import unittest
from pathlib import Path
from unittest.mock import patch
from prepare50 import validate_png
from paths50 import powershell
from installer.setup import validate
import io, zipfile

class Security(unittest.TestCase):
    def test_png_header_bounds(self):
        def header(w,h):
            return bytes.fromhex("89504e470d0a1a0a0000000d49484452")+w.to_bytes(4,"big")+h.to_bytes(4,"big")+bytes(9)
        validate_png(header(480,270))
        for image in (b"",header(0,1),header(8193,1),header(8192,8192),header(1,1)+bytes(16777216)):
            with self.assertRaises(ValueError):
                validate_png(image)

    def test_no_relative_pwsh(self):
        with patch.dict("os.environ", {"INFINITY_PWSH":"pwsh.exe"}):
            with self.assertRaises(ValueError):
                powershell()

    def test_reject_unexpected_resources(self):
        with zipfile.ZipFile(io.BytesIO(),"w") as bundle:
            bundle.writestr("unexpected.txt","test")
            with self.assertRaises(ValueError):
                validate(bundle)
