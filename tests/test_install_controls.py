"""Offline checks for package integrity and destination safeguards."""
import io
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

from installer import setup
import orbit


class InstallControls(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.source = self.root / "Game"
        self.source.mkdir()
        self.pack = self.root / setup.PACK_NAME
        network = patch.object(setup.urllib.request, "urlopen",
                               side_effect=AssertionError("Unexpected network access"))
        self.network = network.start()
        self.addCleanup(network.stop)

    def test_orbit_manifest_verified_before_parsing(self):
        with zipfile.ZipFile(self.pack, "w") as z:
            z.writestr("manifest.json", '{"base":{}}')
        with patch.object(orbit, "PACK_SHA256", setup.digest(self.pack)):
            self.assertEqual(orbit.verified_manifest(self.pack), {"base": {}})
            self.pack.write_bytes(self.pack.read_bytes() + b"changed")
            with patch.object(zipfile, "ZipFile", side_effect=AssertionError("Unverified ZIP opened")):
                with self.assertRaisesRegex(ValueError, "Damaged Orbit resources"):
                    orbit.verified_manifest(self.pack)
        self.network.assert_not_called()

    def test_local_package_offline(self):
        self.pack.write_bytes(b"package")
        self.assertEqual(setup.get_pack(self.pack, setup.sha(b"package"), self.root), self.pack)
        self.network.assert_not_called()

    def test_damaged_bundle_stops_offline(self):
        self.pack.write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError, "Damaged package"):
            setup.get_pack(self.pack, setup.sha(b"package"), self.root)
        self.network.assert_not_called()

    def test_content_digest_even_when_size_matches(self):
        index = {"asset": [3, setup.sha(b"abc")]}
        with patch.object(setup, "INDEX", index), zipfile.ZipFile(io.BytesIO(), "w") as z:
            z.writestr("asset", b"abd")
            with self.assertRaisesRegex(ValueError, "Incompatible resource"):
                setup.validate(z)

    def test_fallback_requires_expected_digest(self):
        response = io.BytesIO(b"changed")
        response.geturl = lambda: "https://example.invalid/resource"
        self.network.side_effect = None
        self.network.return_value = response
        with patch.object(setup, "resource_dirs", return_value=[]):
            with self.assertRaisesRegex(ValueError, "Download verification failed"):
                setup.get_pack(self.root / "missing", setup.sha(b"package"), self.root)

    def test_existing_destination_preserved(self):
        target = self.root / "Rivals Infinity"
        target.mkdir()
        marker = target / "personal.txt"
        marker.write_bytes(b"keep")
        with self.assertRaisesRegex(ValueError, "Destination exists"):
            setup.install(target, self.pack, "", self.source, orbit=True)
        self.assertEqual(marker.read_bytes(), b"keep")

    def test_protected_folders(self):
        for parent in (self.source, self.root / "SteamApps", self.root / "RivalsOfAether"):
            with self.subTest(parent=parent):
                target = parent / "Rivals Infinity"
                with self.assertRaisesRegex(ValueError, "Choose a folder outside"):
                    setup.install(target, self.pack, "", self.source, orbit=True)
                self.assertFalse(target.exists())
