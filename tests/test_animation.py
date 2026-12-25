import os
import tempfile
import unittest
import wave

import christmas_anim as anim


class TestChristmasAnimation(unittest.TestCase):
    def test_default_preset_is_blue(self):
        args = anim.parse_args([])
        rgb = anim.parse_color_rgb(args.color, args.r, args.g, args.b)
        self.assertEqual(rgb, (30, 144, 255))
        self.assertEqual(anim.rgb_to_ansi(rgb), "\033[38;2;30;144;255m")

    def test_full_rgb_customization_and_overrides(self):
        self.assertEqual(anim.parse_color_rgb("12,34,56"), (12, 34, 56))
        self.assertEqual(anim.parse_color_rgb("#0A1B2C"), (10, 27, 44))
        self.assertEqual(anim.parse_color_rgb("blue", r_override=255), (255, 144, 255))
        self.assertEqual(anim.parse_color_rgb("crimson", g_override=0, b_override=128), (239, 0, 128))
        with self.assertRaises(ValueError):
            anim.parse_color_rgb("300,0,0")
        with self.assertRaises(ValueError):
            anim.parse_color_rgb("blue", b_override=-1)

    def test_animation_changes_across_all_phases(self):
        onsets, total = anim.compute_note_onsets(185.0)
        c1 = anim.build_frame(total * 0.05, total, onsets, frame_idx=1)
        c2 = anim.build_frame(total * 0.10, total, onsets, frame_idx=6)
        g1 = anim.build_frame(total * 0.30, total, onsets, frame_idx=12)
        g2 = anim.build_frame(total * 0.48, total, onsets, frame_idx=24)
        s1 = anim.build_frame(total * 0.65, total, onsets, frame_idx=36)
        s2 = anim.build_frame(total * 0.80, total, onsets, frame_idx=48)
        self.assertNotEqual(c1, c2)
        self.assertNotEqual(g1, g2)
        self.assertNotEqual(s1, s2)
        self.assertNotIn("\033[", s2)

    def test_strictly_unicolor_rendering(self):
        onsets, total = anim.compute_note_onsets(185.0)
        frame = anim.build_frame(total * 0.72, total, onsets, frame_idx=20)
        colored = anim.render_unicolor(frame, (30, 144, 255))
        self.assertTrue(colored.startswith("\033[38;2;30;144;255m"))
        self.assertTrue(colored.endswith("\033[0m"))
        self.assertEqual(colored.count("\033["), 2)

    def test_bell_pendulum_syncs_with_notes(self):
        onsets, _ = anim.compute_note_onsets(185.0)
        state, energy, _ = anim.get_bell_dynamics(onsets[0] + 0.01, onsets)
        self.assertNotEqual(state, 2)
        self.assertGreater(energy, 0.5)

    def test_jingle_bells_wav_synthesis(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            wav_path = os.path.join(tmpdir, "jingle.wav")
            onsets, duration = anim.synthesize_jingle_bells_wav(wav_path, bpm=185.0)
            self.assertGreater(len(onsets), 40)
            self.assertGreater(duration, 10.0)
            self.assertTrue(os.path.exists(wav_path))
            with wave.open(wav_path, "rb") as wf:
                self.assertEqual(wf.getnchannels(), 1)
                self.assertEqual(wf.getsampwidth(), 2)
                self.assertGreater(wf.getnframes(), 200000)

    def test_headless_smoke_run(self):
        frames = anim.run_animation(color="blue", r=10, g=120, b=240, sound=False, fast=True, fps=8.0)
        self.assertGreater(frames, 5)


if __name__ == "__main__":
    unittest.main()
