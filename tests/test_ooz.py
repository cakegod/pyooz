import sys
import sysconfig
import unittest
from concurrent.futures import ThreadPoolExecutor

import ooz


def block(value):
    return b'\x8c\x06\x07\xff\xff' + bytes([value])


class DecoderTests(unittest.TestCase):
    def test_import_preserves_free_threading(self):
        self.assertEqual(ooz.RELEASES_GIL, 1)
        if sysconfig.get_config_var('Py_GIL_DISABLED'):
            self.assertFalse(sys._is_gil_enabled())

    def test_bounds_and_errors(self):
        for size in (-1, 2**31):
            with self.assertRaises((ValueError, OverflowError)):
                ooz.decompress(block(1), size)
        with self.assertRaises(RuntimeError):
            ooz.decompress(b'', 1)
        with self.assertRaises(RuntimeError):
            ooz.decompress(b'\xcc\x06abc', 4)
        self.assertEqual(ooz.decompress(b'', 0), b'')
        self.assertEqual(ooz.decompress(b'\xcc\x06abc', 3), b'abc')

    def test_concurrent_blocks(self):
        def check(i):
            value = i % 251
            size = 65536 + i
            self.assertEqual(ooz.decompress(block(value), size), bytes([value]) * size)

        for workers in (1, 2, 4, 8, 16):
            with ThreadPoolExecutor(max_workers=workers) as pool:
                list(pool.map(check, range(512)))


if __name__ == '__main__':
    unittest.main()
