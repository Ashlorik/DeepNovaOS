import struct
import unittest
from dnfr_protocol import HEIGHT, ROW_BYTES, frame_packets, packet, crc16_ccitt, stop_packet

class ProtocolTests(unittest.TestCase):
    def test_all_rows_and_commit(self):
        frame = bytes((i * 13) & 255 for i in range(160 * 128 * 2))
        stream = frame_packets(0xBEEF, frame)
        pos = 0
        for y in range(HEIGHT):
            self.assertEqual(stream[pos:pos+2], b"\xD3\x4E")
            seq, row, size = struct.unpack("<HBH", stream[pos+2:pos+7])
            self.assertEqual((seq, row, size), (0xBEEF, y, ROW_BYTES))
            end = pos + 2 + 5 + size + 2
            self.assertEqual(struct.unpack("<H", stream[end-2:end])[0], crc16_ccitt(stream[pos+2:end-2]))
            pos = end
        self.assertEqual(stream[pos:pos+2], b"\xD3\x4E")
        self.assertEqual(struct.unpack("<HBH", stream[pos+2:pos+7]), (0xBEEF, 0xFE, 0))

    def test_stop_control(self):
        p = stop_packet(9)
        self.assertEqual(struct.unpack("<HBH", p[2:7]), (9, 0xFF, 0))

    def test_reject_bad_row_size(self):
        with self.assertRaises(ValueError): packet(0, 3, b"short")

if __name__ == "__main__": unittest.main()
