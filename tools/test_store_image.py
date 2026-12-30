#!/usr/bin/env python3
"""What tools/store_image.py shows of a plugin for the side column and of one for the page, and how the bench lays the
column out. Nothing is built: the bench's pictures are plain colours here.

    tools/.cache/preview-venv/bin/python tools/test_store_image.py

The tests of the bench need a copy of Tessera (TESSERA_TREE, or the one tools/preview.py keeps); without one they skip.
"""
import json
import os
import sys
import tempfile
import types
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import store_image  # noqa: E402
from PIL import Image, ImageFont  # noqa: E402

PAGE, OPENED, DARK, TILE = (10, 120, 200), (200, 40, 40), (30, 90, 30), (150, 60, 160)
COLUMN = {'id': 'mine', 'tiles': [{'id': 'feed', 'places': ['column']}]}
GRID = {'id': 'mine', 'tiles': [{'id': 'feed'}]}


def colours(image):
    """The colours that fill a real part of the picture."""
    return {colour for count, colour in image.getcolors(1 << 24) if count > 4000}


class Picture(unittest.TestCase):
    def make(self, manifest, place, tap=True):
        """Runs store_image on a plugin with this manifest; (the screens it benched, the picture)."""
        asked = []

        def bench(folder, screens, out):
            asked.extend(screens)
            shown = []
            for key in screens:
                (out / key).mkdir(parents=True)
                for name, colour in (('page-1-light', PAGE), ('page-1-dark', DARK), ('tile', TILE)):
                    Image.new('RGB', (100, 100) if name == 'tile' else (640, 400), colour).save(out / key / f'{name}.png')
                if tap:
                    Image.new('RGB', (640, 400), OPENED).save(out / key / 'tap-1-feed-2x2.png')
                (out / key / 'program.log').write_text(''.join(
                    f'tile_box index={n} box={x},{y},{x + 99},{y + 99}\n' for n, (x, y) in enumerate(((10, 50), (120, 50)))))
                tiles = [{'example': '1-feed', 'span': span, 'px': [100, 100], 'page': 1, 'light': 'tile.png', 'dark': 'tile.png', **place}
                         for span in ('1x1', '2x2')]
                tiles = tiles[1:] if place else tiles
                shown.append({'key': key, 'width': 640, 'height': 400, 'views': [{'grid': '2 x 2', 'tiles': tiles, 'taps': [], 'cards': []}]})
            (out / 'summary.json').write_text(json.dumps({'screens': shown}))

        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / 'translations').mkdir()
            (folder / 'translations' / 'en.json').write_text(json.dumps({'app': {'name': 'Mine', 'summary': 'What it does.'}}))
            (folder / 'tessera-plugin.yaml').write_text(json.dumps(manifest))
            with mock.patch.object(store_image, 'bench', bench), mock.patch.object(sys, 'argv', ['store_image', tmp]), \
                    mock.patch.object(store_image, 'font', lambda weight, size: ImageFont.load_default(size)), \
                    mock.patch.object(store_image, 'say', lambda text: None):
                store_image.main()
            return asked, Image.open(folder / 'store.png').convert('RGB').copy()

    def test_column_is_the_large_screen_and_what_a_tap_opens(self):
        asked, image = self.make(COLUMN, {'place': 'column'})
        self.assertEqual(asked, [store_image.LARGE])
        self.assertEqual(image.size, (1280, 720))
        self.assertLessEqual({PAGE, OPENED}, colours(image))

    def test_column_that_opens_nothing_shows_its_page_in_the_dark_too(self):
        _, image = self.make(COLUMN, {'place': 'column'}, tap=False)
        self.assertLessEqual({PAGE, DARK}, colours(image))

    def test_the_page_in_front_leaves_the_column_free(self):
        _, image = self.make(COLUMN, {'place': 'column'})
        column = image.crop((660, 190, 660 + 2 * 1280 * 1680 // 2560 // 5 - 20, 600))   # two of the large screen's five columns
        self.assertEqual(colours(column), {PAGE})

    def test_a_plugin_of_the_page_keeps_its_three_screens(self):
        for manifest in (GRID, {'id': 'mine', 'tiles': [{'id': 'feed', 'places': ['grid', 'column']}]}):
            asked, image = self.make(manifest, {})
            self.assertEqual(asked, [store_image.LARGE, store_image.SMALL, store_image.TINY])
            self.assertIn(TILE, colours(image))
            self.assertNotIn(OPENED, colours(image))

    def test_what_stands_in_the_column_alone(self):
        self.assertTrue(store_image.only_column(COLUMN))
        for tiles in ([], [{}], [{'places': ['console']}], [{'places': ['column', 'grid']}], [{'places': ['column']}, {}]):
            self.assertFalse(store_image.only_column({'tiles': tiles}), tiles)


def tessera():
    own = os.environ.get('TESSERA_TREE')
    return next((p for p in [Path(own)] if (p / 'tools' / 'render' / 'host.py').is_file()), None) if own else next(
        iter(sorted((HERE / '.cache').glob('tessera-*'))), None)


@unittest.skipUnless(tessera(), 'no copy of Tessera')
class Column(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        os.environ['TESSERA_TREE'] = str(tessera())
        import bench
        cls.bench = bench

    def layout(self, columns, rows, column, places, spans):
        kind = {'id': 'feed', 'min': '1x1', 'max': '4x6', 'places': places}
        entry = types.SimpleNamespace(id='mine', manifest={'bar_items': []})
        examples = [{'key': '1-feed', 'name': 'Feed', 'kind': kind, 'spans': spans}]
        return self.bench.layout_of(entry, examples, self.bench.send_layout.Grid(columns, rows), column)

    def test_the_glass_decides(self):
        rule = (tessera() / 'components' / 'smart_display' / 'spot_rule.h').read_text()
        self.assertIn(f'WIDE_MM = {self.bench.WIDE_MM};', rule)
        self.assertIn(f'COLUMN_MM = {self.bench.COLUMN_MM};', rule)
        for board, columns in (('jc8012p4a1', 2), ('waveshare7', 2), ('guition', 0), ('cyd', 0), ('waveshare43-portrait', 0)):
            screen = self.bench.board_screen(board, 0)
            grid = self.bench.send_layout.Grid(screen.columns, screen.rows)
            self.assertEqual(self.bench.column_of(screen, grid), columns, board)

    def test_each_size_has_a_page_with_a_column(self):
        record, compiled, origins, _, left = self.layout(5, 4, 2, ['column'], ['2x5', '1x2'])
        self.assertEqual([span for _, span in filter(None, origins.values())], ['2x4', '2x2'])   # the column's width, its height at most
        pages = record['layout']['pages']
        self.assertEqual([page['sections'][0]['placement'] for page in pages], [{'column': 0, 'row': 0, 'columns': 2, 'rows': 4}] * 2)
        beside = [tile for i, tile in enumerate(compiled) if not origins[i]]
        self.assertTrue(beside)
        self.assertTrue(all(tile['slot'] < 20 and tile['slot'] % 5 >= 2 for tile in beside))   # the first page, right of it
        self.assertEqual(left, [])

    def test_a_glass_without_a_column_shows_none_and_the_page_is_as_it_was(self):
        self.assertEqual(self.layout(2, 3, 0, ['column'], ['2x2'])[1], [])
        record, compiled, origins, _, _ = self.layout(5, 4, 2, ['grid', 'column'], ['2x2'])
        self.assertEqual((len(compiled), len(origins)), (1, 1))
        self.assertNotIn('sections', record['layout']['pages'][0])


if __name__ == '__main__':
    unittest.main()
