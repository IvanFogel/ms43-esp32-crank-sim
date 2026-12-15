// SPDX-License-Identifier: GPL-3.0-only
using Ms43Sim.Core;

// Only normal board inputs are driven. The RAM observations below distinguish
// HRT Performance R1.2's state layout from the optional integration test image.
sealed class SwitchInputs
{
    readonly Machine m;
    readonly ulong hz;
    readonly bool combined;
    int Stage => combined ? m.Bus.Peek16(0x41ab8) - 0xa500 : m.Bus.ExternalRam[0x1e10];
    int Menu(bool wheel) => combined ? m.Bus.Peek16(0x41abc) : m.Bus.ExternalRam[wheel ? 0x1e2e : 0x1e11];
    int Preview(bool wheel) => combined ? m.Bus.Peek16(0x41abe) - 0xa500 :
        wheel ? m.Bus.ExternalRam[0x1e2a] : Stage;
    int PedalHigh => m.Bus.Peek16(0xe0fe) >> 8;
    int Brakes => m.Bus.Peek16(0xfd2e) & 0x18;

    public SwitchInputs(string path, bool integrated)
    {
        combined = integrated;
        var opt = new MachineOptions {ExternalRamBytes = 8192, Inputs = BoardInputs.KeyOnEngineStopped};
        m = Machine.Create(FlashImageBuilder.AsFlashedFull(FirmwareImage.Load(path)), opt);
        hz = (ulong)opt.CpuHz;
        m.PowerOn();
        var bus = new CanPartners(m.Scheduler, m.Can.Deliver, () => true);
        bus.Start();
        Set(5.0/7, 5.0/14, false, false);
    }

    void Set(double a, double b, bool first, bool second) =>
        m.Board.SetInputs(BoardInputs.KeyOnEngineStopped.WithAnalog(10, a).WithAnalog(6, b)
                         .WithInput(3, 1, first).WithInput(3, 5, second));

    static void Check(bool ok, string error)
    {
        if (!ok) throw new InvalidDataException(error);
    }

    void Until(ulong at)
    {
        Check(at > m.Cycles, "Non-increasing time");
        m.Run(at - m.Cycles);
        Check(m.Cycles >= at && m.Cycles - at < 500, "Machine stopped before the checkpoint");
    }

    public void Pedal(string path)
    {
        var trace = File.ReadAllLines(path).Select(s => s.Split(' ').Select(int.Parse).ToArray()).ToArray();
        int[] times = [0, 5300, 5800, 6600, 7200, 7600, 8100];
        Check(trace.Length == times.Length, "STEP length");
        for (int i = 0; i < times.Length; ++i)
            Check(trace[i].Length == 3 && Math.Abs((long)trace[i][0] - times[i]) <= 10 &&
                  trace[i][1] == (i == 2 ? 1 : 0) && trace[i][2] == (i is 0 or 4 ? 1 : 0),
                  "Unexpected STEP input");
        Until(hz*5/2);
        Check(Stage == 0 && Menu(false) == 0 && PedalHigh < 16 && Brakes == 0, "Pedal initial state");
        foreach (var test in new[] {"step", "step", "step", "small", "short"})
        {
            int before = Stage, expected = test == "step" ? (before + 1) % 3 : before;
            var at = m.Cycles;
            int peak = 0;
            for (int i = 0; i < trace.Length - 1; ++i)
            {
                bool gas = trace[i][1] == 1, brake = trace[i][2] == 1;
                // Two independent divider strings, each fed from its own nominal 5 V.
                double a = gas ? (test == "small" ? 1.2 : 2.5) : 5.0/7;
                double b = gas ? (test == "small" ? 0.6 : 1.25) : 5.0/14;
                Set(a, b, brake, brake);
                if (i == 0 && test == "short")
                {
                    Until(at + hz*2);
                    Set(a, b, false, false);
                    brake = false;
                }
                Until(at + (ulong)trace[i+1][0] * hz / 1000);
                Check(m.Bus.Peek16(0xe0e4) == 0 && Brakes == (brake ? 24 : 0), "RPM or brake mismatch");
                peak = Math.Max(peak, PedalHigh);
                if (!gas) Check(PedalHigh < 0x10, "Release threshold not reached");
                else Check((PedalHigh >= 0x3c) == (test != "small"), "Press threshold mismatch");
                if (i < 3) Check(Stage == before, "Changed before pedal release");
                if (i == 3 && test != "short")
                {
                    Check(Menu(false) != 0 && Preview(false) == expected, "Wrong release preview");
                    if (combined) Check(Stage == before, "Combined build selected before confirm");
                }
            }
            Check(Menu(false) == 0 && Stage == expected && Brakes == 0, "Pedal final state");
            Console.WriteLine($"PASS {test} {before+1} -> {Stage+1}, peak 0x{peak:X2}, released 0x{PedalHigh:X2}, brakes off");
        }
    }

    public void Wheel(string folder, string? crank)
    {
        const int frameUs = 16320, totalUs = 574 * frameUs;
        var actions = new[] {"NEXT", "NEXT", "NEXT", "PREV", "PREV", "PREV"};
        // Optional crank/cam replay uses a captured six-turn window repeatedly.
        // No changes to the default DME firmware, button state or cruise flags.
        var drive = crank == null ? null : new ShaftTrace(m, crank, hz);
        var epoch = m.Cycles + hz/1000;
        ulong Time(long us) => epoch + (ulong)us * hz/1_000_000;
        m.Board.Drive(7,4,true);
        int expected = 0;
        for (int k = 0; k < actions.Length; ++k)
        {
            var name = actions[k];
            var rows = File.ReadAllLines(Path.Combine(folder, name+".txt"));
            Check(rows.Length == 10334 && rows[0] == $"WHEEL {name} 10332" && rows[^1]=="END 0", "Trace size or name");
            var offset = (long)k * totalUs;
            drive?.Schedule(epoch, offset, offset + totalUs);
            int last = -1;
            for (int i = 1; i < rows.Length-1; ++i)
            {
                var e = rows[i].Split(' ').Select(int.Parse).ToArray();
                Check(e.Length == 2 && e[0] > last && e[0] < totalUs && e[1] == (i & 1), "Bad MFL edge");
                last = e[0];
                // Invert the captured ESP level once for the transistor.
                m.Scheduler.Schedule(Time(offset+e[0]), "MFL", () => m.Board.Drive(7,4,e[1] == 0));
            }
            int next = (expected + (name == "NEXT" ? 1 : 2)) % 3;
            var decoded = new HashSet<int>();
            for (int f = 1; f <= 574; f++)
            {
                Until(Time(offset + f*frameUs));
                if (f < 185) continue;
                int state = m.Bus.ExternalRam[0xb6];
                decoded.Add(state);
                Check((m.Bus.Peek16(0xfd18) & 2)==0 && (m.Bus.Peek16(0xfd9c) & 32)!=0, "Cruise or wheel state");
                Check(Brakes == 0 && PedalHigh < 0x10, "Pedals moved during wheel command");
                if (drive == null) Check(m.Bus.Peek16(0xe0e4) == 0, "Unexpected RPM");
                else drive.CheckRpm();
                if (f <= 421) Check(Stage == expected, "Slot changed before confirmation");
                if (f == 369) Check(Menu(true) != 0 && Preview(true) == expected, "Menu failed to open");
                if (f == 421) Check(Menu(true) != 0 && Preview(true) == next, "Wrong wheel preview");
                if (f == 574) Check(Stage == next && Menu(true) == 0 && state == 7, "Wheel final state");
            }
            Check(decoded.SetEquals(name == "NEXT" ? new[]{7,2,4} : new[]{7,2,3,4}), "Unexpected decoded buttons");
            Console.WriteLine($"PASS {name} {expected+1} -> {Stage+1}, cruise off, released, {drive?.Observed ?? "0 RPM"}");
            expected = next;
        }
    }
}
