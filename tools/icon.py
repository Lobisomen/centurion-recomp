"""The icon of the program: turns icon/officer.png into an icon file for Windows, with all the sizes that Windows asks for.

  icon.py OUTPUT.ico      build.py does it by itself, this is only for looking at the file

The picture can be changed with any paint program, as long as it stays a PNG file of 256x256 points with transparency."""
import math, os, struct, sys, zlib

PICTURE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'icon', 'officer.png')
LARGEST = 256; SIZES = (16, 20, 24, 32, 40, 48, 64, 96, 128, LARGEST)


def read_png(path, size):
    """The points of a picture: rows of (red, green, blue, opacity)"""
    data, at, packed, head = open(path, 'rb').read(), 8, b'', None
    while at < len(data):
        n, kind = struct.unpack_from('>I4s', data, at); body = data[at + 8:at + 8 + n]; at += n + 12
        if kind == b'IHDR': head = struct.unpack('>IIBBBBB', body)
        if kind == b'IDAT': packed += body
    if head != (size, size, 8, 6, 0, 0, 0): sys.exit('%s has to be a PNG file of %dx%d points with transparency, 8 bits per colour, not interlaced' % (path, size, size))
    raw, long, rows, above = zlib.decompress(packed), 4 * size, [], bytes(4 * size)
    for y in range(size):                           # a row is stored as the difference to a guess from its neighbours
        start = y * (long + 1); guess, line = raw[start], bytearray(raw[start + 1:start + 1 + long])
        for i in range(long if guess else 0):
            left, up, corner = line[i - 4] if i > 3 else 0, above[i], above[i - 4] if i > 3 else 0
            nearest = min((left, up, corner), key=lambda v: abs(left + up - corner - v))
            line[i] = (line[i] + (0, left, up, (left + up) // 2, nearest)[guess]) & 255
        rows.append([tuple(line[i:i + 4]) for i in range(0, long, 4)]); above = line
    return rows


def reduce(rows, small):
    """The same picture with fewer points: each new one is the average of the area that it covers"""
    k = len(rows) / small; spans = [[(q, min((i + 1) * k, q + 1) - max(i * k, q)) for q in range(int(i * k), math.ceil((i + 1) * k))] for i in range(small)]; new = []
    for down in spans:
        new.append([])
        for across in spans:
            points = [(rows[y][x], h * w) for y, h in down for x, w in across]; solid = sum(p[3] * a for p, a in points)
            new[-1].append(tuple(round(sum(p[c] * p[3] * a for p, a in points) / solid) for c in range(3)) + (round(solid / (k * k)),) if solid else (0, 0, 0, 0))
    return new


def as_bitmap(rows):
    """A picture the way icons hold it: from the bottom to the top, blue first, then a bit for every point that is empty"""
    n = len(rows); wide = (n + 31) // 32 * 4; colours = b''.join(bytes((b, g, r, a)) for row in reversed(rows) for r, g, b, a in row)
    empty = b''.join(sum((not p[3]) << (8 * wide - 1 - x) for x, p in enumerate(row)).to_bytes(wide, 'big') for row in reversed(rows))
    return struct.pack('<IiiHHIIiiII', 40, n, 2 * n, 1, 32, 0, len(colours) + len(empty), 0, 0, 0, 0) + colours + empty


def pictures():
    """size -> the points of the icon in this size"""
    large = read_png(PICTURE, LARGEST); return {n: large if n == LARGEST else reduce(large, n) for n in SIZES}


def make(output):
    """Write the icon file, with all sizes"""
    images = {n: as_bitmap(rows) for n, rows in pictures().items()}; at = 6 + 16 * len(images)
    images[LARGEST] = open(PICTURE, 'rb').read()      # the largest one stays a PNG file, as Windows wants it
    with open(output, 'wb') as f:
        f.write(struct.pack('<HHH', 0, 1, len(images)))
        for n, image in images.items(): f.write(struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(image), at)); at += len(image)
        for image in images.values(): f.write(image)


if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    make(sys.argv[1]); print('%s, %d KB' % (sys.argv[1], os.path.getsize(sys.argv[1]) // 1024))
