#!/usr/bin/env python3
"""Read-only PS3 4.93 CEX reconnect recorder; no payload upload or reboot.

Reads bounded kernel pages through webMAN /peek.lv2 and writes JSON Lines on
this computer. It never consumes HID input, writes kernel memory, or saves raw
memory pages. Polling is non-atomic and can miss brief controller/HCI events.
"""
import argparse
from datetime import datetime, timezone
from html import unescape
from http.client import HTTPException
import ipaddress
import json
from pathlib import Path
import re
import socket
import struct
import time
from urllib.request import urlopen

from reconnect_493_dump import BASE, DumpError, Memory, inspect

LIMIT = 0x800000
ROW = re.compile(r'([0-9A-Fa-f]{8})  ((?:[0-9A-Fa-f]{2} ){16})')


def decode_page(html, start):
    """Reject error pages, missing rows, and contradictory duplicate rows."""
    plain = unescape(re.sub(r'<[^>]+>', '', html.decode('utf-8', errors='replace')))
    cells = {}
    for address, values in ROW.findall(plain):
        address = int(address, 16)
        if start <= address < start + 512:
            if address in cells:
                raise DumpError('Duplicate memory row')
            cells[address] = bytes.fromhex(values)
    if set(cells) != set(range(start, start + 512, 16)):
        raise DumpError('Incomplete webMAN memory response')
    return b''.join(cells[a] for a in range(start, start + 512, 16))


class PeekMemory(Memory):
    def __init__(self, host, timeout=2, request_gap=.2, opener=urlopen):
        self.host = str(ipaddress.IPv4Address(host))
        self.timeout, self.request_gap, self.opener = timeout, request_gap, opener
        self.pages = {}
        self.requests = 0
        self.request_attempts = 0
        self.last_page = None
        self.last_request = 0
        self.validated = False

    def clear(self):
        self.pages.clear()

    def read(self, address, length):
        offset = address - BASE if address >= BASE else address
        if offset < 0x10000 or length < 0 or offset + length > LIMIT:
            raise DumpError('Address outside the supported kernel range')
        result = bytearray()
        while length:
            start = offset & ~511
            if start not in self.pages:
                if len(self.pages) >= 96:
                    raise DumpError('Snapshot page budget exceeded')
                delay = self.last_request + self.request_gap - time.monotonic()
                if delay > 0:
                    time.sleep(delay)
                self.last_request = time.monotonic()
                # No caller-controlled path, operator, value or query parameter.
                url = f'http://{self.host}/peek.lv2?{start:x}'
                self.last_page = start
                self.request_attempts += 1
                with self.opener(url, timeout=self.timeout) as response:
                    html = response.read(256 * 1024 + 1)
                if len(html) > 256 * 1024:
                    raise DumpError('Oversized webMAN memory response')
                self.pages[start] = decode_page(html, start)
                self.requests += 1
            count = min(length, 512 - (offset - start))
            result.extend(self.pages[start][offset - start:offset - start + count])
            offset += count
            length -= count
        return bytes(result)

    def pointer(self, address):
        value = self.number(address)
        if not BASE + 0x10000 <= value < BASE + LIMIT or value & 7:
            raise DumpError('Invalid kernel pointer or changing snapshot')
        return value

    def validate(self):
        if self.validated:
            return
        for address, expected in ((0xf0ae4, 0xf821ff61),
                                  (0x1104d8, 0xe8e2d838),
                                  (0xdddd8, 0xf821ff61)):
            if self.number(address, 4) != expected:
                raise DumpError('Unsupported firmware or unavailable kernel peek')
        if self.pointer(0x34d3e8) != BASE + 0x40d910:
            raise DumpError('Unexpected Bluetooth table pointer')
        self.validated = True


class Aliases:
    def __init__(self):
        self.names = {}

    def device(self, address):
        if not address:
            return None
        if address not in self.names:
            self.names[address] = f'device_{len(self.names) + 1}'
        return self.names[address]

    def deep(self, snapshot):
        snapshot['devices'] = {self.device(mac): value
                               for mac, value in snapshot['devices'].items()}
        return snapshot


def fast_snapshot(mem, aliases):
    """Kernel structures only; no input API calls and no raw key bytes in output."""
    mem.validate()
    n, p = mem.number, mem.pointer
    result = {'bt_ready': bool(n(p(0x34c650), 1))}
    result['active_devices'] = []
    table = p(0x34d3e8)
    for i in range(32):
        entry = table + 32 * i
        flags = n(entry + 8, 4)
        if flags:
            result['active_devices'].append({'device': aliases.device(n(entry)),
                'slot': i, 'flags': f'0x{flags:08x}',
                'key_reply_allowed': bool(flags & 0x8000)})
    result['connections'] = []
    connections = p(0x34d240)
    for i in range(7):
        entry = connections + i * 0x14e8
        address = n(entry + 0x10)
        if address:
            result['connections'].append({'device': aliases.device(address),
                'slot': i, 'flags': f'0x{n(entry, 4):08x}',
                'type': n(entry + 0xc, 4), 'handle': n(entry + 0x28, 2)})
    result['gamepads'] = []
    manager = p(p(0x34bb60))
    array = p(manager + 0x60)
    for i in range(16):
        dev = n(array + 8 * i)
        if not dev:
            continue
        if n(dev) != BASE + 0x356ea8:
            result['gamepads'].append({'index': i, 'recognized_vtable': False})
            continue
        result['gamepads'].append({'index': i, 'recognized_vtable': True,
            'id': n(dev + 0x18, 4, signed=True), 'transport': n(dev + 0x20, 1),
            'vid': f'0x{n(dev + 0x2a, 2):04x}', 'pid': f'0x{n(dev + 0x2c, 2):04x}',
            'unregistered': n(dev + 0x54, 1), 'registered_flag': n(dev + 0x15, 1),
            'opens': n(dev + 0x10, 4), 'newdata': n(dev + 0xd1, 1)})
    pm = p(p(0x34b708))
    result['port_assignments'] = list(mem.read(pm + 0x38, 7))
    result['pairing_manager'] = []
    table = p(0x34bec0)
    for i in range(8):
        obj = n(table + 16 * i + 8)
        if not obj:
            continue
        buf = n(obj + 0x98)
        result['pairing_manager'].append({'slot': i,
            'hid_id': n(obj + 0xc, 4, signed=True), 'state_byte_8': n(obj + 8, 1),
            'vid': f'0x{n(obj + 0x10, 2):04x}', 'pid': f'0x{n(obj + 0x12, 2):04x}',
            'device': aliases.device(n(obj + 0x48, 6)),
            'host_address_present': bool(n(obj + 0x75, 6)),
            'buffer_capacity': n(obj + 0x90, 4), 'state_b0': n(obj + 0xb0, 4, signed=True),
            'status_byte_b4': n(obj + 0xb4, 1),
            'feature_report_id': n(buf, 1) if buf else None})
    ctx = n(0x356ea8 + 0x68) - 0x28
    result['ds5k'] = {'available': False}
    result['ds5p'] = {'available': False}
    if n(ctx) != 0x4453354b484f4f4b:
        return result
    result['ds5k'] = {'available': True, 'context': f'0x{ctx - BASE:x}',
        'enable': n(ctx + 0x70, 4), 'rx_ok': n(ctx + 0x98, 4),
        'last_send_ret': n(ctx + 0x94, 4, signed=True),
        'counters': {name: n(ctx + 0x84 + 4 * i, 4) for i, name in
                     enumerate(('reports', 'converted', 'sent', 'reads'))}, 'slots': []}
    for i in range(4):
        slot = ctx + 0xa8 + i * 0x98
        if not n(slot):
            continue
        result['ds5k']['slots'].append({'slot': i, 'id': n(slot + 0x3c, 4, signed=True),
            'extended': n(slot + 0x2c, 1), 'usb': n(slot + 0x37, 1),
            'off': n(slot + 0x39, 1), 'cached_port': n(slot + 0x36, 1),
            'battery_status': n(slot + 0x35, 1), 'plug': n(slot + 0x3b, 1),
            'last_report_timebase': n(slot + 0x18),
            'device': aliases.device(n(slot + 0x40))})
    wake = n(ctx + 0xa0)
    if wake:
        pair = wake - 0x108
        if n(pair) == 0x445335504149524b:
            result['ds5p'] = {'available': True, 'context': f'0x{pair - BASE:x}'}
            for name, offset, signed in [('pair_ok', 40, False), ('n_pair', 44, False),
                    ('last_pair_ret', 48, True), ('n_takeover', 52, False),
                    ('have_ds5k', 56, False), ('n_fix', 60, False),
                    ('n_paired', 192, False), ('defer_left', 196, False),
                    ('ready_tries', 288, False), ('known_done', 292, False)]:
                result['ds5p'][name] = n(pair + offset, 4, signed=signed)
            result['ds5p']['known'] = [aliases.device(n(pair + 64 + 8 * i))
                                      for i in range(8) if n(pair + 64 + 8 * i)]
    return result


def redact_text(text):
    # UDP printf text is unstructured. This is best-effort scrubbing, not a
    # guarantee suitable for public release of third-party debug messages.
    text = re.sub(r'(?i)\b(?:[0-9a-f]{2}[:-]){5}[0-9a-f]{2}\b', '<address>', text)
    text = re.sub(r'(?i)(?<![0-9a-z])(?:0x)?[0-9a-f]{12,}(?![0-9a-z])', '<hex>', text)
    text = re.sub(r'(?i)(?:\b[0-9a-f]{2}[ :]){15,}[0-9a-f]{2}\b', '<hex-bytes>', text)
    return ''.join(c for c in text if c.isprintable() or c in '\n\t')[:4096]


def udp_source_allowed(peer, actual_interface, expected_host, required_interface):
    if required_interface is not None and actual_interface != required_interface:
        return False
    if peer[0] == expected_host:
        return True
    # Cobra's raw Ethernet debug sender uses source IP 0.0.0.0. Accept that
    # only on an explicitly selected interface and the documented source port.
    return (required_interface is not None and peer == ('0.0.0.0', 18194))


class LogLimit(Exception):
    pass


class Writer:
    def __init__(self, path, max_bytes):
        self.file = Path(path).open('x', encoding='utf-8')
        self.size, self.max_bytes = 0, max_bytes
        self.start = time.monotonic()

    def emit(self, event, **fields):
        row = {'utc': datetime.now(timezone.utc).isoformat(),
               'elapsed_s': round(time.monotonic() - self.start, 3),
               'event': event, **fields}
        line = json.dumps(row, separators=(',', ':')) + '\n'
        size = len(line.encode('utf-8'))
        if self.size + size > self.max_bytes:
            raise LogLimit('Trace size limit reached')
        self.file.write(line)
        self.file.flush()
        self.size += size


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host', type=ipaddress.IPv4Address)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--duration', type=float, default=90)
    parser.add_argument('--interval', type=float, default=2)
    parser.add_argument('--request-gap', type=float, default=.2, help='Minimum seconds between HTTP page requests; default 0.2 limits connection churn')
    parser.add_argument('--deep-every', type=float, default=15)
    parser.add_argument('--marker-file', type=Path)
    parser.add_argument('--udp-debug', action='store_true', help='Listen for existing UDP debug output on port 18194; does not enable it')
    parser.add_argument('--udp-interface', help='Linux interface for UDP capture; also accepts Cobra source 0.0.0.0 on this interface')
    parser.add_argument('--max-mib', type=int, default=8)
    args = parser.parse_args()
    if not (1 <= args.duration <= 3600 and .25 <= args.interval <= 60
            and 5 <= args.deep_every <= 300 and 1 <= args.max_mib <= 64
            and .05 <= args.request_gap <= 2):
        parser.error('duration 1..3600, interval .25..60, deep-every 5..300, max-mib 1..64, request-gap .05..2 required')
    if args.udp_interface and not args.udp_debug:
        parser.error('--udp-interface requires --udp-debug')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    writer = Writer(args.output, args.max_mib * 1024 * 1024)
    memory = PeekMemory(str(args.host), request_gap=args.request_gap)
    aliases = Aliases()
    udp = None
    success = errors = consecutive_errors = udp_packets = udp_received = 0
    udp_interface = None
    previous = None
    marker_offset = 0
    deadline = time.monotonic() + args.duration
    next_deep = 0
    reason = 'duration'
    try:
        writer.emit('start', host=str(args.host), interval_s=args.interval,
                    duration_s=args.duration, request_gap_s=args.request_gap,
                    read_only=True, raw_memory_saved=False,
                    note='Non-atomic kernel snapshots; not an HCI packet trace')
        if args.udp_debug:
            udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            if args.udp_interface:
                udp_interface = socket.if_nametoindex(args.udp_interface)
                udp.setsockopt(socket.IPPROTO_IP, getattr(socket, 'IP_PKTINFO', 8), 1)
            udp.bind(('0.0.0.0', 18194))
            udp.setblocking(False)
            writer.emit('udp_listener', port=18194, interface=args.udp_interface,
                        accepts_cobra_zero_source=udp_interface is not None,
                        console_logging_enabled_by_tool=False)
        print('Recording:', args.output, flush=True)
        while time.monotonic() < deadline:
            tick = time.monotonic()
            if args.marker_file and args.marker_file.exists():
                # Bounded reads, no truncation or modification of the marker file.
                with args.marker_file.open('rb') as markers:
                    markers.seek(marker_offset)
                    chunk = markers.read(8192)
                    end = chunk.rfind(b'\n')
                    if end >= 0:
                        marker_offset += end + 1
                        for line in chunk[:end].decode(errors='replace').splitlines():
                            writer.emit('marker', text=redact_text(line))
            if udp:
                for _ in range(32):
                    try:
                        data, ancillary, flags, peer = udp.recvmsg(8192, socket.CMSG_SPACE(12))
                        udp_received += 1
                        packet_interface = None
                        for level, kind, value in ancillary:
                            if level == socket.IPPROTO_IP and kind == getattr(socket, 'IP_PKTINFO', 8) and len(value) >= 12:
                                packet_interface = struct.unpack('=I4s4s', value[:12])[0]
                    except BlockingIOError:
                        break
                    if udp_source_allowed(peer, packet_interface, str(args.host), udp_interface):
                        udp_packets += 1
                        writer.emit('kernel_udp_text', text=redact_text(data.decode(errors='replace')),
                                    bytes=len(data), truncated=bool(flags & socket.MSG_TRUNC),
                                    source='cobra_zero_source' if peer[0] == '0.0.0.0' else 'console_ip')
            memory.clear()
            try:
                state = fast_snapshot(memory, aliases)
                success += 1
                consecutive_errors = 0
                writer.emit('kernel_sample', changed=state != previous,
                            sample_duration_s=round(time.monotonic() - tick, 3),
                            peek_requests_total=memory.requests, state=state)
                previous = state
            except (OSError, ValueError, HTTPException, DumpError) as error:
                errors += 1
                consecutive_errors += 1
                writer.emit('sample_error', error_type=type(error).__name__,
                            consecutive=consecutive_errors, http_status=getattr(error, 'code', None),
                            os_errno=getattr(error, 'errno', None),
                            last_page=f'0x{memory.last_page:x}' if memory.last_page is not None else None)
                if consecutive_errors >= 5:
                    reason = 'five_consecutive_sample_errors'
                    break
            if time.monotonic() >= next_deep and consecutive_errors == 0:
                try:
                    # Start fresh; do not merge DB state with older fast pages.
                    memory.clear()
                    writer.emit('kernel_database', state=aliases.deep(inspect(memory)))
                except (OSError, ValueError, HTTPException, DumpError) as error:
                    errors += 1
                    writer.emit('database_error', error_type=type(error).__name__,
                                http_status=getattr(error, 'code', None),
                                last_page=f'0x{memory.last_page:x}' if memory.last_page is not None else None)
                next_deep = time.monotonic() + args.deep_every
            delay = min(deadline - time.monotonic(), tick + args.interval - time.monotonic())
            if delay > 0:
                time.sleep(delay)
    except KeyboardInterrupt:
        reason = 'interrupted'
    except LogLimit:
        reason = 'size_limit'
    except (OSError, ValueError, HTTPException) as error:
        reason = type(error).__name__
        errors += 1
    finally:
        if udp:
            udp.close()
        try:
            writer.emit('end', reason=reason, samples=success, errors=errors,
                        udp_packets=udp_packets, udp_datagrams_received=udp_received,
                        peek_requests=memory.requests, peek_request_attempts=memory.request_attempts)
        except LogLimit:
            pass
        writer.file.close()
        memory.clear()
    print(f'Finished: {success} samples, {errors} errors, {udp_packets} UDP debug packets ({reason}).', flush=True)
    return 0 if success and reason in ('duration', 'interrupted') else 1


if __name__ == '__main__':
    raise SystemExit(main())
