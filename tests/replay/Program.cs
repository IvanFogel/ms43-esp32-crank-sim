// SPDX-License-Identifier: GPL-3.0-only
// Logic replay for an unloaded, modelled ECU. No serial or GPIO access.
using Ms43Sim.Core;

if (args is [var image, var slow, "cam-temperature", var fast])
{
    CamTemperature.Run(image, slow, fast);
    return;
}
if (args is [var fw, var trace, "hrt-pedal" or "bench-pedal"])
{
    new SwitchInputs(fw, args[2] == "bench-pedal").Pedal(trace);
    return;
}
if (args is [var fwLive, var dir, "hrt-live" or "bench-live", ..] && args.Length <= 4)
{
    new SwitchInputs(fwLive, args[2] == "bench-live").Wheel(dir, args.Length == 4 ? args[3] : null);
    return;
}
if (args is [var padImage, var capture, "pads", ..] && args.Length <= 4)
{
    Pads.Run(padImage, capture, args.Length == 4 ? args[3] : null);
    return;
}
if (args is [var pedalImage, var pedalFile, "pedals"])
{
    Pedals.Run(pedalImage, pedalFile);
    return;
}

if (args.Length != 3 || !int.TryParse(args[2], out var rpm) || rpm is not (850 or 1000))
    throw new ArgumentException("Expected IMAGE.bin SYMBOLS.txt 850|1000");

var symbols = File.ReadLines(args[1]).Select(s =>
{
    var v = s.Split(' ').Select(int.Parse).ToArray();
    if (v is not [23 or 25 or 26, 0 or 1, > 0 and < 32768])
        throw new InvalidDataException("Expected pin, GPIO level and microseconds");
    return (Pin: v[0], Level: v[1] == 1, Us: v[2]);
}).ToArray();
var turn = rpm == 850 ? 70588 : 60000;
int Duration(int pin) => symbols.Where(s => s.Pin == pin).Sum(s => s.Us);
if (Duration(25) != turn || Duration(26) != 2 * turn || Duration(23) != 2 * turn)
    throw new InvalidDataException("Incomplete or mismatched cycles");

void Run(string label, int? intakeLead, int? exhaustLead, int intakeRaw, int exhaustRaw, int tolerance = 1)
{
    var options = new MachineOptions { ExternalRamBytes = 8192, Inputs = BoardInputs.KeyOnEngineStopped };
    var machine = Machine.Create(FlashImageBuilder.AsFlashedFull(FirmwareImage.Load(args[0])), options);
    var board = machine.Board;
    var hz = (ulong)options.CpuHz;
    machine.PowerOn();
    var bus = new CanPartners(machine.Scheduler, machine.Can.Deliver, () => true);
    bus.Start();
    void Drive(int gpio, bool level)
    {
        if (gpio == 25)
        {
            board.Drive(2, 15, level);
            board.Drive(3, 0, level);
            board.Drive(3, 2, level);
        }
        else board.Drive(2, gpio == 26 ? 14 : 13, level);
    }
    foreach (var pin in new[] {25, 26, 23}) Drive(pin, true);
    machine.Run(hz * 2);
    var start = machine.Cycles + hz / 100;
    void Schedule(int pin, int lead, int repeats)
    {
        long us = -lead;
        var entries = symbols.Where(x => x.Pin == pin).ToArray();
        for (int i = 0; i < repeats; ++i)
        foreach (var segment in entries)
        {
            // One inverting stage on each pin. Consecutive same-level intervals
            // produce no additional edges at the ECU.
            var time = (ulong)((long)start + us * (long)hz / 1_000_000);
            machine.Scheduler.Schedule(time, "RMT", () => Drive(pin, !segment.Level));
            us += segment.Us;
        }
    }
    // Give the exhaust measurement time to become valid. At 850 rpm the
    // first 16 cycles may still report zero, even with both signals present.
    const int cycles = 48;
    Schedule(25, 0, 2 * cycles);
    if (intakeLead.HasValue) Schedule(26, intakeLead.Value, cycles);
    if (exhaustLead.HasValue) Schedule(23, exhaustLead.Value, cycles);
    var samples = new List<(int In, int Ex)>();
    var firstExhaust = 0;
    for (int i = 0; i < cycles; i++)
    {
        var target = start + (ulong)((2*i + 1) * turn) * hz / 1_000_000;
        machine.Run(target - machine.Cycles);
        var values = VariableTrace.Sample(machine, null);
        int Read(string name) => (int)values[VariableTrace.Columns.ToList().IndexOf(name)]!.Value;
        if (Read("cam_ex_raw") > 0 && firstExhaust == 0) firstExhaust = i + 1;
        if (i < cycles - 4) continue;
        if (Math.Abs(Read("rpm_ecu") - rpm) > 2 || Read("f900") != 2)
            throw new InvalidDataException($"No stable crank sync in {label}");
        samples.Add((Read("cam_in_raw"), Read("cam_ex_raw")));
    }
    Console.WriteLine($"{rpm} {label}: sync 2, first exhaust sample {firstExhaust}, last raw intake/exhaust {string.Join(" ", samples)}");
    if (samples.Any(p => Math.Abs(p.In - intakeRaw) > tolerance || Math.Abs(p.Ex - exhaustRaw) > tolerance))
        throw new InvalidDataException($"Unexpected cam readings in {label}");
}

// A crank-only ECU may report the intake default of 160. To prove each channel
// reaches the right input, perturb *one* cam at a time in the model only.
// 6 crank degrees is one nominal tooth, 16 counts of 0.375 degrees each.
Run("crank only", null, null, 160, 0);
Run("fixed cams", 0, 0, 160, 120);
Run("launch spread", 100, 50, 160, 120, 3);
Run("intake advanced 6 deg", turn / 60, 0, 144, 120);
Run("exhaust retarded 6 deg", 0, -turn / 60, 160, 104);
