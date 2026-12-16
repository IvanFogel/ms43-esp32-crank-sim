// SPDX-License-Identifier: GPL-3.0-only
// A paired experiment for a modeled M54B25 bench. No serial or GPIO access.
using Ms43Sim.Core;

static class CamTemperature
{
    // One crank tooth of extra exhaust delay in the 1,000 RPM step gives
    // a distinct reading. Returning to 850 then reveals a held value even if
    // the field was nonzero when the new run began.
    public static void Run(string file, string slowFile, string fastFile)
    {
        var image = FirmwareImage.Load(file);
        var index = VariableTrace.Columns.Select((name, i) => (name, i))
            .ToDictionary(column => column.name, column => column.i);
        var idle = BoardInputs.KeyOnEngineStopped.WithInput(3, 1, true).WithInput(3, 5, false)
            .WithAnalog(10, 0).WithAnalog(6, 0);
        var openAir = idle.WithMuxA(1, 5);
        var openCoolant = idle.WithMuxA(3, 5);
        var bothOpen = openAir.WithMuxA(3, 5);
        Console.WriteLine("model,step,rpm,delay_us,coolant_c,air_c,raw_in,raw_ex");
        Check("normal", idle, false);
        Check("air-open", openAir, false);
        Check("coolant-open", openCoolant, false);
        Check("both-open", bothOpen, true);
        Check("coolant-zero", idle.WithMuxA(3, SensorCurves.CoolantVolts(0)), false);
        Check("coolant-minus30", idle.WithMuxA(3, SensorCurves.CoolantVolts(-30)), true);

        void Check(string label, BoardInputs inputs, bool held)
        {
            var options = new MachineOptions { ExternalRamBytes = 8192, Inputs = inputs };
            var m = Machine.Create(FlashImageBuilder.AsFlashedFull(image), options);
            var hz = (ulong)options.CpuHz;
            m.PowerOn();
            m.Board.Drive(7, 4, true);
            var slow = new ShaftTrace(m, slowFile, hz);
            var fast = new ShaftTrace(m, fastFile, hz);
            if (slow.Rpm != 850 || fast.Rpm != 1000)
                throw new InvalidDataException("Expected 850 and 1000 RPM captures in that order");
            m.Run(2 * hz);
            int first = Stage(slow, 1, 0);
            int changed = Stage(fast, 2, 1000);
            int last = Stage(slow, 3, 0);
            bool matches = held ? first == 0 && last == changed
                                : Math.Abs(first - 121) <= 2 && Math.Abs(last - first) <= 1;
            if (!matches || Math.Abs(changed - 105) > 2)
                throw new InvalidDataException($"Different exhaust response for {label}: {first}, {changed}, {last}");

            int Stage(ShaftTrace trace, int step, int delayUs)
            {
                const int duration = 9_450_000;
                ulong start = m.Cycles + hz/100;
                ulong Time(int us) => start + (ulong)us * hz / 1_000_000;
                trace.Schedule(start, 0, duration, delayUs);
                m.Scheduler.Schedule(Time(duration), "stop", trace.Release);

                // Each input changes once per crank revolution. Sample faster
                // than one revolution, with a cadence distinct from either RPM.
                const int startUs = 4_000_000, intervalUs = 50_021, count = 104;
                int intakeEdges = 0, exhaustEdges = 0, lastIn = 0, lastEx = 0;
                var readings = new List<int>();
                double coolant = 0, air = 0;
                int intake = 0, exhaust = 0;
                for (int i = 0; i < count; ++i)
                {
                    int us = startUs + i * intervalUs;
                    m.Run(Time(us) - m.Cycles);
                    trace.CheckRpm();
                    int inCapture = m.Bus.Peek16(0xfe9c), exCapture = m.Bus.Peek16(0xfe9a);
                    if (i > 0 && inCapture != lastIn) ++intakeEdges;
                    if (i > 0 && exCapture != lastEx) ++exhaustEdges;
                    (lastIn, lastEx) = (inCapture, exCapture);
                    var values = VariableTrace.Sample(m, null);
                    double Get(string name) => values[index[name]]
                        ?? throw new InvalidDataException($"Missing model value {name}");
                    coolant = Get("coolant_c");
                    air = Get("intake_c");
                    intake = (int)Get("cam_in_raw");
                    exhaust = (int)Get("cam_ex_raw");
                    readings.Add(exhaust);
                    if (Math.Abs(intake - 159) > 2)
                        throw new InvalidDataException($"Unexpected intake value in {label} at {us} us");
                }
                double turns = (count - 1) * intervalUs * (double)trace.Rpm / 60_000_000;
                if (Math.Abs(intakeEdges - turns) > 1 || Math.Abs(exhaustEdges - turns) > 1)
                    throw new InvalidDataException($"Cam edge counts in {label}: {intakeEdges}, {exhaustEdges}");
                if (readings.Max() - readings.Min() > 2)
                    throw new InvalidDataException($"Unstable exhaust reading for {label}");
                Console.WriteLine(FormattableString.Invariant(
                    $"{label},{step},{trace.Rpm},{delayUs},{coolant},{air},{intake},{exhaust}"));
                m.Run(Time(duration + 1_500_000) - m.Cycles);
                if (m.Bus.Peek16(0xe0e4) != 0)
                    throw new InvalidDataException("RPM did not return to zero");
                return exhaust;
            }
        }
    }
}
