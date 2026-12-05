"""Actual image-header generator: output integrity and owned-output removal."""
import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import shutil
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "generate.py"
WORKSPACE = SCRIPT.parents[2]
spec = importlib.util.spec_from_file_location("egp_generate", SCRIPT)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class GeneratorIntegrityRegression(unittest.TestCase):
    def test_corruption_missing_output_noop_and_removed_job(self):
        scratch = WORKSPACE / ".egp-data/tests/xmake-migration/worker-1"
        scratch.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="generator-integrity-", dir=scratch) as directory:
            root = Path(directory)
            source = root / "authored"
            (source / "main").mkdir(parents=True)
            shutil.copy2(WORKSPACE / "egp-engine/main/main_builders.py", source / "main/main_builders.py")
            image = source / "main/app_icon.png"
            image.write_bytes((WORKSPACE / "egp-engine/main/app_icon.png").read_bytes())
            output = root / "generated"
            output.mkdir()
            header = output / "main/app_icon.gen.h"
            job = dict(name="app_icon", helper="main/main_builders.py", function="make_app_icon",
                       outputs=[str(header)], inputs=[str(image)], values=None, extra=[])

            def run(jobs):
                buffer = io.StringIO()
                with contextlib.redirect_stdout(buffer):
                    module.execute(source, output, jobs, module.Options(production=False))
                return json.loads(buffer.getvalue())

            self.assertEqual(run([job])["regenerated"], ["app_icon"])
            expected = header.read_bytes()
            timestamp = header.stat().st_mtime_ns
            self.assertEqual(run([job])["regenerated"], [])
            self.assertEqual(header.stat().st_mtime_ns, timestamp)
            header.write_bytes(b"corrupted generated data")
            self.assertEqual(run([job])["regenerated"], ["app_icon"])
            self.assertEqual(header.read_bytes(), expected)
            header.unlink()
            self.assertEqual(run([job])["regenerated"], ["app_icon"])
            self.assertEqual(header.read_bytes(), expected)
            record = json.loads((output / ".egp-generator-state.json").read_text())["app_icon"]
            self.assertEqual(record["outputs"][str(header)], hashlib.sha256(expected).hexdigest())
            unowned = output / "recovery.gen.h"
            unowned.write_bytes(b"unowned output")
            removed = run([])
            self.assertEqual(removed["removed"], [str(header)])
            self.assertFalse(header.exists())
            self.assertEqual(unowned.read_bytes(), b"unowned output")


if __name__ == "__main__":
    unittest.main()
