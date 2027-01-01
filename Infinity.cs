using System;
using System.IO;
using System.Diagnostics;
using System.Threading;
using System.Windows.Forms;

internal static class Infinity {
    // This executable lives in build/, next to the DLL produced by build.cmd.
    static readonly string Root = Directory.GetParent(
        AppDomain.CurrentDomain.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar)).FullName;
    static readonly string Game = Path.Combine(Root, "Versus50");

    // A local baseline detects changes since setup, not the publisher's identity.
    internal static void CheckComponents(string root) {
        string record = Path.Combine(root, ".orbit-components");
        if (!File.Exists(record)) return; // Manual and earlier installations.
        if ((File.GetAttributes(record) & FileAttributes.ReparsePoint) != 0 ||
            new FileInfo(record).Length > 1024 ||
            (File.GetAttributes(Path.Combine(root, "Versus50")) & FileAttributes.ReparsePoint) != 0)
            throw new InvalidDataException("Invalid Orbit component record or game folder.");
        string[] files = {"prepare50.py", "steam_order.py", "paths50.py",
                          "artwork50.ps1", @"Versus50\RoAPad_50.dll"};
        string[] expected = File.ReadAllLines(record);
        if (expected.Length != files.Length)
            throw new InvalidDataException("Incomplete Orbit component record. Reinstall Infinity.");
        using (var sha = System.Security.Cryptography.SHA256.Create()) {
            for (int i = 0; i < files.Length; ++i) {
                string file = Path.Combine(root, files[i]);
                if ((File.GetAttributes(file) & FileAttributes.ReparsePoint) != 0)
                    throw new InvalidDataException("Linked Infinity component: " + files[i]);
                using (var stream = File.OpenRead(file)) {
                    string hash = BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "");
                    if (!String.Equals(hash, expected[i], StringComparison.OrdinalIgnoreCase))
                        throw new InvalidDataException("Infinity component changed: " + files[i] +
                            ". Back up personal files and reinstall Infinity.");
                }
            }
        }
    }

    static void CheckInstallation() {
        CheckComponents(Root);
        foreach (string file in new[] {"RivalsofAether.exe", "RoAPad_50.dll", "data.win",
                                      "splash.png", "Infinity.ico", "InfinityLogo.bgra", "Nebula.bank", "audiogroup2.dat", "audiogroup3.dat"}) {
            if (!File.Exists(Path.Combine(Game, file)))
                throw new FileNotFoundException("Local installation incomplete. Missing " + file);
        }
        if (!File.Exists(Path.Combine(Root, "prepare50.py")))
            throw new FileNotFoundException("Missing prepare50.py");
    }

    static void Launch() {
        if (Process.GetProcessesByName("RivalsofAether").Length != 0)
            throw new InvalidOperationException("Rivals is already running.");
        var prepare = RuntimeTrust.Python(Root, "prepare50.py");
        using (var catalog = Process.Start(prepare)) {
            catalog.WaitForExit();
            if (catalog.ExitCode != 0)
                throw new InvalidOperationException("Could not build the roster. Check Steam, Python and PowerShell 7.");
        }
        var start = new ProcessStartInfo(Path.Combine(Game, "RivalsofAether.exe")) {
            WorkingDirectory = Game, UseShellExecute = false
        };
        using (var game = Process.Start(start)) {
            game.WaitForExit();
            if (game.ExitCode != 0)
                throw new InvalidOperationException("Rivals closed unexpectedly (0x" +
                    game.ExitCode.ToString("X8") + "). Check the Windows Application log and report this code with your Orbit version.");
        }
    }

    [STAThread]
    static int Main(string[] args) {
        bool check = args.Length == 1 && args[0] == "--check";
        try {
            if (check) { CheckInstallation(); return 0; }
            bool first;
            using (var guard = new Mutex(false, @"Local\RivalsVersus50Launcher", out first)) {
                if (!first)
                    throw new InvalidOperationException("Another Infinity launcher is active. Close the other copy of Rivals or wait for setup to finish.");
                CheckInstallation();
                Launch();
            }
            return 0;
        } catch (Exception ex) {
            if (!check) MessageBox.Show(ex.Message, "Infinity", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 2;
        }
    }
}
