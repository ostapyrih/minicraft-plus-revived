"""Regression tests for the acceptance decision itself."""
import unittest
from pathlib import Path
import tempfile

from acceptance import blockers, fingerprint
from scope import classify


class AcceptanceTest(unittest.TestCase):
    def setUp(self):
        self.row = ('Player#example()', 'play::example', 'case', 'paired')

    def test_requires_executed_comparison(self):
        self.assertFalse(blockers([self.row], {'case': 1}, 0, {}))
        for counts in ({}, {'case': 0}, {'other': 200}):
            self.assertTrue(blockers([self.row], counts, 0, {}))

    def test_status_cannot_waive_mismatch(self):
        for status in ('missing', 'partial: foo', 'unpaired', 'intentional difference: foo',
                       'approved', 'blocked: movement', ''):
            row = ('Mob#move()', '-', '-', status)
            self.assertTrue(blockers([self.row, row], {'case': 100000}, 0, {}), status)
        self.assertTrue(blockers([self.row], {'case': 100000}, 1, {}))
        self.assertTrue(blockers([self.row], {'case': 100000}, 0, {'case': 1}))

    def test_corrupt_inventory(self):
        for rows in ([], [self.row, self.row]):
            with self.assertRaises(ValueError):
                blockers(rows, {'case': 1}, 0, {})

    def test_movement_is_gameplay(self):
        for name in ('entity.mob.Player#render(Screen)', 'entity.mob.Player#tick()',
                     'core.Renderer#renderLevel()', 'entity.mob.Mob#move(int,int)',
                     'entity.Entity#moveX(int)', 'entity.Entity#moveY(int)'):
            self.assertEqual(classify('minicraft.' + name)[0], 'game', name)

    def test_changed_body_same_signature(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            source = root / 'Player.java'
            source.write_bytes(b'int speed() { return 1; }\n')
            old = fingerprint(root)
            source.write_bytes(b'int speed() { return 1; }\r\n')
            self.assertEqual(fingerprint(root), old)
            source.write_bytes(b'int speed() { return 16; }\n')
            self.assertNotEqual(fingerprint(root), old)


if __name__ == '__main__':
    unittest.main()
