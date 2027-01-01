"""Local fixtures only. No Steam installation or external assets required."""
import json
import os
from pathlib import Path
import shutil
import struct
import tempfile
import unittest
from unittest.mock import patch
import zlib

import prepare50
import steam_order


def sample_png():
    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data)))
    header = struct.pack('>IIBBBBB', 32, 32, 8, 2, 0, 0, 0)
    pixels = (b'\0' + b'\x88\x22\x55' * 32) * 32
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) +
            chunk(b'IDAT', zlib.compress(pixels)) + chunk(b'IEND', b''))


class CatalogSecurity(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.workshop = self.root / 'Workshop'
        fighter = self.workshop / '12345'
        fighter.mkdir(parents=True)
        (fighter / 'config.ini').write_text('[general]\ntype="0"\nname="Test"')
        self.image = fighter / 'icon.png'
        self.image.write_bytes(sample_png())
        self.file = self.root / 'subscriptions.vdf'
        self.file.write_text('"appid" "383980"\n"0" {"publishedfileid" "12345"}')
        for module in (prepare50, steam_order):
            mock = patch.object(module, 'ROOT', self.workshop)
            mock.start()
            self.addCleanup(mock.stop)

    def test_png_integrity(self):
        png = sample_png()
        prepare50.check_png_chunks(png)
        for raw in (png[:-1], png[:33]+png[-12:], png[:-5]+b'X'+png[-4:],
                    png[:45]+bytes([png[45]^1])+png[46:]):
            with self.assertRaises(ValueError):
                prepare50.check_png_chunks(raw)

    def test_bad_optional_color_profile_only_removed_from_copy(self):
        png=sample_png()
        profile=struct.pack('>I',3)+b'iCCPbad'+bytes(4)
        original=png[:33]+profile+png[33:]
        self.image.write_bytes(original)
        stage=self.root/'art'
        stage.mkdir()
        rows,_,_=prepare50.snapshot(self.file,stage)
        self.assertEqual(Path(rows[0]['icon']).read_bytes(),png)
        self.assertEqual(self.image.read_bytes(),original)

    def test_render_inputs_are_stable_and_private(self):
        stage = self.root / 'art'
        stage.mkdir()
        rows, data, stamp = prepare50.snapshot(self.file, stage)
        self.assertEqual(prepare50.snapshot(self.file)[2], stamp)
        self.assertEqual(set(json.loads(data)[0]), {'id','name','index'})
        self.assertEqual(len(list(stage.iterdir())), 1)
        self.image.write_bytes(b'changed')
        for key in ('file','icon','victory'):
            copy = Path(rows[0][key])
            self.assertEqual(copy.parent, stage)
            self.assertEqual(copy.read_bytes(), sample_png())

    def test_ignore_unreadable_history(self):
        history = self.root / 'cards.json'
        for case in (b'{', b'null', b'[{}]', b'[{"name":null,"id":"1"}]'):
            history.write_bytes(case)
            self.assertEqual(prepare50.previous_roster(history), [])

    def test_refuse_nonfile_destination(self):
        out = self.root / 'Versus50'
        (out / 'catalog.sha256').mkdir(parents=True)
        with self.assertRaisesRegex(ValueError, 'Unexpected catalog'):
            prepare50.prepare(self.file, out)

    @unittest.skipUnless(os.name=='nt', 'Windows junctions')
    def test_junctions_leave_external_data_alone(self):
        from _winapi import CreateJunction
        other = self.root / 'outside'
        other.mkdir()
        marker = other / 'personal.txt'
        marker.write_bytes(b'keep')
        linked = self.root / 'Versus50'
        CreateJunction(str(other), str(linked))
        try:
            with self.assertRaisesRegex(ValueError, 'regular directory'):
                prepare50.prepare(self.file, linked)
            self.assertEqual(list(other.iterdir()), [marker])
            self.assertEqual(marker.read_bytes(), b'keep')
        finally:
            linked.rmdir()

    @unittest.skipUnless(shutil.which('pwsh'), 'PowerShell 7 required')
    def test_subscription_changes_and_personal_files(self):
        out = self.root / 'Versus50'
        out.mkdir()
        marker = self.root / 'personal.txt'
        marker.write_bytes(b'keep')
        os.link(marker, out / 'catalog.sha256')
        prepare50.prepare(self.file, out)
        self.assertEqual(marker.read_bytes(), b'keep')
        other = self.workshop / '54321'
        other.mkdir()
        (other/'config.ini').write_text('[general]\ntype="0"\nname="Another"')
        (other/'icon.png').write_bytes(sample_png())
        self.file.write_text(self.file.read_text()+'\n"1" {"publishedfileid" "54321"}')
        prepare50.prepare(self.file, out)
        self.assertEqual([r['id'] for r in json.loads((out/'cards.json').read_bytes())],
                         ['54321','12345'])
        self.assertEqual((out/'icons50.bin').stat().st_size, 1800)

    @unittest.skipUnless(shutil.which('pwsh'), 'PowerShell 7 required')
    def test_generate_and_reuse_catalog(self):
        out = self.root / 'Versus50'
        prepare50.prepare(self.file, out)
        self.assertFalse(list(self.root.glob('catalog-*')))
        self.assertNotIn('Workshop', (out/'cards.json').read_text())
        self.assertEqual((out/'icons50.bin').stat().st_size, 900)
        with patch.object(prepare50.subprocess, 'run', side_effect=AssertionError('Cache missed')):
            prepare50.prepare(self.file, out)
