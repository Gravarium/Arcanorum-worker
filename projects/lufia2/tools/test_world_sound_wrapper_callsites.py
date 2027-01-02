import tempfile
import unittest
from pathlib import Path

from world_sound_wrapper_callsites import collect


class WorldSoundWrapperCallsiteTests(unittest.TestCase):
    def test_collects_numeric_and_named_a_values(self):
        with tempfile.TemporaryDirectory() as temp:
            world = Path(temp) / "lib/lufia2-decomp/src/world"
            world.mkdir(parents=True)
            (world / "scene.c").write_text(
                "enum { FINAL_SOUND = 0x2bu };\n"
                "void first(void) {\n"
                "  OpLoadA(cpu, 0x74u);\n"
                "  CallTimedSceneChild(&scene, 0x86b26eu, 0x86d378u);\n"
                "}\n"
                "void second(void) {\n"
                "  OpLoadA(cpu, FINAL_SOUND);\n"
                "  GroupSceneWindowChild(memory, cpu, child, context, 0x86b102u, 0x86d378u, &result);\n"
                "}\n",
                encoding="utf-8",
            )
            rows = collect(Path(temp))
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[0]["callsite"], 0x86B26E)
        self.assertEqual(rows[0]["a_value"], 0x74)
        self.assertEqual(rows[1]["a_operand"], "FINAL_SOUND")
        self.assertEqual(rows[1]["a_value"], 0x2B)


if __name__ == "__main__":
    unittest.main()
