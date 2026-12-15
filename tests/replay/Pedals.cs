// SPDX-License-Identifier: GPL-3.0-only
using Ms43Sim.Core;

// A model of the proposed single MCP41HV51 circuit, using two buffered
// outputs and independent digital inputs *after* brake signal conditioning.
// This tests expected firmware values, not the physical connector voltages.
static class Pedals
{
    internal static double Volts(int code, bool enabled)
    {
        const double a = 5.0 * 3 / 4, b = 5.0 / 7;
        if (!enabled) return b;
        const double ra = 750, rb = 6000.0 / 7, rab = 100000;
        return b + (a - b) * (rb + code / 255.0 * rab) / (ra + rb + rab);
    }

    public static void Run(string file, string path)
    {
        var options = new MachineOptions { ExternalRamBytes = 8192, Inputs = BoardInputs.KeyOnEngineStopped };
        var machine = Machine.Create(FlashImageBuilder.AsFlashedFull(FirmwareImage.Load(file)), options);
        machine.PowerOn();
        var partners = new CanPartners(machine.Scheduler, machine.Can.Deliver, () => true);
        partners.Start();
        int brakeBits() => machine.Bus.Peek16(0xFD2E) & 0x18;
        double pedal() => machine.Bus.Peek16(0xE0FE) * 0.0018310546875;
        void Set(double volts, bool brake)
        {
            machine.Board.SetInputs(BoardInputs.KeyOnEngineStopped
                .WithAnalog(10, volts).WithAnalog(6, volts / 2)
                .WithInput(3, 1, brake).WithInput(3, 5, brake));
        }
        var ms = (ulong)options.CpuHz/1000;
        Set(Volts(0, false), false);
        machine.Run(2500 * ms);
        if (brakeBits() != 0 || pedal() > 1)
            throw new InvalidDataException("Unexpected released inputs");
        string[] names = ["BRAKE", "GAS25", "GAS50", "GAS75", "STEP"];
        var trace = File.ReadLines(path).Select(s => s.Split(' ')).GroupBy(s => s[0]).ToArray();
        if (!trace.Select(g => g.Key).SequenceEqual(names))
            throw new InvalidDataException("Incomplete pedal test");
        var errors = new List<string>();
        foreach (var group in trace)
        {
            int brakeCount = 0, brakeMs = 0, marked = 0, next = 0;
            double maxPedal = 0, maxV = 0;
            var at = machine.Cycles;
            foreach (var row in group)
            {
                if (row.Length != 5 || int.Parse(row[1]) != next || row[3] is not ("0" or "1") ||
                    row[4] is not ("0" or "1") || row[3] == "1" && row[4] == "1")
                    throw new InvalidDataException("Invalid control trace");
                double volts = Volts(byte.Parse(row[2]), row[3] == "1");
                maxV = Math.Max(maxV, volts);
                Set(volts, row[4] == "1");
                next += 10;
                machine.Run(at + (ulong)next * ms - machine.Cycles);
                if (brakeBits() == 0x18)
                {
                    if (marked == 0) ++brakeCount;
                    brakeMs += 10;
                }
                marked = brakeBits();
                maxPedal = Math.Max(maxPedal, pedal());
                if (machine.Bus.Peek16(0xE0E4) != 0) throw new InvalidDataException("Unexpected RPM");
            }
            machine.Run(350 * ms);
            var (low, high, count, duration) = group.Key switch {
                "BRAKE" => (0, 1, 1, 5500),
                "GAS25" => (24, 26, 0, 0),
                "GAS50" => (49, 51, 0, 0),
                "GAS75" => (74, 76, 0, 0),
                "STEP" => (49, 51, 2, 5700),
                _ => throw new InvalidDataException("Unknown test")
            };
            Console.WriteLine($"{group.Key}  peak {maxV:F3}/{maxV/2:F3} V, decoded {maxPedal:F2}%, brake {brakeCount} x ({brakeMs} ms total), final {pedal():F2}% / {brakeBits():X2}");
            if (maxPedal < low || maxPedal > high || brakeCount != count || Math.Abs(duration - brakeMs) > 100 ||
                brakeBits() != 0 || pedal() > 1)
                errors.Add(group.Key);
        }
        if (errors.Count != 0) throw new InvalidDataException("Unexpected response to " + string.Join(", ", errors));
    }
}
