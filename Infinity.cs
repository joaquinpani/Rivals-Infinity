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

    static void CheckInstallation() {
        foreach (string file in new[] {"RivalsofAether.exe", "RoAPad_50.dll", "data.win",
                                      "splash.png", "Infinity.ico", "InfinityLogo.bgra", "Nebula.bank", "audiogroup2.dat", "audiogroup3.dat"}) {
            if (!File.Exists(Path.Combine(Game, file)))
                throw new FileNotFoundException("La copia local de Infinity no está preparada. Falta " + file);
        }
        if (!File.Exists(Path.Combine(Root, "preparar50.py")))
            throw new FileNotFoundException("Falta preparar50.py");
    }

    static void Launch() {
        if (Process.GetProcessesByName("RivalsofAether").Length != 0)
            throw new InvalidOperationException("Rivals ya está abierto.");
        var prepare = new ProcessStartInfo("python.exe", "-X utf8 preparar50.py") {
            WorkingDirectory = Root, UseShellExecute = false, CreateNoWindow = true
        };
        using (var catalog = Process.Start(prepare)) {
            catalog.WaitForExit();
            if (catalog.ExitCode != 0)
                throw new InvalidOperationException("No se pudo preparar el catálogo. Comprueba Steam, Python y PowerShell 7.");
        }
        var start = new ProcessStartInfo(Path.Combine(Game, "RivalsofAether.exe")) {
            WorkingDirectory = Game, UseShellExecute = false
        };
        using (var game = Process.Start(start)) game.WaitForExit();
    }

    [STAThread]
    static int Main(string[] args) {
        bool check = args.Length == 1 && args[0] == "--check";
        try {
            if (check) { CheckInstallation(); return 0; }
            bool first;
            using (var guard = new Mutex(false, @"Local\RivalsVersus50Launcher", out first)) {
                if (!first) return 3;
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
