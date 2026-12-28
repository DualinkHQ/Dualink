# SPDX-License-Identifier: GPL-2.0-only
"""Build the HOME Menu model using the pinned bannertool CGFX material and texture."""
from math import cos, sin, radians, pi
from pathlib import Path
import struct


def decompress(data):
    if data[0] != 0x11:
        raise ValueError("Expected LZ11 banner")
    length = int.from_bytes(data[1:4], "little")
    out = bytearray()
    stream = iter(data[4:])
    while len(out) < length:
        flags = next(stream)
        for bit in range(7, -1, -1):
            if len(out) == length:
                break
            if not flags & (1 << bit):
                out.append(next(stream))
                continue
            first = next(stream)
            mode = first >> 4
            count = (3, 4)[mode] if mode < 2 else 2
            value = first if mode >= 2 else first & 15
            for _ in range(count - 1):
                value = (value << 8) | next(stream)
            size = (value >> 12) + (17 if mode == 0 else 273 if mode == 1 else 1)
            back = (value & 4095) + 1
            for _ in range(size):
                out.append(out[-back])
    return out


def geometry():
    vertices = []
    indices = []
    yaw = radians(-18)
    pitch = radians(13)

    def face(points, color):
        # Texture coordinates use the same bottom-left origin as the template.
        if isinstance(color, int):
            uv = [(113 + 18 * color, 110)] * 4
        else:
            left, top, right, bottom = color
            uv = [(left, bottom), (right, bottom), (right, top), (left, top)]
        base = len(vertices)
        for (x, y, z), (u, v) in zip(points, uv):
            depth = z * cos(yaw) - x * sin(yaw)
            vertices.append((x * cos(yaw) + z * sin(yaw),
                             y * cos(pitch) - depth * sin(pitch) - 2.25,
                             y * sin(pitch) + depth * cos(pitch) - 1,
                             u / 256, 1 - v / 128))
        indices.extend(base + i for i in (0, 1, 2, 0, 2, 3))

    # Coordinates for the touch deck run from the front edge toward the hinge.
    def deck(x, y, height):
        return x, y * 0.32 + height * 0.947, -y * 0.947 + height * 0.32

    def lid(x, y, height):
        return x, y, height

    def box(space, x, y, w, h, back, front, color, side=1):
        a, b = x - w / 2, x + w / 2
        c, d = y - h / 2, y + h / 2
        def ring(z):
            return [space(a,c,z), space(b,c,z), space(b,d,z), space(a,d,z)]
        low, high = ring(back), ring(front)
        face(high, color)
        face(low[::-1], 0)
        for i in range(4):
            j = (i + 1) % 4
            face([low[i], low[j], high[j], high[i]], 2 if i == 3 else side)

    def cylinder(space, x, y, r, back, front, color):
        def point(i, z):
            angle = 2 * pi * i / 12
            return space(x + r*cos(angle), y + r*sin(angle), z)
        for i in range(12):
            face([point(i,back), point(i+1,back), point(i+1,front), point(i,front)], 1)
            face([space(x,y,front), point(i,front), point(i+1,front), space(x,y,front)], color)

    box(lid, 0, 3.35, 14, 6.7, -0.7, 0, 1)
    box(lid, 0, 3.40, 13.75, 6.32, 0, .10, 0)
    box(lid, 0, 3.40, 12.45, 5.30, .10, .14, (2, 2, 221, 90))
    box(deck, 0, -3.5, 14, 7, -.8, 0, 2)
    box(deck, 0, -3.5, 7.8, 5, 0, .10, 0)
    box(deck, 0, -3.5, 7.3, 4.55, .10, .15, (1, 95, 99, 127))
    box(lid, 0, 0, 13.6, .52, -.26, .36, 3)
    for x in (-5.9, 5.9):
        box(lid, x, 0, 1.4, .66, -.35, .43, 1)
    cylinder(deck, -5.4, -2.25, .79, 0, .38, 4)
    box(deck, -5.4, -4.9, 1.88, .57, 0, .24, 0)
    box(deck, -5.4, -4.9, .57, 1.88, 0, .25, 0)
    for x, y, color in ((5.36,-2.1,3), (6.32,-3.25,6), (5.36,-4.4,7), (4.4,-3.25,5)):
        cylinder(deck, x, y, .43, 0, .33, color)
    box(deck, 0, -6.47, 1.55, .28, 0, .09, 4)
    return vertices, indices


def build(template, output):
    model = decompress(Path(template).read_bytes()[0x88:])
    # bannertool 1.2.3 uses one interleaved XYZ/UV stream in the IMAG block.
    if (model[:4] != b'CGFX' or model[0x14f8:0x14fc] != b'IMAG'
            or model[0x1500:0x1506] != bytes((0,1,2,1,3,2))
            or len(model) != 0x11580 or struct.unpack_from('<I',model,0xe58)[0] != 20):
        raise ValueError('Unexpected CGFX template')
    vertices, indices = geometry()
    faces = struct.pack(f'<{len(indices)}H', *indices)
    stream = b''.join(struct.pack('<5f', *v) for v in vertices)
    texture = model[0x1580:]
    del model[0x1500:]
    model.extend(faces)
    model.extend(bytes(-len(model) % 8))
    vertex_start = len(model)
    model.extend(stream)
    model.extend(bytes(-len(model) % 128))
    texture_start = len(model)
    model.extend(texture)

    def word(offset, value):
        struct.pack_into('<I', model, offset, value)

    word(0x0c, len(model))
    word(0x14fc, len(model) - 0x14f8)
    word(0xe08, 0x1403)  # unsigned short indices
    word(0xe10, len(faces))
    word(0xe48, len(stream))
    word(0xe4c, vertex_start - 0xe4c)
    word(0x1054, texture_start - 0x1054)
    for axis in range(3):
        values = [v[axis] for v in vertices]
        struct.pack_into('<f', model, 0xd98 + axis*4, (max(values)+min(values))/2)
        struct.pack_into('<f', model, 0xdc8 + axis*4, max(values)-min(values))
    Path(output).write_bytes(model)
