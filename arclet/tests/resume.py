"""Compare the owner's stored position separately from the advancing world."""
import struct

def owner(data):
    start = 7 if data[2] == 33 else 2
    tick = struct.unpack_from('<I', data, start+10)[0]
    pixel = data[3] if start == 7 else 0x88
    return (pixel, data[start+23:start+30]), tick

def check_resume(before, after, ticks):
    a, t = owner(before)
    b, u = owner(after)
    assert a == b and u == t + ticks, (a, b, t, u, ticks)
