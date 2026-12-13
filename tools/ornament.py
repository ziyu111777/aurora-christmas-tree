import numpy as np, cairo as ca, math as m
from scipy.interpolate import PchipInterpolator

np.seterr(all="ignore")
N = 3
L = 256 * N
Y, X = (np.indices((L, L), dtype="f") + 0.5) / N


def reset():
    global a, img, c
    a = np.zeros((L, L, 4), np.uint8)
    img = ca.ImageSurface.create_for_data(a, ca.FORMAT_ARGB32, L, L)
    c = ca.Context(img)
    c.scale(N, N)
    c.set_line_join(ca.LINE_JOIN_ROUND)
    c.set_line_cap(ca.LINE_CAP_ROUND)


def hexcol(ss):
    return [k / 255 for k in bytes.fromhex(ss)]


def grad(x, y, xx, yy, ss):
    gg = ca.LinearGradient(x, y, xx, yy)
    if isinstance(ss, str):
        ss = ss.split()
    for i, col in enumerate(ss):
        pos = i / (len(ss) - 1)
        if type(col) == tuple:
            pos, col = col
        gg.add_color_stop_rgba(pos, *hexcol(col), 1)
    return gg


def src(color):
    if isinstance(color, str):
        c.set_source_rgb(*hexcol(color))
    else:
        c.set_source(color)


def fill(color, outline=None, w=1):
    src(color)
    if outline is None:
        c.fill()
    else:
        c.fill_preserve()
        src(outline)
        c.set_line_width(w)
        c.stroke()


def stroke(color, w=1):
    src(color)
    c.set_line_width(w)
    c.stroke()


def oval(cx, cy, w, h):
    c.new_sub_path()
    c.save()
    c.translate(cx, cy)
    c.scale(w, h)
    c.arc(0, 0, 1, 0, m.tau)
    c.restore()


def path(points, close=True):
    c.move_to(*points[0])
    for p in points[1:]:
        (c.curve_to if len(p) == 6 else c.line_to)(*p)
    if close:
        c.close_path()


def band(x1, y1, x2, y2):
    return grad(
        x1, y1, x2, y2, "c97704 ffd665 fffff0 ffe597 d57e0e 804009 ffc84a fffab8 e1962b"
    )


def gaussian(x, y, x0, y0, sx, sy, rot=0):
    dx = x - x0
    dy = y - y0
    return np.exp(
        -(((dx * m.cos(rot) + dy * m.sin(rot)) / sx) ** 2)
        - ((dy * m.cos(rot) - dx * m.sin(rot)) / sy) ** 2
    )


def mult(rgb, val):
    return np.array(rgb, dtype="f") * val[..., None]


def paint(rgb, mask):
    img.flush()
    a[mask, :3] = (rgb[mask, ::-1] + 0.5).clip(0, 255).astype("u1")
    a[mask, 3] = 255
    img.mark_dirty()


def star(x, y, r):
    c.save()
    c.translate(x, y)
    for k in range(4):
        path(
            [
                (0, 0),
                (r * 0.33, 0.115 * r),
                (r * 0.56, 0.065 * r, 0.87 * r, 0.014 * r, r, 0),
                (r * 0.90, -0.021 * r, 0.56 * r, -0.065 * r, r * 0.33, -0.115 * r),
            ]
        )
        fill("fffeda")
        c.rotate(m.pi / 2)
    oval(0, 0, 0.28 * r, 0.28 * r)
    fill("ffffff")
    c.restore()


def sphere(cx, cy, r, color):
    x = (X - cx) / r
    y = (Y - cy) / r
    z = np.sqrt(np.maximum(1 - x * x - y * y, 0))
    key, bright, dark, lower = {
        "red": ((294, 11, 21), (251, 63, 39), (43, 1, 17), (255, 36, 4)),
        "green": ((2, 255, 103), (45, 244, 126), (1, 23, 25), (24, 250, 82)),
        "gold": ((255, 163, 10), (255, 211, 79), (65, 16, 3), (255, 222, 83)),
    }[color]
    # Simulated glass, with a diffuse inner backing of tinted silver.
    f = (
        0.46
        - 0.40 * x
        - 0.31 * y
        + 0.113 * z
        - 0.40 * gaussian(x, y, 0.41, 0.22, 0.51, 0.51)
        - 0.31 * gaussian(x, y, -0.29, 0.34, 0.32, 0.23)
    ).clip(0, 1)
    rgb = mult(key, f) + mult(dark, 1 - f)
    rgb += mult(
        bright,
        gaussian(x, y, -0.35, -0.42, 0.7, 0.5) * (0.69 if color != "gold" else 0.42),
    )
    rgb += mult(
        lower,
        gaussian(x, y, 0.015, 0.73, 0.60, 0.23) * 0.95
        + gaussian(x, y, -0.64, 0.47, 0.20, 0.13, 0.72) * 0.70,
    )
    # refraction, lower caustic and edge
    rgb += mult(
        bright,
        0.24 * gaussian(x, y, 0.16, 0.79, 0.5, 0.19)
        + np.exp(-(((z - 0.46) / 0.16) ** 2)) * (0.17 + 0.19 * y),
    )
    rgb += mult(
        (255, 221, 162),
        np.exp(-(((z - 0.44) / 0.11) ** 2))
        * 0.6
        * gaussian(x, y, -0.18, 0.88, 0.27, 0.42),
    )
    rgb += mult(
        (245, 245, 222), np.exp(-(((z - 0.22) / 0.11) ** 2)) * (0.205 + 0.185 * x)
    )
    rgb += mult((232, 229, 232), np.exp(-((z / 0.14) ** 2)) * (0.26 + 0.09 * x))
    # specular sky strip, specular key from camera left
    rgb += mult(
        (155, 200, 255),
        (0.19 + 0.35 * gaussian(x, y, 0.5, 0, 0.6, 1))
        * gaussian(x, y, 0.58, -0.43, 0.25, 0.063, 0.66),
    )
    rgb += mult(
        (255, 255, 255),
        0.88 * gaussian(x, y, -0.425, -0.49, 0.283, 0.132, -0.68)
        + 0.31 * gaussian(x, y, -0.42, -0.52, 0.39, 0.23, -0.68),
    )
    rgb += mult(
        (255, 255, 236),
        0.88 * gaussian(x, y, -0.602, -0.30, 0.057, 0.038, -0.68)
        + 2.0 * gaussian(x, y, -0.37, -0.52, 0.12, 0.089, -0.68),
    )
    rgb += mult(
        (255, 244, 224),
        0.22 * gaussian(x, y, 0.77, 0.245, 0.14, 0.35, 0.35)
        + 0.72 * gaussian(x, y, 0.79, 0.21, 0.059, 0.16, 0.35),
    )
    rgb += mult(
        (255, 244, 240), 0.66 * gaussian(x, y, -0.88, 0.026, 0.032, 0.207, 0.09)
    )
    rgb += mult(
        (255, 215, 162), 0.6 * gaussian(x, y, -0.16, -0.826, 0.14, 0.052, -0.23)
    )
    for px, py, rad, M in [
        (0.43, -0.52, 0.043, 0.75),
        (0.35, -0.53, 0.021, 0.8),
        (0.44, 0.71, 0.033, 0.79),
        (-0.695, 0.34, 0.038, 0.59),
        (0.745, -0.05, 0.022, 0.67),
        (0.539, -0.488, 0.019, 0.7),
        (-0.78, -0.165, 0.019, 0.9),
        (0.49, 0.61, 0.016, 0.8),
    ]:
        rgb += mult(
            (255, 244, 194),
            M
            * (
                gaussian(x, y, px, py, rad, rad)
                + 0.19 * gaussian(x, y, px, py, rad * 3.5, rad * 3.5)
            ),
        )
    rgb *= 1 - 0.48 * gaussian(x, y, 0, -0.911, 0.24, 0.067)[..., None]
    paint(rgb, z > 0)


def bauble(color):
    reset()
    sphere(128, 138, 108, color)
    oval(128, 19, 10, 8)
    stroke(band(118, 11, 138, 20), 5)
    cap = band(102, 0, 154, 0)
    path(
        [(102, 26), (102, 17, 154, 17, 154, 26), (155, 42), (143, 37, 113, 37, 101, 42)]
    )
    fill(cap, "80400b", 1)
    for k in range(8):
        x = 102 + k * 6.5
        y = 39 + 0.006 * (x + 3.25 - 128) ** 2
        path([(x, 27), (x + 6.5, 27), (x + 6.5, y), (x + 3.4, y + 3), (x, y)])
        fill(grad(x, 0, x + 6.5, 0, "874009 ffbe4d fff3a9 e5991d"))
    oval(128, 25, 26, 5)
    fill(grad(122, 20, 123, 31, "fff4b8 ffcc68 763006"))
    path([(102, 27), (114, 22, 142, 22, 154, 27)], False)
    stroke("ffeda0", 1.7)
    star(86, 82, 22)
    star(176, 214, 9)
    export(color)


def bow():
    for direction in (-1, 1):
        c.save()
        c.translate(128, 43)
        c.scale(direction, 1)
        path(
            [
                (3, 8),
                (16, 4, 48, 16, 61, 32),
                (70, 43, 76, 59, 96, 65),
                (71, 66),
                (64, 81),
                (42, 65, 40, 37, 28, 32),
                (14, 21, 8, 21, 3, 8),
            ]
        )
        fill(
            grad(41, 61, 72, 29, "80101b c9000d f6372b ff7361 cd0a12 7a0315"),
            "7c030d",
            1.4,
        )
        path(
            [
                (2, 2),
                (21, -14, 43, -38, 68, -32),
                (82, -31, 86, -9, 81, 11),
                (77, 34, 51, 31, 26, 18),
                (9, 10),
            ]
        )
        fill(
            grad(
                60,
                -35,
                53,
                29,
                [
                    (0, "9a0008"),
                    (0.09, "f43615"),
                    (0.21, "ff9480"),
                    (0.36, "ff302a"),
                    (0.67, "ba0010"),
                    (0.8, "e20010"),
                    (1, "ff8362"),
                ],
            ),
            "880312",
            1.1,
        )
        path([(7, 9), (42, 4, 71, -6, 75, 12), (79, 33, 43, 28, 27, 19), (18, 13)])
        fill(grad(10, 10, 65, 13, "380012 8b0012 4e000e a90913 f74034"), "ff5342", 1.4)
        path([(10, 4), (32, 1, 54, -7, 75, 1), (50, -14, 29, -4, 10, 4)])
        fill(grad(13, 2, 72, -5, "83010a e81015 ff6556"))
        path([(5, -3), (24, -11, 49, -34, 72, -29), (58, -32, 29, -24, 5, -3)])
        fill(grad(16, -5, 75, -23, "d10614 ffc1a5 ffe4cd ff302a"))
        path([(10, 12), (27, 27, 35, 32, 40, 39), (33, 20, 22, 19, 10, 12)])
        fill("8d0514")
        c.restore()
    path(
        [
            (109, 33),
            (110, 22, 144, 21, 147, 34),
            (149, 46, 146, 60, 141, 64),
            (137, 68, 114, 69, 110, 61),
            (107, 54, 106, 42, 109, 33),
        ]
    )
    fill(
        grad(107, 36, 148, 42, "880009 f4261e ff9d7c f8362d c50313 8a0016 ed2324"),
        "7d0214",
        2,
    )
    path([(111, 34), (117, 25, 136, 26, 143, 32), (128, 30, 120, 30, 111, 34)])
    fill("ffbd8a")


def bell():
    reset()
    # Turned metal, parametrized by height and angle. Lower edge of the bell curves toward viewer.
    h = Y.copy()
    radius = PchipInterpolator(
        [47, 50, 58, 78, 99, 127, 144, 162, 173, 177, 181, 186, 188],
        [6, 25, 42, 59, 66, 70, 75, 87, 101, 107, 108, 107, 103],
    )
    for _ in range(5):
        R = radius(h.clip(47, 188))
        nx = np.clip((X - 128) / R, -1, 1)
        nz = np.sqrt(1 - nx * nx)
        h = Y - 0.218 * nz * R
    g = (h - 47) / 141
    # Polished gold reflection gradient
    stops = [
        (-1, "f7d479"),
        (-0.962, "944006"),
        (-0.88, "fcc12d"),
        (-0.81, "ffda4a"),
        (-0.72, "d68212"),
        (-0.52, "ffdc4e"),
        (-0.377, "fffaad"),
        (-0.285, "fff7a3"),
        (-0.09, "ffd036"),
        (0.12, "f0a31e"),
        (0.32, "d47a07"),
        (0.49, "8b3404"),
        (0.58, "ae4f08"),
        (0.69, "eb9115"),
        (0.75, "fba52b"),
        (0.84, "ffc74e"),
        (0.925, "ffe680"),
        (1, "b24b02"),
    ]
    u = nx + 0.068 * np.sin((g - 0.49) * 5) * nz + 0.06 * np.sin(14 * g) * nz
    st = np.array([m[0] for m in stops])
    palette = np.array([hexcol(m[1]) for m in stops]) * 255
    rgb = np.stack([np.interp(u, st, palette[:, j]) for j in range(3)], axis=-1)
    rgb *= 1 - 0.42 * gaussian(nx, g, 0, 0.095, 0.77, 0.09)[..., None]
    rgb += mult(
        (255, 246, 238),
        gaussian(nx, g, -0.36, 0.38, 0.18, 0.21) * 0.57
        + gaussian(nx, g, 0.83, 0.42, 0.058, 0.11) * 0.83
        + gaussian(nx, g, -0.68, 0.31, 0.11, 0.071, -0.27) * 0.67,
    )
    rgb += mult(
        (255, 221, 157),
        np.exp(-(((g - 0.24) / 0.024) ** 2)) * (0.24 + 0.18 * nz)
        + 0.16 * gaussian(nx, g, -0.52, 0.77, 0.54, 0.15),
    )
    rgb *= 1 - 0.36 * np.exp(-(((h - 165) / 5) ** 2))[..., None]
    rgb += mult(
        (255, 233, 163),
        0.51 * np.exp(-(((h - 170) / 2.45) ** 2))
        + 0.36 * np.exp(-(((h - 179) / 3) ** 2)),
    )
    paint(rgb, (abs(X - 128) < R) & (h >= 47) & (h <= 188))
    oval(128, 188, 110, 26)
    fill(grad(128, 160, 128, 213, "ffcf4d fbe19e cb7a11 7f3802 faae1b"), "ffd461", 1.4)
    oval(128, 192, 103, 22)
    fill(grad(127, 169, 128, 212, "6e2b00 2e0902 4d1001 9c4204 e3a21e"))
    oval(128, 192, 105, 23)
    stroke(band(20, 196, 234, 196), 7)
    path([(22, 188), (32, 221, 213, 232, 235, 187)], False)
    stroke(band(21, 188, 227, 201), 3)
    path([(23, 192), (32, 215, 220, 232, 233, 191)], False)
    stroke("fff7be", 1.3)
    path([(116, 184), (140, 184), (136, 222), (120, 222)])
    fill(band(116, 204, 141, 204))
    sphere(128, 222, 24, "gold")
    bow()
    star(95, 109, 24)
    star(203, 188, 14)
    export("goldbell")


def ice():
    reset()
    c.translate(128, 128)
    for i in range(6):
        c.save()
        c.rotate(i * m.pi / 3)
        path([(-7, -16), (-6, -104), (0, -118), (6, -104), (7, -16)])
        fill("faffff", "aaeaff", 1.4)
        path([(0, -22), (-6, -16), (-6, -102), (0, -117)])
        fill(grad(0, -110, 0, -21, "94dfff ffffff d0f6ff 66ceff d2fdff"))
        path([(0, -19), (5, -19), (5, -104), (0, -116)])
        fill(grad(0, -110, 0, -21, "e0fbff a0dfff a6edff ffffff 9be6ff"))
        for side in [-1, 1]:
            c.save()
            c.scale(side, 1)
            for yy, length, w in [(45, 36, 6.2), (71, 23, 5.3)]:
                c.save()
                c.translate(0, -yy)
                c.rotate(-m.pi / 4)
                path([(-5, w), (-5, -w), (length, -w), (length + 10, 0), (length, w)])
                fill("f9ffff", "c8faff", 1.4)
                path([(-2, -w + 1), (length, -w + 1), (length + 9, 0), (-2, 0)])
                fill(grad(0, 0, length + 8, 0, "c6faff abdbff 68c6fd b3f2ff"))
                c.restore()
            path([(1, -43), (20.25, -35.074), (15, -25.981), (1, -32)])
            fill("eafcff", "ffffff", 1.7)
            path([(1, -42), (20.25, -35.074), (18, -31.176), (1, -36)])
            fill("91ddff" if side == -1 else "d1f3ff")
            c.restore()
        path([(0, -119), (-8, -103), (0, -90), (8, -103)])
        fill("eeffff", "aff0ff", 1)
        path([(0, -119), (-8, -103), (0, -90)])
        fill("9ddfff")
        c.restore()
    for i in range(6):
        c.save()
        c.rotate(i * m.pi / 3)
        path([(0, -24), (20.7846, -12), (0, 0)])
        fill(
            ("e3ffff", "a4e6ff", "f5ffff", "86cbff", "d8fcff", "efffff")[i],
            "ffffff",
            1.2,
        )
        path([(0, -24), (20.7846, -12)], False)
        stroke("ffffff", 3.2)
        c.restore()
    oval(0, 0, 10, 10)
    fill("ffffff")
    export("ice")


def export(name):
    img.flush()
    o = a.reshape(256, N, 256, N, 4).mean((1, 3))[..., [2, 1, 0, 3]]
    p = o[..., 3:4] / 255
    o[..., :3] = np.where(p > 0, o[..., :3] / np.maximum(p, 1e-6), 0)
    out = (o + 0.5).clip(0, 255).astype("u1")
    out.tofile(name + ".rgba")
    YY, XX = np.where(out[..., 3])
    print(name, XX.min(), XX.max(), YY.min(), YY.max())
    return out


if __name__ == "__main__":
    for n in ("red", "green", "gold"):
        bauble(n)
    bell()
    ice()
