#pragma once

namespace alpine_lake {
constexpr int S = 3, topY = 388, H0 = 686 - topY, WX = 1920 * S, HY = H0 * S;
struct Pt {
    float x, y;
    Pt operator+(Pt q) const { return {x + q.x, y + q.y}; }
    Pt operator-(Pt q) const { return {x - q.x, y - q.y}; }
    Pt operator*(float b) const { return {x * b, y * b}; }
};
struct Layer {
    C cool, warm;
    float alpha = 0, trigger = 0;
};
struct Plume {
    float x, y, size, phase, start;
};
struct Lit {
    C cool, warm;
    float st;
};
struct Lights {
    float x, y, rad;
    C hue;
    float start, phase;
};
static vector<Layer> texture, raster;
static vector<Plume> smoke;
static vector<Lights> candles;
static Rand rng{5837};
const C timber(.018, .033, .071), moon(.28, .50, .81), slate(.035, .077, .153),
    frost(.48, .69, .90), navy(.006, .015, .044), amber(1.12, .54, .128), flame(1.24, .82, .42),
    wall(.071, .115, .201), stone(.055, .083, .14);
static float start(float x) {
    return 28.48f + 3.93f * powf(sat((abs(x - 960) - 260) / 700.f), .86f) +
           .12f * noise(.023 * x, 13);
}
static float clock0;
static float hash(int i, int j) {
    return ns[(unsigned(i) * 179311u + unsigned(j) * 67037u) & 262143u];
}
static Lit mat(C base, C delta = C(0)) {
    return {base, delta, clock0};
}
static void pixel(int x, int y, Lit a) {
    if (unsigned(x) >= WX || unsigned(y) >= HY)
        return;
    Layer &p = raster[x + y * WX];
    p = {a.cool, a.warm, 1, a.st};
}
static void point(Pt a, float rx, float ry, Lit c) {
    if (rx <= 0 || ry <= 0)
        return;
    int lo = max(0, int((a.y - topY - ry) * S)), hi = min(HY - 1, int((a.y - topY + ry) * S));
    for (int j = lo; j <= hi; j++) {
        float dy = ((j + .5f) / S + topY - a.y) / ry;
        float d = 1 - dy * dy;
        if (d < 0)
            continue;
        float w = rx * sqrtf(d);
        int x0 = max(0, int(ceilf((a.x - w) * S - .5f))),
            x1 = min(WX - 1, int((a.x + w) * S - .5f));
        for (int i = x0; i <= x1; i++)
            pixel(i, j, c);
    }
}
static void polygon(initializer_list<Pt> v, Lit c, float texture = 0) {
    int n = v.size();
    const Pt *a = v.begin();
    float low = 690, high = 0;
    for (auto &q : v) {
        low = min(low, q.y);
        high = max(high, q.y);
    }
    for (int j = max(0, int((low - topY) * S)); j < min(HY, int((high - topY) * S + 1)); j++) {
        float y = topY + (j + .5f) / S;
        int nc = 0;
        float cross[16];
        for (int i = 0; i < n; i++) {
            Pt p = a[i], b = a[(i + 1) % n];
            if ((p.y > y) != (b.y > y))
                cross[nc++] = p.x + (b.x - p.x) * (y - p.y) / (b.y - p.y);
        }
        if (nc == 2) {
            if (cross[1] < cross[0])
                swap(cross[0], cross[1]);
        } else
            sort(cross, cross + nc);
        for (int k = 1; k < nc; k += 2) {
            int x0 = max(0, int(ceilf(cross[k - 1] * S - .5f))),
                x1 = min(WX - 1, int(cross[k] * S - .5f));
            for (int i = x0; i <= x1; i++) {
                Lit s = c;
                if (texture > 0) {
                    float f = 1 + texture * (.52f * noise(i * .117f, j * .134f) +
                                             .58f * hash(i, j) + .29f * noise(i * .03f, j * .084f));
                    s.cool *= f;
                    s.warm *= f;
                }
                pixel(i, j, s);
            }
        }
    }
}
static void quad(Pt a, Pt b, Pt c, Pt d, Lit col, float tex = 0) {
    polygon({a, b, c, d}, col, tex);
}
static void line(Pt a, Pt b, float w, Lit c) {
    Pt u = b - a;
    float d = sqrtf(u.x * u.x + u.y * u.y);
    if (d < .001f)
        return;
    Pt v = {-u.y * w * .5f / d, u.x * w * .5f / d};
    quad(a + v, a - v, b - v, b + v, c);
}
static void rect(float x, float y, float dx, float dy, Lit c, float tex = 0) {
    quad({x, y}, {x + dx, y}, {x + dx, y + dy}, {x, y + dy}, c, tex);
}
static void pool(Pt p, float rx, float ry, C c, float slope = 0) {
    if (rx < .01f || ry < .01f)
        return;
    int l = max(0, int((p.y - topY - 2.4f * ry) * S)),
        h = min(HY - 1, int((p.y - topY + 2.4f * ry) * S));
    for (int j = l; j <= h; j++) {
        float y = topY + (j + .5f) / S - p.y, x = p.x + y * slope;
        float dy = y / ry;
        int x0 = max(0, int((x - rx * 2.4f) * S)), x1 = min(WX - 1, int((x + rx * 2.4f) * S));
        for (int i = x0; i <= x1; i++) {
            auto &a = raster[i + j * WX];
            float z = 1 - (sq(((i + .5f) / S - x) / rx) + dy * dy) * .0625f;
            if (z < .42f)
                continue;
            float k = sq(sq(sq(sq(z))));
            if (a.warm.mx() < c.mx() * k * .54f)
                a.trigger = clock0;
            a.warm += c * k;
        }
    }
}
static void lantern(Pt p, float sz, C c, bool lens = false) {
    if (sz < .12f)
        return;
    point(p, sz, sz, mat(moon * .35f, c * 1.34f));
    pool(p, sz * 2.67f, sz * 2.91f, c * .226f);
    if (lens)
        candles.push_back({p.x, p.y, sz, c, clock0, rng(0, TAU)});
}
static void drift(Pt l, Pt r, float depth, float intensity, float heat = .0f) {
    float dx = r.x - l.x, dy = r.y - l.y;
    int n = max(2, int(1.64f * hypotf(dx, dy)));
    for (int i = 0; i <= n; i++) {
        float t = float(i) / n;
        Pt p = l + (r - l) * t;
        float f = noise(p.x * .28f, p.y * .13f);
        float s = depth * (.89f + .19f * f + .15f * rng());
        float q = 1 + .12f * f + .07f * rng.n();
        point(p, s * 1.1f, s * .89f, mat(moon * (intensity * .59f * q), amber * (heat * .58f)));
        point(p - Pt{0, .43f * s}, s * .91f, s * .57f, mat(moon * (intensity * q), amber * heat));
        if (rng() < .12f && s > 1.f)
            line(p, p + Pt{0, s * rng(1.1f, 2.3f)}, s * .2f,
                 mat(moon * (intensity * .40f), amber * (heat * .19f)));
    }
}
static void garland(Pt from, Pt to, float drop, float dist, C col, float s = 1.f) {
    float n = hypotf(to.x - from.x, to.y - from.y);
    int count = max(2, int(n / dist));
    float start = clock0;
    Pt prev = from;
    for (int i = 0; i <= count; i++) {
        float f = i / float(count);
        Pt p = from + (to - from) * f + Pt{0, drop * 4 * f * (1 - f)};
        if (i)
            line(prev, p, .62f * s, mat(navy));
        clock0 = start + .19f * f;
        C c = i % 4 == 0 ? flame : col;
        if (i % 12 == 7)
            c = C(1.31, .18, .059);
        lantern(p, rng(.5f, .89f) * s, c * rng(.87f, 1.51f), i % 9 == 5);
        prev = p;
    }
    clock0 = start;
}

static void spruce(float x, float y, float h, bool lit = false, float load = 1) {
    float step = rng(.061f, .086f);
    float shift = rng(-.038f, .036f);
    float w = rng(.121f, .184f) * h;
    float phase = rng(0, TAU);
    float near = smooth(14, 91, h);
    float last = clock0;
    clock0 = start(x) + rng(-.08f, .09f);
    C ink = mix(C(.026, .064, .135), C(.004, .017, .051), near);
    Pt base{x, y};
    Pt peak{x + shift * h, y - h};
    line(base, peak, h * .023f, mat(ink));
    for (float t = .934f; t > .016f; t -= step * rng(.64f, 1.28f)) {
        float r = powf(t, .87f) * w;
        Pt hub = peak + (base - peak) * t;
        for (int i = 0; i < 12; i++) {
            float a = i * 2.39f + phase;
            float z = sinf(a), k = cosf(a);
            float len = r * rng(.64f, 1.18f);
            Pt tip = hub + Pt{len * k, len * (.50f + .22f * z) + h * .023f};
            Pt foot = hub + Pt{0, -.123f * h};
            Pt bend = (hub + tip) * .5f + Pt{0, len * .11f};
            C bark = ink * rng(.72f, 1.21f);
            polygon({foot, tip, bend, hub}, mat(bark), .28f);
            float scale = (.68f + .35f * z) * rng(.84f, 1.09f);
            float q = (.24f + .58f * near) * load * scale;
            int count = max(4, int(h * .092f));
            for (int j = 0; j < count; j++) {
                float u = j / float(count);
                Pt q0 = hub + (tip - hub) * u +
                        Pt{0, (-.055f * h) * (1 - u) + len * .22f * u * (1 - u)};
                float d = h * (.011f + .016f * (1 - u)) * (.46f + .61f * t);
                Pt end = q0 + Pt{k * d * rng(-.3f, 1.71f), d * rng(.84f, 2.65f)};
                line(q0, end, d * .82f, mat(bark * .9f));
                if (rng() < .94f) {
                    q0.y -= rng(-.39f, .57f) * d;
                    float a = rng(.3f, .9f);
                    point(q0, d * rng(.63f, 1.47f), d * rng(.4f, .86f), mat(moon * (q * a * .66f)));
                    point(q0 - Pt{0, d * .32f}, d * rng(.55f, 1.01f), d * .33f,
                          mat(frost * (q * a * .71f), lit ? amber * (.013f * a) : C(0)));
                }
            }
        }
    }
    if (lit) {
        for (int j = 0; j < int(h * .64f); j++) {
            float t = rng(.1f, .96f);
            Pt p = peak + (base - peak) * t + Pt{w * t * rng(-.95f, .95f), .0f};
            float amp = rng(.53f, 1.31f);
            clock0 = start(x) + t * .20f + .17f * rng();
            C c = rng() < .17f ? C(1.12, .18, .04) : rng() < .37f ? C(.99, .89, .55) : amber;
            lantern(p, rng(.33f, .92f) * max(.4f, min(1.26f, h * .014f)), c * amp,
                    h > 48 && j % 15 == 0);
        }
        clock0 = start(x);
        lantern(peak, max(.53f, h * .017f), flame * 1.7f, true);
    }
    clock0 = last;
}

struct Facade {
    Pt ctr, axis;
    C base, glow;
    float w, h;
    Pt get(float u, float y) const { return ctr + axis * u + Pt{0, -y}; }
    void patch(float l, float b, float dx, float dy, Lit c, float tex = 0) const {
        quad(get(l, b), get(l + dx, b), get(l + dx, b + dy), get(l, b + dy), c, tex);
    }
    void strut(float u, float y, float a, float b, float r, Lit c) const {
        line(get(u, y), get(a, b), r, c);
    }
    void pane(float u, float y, float ww, float hh, bool shutters, bool church = false) const {
        float s = w * .015f;
        float last = clock0;
        clock0 += rng(-.025f, .21f);
        float rate = rng(.46f, 1.16f);
        if (rng() < .105f)
            rate = .047f;
        C warm = mix(amber, flame, rng(.03f, .78f)) * rate;
        Pt mid = get(u, y);
        if (shutters)
            for (int sign : {-1, 1}) {
                patch(u + (sign == -1 ? -1.13f : .61f) * ww, y - hh * .52f, .5f * ww, hh * 1.06f,
                      mat(navy, amber * .029f));
            }
        patch(u - ww * .65f, y - hh * .59f, 1.3f * ww, 1.18f * hh, mat(moon * .29f, amber * .34f));
        patch(u - ww * .58f, y - hh * .55f, ww * 1.16f, 1.1f * hh, mat(navy, amber * .061f));
        C c = moon * rng(.023f, .115f);
        if (church) {
            point(get(u, y + .38f * hh), ww * .57f, ww * .57f, mat(navy, amber * .07f));
            point(get(u, y + .38f * hh), ww * .46f, ww * .51f, mat(c, warm));
        }
        patch(u - ww * .5f, y - hh * .5f, ww, hh, mat(c, warm), .25f);
        patch(u - ww * .44f, y - hh * .35f, ww * .39f, .69f * hh, mat(c, warm * 1.36f));
        patch(u - ww * .5f, y + hh * .087f, ww, hh * .069f, mat(navy, warm * .071f));
        patch(u - ww * .051f, y - hh * .52f, ww * .115f, hh * 1.06f, mat(navy, warm * .067f));
        patch(u - ww * .69f, y - hh * .65f, ww * 1.38f, hh * .074f, mat(navy));
        patch(u - ww * .67f, y - hh * .586f, ww * 1.32f, hh * .061f,
              mat(frost * .44f, warm * .59f));
        pool(mid, ww * .99f, hh * .80f, warm * .184f);
        pool(mid, ww * 1.51f, hh * 1.45f, warm * .055f);
        if (ww > 5.f && rate > .85f && rng() < .24f)
            candles.push_back({mid.x, mid.y, .53f, warm * .43f, clock0, rng(0, TAU)});
        clock0 = last;
    }
    void planking() {
        patch(0, 0, w, h, mat(base, glow), .29f);
        int n = round(h / 2.1f) + 3;
        for (int j = 0; j < n; j++) {
            float y = j * h / n;
            patch(0, y, w, h / n * .25f, mat(base * .57f, glow * .68f));
        }
        patch(0, 0, w, h * .135f, mat(stone, .45f * glow.r));
        for (float u : {.0f, .97f})
            patch(u * w, 0, w * .032f, h, mat(base * .52f, glow * .52f));
        patch(0, h * .9f, w, h * .1f, mat(navy));
        patch(0, h * .85f, w, h * .035f, mat(moon * .24f, glow));
    }
    void windows(int n, int levels, bool shutter = true) {
        float gap = w / n;
        float wide = min(gap * .39f, .193f * h / levels);
        for (int i = 0; i < n; i++) {
            for (int row = 0; row < levels; row++) {
                float v = .063f + (.78f * (.5f + row)) / levels;
                pane((i + .5f) * gap, v * h, wide, wide * 1.46f, shutter);
            }
        }
    }
    void rail(float y, float s) {
        patch(-s, y - s * 1.52f, w + 2 * s, s * 1.66f, mat(navy, glow * .44f));
        patch(-s, y + s * 4, w + 2 * s, s * .84f, mat(timber, glow * .49f));
        for (int k = 0; k < w / (s * 1.67f); k++) {
            float u = k * s * 1.67f;
            patch(u, y, s * .76f, s * 4.45f, mat(timber, glow * .24f));
        }
        drift(get(0, y + 4.7f * s), get(w, y + 4.7f * s), s * .7f, .64f, .071f);
    }
};
static void chalet(float x, float y, float size, int dir, bool decorated = false,
                   bool lodge = false) {
    clock0 = start(x) + rng(-.13f, .03f);
    int levels = lodge ? 3 : rng() < .18f ? 1 : 2;
    float w = size * rng(.50f, .71f), o = size - w;
    if (lodge) {
        w = .53f * size;
        o = .47f * size;
    }
    float eaves = size * rng(.29f, .43f) * (levels == 1 ? .71f : 1.f);
    if (lodge)
        eaves *= 1.17f;
    float height = w * rng(.36f, .72f), gutter = .048f * size;
    float s = max(.18f, size * .014f);
    Pt corner{x + dir * (w - size * .5f), y};
    float pitch = rng(.026f, .109f);
    C c = mix(slate, wall, rng(.18f, .87f)),
      warm = mix(amber, C(1, .37, .16), rng()) * rng(.05f, .181f);
    Facade f{corner, Pt{-float(dir), -pitch * .56f}, c, warm, w, eaves};
    Facade g{corner, Pt{float(dir), -pitch * 1.57f}, c * .64f, warm * .69f, o, eaves};
    f.planking();
    g.planking();
    // Timber gable, narrow half-timbered attic and rafter supports.
    polygon({f.get(0, eaves), f.get(w, eaves), f.get(.50f * w, eaves + height)},
            mat(c * .76f, warm * .86f), .27f);
    for (int i = 1; i < 12; i++) {
        float u = i / 12.f, mag = 1 - abs(1 - 2 * u);
        f.patch(w * u, eaves, .66f * s, mag * height, mat(navy, warm * .21f));
    }
    for (int i : {-1, 1})
        f.strut(w * .5f, eaves, .5f * w + i * w * .226f, eaves + .43f * height, s * .67f,
                mat(navy, warm * .51f));
    f.pane(w * .5f, eaves + .29f * height, .103f * w, .129f * w, false);
    int n = levels == 1 ? 2 : rng() < .68f ? 3 : 2;
    f.windows(n, levels);
    g.windows(max(1, int(n * o / w + .42f)), levels, false);
    if (levels >= 2 && rng() < .79f && size > 27)
        f.rail(eaves * (levels == 2 ? .49f : .627f), s);
    if (levels >= 2 && rng() < .52f && size > 35)
        g.rail(.49f * eaves, s);
    // Portico and sloping roofs with a shadow band under their overhangs.
    Pt t = f.get(.5f * w, eaves + height + gutter * .2f) + Pt{-dir * gutter * .58f, 0};
    Pt a = f.get(-gutter, eaves - gutter * .95f) + Pt{-dir * gutter * .58f, 0};
    Pt b = f.get(w + gutter, eaves - gutter * .95f) + Pt{-dir * gutter * .58f, 0};
    Pt offset = g.axis * (o + gutter * 1.46f);
    Pt lift = {0, -s * 2.24f};
    quad(a, a + offset, t + offset, t, mat(navy));
    quad(a + lift, a + offset + lift, t + offset + lift, t + lift,
         mat(moon * rng(.43f, .79f), amber * .027f), .27f);
    for (int i = 0; i < 15; i++) {
        float u = rng(.06f, .93f), v = rng(.02, .93);
        Pt pos = t + (a - t) * u + offset * v + lift;
        point(pos, s * rng(.34f, 1.58f), s * rng(.31f, .87f),
              mat(moon * rng(.33f, .72f), amber * .035f));
    }
    for (Pt q : {a, b}) {
        line(t, q, s * 2.82f, mat(navy, warm * .44f));
        drift(t + lift, q + lift, s * 1.66f, .90f, .022f);
        if (decorated)
            garland(t - Pt{.0f, -s * 1.64f}, q - Pt{.0f, -s * 1.64f}, s * .44f, 3.59f * s, amber,
                    rng(.73f, .99f) * s);
    }
    drift(t + lift, t + offset + lift, s * 1.66f, .98f, .009f);
    drift(a + lift, a + offset + lift, s * 1.46f, .78f, .024f);
    if (decorated && o > 17)
        garland(a + Pt{0, s * 2}, a + offset + Pt{0, s * 2}, s * 1.25f, s * 3.21f, flame, s * .81f);
    if (size > 25 && rng() < .82f) {
        Pt u = t + (a - t) * rng(.23f, .44f) + offset * rng(.33f, .84f);
        float length = size * rng(.14f, .24f);
        u.y -= length;
        rect(u.x - s * 1.62f, u.y, s * 3.25f, length, mat(stone, .016f), .53f);
        rect(u.x - s * 1.82f, u.y, .81f * s, length, mat(navy));
        rect(u.x - 2.45f * s, u.y, 4.9f * s, 1.42f * s, mat(timber));
        drift(u - Pt{2.3f * s, 0}, u + Pt{2.3f * s, 0}, .92f * s, .82f);
        if (size > 59 && rng() < .62f)
            smoke.push_back({u.x, u.y - 1.1f * s, s, rng(0, TAU), clock0});
    }
    pool(corner + Pt{0, 2 * s}, size * .47f, size * .047f, warm * 1.26f);
}
static void chapel(float x, float y, float s, int dir, bool belfry) {
    clock0 = start(x) - .074f;
    auto v = [&](float u, float h) -> Pt { return {x + u * s * dir, y - h * s}; };
    auto line0 = [&](float u, float y, float u1, float y1, float w, Lit col) {
        line(v(u, y), v(u1, y1), s * w, col);
    };
    float n = belfry ? 1 : .86f;
    float w = 69;
    // Long nave, buttresses and windows.
    Facade hall{v(6, 0), {float(dir), -.085f}, wall * 1.08f, amber * .16f, w * s, 43 * s};
    hall.patch(0, 0, 69 * s, 43 * s, mat(wall, amber * .13f), .38f);
    for (int i = 0; i < 5; i++) {
        float u = i * 13 + 8;
        hall.pane(u * s, 22 * s, 4.13f * s, 18 * s, false, true);
        hall.patch((u + 5) * s, 0, 2.5f * s, 40 * s, mat(stone, amber * .066f));
    }
    quad(v(3, 40), v(80, 46), v(61, 76), v(-12, 70), mat(moon * .51f, amber * .035f), .29f);
    drift(v(3, 40), v(80, 46), 1.67f * s, .77f);
    drift(v(-12, 70), v(61, 76), 1.92f * s, .93f);
    line0(3, 38, 80, 44, 1.4f, mat(navy));
    for (int i = 0; i < 9; i++)
        line0(4 + i * 8, 42 + i * .7f, -8 + i * 8, 69 + i * .7f, .77f, mat(moon * .41f));
    Facade mainface{v(-25, 0), {float(dir), .038f}, wall * 1.31f, amber * .143f, 26 * s, 94 * s};
    mainface.patch(0, 0, mainface.w, mainface.h, mat(wall * 1.43f, amber * .16f), .29f);
    Facade sideface{v(1, -1), {float(dir), -.095f}, stone, amber * .08f, 12 * s, 94 * s};
    sideface.patch(0, 0, 12 * s, 94 * s, mat(stone, amber * .09f), .21f);
    for (float k : {.0f, 22.8f})
        mainface.patch(k * s, 0, 3.12f * s, 94 * s, mat(moon * .29f, amber * .16f));
    for (float h : {.0f, 31.f, 62.f, 91.f}) {
        line0(-26, h, 1, h - .6f, 2.47f, mat(slate, amber * .033f));
        line0(1, h - .6f, 14, h + .5f, 2.47f, mat(navy, amber * .037f));
        drift(v(-26, h + 1), v(1, h + .4f), 1.12f * s, .78f);
        drift(v(1, h + .4f), v(14, h + 1.5f), 1.12f * s, .62f);
    }
    mainface.pane(13 * s, 15 * s, 7.8f * s, 20 * s, false, true);
    for (float k : {8.8f, 17.2f})
        mainface.pane(k * s, 76 * s, 4.22f * s, 13.4f * s, false, true);
    sideface.pane(6 * s, 75 * s, 4.15f * s, 12 * s, false, true);
    sideface.pane(6 * s, 45 * s, 2.32f * s, 10 * s, false);
    point(v(-12, 46), 10.1f * s, 10.1f * s, mat(moon * .31f, amber * .17f));
    point(v(-12, 46), 9.2f * s, 9.2f * s, mat(timber, amber * .08f));
    point(v(-12, 46), 7.72f * s, 7.72f * s, mat(wall, flame * .78f));
    for (int i = 0; i < 12; i++) {
        float angle = i * pi / 6;
        point(v(-12 + 6.49f * cosf(angle), 46 + 6.49f * sinf(angle)), .58f * s, .68f * s,
              mat(timber));
    }
    line0(-12, 46, -7, 49, 1, mat(navy));
    line0(-12, 46, -15, 48, 1.18f, mat(navy));
    pool(v(-12, 46), 14 * s, 14 * s, amber * .12f);
    float spire = belfry ? 177 : 190;
    auto shape = [&](float h) -> float {
        if (belfry) {
            if (h < 10)
                return 23 - h * .86f;
            if (h < 28)
                return 14.4f - (h - 10) * .68f;
            return 3.38f * max(0.f, 1 - (h - 28) / 53);
        } else
            return 22 * powf(sat(1 - h / 95), 1.67f);
    };
    auto crown = [&](float x0, float y0, float x1, float y1) {
        float a = -6;
        float j0 = shape(y0), j1 = shape(y1);
        quad(v(a - j0, 94 + y0), v(a + x0, 94 + y0), v(a + x1, 94 + y1), v(a - j1, 94 + y1),
             mat(moon * .36f), .31f);
        quad(v(a + x0, 94 + y0), v(a + j0, 94 + y0), v(a + j1, 94 + y1), v(a + x1, 94 + y1),
             mat(moon * .145f), .34f);
        line0(a - j0, 94 + y0, a - j1, 94 + y1, 1.19f, mat(frost * .55f));
    };
    for (int k = 0; k < (belfry ? 81 : 95); k++)
        crown(.22f * shape(k), k, .22f * shape(k + 1), k + 1);
    if (belfry) {
        for (int k = 0; k < 28; k++) {
            float u = k / 28.f;
            float r = 2 + 10.4f * powf(sinf(pi * u), .7f) * (.53f + u);
            point(v(-6, 120 + k), r * s, 2 * s, mat(moon * .21f));
            point(v(-6 - r * .39f, 120 + k), r * s * .32f, 2 * s, mat(moon * .52f));
        }
        line0(-6, 122, -6, 103, 6.31f, mat(stone));
        line0(-6, 122, -6, 103, 2.2f, mat(moon * .44f, flame * .71f));
        drift(v(-14, 121), v(2, 121), 1.2f * s, .64f);
        for (int j = 0; j < 25; j++) {
            float u = j / 24.f;
            float r = 2 + 10.4f * powf(sinf(pi * u), .7f) * (.53f + u);
            for (float a : {-1.f, -.5f, 0.f, .5f, 1.f}) {
                Pt q = v(-6 + a * r, 120 + 28 * u);
                point(q, .49f * s, .81f * s, mat(frost * .54f, amber * .41f));
            }
        }
        line0(-6, 145, -6, 180, 1.17f, mat(frost * .41f, amber * .59f));
    }
    drift(v(-29, 95), v(17, 95), 1.5f * s, .79f, .034f);
    garland(v(-27, 92), v(16, 92), 2 * s, 3.3f * s, amber, s * .77f);
    line0(-6, spire - 6, -6, spire + 12, 1.22f, mat(frost * .47f, flame * .63f));
    line0(-11, spire + 7, -1, spire + 7, 1.16f, mat(frost * .47f, flame * .41f));
    lantern(v(-6, spire), 1.86f * s, flame * 1.27f, true);
}
static float slope(float x, float d) {
    float t = min(x, 1920 - x) / 714.f;
    return 493 + 161 * d + (147 - 123 * d) * powf(sat(t), 1.12f) +
           13 * noise(x * .0041f, 5.135f * d) + 3 * noise(x * .017f, 8 * d) +
           6 * sin(x * .011f + 5 * d);
}
static void terrain(float depth, float limit) {
    for (int i = 0; i < WX; i++) {
        float x = (i + .5f) / S;
        float t = min(x, 1920 - x);
        if (t > limit)
            continue;
        float y0 = slope(x, depth) + noise(.105f * x, depth) * .94f;
        float cutoff = smooth(limit - 57, limit, t);
        y0 = lerp1(y0, 686, cutoff);
        float b = (noise(x * .008f, 11 * depth) + 1) * .5f;
        clock0 = start(x);
        for (int j = max(0, int((y0 - topY) * S)); j < HY; j++) {
            float y = topY + (j + .5f) / S;
            float n =
                noise(x * .067f, y * .37f) + .36f * noise(x * .24f, y * .57f) + .33f * hash(i, j);
            float v = y - y0;
            float light = (.286f + .095f * n + .096f * b + .28f * bell((v - 2) * .52f) +
                           .083f * noise(.028f * x, .07f * y)) *
                          (1 - .69f * smooth(10, 28, v));
            if (y > 671)
                light *= 1 - .78f * smooth(671, 686, y);
            C dark = moon * max(.065f, light);
            pixel(i, j, mat(dark, amber * (.044f * b)));
        }
    }
}
static void lamp(float x, float y, float s) {
    clock0 = start(x) - .17f;
    Pt q{x, y - 19 * s};
    line(q, {x, y}, 1.33f * s, mat(navy));
    point({x, y}, 2.6f * s, .72f * s, mat(wall));
    point(q, 2.28f * s, 3.68f * s, mat(timber));
    point(q, 1.59f * s, 2.9f * s, mat(moon * .37f, flame * 1.24f));
    drift(q - Pt{2.55f * s, 3 * s}, q + Pt{2.56f * s, -3 * s}, .92f * s, .68f);
    lantern(q, 1.4f * s, flame * .77f, true);
    pool({x, y}, 10 * s, 1.73f * s, amber * .32f);
    pool({x, y}, 18 * s, 4.23f * s, amber * .119f);
}
static void town() {
    // A terraced village. The terrain silhouette winds down to the shore.
    for (int x = 0; x < WX; x++) {
        float a = (x + .5f) / S;
        float u = min(a, 1920 - a);
        if (u >= 820)
            continue;
        float y0 = slope(a, .055f) - 9 + 6 * noise(a * .016f, 135);
        y0 = lerp1(y0, 681, smooth(700, 830, u));
        for (int y = max(0, int((y0 - topY) * S)); y < HY; y++) {
            float v = topY + (y + .5f) / S - y0;
            float k = .72f + .28f * noise(a * .1f, v * .27f);
            pixel(x, y, mat(mix(slate, navy, smooth(0, 50, v)) * k));
        }
    }
    for (int flank = 0; flank < 2; flank++) {
        for (float x = 0; x < 720;) {
            float g = flank ? 1920 - x : x;
            spruce(g, slope(g, .055f) + 6 * smooth(692, 721, x), rng(12, 68) * (1 - .00081f * x),
                   false, .85f);
            x += rng(1.21f, 3.63f);
        }
    }
    auto saved = rng;
    for (int side = 0; side < 2; side++)
        for (float a = 712; a < 819; a += rng(.97f, 2.67f)) {
            float x = side ? 1920 - a : a;
            float y = lerp1(slope(x, .055f) - 4, 686, smooth(700, 830, a));
            spruce(x, y, rng(6, 22) * (1 - .78f * smooth(720, 815, a)), false, .76f);
        }
    rng = saved;
    terrain(.026f, 690);
    for (int stage = 0; stage < 3; stage++) {
        float depth = .126f + stage * .193f;
        terrain(depth, 718 - stage * 21);
        for (int flank = 0; flank < 2; flank++) {
            float at = rng(-40, -10);
            while (at < 673) {
                float size = rng(21, 39) * (1 - .58f * at / 740.f) * (1 + .38f * stage);
                if (at > 450)
                    size *= .75f;
                float x = flank ? 1920 - at : at;
                float y = slope(x, depth) + rng(3, 10);
                if (rng() < .59f) {
                    chalet(x, y, size, rng() > .51f ? 1 : -1, stage > 0 && rng() < .21f);
                    if (rng() < .49f)
                        spruce(x + size * .39f, y, rng(15, 44) * (1 - .00068f * at), false, .72f);
                    at += size * rng(.83f, 1.38f);
                } else {
                    for (int i = 0; i < 3; i++)
                        spruce(x + rng(-.3f, .3f) * size, y + rng(0, 6), size * rng(.41f, 1.24f),
                               false, .75f);
                    at += size * rng(.54f, 1.08f);
                }
            }
        }
    }
    terrain(.61f, 632);
    chapel(285, 591, .92f, 1, false);
    chapel(1678, 577, .88f, -1, true);
    for (int side : {-1, 1}) {
        for (int i = 0; i < 53; i++) {
            float at = rng(0, 596);
            float x = side < 0 ? at : 1920 - at;
            if (abs(x - 241) < 47 || abs(x - 1690) < 38)
                continue;
            float h = (1 - at * .00081f) * rng(13, 67);
            spruce(x, slope(x, .657f) + .067f * h, h, false, .84f);
        }
    }
    chalet(45, 583, 82, -1, true, false);
    chalet(144, 590, 91, 1, true, true);
    chalet(365, 614, 77, -1, true, true);
    chalet(433, 620, 52, -1, false);
    chalet(500, 621, 53, 1, true);
    chalet(550, 628, 35, -1, true);
    chalet(593, 633, 38, 1, false);
    chalet(1824, 598, 66, -1, false);
    chalet(1737, 596, 49, 1, true);
    chalet(1566, 605, 74, 1, true, true);
    chalet(1493, 609, 61, 1, false);
    chalet(1431, 626, 69, -1, true);
    chalet(1360, 633, 49, -1, false);
    spruce(85, 600, 87, true);
    spruce(99, 604, 54);
    spruce(204, 611, 74);
    spruce(315, 620, 56, true);
    spruce(448, 632, 76);
    spruce(487, 646, 49);
    spruce(1748, 602, 95, true);
    spruce(1857, 606, 86);
    spruce(1877, 599, 115);
    spruce(1517, 626, 73, true);
    spruce(1399, 632, 56);
    spruce(1349, 643, 54);
    terrain(.802f, 597);
    chalet(3, 628, 91, 1, false, true);
    chalet(99, 639, 95, -1, true, true);
    chalet(195, 643, 95, 1, true);
    chalet(310, 645, 111, -1, true, true);
    chalet(396, 650, 64, 1, true);
    chalet(448, 654, 56, -1);
    chalet(535, 658, 35, -1, true);
    chalet(1871, 642, 145, -1, true, true);
    chalet(1743, 648, 89, -1, true);
    chalet(1646, 644, 92, 1, true, true);
    chalet(1561, 648, 72, -1, true);
    chalet(1505, 651, 52, 1, false);
    chalet(1430, 649, 60, 1, true);
    terrain(.897f, 506);
    spruce(12, 651, 141);
    spruce(59, 651, 77);
    spruce(149, 658, 78);
    spruce(257, 659, 67, true);
    spruce(374, 663, 58);
    spruce(1724, 651, 47);
    spruce(1787, 661, 88, true);
    spruce(1906, 663, 155);
    spruce(1880, 670, 84);
    for (int i = 0; i < 2; i++) {
        for (float at = 4; at < 459; at += rng(17, 43)) {
            float x = i ? 1920 - at : at;
            lamp(x, slope(x, .90f) + rng(1, 7), rng(.56f, 1.01f));
        }
    }
    terrain(1.f, 440);
    for (int side = 0; side < 2; side++) {
        Pt prev{};
        float st = side ? 1920 : 0;
        for (int n = 0; n < 11; n++) {
            float x = side ? 1920 - 43 * n : 43 * n, y = slope(x, 1.f) + 5;
            lamp(x, y, 1.f);
            Pt q{x, y - 20};
            if (n > 0)
                garland(prev, q, 5.f, 4.2f, amber, .96f);
            prev = q;
        }
        for (float a = 0; a < 390; a += rng(6, 19)) {
            float x = side ? 1920 - a : a;
            if (rng() < .61f)
                spruce(x, slope(x, 1.f) + 9, rng(11, 31));
        }
    }
    spruce(31, 675, 118, true);
    spruce(71, 665, 33);
    spruce(158, 679, 61);
    spruce(272, 675, 51);
    spruce(1851, 677, 100);
    spruce(1909, 680, 97, true);
    spruce(1669, 683, 59, true);
    spruce(1630, 679, 27);
    for (int flank = 0; flank < 2; flank++) {
        for (int n = 0; n < 29; n++) {
            float x = rng(0, 393);
            if (flank)
                x = 1920 - x;
            float y = slope(x, .885f) + rng(1, 12);
            clock0 = start(x);
            pool({x, y}, rng(9, 27), rng(3, 7), amber * rng(.08f, .19f));
        }
    }
    for (auto &l : candles) {
        clock0 = l.start;
        pool({l.x, l.y}, 12 * l.rad, 14 * l.rad, l.hue * .036f);
    }
}
static void bake() {
    rng = {5837};
    texture.clear();
    raster.clear();
    smoke.clear();
    candles.clear();
    raster.resize(WX * HY);
    texture.resize(1920 * H0);
    town();
    for (int y = 0; y < H0; y++)
        for (int x = 0; x < 1920; x++) {
            auto &d = texture[y * 1920 + x];
            float total = 0;
            for (int j = 0; j < S; j++)
                for (int i = 0; i < S; i++) {
                    const auto &q = raster[(y * S + j) * WX + x * S + i];
                    float w = q.warm.mx() + q.alpha * .001f;
                    d.cool += q.cool;
                    d.warm += q.warm;
                    d.alpha += q.alpha;
                    d.trigger += w * q.trigger;
                    total += w;
                }
            constexpr float inv = 1.f / (S * S);
            d.cool *= inv;
            d.warm *= inv;
            d.alpha *= inv;
            d.trigger /= max(1.e-8f, total);
            float haze = .073f * smooth(315, 791, min(x, 1920 - x)) + .018f;
            float fall = 1 - .44f * smooth(466, 794, min(x, 1920 - x));
            d.cool += moon * (haze * d.alpha);
            d.warm *= fall;
        }
    vector<Layer>().swap(raster);
}
static void render(Pic &p, float t) {
    float low = 1 - .38f * smooth(18.1, 19.3, t) + .42f * smooth(22.45, 25.1, t);
    float burst = bell((t - .72f) / .234f) * .74f + .5f * bell((t - 3.5f) / .26f) +
                  .95f * bell((t - 22.6f) / .52f);
    float light = (low * .79f + burst);
    for (int j = topY; j < 686; j++)
        for (int i = 0; i < 1920; i++) {
            auto &a = texture[(j - topY) * 1920 + i];
            if (a.alpha <= 0 && a.warm.r < .0001f)
                continue;
            float dt = t - a.trigger;
            float w = smooth(0, .187f, dt);
            if (dt > 0 && dt < .69f)
                w += .4f * bell((dt - .24f) * 8.2f);
            C &c = p(i, j);
            c = c * (1 - a.alpha) + a.cool * light + a.warm * (w * .86f);
        }
    for (auto plume : smoke) {
        float h = plume.size;
        for (int i = 0; i < 33; i++) {
            float t0 = t + h * 3, life = fract(i / 33.f + t0 * .15f), a = plume.phase + i * 1.7f;
            float y = plume.y - 60 * h * life;
            float x = plume.x + h * (.9f * cosf(16 * life + a) + 17 * life * life +
                                     life * 6 * cosf(8 * life + t0));
            float u = sq(1 - life) * smooth(0, .11f, life) * .098f;
            C c = moon * (.33f + .36f * smooth(28.4f, 33, t)) +
                  amber * (.22f * smooth(0, .4f, t - plume.start) * sq(1 - life));
            p.blob(x, y, h * (2 + 8 * life), h * (2 + 6 * life), c * u, -.42f);
        }
    }
    if (t > 28) {
        for (auto l : candles) {
            float dt = t - l.start;
            if (dt < 0 || l.y > 673)
                continue;
            float e = .5f + .5f * cosf(t * 2.01f + l.phase);
            float flash = bell((dt - .196f) * 6.32f);
            float k = smooth(0, .19f, dt) * (.048f + .34f * flash + .052f * e);
            p.bulb(l.x, l.y, min(4.f, l.rad * 2.48f), l.hue * k);
            p.glint(l.x, l.y, min(11.f, (4 + 4 * flash) * l.rad), l.hue * (1.02f * k), .143f);
        }
    }
}
} // namespace alpine_lake
inline void villageInit() {
    alpine_lake::bake();
}
inline void village(Pic &p, float t) {
    alpine_lake::render(p, t);
}
