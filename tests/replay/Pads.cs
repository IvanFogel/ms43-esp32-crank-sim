// SPDX-License-Identifier: GPL-3.0-only
using Ms43Sim.Core;

static class Pads
{
    // A six-turn slice aligned by decode.py on the second observed gap.
    // Preserve each measured timestamp, including inter-channel start skew.
    public static void Run(string file, string path, string? cycle)
    {
        var lines = File.ReadAllLines(path);
        var header = lines[0].Split(' ').Select(int.Parse).ToArray();
        if (header is not [850 or 1000, > 0]) throw new InvalidDataException("Capture header");
        var rpm = header[0];
        var period = header[1];
        if (Math.Abs(period - 360_000_000.0/rpm) > 100)
            throw new InvalidDataException("Capture length");
        var edges = lines.Skip(1).Select(line => line.Split(' ').Select(int.Parse).ToArray()).ToArray();
        if (edges.Length != 708 || edges[0] is not [0, 7] ||
            edges.Any(e => e is not [>= 0, >= 0 and <= 7] || e[0] >= period) ||
            edges.Zip(edges.Skip(1)).Any(p => p.First[0] >= p.Second[0]))
            throw new InvalidDataException("Expected 696 crank and 12 cam edges");
        var options = new MachineOptions { ExternalRamBytes = 8192, Inputs = BoardInputs.KeyOnEngineStopped };
        var machine = Machine.Create(FlashImageBuilder.AsFlashedFull(FirmwareImage.Load(file)), options);
        var hz = (ulong)options.CpuHz;
        machine.PowerOn();
        var partners = new CanPartners(machine.Scheduler, machine.Can.Deliver, () => true);
        partners.Start();
        void Drive(int bits)
        {
            // The three hypothetical transistor interfaces invert GPIO25, GPIO26 and GPIO23.
            bool crank = (bits & 1) == 0;
            machine.Board.Drive(2, 15, crank);
            machine.Board.Drive(3, 0, crank);
            machine.Board.Drive(3, 2, crank);
            machine.Board.Drive(2, 14, (bits & 2) == 0);
            machine.Board.Drive(2, 13, (bits & 4) == 0);
        }
        Drive(0);
        machine.Run(hz * 2);
        var start = machine.Cycles + hz/100;
        ulong Time(int us) => start + (ulong)us * hz / 1_000_000;
        var stopUs = cycle == null ? 16 * period : 9_500_000;
        for (int n = 0; n * period < stopUs; n++)
        foreach (var e in edges)
        {
            var t = n * period + e[0];
            if (t < stopUs) machine.Scheduler.Schedule(Time(t), "measured pin", () => Drive(e[1]));
        }
        machine.Scheduler.Schedule(Time(stopUs), "stop", () => Drive(0));
        var samples = new List<(int Rpm, int In, int Ex)>();
        void Sample()
        {
            var values = VariableTrace.Sample(machine, null);
            int Read(string name) => (int)values[VariableTrace.Columns.ToList().IndexOf(name)]!.Value;
            if (Read("f900") != 2 || machine.Bus.Peek16(0xE5AE) != 0)
                throw new InvalidDataException("Crank sync lost");
            samples.Add((Read("rpm_ecu"), Read("cam_in_raw"), Read("cam_ex_raw")));
        }
        if (cycle == null)
        {
            for (int i = 0; i < 48; i++)
            {
                machine.Run(Time((2*i+1)*period/6) - machine.Cycles);
                if (i >= 24) Sample();
            }
        }
        else
        {
            double peak = 0;
            int brakeMs = 0, index = 0;
            foreach (var line in File.ReadLines(cycle))
            {
                var fields = line.Split(' ');
                if (fields.Length != 5 || fields[0] != $"CYCLE{rpm}" || int.Parse(fields[1]) != index * 10
                    || index > 950 || fields[3] is not ("0" or "1") || fields[4] is not ("0" or "1"))
                    throw new InvalidDataException("Cycle trace mismatch");
                var v = Pedals.Volts(byte.Parse(fields[2]), fields[3] == "1");
                var brake = fields[4] == "1";
                if (brake && fields[3] == "1") throw new InvalidDataException("Pedal overlap");
                machine.Board.SetInputs(BoardInputs.KeyOnEngineStopped
                    .WithAnalog(10, v).WithAnalog(6, v/2)
                    .WithInput(3, 1, brake).WithInput(3, 5, brake));
                ++index;
                machine.Run(Time(index * 10_000) - machine.Cycles);
                var pedal = machine.Bus.Peek16(0xE0FE) * 0.0018310546875;
                peak = Math.Max(peak, pedal);
                if ((machine.Bus.Peek16(0xFD2E) & 0x18) == 0x18)
                {
                    if (pedal > 1 || index < 750) throw new InvalidDataException("Unexpected brake response");
                    brakeMs += 10;
                }
                if (index >= 300 && index < 950 && index % 10 == 0) Sample();
            }
            Console.WriteLine($"Combined {rpm} rpm, peak {peak:F2}%, brake {brakeMs} ms");
            if (index != 951 || peak < 24 || peak > 26 || brakeMs < 640 || brakeMs > 760)
                throw new InvalidDataException("Combined controls outside target");
        }
        Console.WriteLine($"Pad replay {rpm} rpm, {samples.Count} samples. ECU speed {samples.Min(p=>p.Rpm)}..{samples.Max(p=>p.Rpm)}, raw intake {samples.Min(p=>p.In)}..{samples.Max(p=>p.In)}, exhaust {samples.Min(p=>p.Ex)}..{samples.Max(p=>p.Ex)}");
        if (samples.Any(p => Math.Abs(p.Rpm-rpm) > 5 || Math.Abs(p.In-160)>3 || Math.Abs(p.Ex-120)>3))
            throw new InvalidDataException("Speed or cam response outside expected range");
        machine.Run(hz * 2);
        if (machine.Bus.Peek16(0xE0E4) != 0 || (machine.Bus.Peek16(0xF900) & 255) == 2 ||
            (machine.Bus.Peek16(0xFD2E) & 0x18) != 0 || machine.Bus.Peek16(0xE0FE) > 546)
            throw new InvalidDataException("Machine did not return to zero");
        Console.WriteLine("PASS input replay and return to zero RPM");
    }
}
