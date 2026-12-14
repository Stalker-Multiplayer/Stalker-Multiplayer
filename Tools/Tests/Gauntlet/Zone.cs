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
    static readonly Regex Forecast = new(@"forecast seed=\d+ clock=\d+->\d+ duration=15s keys=\d+ weather=\S+");
    static readonly Regex Listener = new(@"LogNet: .*?IpNetDriver listening on port (\d+)");
    static readonly Regex Failure = new(@"Fatal error:|Ensure condition failed:|LogNet: Error:|LogScript: Warning: Accessed None|LogStalkerSettings: Warning: Cannot read server config|LogStalkerPlayer: (Error:|Warning: Failed to (spawn|possess))");

    readonly string map, run;
    readonly int timeout, profileSeconds;
    readonly Dictionary<IAppInstance, ILogStreamReader> readers = new();
    readonly Dictionary<IAppInstance, HashSet<int>> counts = new();
    readonly Dictionary<IAppInstance, List<string>> forecasts = new();
    readonly Stopwatch stage = new();
    int ready, entered, listeners, port, nextForecast = -1, samples;
    bool loaded, verified;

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
                if (line.Contains($"LogStalkerGameMode: Sublevel loaded map={map} mode=Zone")) loaded = true;
                if (line.Contains("Zone ready "))
                {
                    if (++ready != 1 || !Regex.IsMatch(line, @"Zone ready lootSpots=[1-9]\d* players=0\b"))
                        throw new Exception(line);
                }
                if (Regex.IsMatch(line, @"Entered Zone controller=\S+ clock=\d+"))
                {
                    if (forecasts[app].Count < 2 || ++entered > 2)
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
            var forecast = Forecast.Match(line);
            if (forecast.Success) forecasts[app].Add(forecast.Value);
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
                throw new TimeoutException($"Zone {map}: clients={clients.Length}, loaded={loaded}, ready={ready}, listeners={listeners}, entered={entered}, forecasts={forecasts[server].Count}, next={nextForecast}");

            if (!loaded || ready == 0 || forecasts[server].Count < 2) return;
            if (listeners < 2) throw new Exception("No gameplay listener after server travel");
            int n = clients.Length;
            if (n > 0 && (entered < n || !counts[server].Contains(n) || clients.Any(c => !counts[c].Contains(n)))) return;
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
            if (forecasts[server].Count <= nextForecast || clients.Any(c => !forecasts[c].Contains(forecasts[server][nextForecast]))) return;
            if (!verified)
            {
                ReportInfo($"Zone {map}: empty world advanced, both clients replicated counts and {forecasts[server][nextForecast]}");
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
