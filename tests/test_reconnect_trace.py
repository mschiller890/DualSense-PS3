"""Read-only URL, privacy, lifecycle and corrupt-page regressions; no PS3."""
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))
import reconnect_493_trace as trace
from test_reconnect_dump import capture, TEST_KEY
BASE = trace.BASE


def html_page(start, data):
    return ('<html><pre>' + ''.join(
        f'{start + i:08X}  ' + ''.join(f'{b:02X} ' for b in data[i:i+16]) + ' ................<br>'
        for i in range(0, 512, 16)) + '</pre></html>').encode()


class TraceTests(unittest.TestCase):
    def test_bad_or_partial_pages_never_become_zero_memory(self):
        with self.assertRaises(trace.DumpError):
            trace.decode_page(b'<html>Access denied</html>', 0x10000)
        page = html_page(0x10000, bytes(512))
        with self.assertRaises(trace.DumpError):
            trace.decode_page(page.replace(b'00010010', b'00010000'), 0x10000)
        self.assertEqual(trace.decode_page(page, 0x10000), bytes(512))

    def test_cross_page_reads_are_bounded_and_only_use_peek(self):
        requests = []
        def opener(url, timeout):
            requests.append(url)
            address = int(url.split('?')[1], 16)
            return io.BytesIO(html_page(address, bytes([address // 512 % 256]) * 512))
        mem = trace.PeekMemory('10.0.0.132', request_gap=0, opener=opener)
        self.assertEqual(mem.read(BASE + 0x101fe, 4), b'\x80\x80\x81\x81')
        self.assertEqual(requests, ['http://10.0.0.132/peek.lv2?10000',
                                    'http://10.0.0.132/peek.lv2?10200'])
        with self.assertRaises(trace.DumpError):
            mem.read(BASE + 0x7fffff, 2)
        with self.assertRaises(ValueError):
            trace.PeekMemory('10.0.0.132/poke.lv2?123=ff')
        self.assertEqual(len(requests), 2)

    def test_private_pairing_bytes_do_not_reach_json(self):
        data, _ = capture()
        class Fixture(trace.PeekMemory):
            def read(self, address, length):
                offset = address - BASE if address >= BASE else address
                return bytes(data[offset:offset+length])
        memory = Fixture('10.0.0.132')
        state = trace.Aliases().deep(trace.inspect(memory))
        value = next(iter(state['devices'].values()))
        self.assertTrue(value['db_key_matches_active'])
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'trace.jsonl'
            writer = trace.Writer(path, 8192)
            writer.emit('kernel_database', state=state)
            writer.file.close()
            output = path.read_text()
        self.assertNotIn(TEST_KEY.decode(), output)
        self.assertNotIn(TEST_KEY.hex(), output)
        self.assertNotIn('112233445566', output)
        self.assertNotIn(str(0x112233445566), output)
        self.assertIn('device_1', output)

    def test_reused_cached_slot_is_not_a_live_controller(self):
        data, put = capture()
        put(0x34bb60, BASE + 0x510000)
        put(0x510000, BASE + 0x510100)
        put(0x510160, BASE + 0x510200)
        put(0x34b708, BASE + 0x510300)
        put(0x510300, BASE + 0x510400)
        data[0x510438:0x51043f] = bytes([255] * 7)
        put(0x34bec0, BASE + 0x510500)
        put(0x356ea8 + 0x68, BASE + 0x600028)
        put(0x600000, 0x4453354b484f4f4b)
        put(0x600084, 100, 4)
        put(0x6000a8, BASE + 0x620000)
        put(0x6000a8 + 0x36, 1, 1)  # Cached port, not live registration.
        put(0x6000a8 + 0x3c, 2, 4)
        put(0x6000a8 + 0x40, 0x112233445566)
        class Fixture(trace.PeekMemory):
            def read(self, address, length):
                offset = address - BASE if address >= BASE else address
                return bytes(data[offset:offset+length])
        memory = Fixture('10.0.0.132')
        aliases = trace.Aliases()
        state = trace.fast_snapshot(memory, aliases)
        self.assertEqual(state['gamepads'], [])
        self.assertEqual(state['ds5k']['slots'][0]['cached_port'], 1)
        self.assertEqual(state['ds5k']['slots'][0]['device'], 'device_1')
        # A later USB registration appears independently of cached BT state.
        put(0x510200, BASE + 0x620000)
        put(0x620000, BASE + 0x356ea8)
        put(0x620018, 7, 4)
        put(0x620020, 1, 1)
        put(0x62002a, 0x054c, 2)
        put(0x62002c, 0x0ce6, 2)
        state = trace.fast_snapshot(memory, aliases)
        self.assertEqual(state['gamepads'][0]['transport'], 1)
        self.assertEqual(state['gamepads'][0]['pid'], '0x0ce6')

    def test_cobra_zero_source_requires_selected_interface(self):
        allow = trace.udp_source_allowed
        self.assertTrue(allow(('0.0.0.0', 18194), 6, '192.168.0.20', 6))
        self.assertFalse(allow(('0.0.0.0', 18194), 2, '192.168.0.20', 6))
        self.assertFalse(allow(('0.0.0.0', 18194), None, '192.168.0.20', None))
        self.assertFalse(allow(('0.0.0.0', 9999), 6, '192.168.0.20', 6))
        self.assertTrue(allow(('192.168.0.20', 18194), 6, '192.168.0.20', 6))
        self.assertFalse(allow(('192.168.0.21', 18194), 6, '192.168.0.20', 6))

    def test_writer_limit_no_overwrite_and_debug_scrubbing(self):
        text = trace.redact_text('addr=11:22:33:44:55:66 key=0x112233445566778899aabbccddeeff00')
        self.assertNotIn('11:22:33:44:55:66', text)
        self.assertNotIn('112233445566778899aabbccddeeff00', text)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'trace.jsonl'
            writer = trace.Writer(path, 1)
            with self.assertRaises(trace.LogLimit):
                writer.emit('too_big')
            writer.file.close()
            with self.assertRaises(FileExistsError):
                trace.Writer(path, 4096)
            self.assertEqual(path.stat().st_size, 0)


if __name__ == '__main__':
    unittest.main()
