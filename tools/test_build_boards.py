#!/usr/bin/env python3
"""tools/build_boards.py without the network: which releases are built, and what the list says after it."""
import sys
import unittest
from datetime import timedelta
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_boards as bb  # noqa: E402

OLD, NEW = 'a' * 40, 'b' * 40


def board(sha=OLD, version='0.1', **more):
    return {'id': 'proto', 'repo': 'https://github.com/maker/boards', 'repo_id': 7, 'path': '.', 'maintainer': 'maker', 'photo': 'photo.jpg',
            'release': {'version': version, 'sha': sha, 'date': '2026-12-31', 'tag': 'v' + version}, **more}


def planned(found, build=('proto',), tessera='0.4.139', gone=()):
    return {'tessera': tessera, 'boards': {'proto': found} if found else {}, 'build': list(build), 'problems': {}, 'gone': list(gone)}


def listed(*boards, **more):
    return {'format': 1, 'boards': list(boards), 'claims': {}, 'tries': {}, **more}


BUILT = board(built={'tessera': '0.4.138', 'at': '2026-12-30T00:00:00Z'})


class TheList(unittest.TestCase):
    def after(self, found, ended, old, entries=('proto',), **more):
        return bb.publish(planned(found, **more), {'proto': ended} if ended else {}, old, list(entries), [])

    def test_a_release_that_was_built_is_listed(self):
        out, news = self.after(board(), 'success', {})
        self.assertEqual((out['boards'][0]['built']['tessera'], out['claims']['proto']['repo_id'], news), ('0.4.139', 7, []))

    def test_a_first_release_that_fails_is_not_and_its_maker_hears_it_once(self):
        out, news = self.after(board(), 'failure', {})
        self.assertEqual((out['boards'], len(news)), ([], 1))
        self.assertIn('@maker', news[0][2])
        self.assertEqual(self.after(board(), 'failure', out)[1], [])

    def test_a_new_release_that_fails_leaves_the_one_before_it(self):
        out, news = self.after(board(NEW, '0.2'), 'failure', listed(BUILT))
        self.assertEqual(out['boards'], [BUILT])
        self.assertIn('keeps 0.1', news[0][2])

    def test_a_tessera_that_does_not_build_it_makes_it_wait_until_one_does(self):
        out, news = self.after(board(), 'failure', listed(BUILT))
        self.assertEqual((out['boards'][0]['waits'], len(news)), ({'tessera': '0.4.139'}, 1))
        out, _ = self.after(board(), None, out, build=())
        self.assertEqual(out['boards'][0]['waits'], {'tessera': '0.4.139'})
        out, _ = self.after(board(NEW, '0.2'), 'success', out)
        self.assertEqual((out['boards'][0].get('waits'), out['boards'][0]['release']['version'], out['tries']), (None, '0.2', {}))
        self.assertEqual(out['boards'][0]['since'], {'tessera': '0.4.139'})
        out, _ = self.after(board(NEW, '0.2'), 'success', out, tessera='0.4.140')
        self.assertEqual(out['boards'][0]['since'], {'tessera': '0.4.139'})

    def test_a_new_release_for_the_same_tessera_asks_nothing_of_who_has_the_old_one(self):
        out, _ = self.after(board(NEW, '0.2'), 'success', listed(BUILT), tessera='0.4.138')
        self.assertNotIn('since', out['boards'][0])

    def test_a_build_that_was_stopped_says_nothing_of_the_board(self):
        for ended in (None, 'cancelled', 'timed_out'):
            out, news = self.after(board(), ended, listed(BUILT))
            self.assertEqual((out['boards'], bool(out['tries']), news), ([BUILT], bool(ended), []))
        self.assertFalse(bb.due(board(), BUILT, out['tries'], '0.4.139'))
        self.assertEqual(len(self.after(board(), 'failure', out)[1]), 1)

    def test_one_that_cannot_be_read_stays_and_one_that_is_gone_leaves(self):
        self.assertEqual(self.after(None, None, listed(BUILT), build=())[0]['boards'], [BUILT])
        self.assertEqual(self.after(None, None, listed(BUILT), build=(), gone=('proto',))[0]['boards'], [])
        self.assertEqual(self.after(None, None, listed(BUILT), build=(), entries=())[0]['boards'], [])


class WhatIsBuilt(unittest.TestCase):
    def test_a_release_once_for_each_tessera_and_a_failed_one_a_day_later(self):
        self.assertTrue(bb.due(board(), None, {}, '0.4.138'))
        self.assertFalse(bb.due(board(), BUILT, {}, '0.4.138'))
        self.assertTrue(bb.due(board(), BUILT, {}, '0.4.139'))
        self.assertTrue(bb.due(board(NEW), BUILT, {}, '0.4.138'))
        tried = {'proto': {'sha': NEW, 'tessera': '0.4.138', 'at': bb.stamp()}}
        self.assertFalse(bb.due(board(NEW), BUILT, tried, '0.4.138'))
        self.assertTrue(bb.due(board(NEW), BUILT, tried, '0.4.139'))
        tried['proto']['at'] = (bb.now() - timedelta(days=2)).strftime('%Y-%m-%dT%H:%M:%SZ')
        self.assertTrue(bb.due(board(NEW), BUILT, tried, '0.4.138'))

    def test_the_rules_kept_by_hand_read(self):
        self.assertEqual(bb.read_rules(), ([], []))


if __name__ == '__main__':
    unittest.main()
