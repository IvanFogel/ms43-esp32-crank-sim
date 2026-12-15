// SPDX-License-Identifier: GPL-3.0-only
using Ms43Sim.Core;

sealed class ShaftTrace
{
    readonly int[][] edges;
    readonly int period;
    readonly int rpm;
    readonly Machine m;
    readonly ulong hz;

    public ShaftTrace(Machine machine, string file, ulong cpuHz)
    {
        m = machine;
        hz = cpuHz;
        var lines = File.ReadAllLines(file);
        var header = lines[0].Split(' ').Select(int.Parse).ToArray();
        if (header is not [850 or 1000, > 0]) throw new InvalidDataException("Shaft trace header");
        rpm = header[0];
        period = header[1];
        if (Math.Abs(period - 360_000_000.0/rpm) > 100) throw new InvalidDataException("Shaft period");
        edges = lines.Skip(1).Select(line => line.Split(' ').Select(int.Parse).ToArray()).ToArray();
        if (edges.Length != 708 || edges[0] is not [0, 7] ||
            edges.Any(e => e is not [>= 0, >= 0 and <= 7] || e[0] >= period) ||
            edges.Zip(edges.Skip(1)).Any(p => p.First[0] >= p.Second[0]))
            throw new InvalidDataException("Shaft trace edges");
        Drive(0);
    }

    void Drive(int bits)
    {
        bool crank = (bits & 1) == 0;
        m.Board.Drive(2, 15, crank);
        m.Board.Drive(3, 0, crank);
        m.Board.Drive(3, 2, crank);
        m.Board.Drive(2, 14, (bits & 2) == 0);
        m.Board.Drive(2, 13, (bits & 4) == 0);
    }

    public void Schedule(ulong epoch, long firstUs, long limitUs)
    {
        for (long offset = firstUs / period * period; offset < limitUs; offset += period)
            foreach (var edge in edges)
            {
                long us = offset + edge[0];
                if (us >= firstUs && us < limitUs)
                    m.Scheduler.Schedule(epoch + (ulong)us*hz/1_000_000, "shaft", () => Drive(edge[1]));
            }
    }

    int low = int.MaxValue, high;
    public string Observed => $"sync 2, {low}..{high} RPM";
    public void CheckRpm()
    {
        int sync = m.Bus.Peek16(0xf900) & 255;
        int actual = m.Bus.Peek16(0xe0e4);
        if (sync != 2 || m.Bus.Peek16(0xe5ae) != 0)
            throw new InvalidDataException($"Shaft sync state {sync} at {actual} RPM");
        low = Math.Min(low, actual);
        high = Math.Max(high, actual);
        // A 60,008 us turn corresponds to 999.87 RPM. Truncation to an
        // integer can yield 999, even with full crank synchronization.
        if (Math.Abs(actual - rpm) > 1)
            throw new InvalidDataException($"Speed outside {rpm} +/-1 RPM, observed {actual}, sync {sync}");
    }
}
