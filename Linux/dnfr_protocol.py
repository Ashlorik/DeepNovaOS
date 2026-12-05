"""Pure-Python implementation of DeepNova Frame Receiver protocol v1."""
import struct

WIDTH = 160
HEIGHT = 128
MAGIC = b"\xD3\x4E"
ROW_BYTES = WIDTH * 2


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def packet(seq: int, row: int, payload: bytes = b"") -> bytes:
    if not 0 <= row <= 255:
        raise ValueError("row must fit in uint8")
    if len(payload) > ROW_BYTES:
        raise ValueError("payload exceeds one RGB565 row")
    if row in (0xFE, 0xFF) and payload:
        raise ValueError("control packets cannot contain payload")
    if row < HEIGHT and len(payload) != ROW_BYTES:
        raise ValueError("image row must contain exactly 320 bytes")
    header = struct.pack("<HBH", seq & 0xFFFF, row, len(payload))
    body = header + payload
    return MAGIC + body + struct.pack("<H", crc16_ccitt(body))


def frame_packets(seq: int, rgb565_le: bytes) -> bytes:
    if len(rgb565_le) != WIDTH * HEIGHT * 2:
        raise ValueError("frame must be exactly 160x128 RGB565")
    out = bytearray()
    for y in range(HEIGHT):
        start = y * ROW_BYTES
        out.extend(packet(seq, y, rgb565_le[start:start + ROW_BYTES]))
    out.extend(packet(seq, 0xFE))
    return bytes(out)


def stop_packet(seq: int) -> bytes:
    return packet(seq, 0xFF)
