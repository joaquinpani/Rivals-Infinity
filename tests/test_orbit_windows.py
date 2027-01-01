"""Exercise setup and launcher together without starting the installer UI."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
import zipfile
from installer.setup import record_components


class OrbitWindows(unittest.TestCase):
    def test_components_and_backup(self):
        framework = Path(os.environ['WINDIR']) / 'Microsoft.NET/Framework64/v4.0.30319'
        if not (framework / 'csc.exe').exists():
            self.skipTest('Requires .NET Framework compiler')
        with tempfile.TemporaryDirectory() as tmp:
            # Reuse the production bundle list without executing the builder.
            import ast
            builder = Path(__file__).resolve().parents[1] / 'build-orbit.py'
            tree = ast.parse(builder.read_text(encoding='utf-8-sig'))
            files = next(ast.literal_eval(node.value) for node in tree.body
                         if isinstance(node, ast.Assign) and getattr(node.targets[0],'id',None)=='files')
            files.append('Infinity-recursos.zip')
            for name,entries in [('normal',files), ('missing',files[:-1]),
                                 ('unexpected',files+['extra.txt']), ('empty',files)]:
                with zipfile.ZipFile(Path(tmp)/(name+'.zip'),'w') as archive:
                    for entry in entries:
                        archive.writestr(entry, b'' if name=='empty' else b'ok')
            root = Path(tmp) / 'Rivals Infinity'
            game = root / 'Versus50'
            game.mkdir(parents=True)
            for name in ('prepare50.py','steam_order.py','paths50.py','artwork50.ps1',
                         'Versus50/RoAPad_50.dll'):
                (root / name).write_bytes(name.encode())
            record_components(root)
            source = Path(tmp) / 'Checks.cs'
            source.write_text(r'''
using System;
using System.IO;
using System.IO.Compression;
class Checks {
    static void Main(string[] args) {
        string root = args[0];
        string game = Path.Combine(root, "Versus50");
        string sprites = Path.Combine(root, "1869814191", "sprites");
        Directory.CreateDirectory(sprites);
        string sprite = Path.Combine(sprites, "idle_strip1.png");
        using (var png = new System.Drawing.Bitmap(4,4)) {
            png.SetPixel(2,2,System.Drawing.Color.Black);
            png.Save(sprite, System.Drawing.Imaging.ImageFormat.Png);
        }
        using (var title = new Title().team(0,root)) {
            bool drawn = false;
            for (int x=0;x<49;x++) for (int y=0;y<title.Height;y++)
                if (title.GetPixel(x,y).A>0) drawn=true;
            if (!drawn) throw new Exception("Valid sprite not rendered");
        }
        File.WriteAllText(sprite, "not an image");
        using (var title = new Title().team(0,root)) {
            if (title.GetPixel(24,111).A!=0) throw new Exception("Bad sprite accepted");
        }
        foreach (string name in new[]{"normal","missing","unexpected","empty"}) {
            using (var bundle = ZipFile.OpenRead(Path.Combine(Path.GetDirectoryName(root), name+".zip"))) {
                try { Orbit.ValidateBundle(bundle); }
                catch (InvalidDataException) { if (name=="normal") throw; else continue; }
                if (name!="normal") throw new Exception("Accepted invalid bundle: "+name);
            }
        }
        Infinity.CheckComponents(root);
        File.WriteAllText(Path.Combine(game, "RivalsofAether.exe"), "fixture");
        File.WriteAllText(Path.Combine(game, "cards.json"), "changed catalog");
        File.WriteAllText(Path.Combine(game, "personal.txt"), "keep");
        Infinity.CheckComponents(root);
        File.AppendAllText(Path.Combine(root, "paths50.py"), "changed");
        bool rejected = false;
        try { Infinity.CheckComponents(root); } catch (InvalidDataException) { rejected = true; }
        if (!rejected) throw new Exception("Modified component accepted");
        File.WriteAllText(Path.Combine(root, ".orbit-components"), new string('a', 1025));
        try { Infinity.CheckComponents(root); throw new Exception("Invalid record accepted"); }
        catch (InvalidDataException) { }
        File.Delete(Path.Combine(root, ".orbit-components"));
        Infinity.CheckComponents(root);
        try { Orbit.BackupInstallation(root); throw new Exception("Missing marker accepted"); }
        catch (IOException) { if (!Directory.Exists(root)) throw; }
        File.WriteAllText(Path.Combine(root, ".orbit-v1"), "JM Studios / Infinity / local");
        Orbit.CheckRecycleTree(root);
        string backup = Orbit.BackupInstallation(root);
        if (Directory.Exists(root) || File.ReadAllText(Path.Combine(backup, "Versus50", "personal.txt")) != "keep")
            throw new Exception("Personal file missing");
    }
}
''', encoding='ascii')
            exe = Path(tmp) / 'Checks.exe'
            refs = ['/r:' + str(framework / 'WPF' / (n + '.dll')) for n in
                    ('PresentationCore','UIAutomationClient','UIAutomationTypes','WindowsBase')]
            subprocess.run([framework / 'csc.exe','/nologo','/codepage:65001','/main:Checks',
                            '/out:' + str(exe), *refs, '/r:System.IO.Compression.dll',
                            '/r:System.IO.Compression.FileSystem.dll','/r:Microsoft.VisualBasic.dll',
                            source,'Infinity.cs', *[Path('installer') / (n+'.cs') for n in
                            ('Orbit','Nebula','Surface','Audio','RuntimeTrust','FolderPicker','Title')]],
                           cwd=Path(__file__).resolve().parents[1], check=True)
            subprocess.run([exe,root], check=True)
