using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;
using Gauntlet;

namespace StalkerMP;

// RunUnreal -build=editor maps these roles to EditorServer and EditorGame.
public sealed class Zone : UnrealTestNode<UnrealTestConfiguration>
{
    const string SettingsFile = "Server_Zone.cfg";
    const string Options = "-NoSteam -NoSound -NoSplash -NoCrashDialog -ForceLogFlush -unattended " +
        "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False";
    static readonly Regex Forecast = new(@"forecast seed=(\d+) clock=(\d+)->(\d+) duration=15s keys=(\d+) weather=\S+");
    static readonly Regex Interval = new(@"interval seed=(\d+) key=(\d+) seconds=(-?\d+)->(\d+)");
    static readonly Regex LocalMap = new(@"Local map ready layer=(\S+) data=\S+ material=(\S+)");
    static readonly Regex Queued = new(@"Waiting for Zone controller=(\S+)");
    static readonly Regex Entered = new(@"Entered Zone controller=(\S+) clock=\d+");
    static readonly Regex Listener = new(@"LogNet: .*?IpNetDriver listening on port (\d+)");
    static readonly Regex Failure = new(@"Fatal error:|Ensure condition failed:|LogNet: Error:|LogScript: Warning: Accessed None|LogStalkerSettings: Warning: Cannot read server config|LogStalker(GameMode|Weather|Network): Error:|LogStalkerPlayer: (Error:|Warning: Failed to (spawn|possess))");

    readonly string map, run;
    readonly int timeout, profileSeconds;
    readonly bool earlyJoin;
    readonly Dictionary<IAppInstance, ILogStreamReader> readers = new();
    readonly Dictionary<IAppInstance, HashSet<int>> counts = new();
    readonly Dictionary<IAppInstance, List<ForecastLog>> forecasts = new();
    readonly HashSet<IAppInstance> mapsReady = new();
    readonly HashSet<string> entered = new();
    readonly Stopwatch stage = new();
    int ready, listeners, port, nextForecast = -1, samples;
    bool loaded, verified, awaitingJoin;
    string queued;

    // A header can match even when a client stays on the first interpolation pair.
    // Compare the intervals actually selected on each machine, allowing clock corrections.
    sealed class ForecastLog
    {
        public readonly string Header;
        readonly string seed;
        readonly int start, keys;
        readonly Dictionary<int, (int From, int To)> intervals = new();

        public ForecastLog(Match match)
        {
            Header = match.Value;
            seed = match.Groups[1].Value;
            start = int.Parse(match.Groups[2].Value);
            keys = int.Parse(match.Groups[4].Value);
            if ((start + 21600) % 86400 != int.Parse(match.Groups[3].Value))
                throw new Exception($"Expected a six-hour forecast: {Header}");
        }

        public void Record(Match match)
        {
            int index = int.Parse(match.Groups[2].Value);
            int from = int.Parse(match.Groups[3].Value), to = int.Parse(match.Groups[4].Value);
            if (seed != match.Groups[1].Value || index >= keys - 1 || from >= to ||
                (intervals.TryGetValue(index, out var existing) && existing != (from, to)) ||
                (intervals.TryGetValue(index - 1, out var previous) && previous.To != from) ||
                (intervals.TryGetValue(index + 1, out var next) && next.From != to))
                throw new Exception($"Invalid interval for {Header}: {match.Value}");
            intervals[index] = (from, to);
        }

        public bool AdvancedWith(params ForecastLog[] clients)
        {
            var common = intervals.Where(pair => clients.All(c =>
                c.intervals.TryGetValue(pair.Key, out var other) && other == pair.Value)).ToArray();
            return common.Length >= 3 && common.Any(pair => pair.Value.From >= start + 4 * 3600);
        }
    }

    public Zone(UnrealTestContext context) : base(context)
    {
        map = context.TestParams.ParseValue("ZoneMap", "Develop").ToLowerInvariant() switch
        {
            "develop" => "Develop",
            "zaton" => "Zaton",
            _ => throw new ArgumentException("ZoneMap must be Develop or Zaton")
        };
        run = context.TestParams.ParseValue("ZoneRun", "");
        timeout = context.TestParams.ParseValue("ZoneTimeout", 180);
        profileSeconds = context.TestParams.ParseValue("ProfileSeconds", 0);
        earlyJoin = context.TestParams.ParseValue("ZoneEarlyJoin", 0) != 0;
        if (earlyJoin && profileSeconds > 0) throw new ArgumentException("Cannot profile the early join scenario");
    }

    public override UnrealTestConfiguration GetConfiguration()
    {
        if (CachedConfig != null) return CachedConfig;
        var config = base.GetConfiguration();
        config.MaxDuration = timeout * 4 + profileSeconds + 30;
        var server = config.RequireRole(UnrealTargetRole.Server);
        var settings = Directory.CreateDirectory(Path.Combine(run, "Server")).FullName;
        var template = Path.Combine(Path.GetDirectoryName(Context.Options.ProjectPath.ToNormalizedPath()),
            "GameFiles", "ConfigExamples", SettingsFile);
        File.WriteAllLines(Path.Combine(settings, SettingsFile), File.ReadLines(template).Select(line =>
            line.StartsWith("Maps=") ? $"Maps={map}" :
            line.StartsWith("Zone_DayLengthMinutes=") ? "Zone_DayLengthMinutes=1" : line));
        server.CommandLine = $@"{Options} -SettingsDir=""{settings}"" -ServerConfig={SettingsFile} -Port=17778 -QueryPort=37017";
        if (earlyJoin) server.CommandLine += " -ZoneTestEarlyJoin";
        if (profileSeconds > 0)
            server.CommandLine += $@" -trace=cpu,frame,log,net -NetTrace=1 -tracefile=""{run}\Server.utrace""";

        int index = 0;
        foreach (var client in config.RequireRoles(UnrealTargetRole.Client, 2))
        {
            settings = Directory.CreateDirectory(Path.Combine(run, $"Client{++index}")).FullName;
            File.WriteAllText(Path.Combine(settings, "Video.cfg"), "FPSLimit=60\n");
            client.DeferredLaunch = true;
            client.CommandLine = $@"{Options} -SettingsDir=""{settings}""";
        }
        return config;
    }

    void ReadEvents(IAppInstance app, bool server)
    {
        if (app.HasExited) throw new Exception($"Unexpected exit ({app.ExitCode}): {app.CommandLine}");
        if (!readers.ContainsKey(app))
        {
            readers[app] = app.GetLogReader();
            counts[app] = new();
            forecasts[app] = new();
        }
        foreach (var line in readers[app].EnumerateNextLines())
        {
            if (Failure.IsMatch(line)) throw new Exception(line);
            if (server)
            {
                if (line.Contains("Zone awaiting early join")) awaitingJoin = true;
                var waiting = Queued.Match(line);
                if (waiting.Success)
                {
                    if (!earlyJoin || !awaitingJoin || ready != 0 || queued != null)
                        throw new Exception($"Unexpected waiting player: {line}");
                    queued = waiting.Groups[1].Value;
                }
                if (line.Contains($"LogStalkerGameMode: Sublevel loaded map={map} mode=Zone")) loaded = true;
                if (line.Contains("Zone ready "))
                {
                    if (!loaded || ++ready != 1 || (earlyJoin && queued == null) ||
                        !Regex.IsMatch(line, $@"Zone ready lootSpots=[1-9]\d* players={(earlyJoin ? 1 : 0)}\b"))
                        throw new Exception(line);
                }
                var entry = Entered.Match(line);
                if (entry.Success)
                {
                    string controller = entry.Groups[1].Value;
                    if (ready != 1 || (!earlyJoin && forecasts[app].Count < 2) ||
                        (earlyJoin && entered.Count == 0 && queued != controller) ||
                        !entered.Add(controller) || entered.Count > 2)
                        throw new Exception($"Unexpected Zone entry: {line}");
                }
                var listener = Listener.Match(line);
                if (listener.Success)
                {
                    ++listeners;
                    port = int.Parse(listener.Groups[1].Value);
                }
            }
            var count = Regex.Match(line, server ? @"LogStalkerNetwork: Authority players=(\d+)" : @"LogStalkerNetwork: Replicated players=(\d+)");
            if (count.Success) counts[app].Add(int.Parse(count.Groups[1].Value));
            var localMap = LocalMap.Match(line);
            if (!server && localMap.Success)
            {
                string material = map == "Develop" ? "Map_Develop_BR_Mat" : "map_zaton_BR_Mat";
                if (localMap.Groups[1].Value != $"{map}_BR" ||
                    !localMap.Groups[2].Value.Equals(material, StringComparison.OrdinalIgnoreCase))
                    throw new Exception($"Unexpected gameplay map: {line}");
                mapsReady.Add(app);
            }
            var forecast = Forecast.Match(line);
            if (forecast.Success) forecasts[app].Add(new ForecastLog(forecast));
            var interval = Interval.Match(line);
            if (interval.Success && forecasts[app].Count > 0)
                forecasts[app][^1].Record(interval);
        }
    }

    public override void TickTest(UnrealSessionInstance session)
    {
        base.TickTest(session);
        try
        {
            if (!stage.IsRunning) stage.Start();
            var server = session.ServerApp;
            var clients = session.ClientApps;
            ReadEvents(server, true);
            foreach (var client in clients) ReadEvents(client, false);
            if (!verified && stage.Elapsed.TotalSeconds > timeout)
                throw new TimeoutException($"Zone {map}: clients={clients.Length}, loaded={loaded}, ready={ready}, listeners={listeners}, waiting={queued}, entered={entered.Count}, maps={mapsReady.Count}, forecasts={forecasts[server].Count}, next={nextForecast}");

            int n = clients.Length;
            if (earlyJoin && n == 0)
            {
                if (!awaitingJoin || listeners < 2) return;
            }
            else if (!loaded || ready == 0 || forecasts[server].Count < (earlyJoin ? 1 : 2)) return;
            // Profiling also runs against older copies via -ProjectRoot. Use the same
            // header-based sampling window on both sides of that comparison.
            if (!earlyJoin && profileSeconds == 0 && !forecasts[server][0].AdvancedWith())
                throw new Exception($"Weather did not advance on the empty server: {forecasts[server][0].Header}");
            if (listeners < 2) throw new Exception("No gameplay listener after server travel");
            if (n > 0 && (entered.Count < n || !counts[server].Contains(n) ||
                clients.Any(c => !counts[c].Contains(n) || (profileSeconds == 0 && !mapsReady.Contains(c))))) return;
            if (n < 2)
            {
                // Travel opens another socket. Resolve it before launching each deferred role.
                var role = session.DeferredRoles.First().Role;
                var install = (WindowsAppInstall)session.FindInstallForDeferredRole(role);
                // EditorGame needs the URL immediately after the project, before any switches.
                install.CommandArguments = Regex.Replace(install.CommandArguments, @"(?i)\.uproject""?(?=\s)", $"$0 127.0.0.1:{port}");
                if (!install.CommandArguments.Contains($"127.0.0.1:{port}") || !session.LaunchDeferredRole(role))
                    throw new Exception($"Failed to launch Zone client: {install.CommandArguments}");
                ReportInfo($"Zone {map}: starting client {n+1} on port {port}");
                stage.Restart();
                return;
            }
            if (nextForecast < 0)
            {
                nextForecast = forecasts[server].Count;
                stage.Restart();
            }
            if (!verified)
            {
                // Both deferred clients must see progression within the same complete forecast.
                if (forecasts[server].Count <= nextForecast) return;
                var expected = forecasts[server][nextForecast];
                var observed = clients.Select(c => forecasts[c].Find(f => f.Header == expected.Header)).ToArray();
                if (observed.Any(f => f == null) || (profileSeconds == 0 && !expected.AdvancedWith(observed))) return;
                ReportInfo(profileSeconds > 0
                    ? $"Zone {map}: sampling after both clients matched player counts and {expected.Header}"
                    : $"Zone {map}: {(earlyJoin ? "early player admitted" : "empty world advanced")}, both clients matched the map, players and intervals of {expected.Header}");
                verified = true;
                stage.Restart();
            }
            if (profileSeconds > 0 && !Sample(((LocalAppProcess)server).ProcessResult.ProcessObject)) return;
            MarkTestComplete();
            SetUnrealTestResult(TestResult.Passed);
        }
        catch (Exception error)
        {
            ReportError("{0}", error.Message);
            MarkTestComplete();
            SetUnrealTestResult(TestResult.Failed);
        }
    }

    public override void StopTest(StopReason reason)
    {
        // Release the role logs before Gauntlet moves artifacts out of the device cache.
        foreach (var reader in readers.Values.OfType<IDisposable>()) reader.Dispose();
        readers.Clear();
        base.StopTest(reason);
    }

    bool Sample(Process server)
    {
        double elapsed = stage.Elapsed.TotalSeconds;
        if (elapsed < samples) return false;
        server.Refresh();
        using var csv = new StreamWriter(Path.Combine(run, "Server.csv"), append: samples > 0);
        if (samples++ == 0) csv.WriteLine("Map,ElapsedSeconds,ServerUptimeSeconds,PrivateMiB,WorkingSetMiB,CpuSeconds");
        csv.WriteLine(FormattableString.Invariant($"{map},{elapsed:F3},{(DateTime.Now - server.StartTime).TotalSeconds:F3},{server.PrivateMemorySize64 / 1048576d:F2},{server.WorkingSet64 / 1048576d:F2},{server.TotalProcessorTime.TotalSeconds:F3}"));
        if (elapsed < profileSeconds) return false;
        if (new FileInfo(Path.Combine(run, "Server.utrace")).Length == 0) throw new Exception("Empty server trace");
        return true;
    }
}
