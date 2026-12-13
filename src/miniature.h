#pragma once
namespace nocturne_sled {
struct V {
    float x, y;
    V(float a = 0, float b = 0) : x(a), y(b) {}
    V operator+(V b) const { return {x + b.x, y + b.y}; }
    V operator-(V b) const { return {x - b.x, y - b.y}; }
    V operator*(float b) const { return {x * b, y * b}; }
    V rot(float a) const {
        float c = cosf(a), s = sinf(a);
        return {x * c - y * s, x * s + y * c};
    }
};
inline V norm(V v) {
    return v * (1.f / max(.00001f, hypotf(v.x, v.y)));
}
inline V perp(V v) {
    return {-v.y, v.x};
}
inline V cubic(V a, V b, V c, V d, float u) {
    float v = 1 - u;
    return a * (v * v * v) + b * (3 * v * v * u) + c * (3 * v * u * u) + d * (u * u * u);
}
struct Mat {
    V o;
    float r, scale;
    V operator()(V q) const { return o + q.rot(r) * scale; }
    Mat around(V q, float angle, float z = 1) const {
        return {(*this)(q)-q.rot(r + angle) * (scale * z), r + angle, scale * z};
    }
    Mat at(V place, float angle = 0, float z = 1) const {
        return {(*this)(place), r + angle, z * scale};
    }
};
inline C rgb(int n) {
    return C((n >> 16 & 255) / 255.f, (n >> 8 & 255) / 255.f, (n & 255) / 255.f);
}
inline float moon(float x, float y) {
    return 1.f - smooth(79, 118, hypotf(x - 381, y - 238));
}
struct Stops {
    C a, b, c;
    Stops(int v) : a(rgb(v)), b(a), c(a) {}
    Stops(int l, int m, int n) : a(rgb(l)), b(rgb(m)), c(rgb(n)) {}
    C at(float s) const { return s < .5f ? mix(a, b, s * 2) : mix(b, c, s * 2 - 1); }
};
struct Path {
    V e[240];
    int n = 0;
    Path(float x, float y) { e[n++] = {x, y}; }
    Path(V p) { e[n++] = p; }
    Path &l(float x, float y) {
        e[n++] = {x, y};
        return *this;
    }
    Path &l(V v) {
        e[n++] = v;
        return *this;
    }
    Path &c(float x1, float y1, float x2, float y2, float x, float y) {
        V a = e[n - 1];
        for (int i = 1; i <= 10; i++)
            e[n++] = cubic(a, {x1, y1}, {x2, y2}, {x, y}, i * .1f);
        return *this;
    }
    Path &q(float x1, float y1, float x, float y) {
        V a = e[n - 1], b(x1, y1), d(x, y);
        for (int i = 1; i <= 8; i++) {
            float t = i * .125f;
            e[n++] = a * sq(1 - t) + b * (2 * t * (1 - t)) + d * sq(t);
        }
        return *this;
    }
};
constexpr int ss = 4;
struct Layer {
    int left, top, w, h;
    Mat m;
    vector<C> pix;
    vector<unsigned char> al;
    Layer(Mat b, int width, int height, int yo = 0) : m(b) {
        left = int(floorf(b.o.x)) - width / 2;
        top = int(floorf(b.o.y)) - height / 2 + yo;
        w = width * ss;
        h = height * ss;
        pix.resize(w * h);
        al.resize(w * h);
    }
    V world(V p) const { return m(p); }
    V local(V p) const { return (m(p) - V(left - .5f, top - .5f)) * ss; }
    void shape(const V *poly, int n, Stops s) {
        float ymin = 1e6f, ymax = -1e6f;
        for (int i = 0; i < n; i++) {
            ymin = min(ymin, poly[i].y);
            ymax = max(ymax, poly[i].y);
        }
        int jl = max(0, int(ceilf(ymin - .5f))), jh = min(h, int(ceilf(ymax - .5f)));
        for (int j = jl; j < jh; j++) {
            float y = j + .5f, xs[480];
            int a = 0;
            for (int i = 0, k = n - 1; i < n; k = i++) {
                V A = poly[k], B = poly[i];
                if ((A.y > y) != (B.y > y))
                    xs[a++] = A.x + (y - A.y) * (B.x - A.x) / (B.y - A.y);
            }
            if (a == 0)
                continue;
            if (a > 2)
                sort(xs, xs + a);
            else if (xs[0] > xs[1])
                swap(xs[0], xs[1]);
            C co = s.at((y - ymin) / (ymax - ymin + .00001f));
            for (int p = 0; p + 1 < a; p += 2) {
                int x0 = max(0, int(ceilf(xs[p] - .5f))), x1 = min(w, int(ceilf(xs[p + 1] - .5f)));
                if (x0 < x1) {
                    fill_n(pix.data() + j * w + x0, x1 - x0, co);
                    memset(al.data() + j * w + x0, 1, x1 - x0);
                }
            }
        }
    }
    void fill(const Path &path, Stops s) {
        V pt[240];
        for (int i = 0; i < path.n; i++)
            pt[i] = local(path.e[i]);
        shape(pt, path.n, s);
    }
    void ov(float x, float y, float a, float b, Stops s, float angle = 0) {
        V pt[28];
        for (int i = 0; i < 28; i++) {
            float t = i * (TAU / 28);
            pt[i] = local(V(x, y) + V(a * cosf(t), b * sinf(t)).rot(angle));
        }
        shape(pt, 28, s);
    }
    void ink(const Path &path, Stops s, float w0, float w1 = -1) {
        int n = path.n;
        V pt[480];
        if (w1 < 0)
            w1 = w0;
        for (int i = 0; i < n; i++) {
            V p = path.e[i], v = norm(path.e[min(n - 1, i + 1)] - path.e[max(0, i - 1)]);
            V q = perp(v) * (.5f * lerp1(w0, w1, i / float(n - 1)));
            pt[i] = local(p + q);
            pt[2 * n - 1 - i] = local(p - q);
        }
        shape(pt, 2 * n, s);
    }
    void edge(const Path &path, Stops s, float w0, float w1 = -1) { ink(path, s, w0, w1); }
    void unite(Pic &p) {
        // Supersampled coverage and a warm grazing edge from the winter sun behind the horizon.
        int endY = min(h / ss, p.h - top), endX = min(w / ss, p.w - left);
        for (int y = max(0, -top); y < endY; y++)
            for (int x = max(0, -left); x < endX; x++) {
                int idx = ss * (y * w + x);
                if (!al[idx] && !al[idx + ss - 1] && !al[idx + (ss - 1) * w] &&
                    !al[idx + (ss - 1) * w + ss - 1] && !al[idx + 2 * w + 2]) {
                    if (!al[idx + 1] && !al[idx + 3 * w + 1] && !al[idx + 3 * w + 2] &&
                        !al[idx + 2] && !al[idx + w + 1] && !al[idx + w + 2] && !al[idx + w] &&
                        !al[idx + w + 3] && !al[idx + 2 * w + 1] && !al[idx + 2 * w] &&
                        !al[idx + 2 * w + 3])
                        continue;
                }
                float gx = float(x + left), gy = float(y + top);
                float back = moon(gx, gy);
                int count = 0;
                float rim = 0, opposite = 0;
                C accum;
                for (int j = 0; j < ss; j++)
                    for (int i = 0; i < ss; i++) {
                        int k = idx + j * w + i;
                        if (!al[k])
                            continue;
                        count++;
                        accum += pix[k];
                        if (k > w * 5 && k < w * (h - 5)) {
                            rim += (1 - al[k + 4 * w + 2]) * .51f + (1 - al[k - 4 * w - 2]) * .82f;
                            opposite += (1 - al[k - 3]) * .62f + (1 - al[k + 4]) * .44f;
                        }
                    }
                if (count == 0)
                    continue;
                const float s = 1.f / (ss * ss);
                C shade =
                    accum * (s * (.91f - .84f * back)) + C(.026, .018, .050) * (back * s * count);
                shade += C(1, .645, .248) * (s * (rim + .49f * opposite) * (.665f - .61f * back));
                shade += C(.018, .022, .050) * (s * count * (1 - back));
                p(x + left, y + top) = p(x + left, y + top) * (1 - s * count) + shade;
            }
    }
};
inline void flare(Pic &p, V v, C c, float sz, float level = 1) {
    float b = (1 - .80f * moon(v.x, v.y)) * level;
    p.bulb(v.x, v.y, sz * .82f, c * (1.43f * b));
    p.bulb(v.x, v.y, sz * 4.9f, c * (.16f * b));
}
inline V axis(float angle, float length) {
    float r = angle * (pi / 180.f);
    return {length * sinf(r), length * cosf(r)};
}
inline float cyc(float t, const array<float, 8> &f) {
    float u = fract(t) * 8.f;
    int i = int(u);
    float v = u - i, a = f[(i + 7) % 8], b = f[i], c = f[(i + 1) % 8], d = f[(i + 2) % 8];
    return b + .5f * v * (c - a + v * (2 * a - 5 * b + 4 * c - d + v * (3 * (b - c) + d - a)));
}
inline void leg(Layer &a, bool front, bool near, float phase) {
    // Forward kinematics. The carpus folds backwards, the hock folds forwards.
    // Three flexion angles and a pastern independently keyed over a full suspended stride.
    float u = phase + (near ? 0.f : (front ? .121f : .106f));
    float A, B, D, E;
    V v;
    if (front) {
        A = cyc(u, {-22, -9, 12, 25, 17, 3, -13, -29});
        B = cyc(u, {-71, -38, -4, 10, -12, -35, -66, -86});
        D = cyc(u, {-72, -41, -6, 29, 61, 105, 81, -24});
        E = cyc(u, {-96, -61, -28, 13, 83, 132, 117, 5});
        v = {-25 + 2.75f * sinf(u * TAU - 1), .7f};
    } else {
        A = cyc(u, {18, 10, -19, -37, -42, -53, -31, 2});
        B = cyc(u, {65, 66, 47, 41, 28, 8, 27, 48});
        D = cyc(u, {65, 55, 22, -18, -32, -42, -2, 31});
        E = cyc(u, {53, 55, 14, -38, -64, -62, -30, 15});
        v = {22.f, -3};
    }
    V k = v + axis(A, front ? 13.f : 17.f), j = k + axis(B, front ? 17.8f : 19.4f),
      f = j + axis(D, front ? 15.2f : 16.8f), h = f + axis(E, 6.2f);
    Stops light = near ? Stops(0x754129, 0x552b20, 0x391a18) : Stops(0x301c21);
    Stops dark = near ? Stops(0x482522, 0x21141d, 0x31191b) : Stops(0x1d1422);
    auto seg = [&](V p, V q, float b, float e, Stops color, float bend) {
        V d = q - p, r = perp(norm(d)), m = p + d * .5f + r * bend;
        a.ink(Path(p).q(m.x, m.y, q.x, q.y), color, b * 2, e * 2);
        a.ov(p.x, p.y, b, b, color);
        a.ov(q.x, q.y, e, e, color);
    };
    seg(v, k, front ? 7.1f : 10.5f, front ? 3.9f : 5.6f, light, front ? .61f : -1.06f);
    seg(k, j, front ? 3.8f : 5.0f, front ? 1.85f : 2.06f, light, .31f);
    seg(j, f, 1.78f, 1.29f, dark, -.31f);
    seg(f, h, 1.79f, 1.48f, dark, .36f);
    V n = perp(norm(h - f)), hd = norm(h - f);
    a.fill(Path(f + hd * 2.3f + n * 2)
               .l(h + n * 1.8f + hd * 1.67f)
               .l(h - n * 2.1f + hd * .3f)
               .l(f + hd * 2.f - n * 1.68f),
           0x100e19);
    a.ov(j.x, j.y, 2.02f, 1.98f, dark);
    if (near) {
        a.ink(Path(f + n * .9f).l(j + n * .77f), 0x8a502b, .66f, .89f);
        a.ink(Path(f + hd * .64f).l(f + hd * 1.60f), 0xe1af6c, 3.15f);
        V b2 = perp(norm(j - k));
        a.ink(Path(k + b2 * 2.71f).l(j + b2 * 1.15f), 0xba8048, .69f, .25f);
    }
}
inline void rack(Layer &a, bool near) {
    Mat orig = a.m;
    if (!near)
        a.m = a.m.around({-45, -37}, -.24f, .84f).at({-4, -1});
    int color = near ? 0x9c6940 : 0x69442e;
    auto b = [&](const Path &q, float w0, float w1 = .23f) { a.ink(q, color, w0, w1); };
    b(Path(-45, -36).c(-42, -46, -28, -45, -21, -54).c(-15, -62, -16, -73, -19, -79), 3.36f, .32f);
    b(Path(-40, -44).c(-48, -53, -57, -47, -59, -59), 2.21f);
    b(Path(-51, -50).q(-49, -56, -52, -61), 1.33f);
    b(Path(-32, -47).c(-37, -56, -29, -60, -35, -69), 2.67f);
    b(Path(-34, -53).q(-41, -55, -40, -62), 1.65f);
    b(Path(-21, -54).c(-28, -58, -21, -69, -28, -74), 1.96f);
    b(Path(-17, -62).q(-8, -66, -9, -74), 1.68f);
    b(Path(-17, -72).q(-21, -74, -23, -79), 1.32f);
    if (near)
        a.ink(Path(-43, -39).c(-39, -46, -27, -45, -20, -56), 0xd8b777, .72f, .24f);
    a.m = orig;
}
inline void deer(Pic &p, Mat mat, float phase, int index, float time) {
    Layer a(mat, 198, 208, -9);
    float q = phase * TAU;
    leg(a, true, false, phase);
    leg(a, false, false, phase);
    // A short flag at the croup, with a soft white underside.
    a.m = mat.around({30, -9}, -.15f + .24f * sinf(q + .9f));
    a.fill(Path(28, -11).q(40, -10, 45, -18).q(48, -5, 33, -3),
           Stops(0x8e5227, 0xdda872, 0xf0d4a8));
    a.m = mat;
    Path body(-34, -8);
    body.c(-32, -16, -21, -18, -11, -15)
        .c(4, -11, 16, -17, 25, -15)
        .c(35, -13, 39, -5, 33, 5)
        .c(30, 11, 26, 12, 22, 11)
        .c(17, 10, 13, 9, 5, 12)
        .c(-6, 17, -26, 16, -31, 8)
        .q(-37, 1, -34, -8);
    a.fill(body, Stops(0xa8683c, 0x754026, 0x402022));
    a.fill(Path(-28, 7).c(-19, 14, 3, 14, 17, 7).c(10, 14, -14, 22, -28, 7),
           Stops(0x9a5735, 0xc99460, 0x976644));
    a.ink(Path(-15, -14).c(1, -10, 12, -15, 25, -14).q(31, -13, 33, -9), 0xc78b50, .83f, .29f);
    leg(a, false, true, phase);
    leg(a, true, true, phase);
    a.fill(Path(6, -11).c(16, -15, 29, -18, 34, -7).q(39, 4, 24, 10).c(15, 10, 12, 5, 11, 0),
           Stops(0xac6c3b, 0x824323, 0x522820));
    a.fill(Path(-32, -8).q(-18, -19, -11, -5).q(-10, 8, -25, 11).q(-34, 9, -32, -8),
           Stops(0x96532e, 0x673321, 0x4e2721));
    Mat neck = mat.around({-22, -3}, .075f * sinf(q - .74f) + .031f * sinf(time * 3.4f + index));
    a.m = neck;
    a.fill(Path(-48, -31)
               .c(-43, -22, -41, -17, -39, -7)
               .q(-39, -3, -31, 5)
               .q(-22, 6, -15, -9)
               .c(-26, -17, -35, -22, -38, -35)
               .l(-46, -36),
           Stops(0x996037, 0x733e28, 0x642f22));
    a.fill(Path(-49, -29)
               .c(-45, -21, -44, -17, -45, -11)
               .l(-42, -14)
               .q(-43, -9, -40, -4)
               .l(-40, -8)
               .q(-38, 0, -34, 1)
               .l(-34, -4)
               .l(-31, 0)
               .q(-28, -11, -42, -30),
           Stops(0xe2c39b, 0xc59361, 0x7f4c32));
    // Near collar and miniature bells.
    Path strap(-33, -25);
    strap.q(-31, -16, -43, -13);
    a.ink(strap, 0x260f16, 5.f);
    a.ink(strap, 0xae1622, 3.7f);
    a.ink(strap, 0xe2a349, .72f);
    a.ov(-41, -12, 2.4f, 2.4f, Stops(0xfcfbd0, 0xf3a53c, 0x8e4815));
    a.ov(-35, -18, 1.3f, 1.3f, 0xffcd76);
    V charm = neck({-41, -12});
    Mat head = neck.around({-43, -32},
                           -.092f + .107f * cosf(q + 1.f) + .038f * cosf(index + time * 1.95f));
    a.m = head;
    rack(a, false);
    a.fill(Path(-47, -36).q(-45, -43, -38, -48).q(-34, -39, -42, -35), 0x4c2721);
    a.fill(Path(-64, -27)
               .c(-59, -31, -58, -36, -52, -38)
               .q(-48, -41, -42, -39)
               .c(-36, -37, -38, -30, -42, -27)
               .q(-47, -23, -53, -24)
               .l(-63, -21)
               .q(-68, -22, -64, -27),
           Stops(0xc98243, 0x8b4e2b, 0x58251c));
    a.fill(Path(-63, -22).l(-47, -27).q(-46, -23, -55, -23).l(-62, -20), 0xe1bd80);
    rack(a, true);
    a.fill(Path(-42, -36).c(-39, -42, -30, -41, -27, -41).c(-30, -35, -37, -32, -42, -33),
           Stops(0xbf8c51, 0x9b552a, 0x442019));
    a.ink(Path(-40, -35).q(-36, -38, -30, -39), 0x372024, 1.8f, .1f);
    a.ov(-64, -24, 3.2f, 2.65f, index == 0 ? 0xee1321 : 0x1b1219, .1f);
    a.ov(-51, -33, 1.75f, 1.36f, 0x180c13, -.06f);
    a.ov(-51.45f, -33.42f, .63f, .62f, 0xffdfa1);
    Path bridle(-57, -34);
    bridle.q(-58, -28, -54, -23);
    a.ink(bridle, 0x39141a, 1.7f);
    a.ink(bridle, 0xe1b161, .6f);
    a.ink(Path(-55, -26).q(-47, -28, -40, -35), 0x220e15, 1.28f);
    a.ov(-55, -26, 1.34f, 1.34f, 0xffbf59);
    a.m = mat;
    a.ink(Path(-5, -14).q(-10, 1, -7, 15), 0x3a171e, 3.2f);
    a.ink(Path(-5, -14).q(-10, 1, -7, 15), 0xc68843, .98f);
    a.ink(Path(-33, -12).q(-20, -5, -7, -3), 0x2d171a, 2.78f);
    a.ink(Path(-33, -12).q(-20, -5, -7, -3), 0xc68843, 1.0f);
    a.ov(-7, -3, 2, 2, 0xf7bf54);
    a.unite(p);
    flare(p, charm, C(1, .62, .16), 1.f, .57f + .39f * sq(cosf(q)));
    flare(p, mat({-7, -3}), C(1, .8, .4), .83f, .73f);
    if (!index)
        flare(p, head({-64, -24}), C(1, .09, .03), 1.74f, 1.02f + .21f * cosf(q));
}
inline void gift(Layer &a, float x, float y, float wd, float ht, float rot, int tone0, int tone1) {
    Mat old = a.m;
    a.m = old.at({x, y}, rot);
    float d = wd * .5f;
    a.fill(Path(-d, -ht).l(d, -ht).l(d, 0).l(-d, 0), Stops(tone1, tone0, 0x390e19));
    a.fill(Path(-d - 1, -ht).l(d + 1, -ht).l(d + 1, -ht + 4).l(-d - 1, -ht + 4),
           Stops(0xf1b86a, tone1, tone0));
    a.ink(Path(-2, -ht).l(-2, 0), Stops(0xffedb0, 0xf9b340, 0x9d4712), 3.8f);
    a.ink(
        Path(-2, -ht).c(-12, -ht - 13, -14, -ht + 1, -2, -ht).c(4, -ht - 13, 13, -ht - 4, -2, -ht),
        0xffd477, 1.61f);
    a.m = old;
}
inline void rider(Layer &a, float t) {
    Mat orig = a.m;
    // Fur-lined riding coat, bent torso, turned profile and beard.
    a.m = orig.around({-19, -10}, .033f * sinf(t * 7.2f));
    Mat torso = a.m;
    a.fill(Path(-53, -14)
               .q(-50, -35, -34, -47)
               .q(-21, -59, -6, -52)
               .q(11, -47, 11, -16)
               .l(11, 3)
               .l(-59, 0),
           Stops(0xb22321, 0x860d19, 0x410812));
    a.ink(Path(-50, -20).q(-22, -10, 6, -18), 0x28121a, 7.2f);
    a.fill(Path(-39, -21).l(-28, -20).l(-29, -12).l(-40, -13), Stops(0xffecae, 0xc08732, 0x926029));
    a.fill(Path(-37, -19).l(-30, -18).l(-31, -14).l(-38, -15), 0x311519);
    a.m = torso.around({-32, -55}, .058f * sinf(6 * t + .7f));
    a.ov(-34, -61, 15.7f, 16.1f, Stops(0xab6440, 0xe29260, 0x794231));
    a.fill(Path(-43, -69)
               .q(-47, -75, -34, -76)
               .q(-15, -78, -15, -57)
               .q(-11, -49, -8, -54)
               .q(-7, -45, -25, -45)
               .q(-30, -49, -26, -62)
               .l(-31, -68),
           Stops(0xece5df, 0xdbd0be, 0xa8a0a3));
    a.ov(-48, -60, 4.5f, 3.3f, Stops(0xffd395, 0xdf8b60, 0x922a24));
    a.ov(-44, -64, 1.24f, 1.68f, 0x271411);
    a.ink(Path(-46, -65).q(-43, -67, -40, -66), 0xffecdc, 1.55f, .43f);
    a.ov(-42.5f, -62.1f, 3.33f, 2.85f, 0xedb26f);
    a.ov(-42.5f, -62.1f, 2.43f, 2.09f, 0x803e25);
    a.ov(-43.64f, -63.6f, 1.07f, 1.4f, 0x180d0b);
    a.ink(Path(-39, -63).l(-29, -65), 0xffdba1, .8f);
    float beard = 2.5f * sinf(t * 10);
    a.fill(Path(-52, -55)
               .q(-54, -49, -47, -47)
               .q(-47, -41, -43, -39)
               .l(-43, -43)
               .q(-40, -34, -31, -32)
               .l(-33, -36)
               .q(-28, -31, -21 + beard, -30)
               .q(-28, -36, -24, -38)
               .q(-21, -35, -18, -37)
               .q(-24, -39, -24, -50)
               .q(-25, -60, -30, -61)
               .q(-29, -48, -41, -54)
               .q(-46, -58, -52, -55),
           Stops(0xeecfba, 0xd0c6b1, 0x877d81));
    a.fill(Path(-47, -58)
               .q(-53, -58, -55, -53)
               .q(-49, -52, -46, -55)
               .q(-41, -50, -35, -54)
               .q(-40, -54, -42, -58),
           0xfff2db);
    a.ink(Path(-44, -50).q(-42, -44, -34, -39), 0xd3c2b2, .83f, .36f);
    a.m = torso.around({-30, -68}, .046f * sinf(6.5f * t));
    float flap = 3 * sinf(7 * t);
    a.fill(Path(-47, -70)
               .q(-39, -94, -18, -89)
               .c(-4, -86, 3, -74, 18, -78 + flap)
               .q(7, -66, -8, -73)
               .l(-15, -69)
               .q(-21, -60, -47, -70),
           Stops(0xdf3e29, 0xb00810, 0x480510));
    a.ink(Path(-40, -79).q(-26, -94, -9, -80), 0xff8053, 1.61, .2f);
    a.ink(Path(-48, -69).q(-33, -77, -16, -66), Stops(0xffffff, 0xfff1d7, 0xb3967e), 7.54f);
    for (int i = 0; i < 8; i++) {
        float u = i / 7.f;
        a.ov(-47 + 31 * u, -69 - 13 * u * (1 - u) + u * 3, 3.54f, 3.9f,
             Stops(0xffe7c8, 0xe2d0b3, 0xac8c75));
    }
    a.ov(17, -77 + flap, 5.9f, 5.6f, Stops(0xfffee1, 0xede6dd, 0xb5a59f));
    // The near mitten keeps contact with the reins.
    a.m = orig;
    float hand = 1.84f * sinf(t * 6.1f);
    a.ov(-66, -38 + hand, 7.1f, 5.58f, Stops(0x542521, 0x2c1c23, 0x140e18), .57f);
    a.ov(-62, -42 + hand, 2.04f, 4.24f, 0x482121, -.20f);
    a.fill(Path(-21, -49)
               .c(-32, -49, -33, -37, -39, -34)
               .l(-56, -40 + hand)
               .l(-62, -28 + hand)
               .c(-52, -24, -39, -15, -30, -21)
               .q(-15, -25, -12, -38)
               .q(-9, -47, -21, -49),
           Stops(0xd0301f, 0x900f19, 0x460510));
    a.ink(Path(-20, -48).q(-29, -47, -35, -32), 0xe8582c, 1.42f, .47f);
    a.ink(Path(-56, -40 + hand).q(-60, -35 + hand, -61, -28 + hand),
          Stops(0xfff7d9, 0xe9ddc5, 0xb28f7d), 6.02f);
    a.m = orig;
}
inline void vehicle(Pic &p, Mat m, float t) {
    Layer a(m, 280, 238, -20);
    Stops brass(0xfff3aa, 0xe8a03c, 0xa24e16), redLac(0xc2241b, 0x7c0816, 0x320719);
    // The two runners are staggered by the slight yaw of the coach.
    Path blade(-100, 19);
    blade.c(-95, 16, -98, 9, -105, 12)
        .c(-116, 17, -107, 39, -71, 40)
        .c(-24, 42, 43, 42, 79, 39)
        .q(97, 37, 103, 26);
    a.m = m.at({7, -6});
    a.ink(blade, 0x85461c, 3.1f);
    a.m = m;
    a.ink(Path(-79, 40).q(-45, 41, -39, 14), brass, 3.8f);
    a.ink(Path(-62, 18).c(-35, 15, -33, 37, -21, 39).c(-4, 42, -8, 25, -16, 28).q(-22, 30, -17, 34),
          brass, 3.05f, 1.31f);
    a.ink(Path(84, 39).q(47, 41, 37, 14), brass, 3.81f);
    a.ink(Path(66, 14).c(43, 11, 31, 36, 21, 39).c(4, 42, 7, 25, 16, 28).q(22, 30, 17, 34), brass,
          3.14f, 1.4f);
    a.ink(blade, 0x4a2119, 6.45f);
    a.ink(blade, brass, 4.7f);
    a.ink(blade, 0xffedb0, 1.1f);
    a.ov(-101, 16, 3.3f, 3.5f, brass);
    a.ink(Path(-84, -7).q(-94, 16, -73, 28).q(-58, 35, -46, 17), brass, 3.64f);
    a.ink(Path(76, 9).q(102, 21, 83, 39), brass, 3.78f);
    a.ink(Path(71, 36).c(92, 34, 96, 19, 89, 17).q(83, 15, 82, 22), brass, 2.8f, 1.11f);
    a.fill(Path(-88, -27).c(-44, -10, -22, -28, 8, -28).q(58, -31, 85, -43).l(75, 5).l(-70, 9),
           0x450b16);
    // A soft sack tied at the neck and filled with gifts.
    a.fill(Path(13, -11)
               .c(4, -33, 6, -50, 30, -60)
               .q(41, -68, 29, -82)
               .l(48, -75)
               .q(54, -82, 64, -78)
               .l(56, -63)
               .c(84, -61, 90, -39, 79, -18)
               .q(60, 1, 13, -11),
           Stops(0xf16a25, 0xa6260d, 0x530716));
    a.fill(Path(41, -63)
               .q(54, -80, 68, -86)
               .q(68, -73, 56, -65)
               .q(63, -65, 71, -69)
               .q(65, -59, 48, -59),
           Stops(0xde3523, 0xc7251e, 0x670718));
    a.ink(Path(37, -62).q(50, -60, 58, -65), brass, 5);
    a.ink(Path(44, -61).q(21, -40, 26, -22), 0xe88645, 2.2f, .15f);
    a.ink(Path(49, -61).q(57, -49, 45, -27), 0x87211e, 2.62f, .22f);
    a.ink(Path(47, -63).c(29, -67, 38, -50, 47, -63).c(67, -69, 62, -49, 47, -63), brass, 2.21f);
    a.ink(Path(50, -61).q(67, -50, 58, -32), brass, 1.62f);
    gift(a, 73, -13, 27, 40, .20f, 0x045648, 0x11ab75);
    gift(a, 18, -3, 31, 26, -.16f, 0x9b4322, 0xfca12a);
    rider(a, t);
    // Sweeping nose and high scroll back.
    Path hull(-93, -29);
    hull.c(-89, -40, -75, -39, -70, -29)
        .c(-62, -13, -50, -10, -21, -11)
        .c(13, -12, 58, -10, 75, -36)
        .c(80, -44, 94, -56, 106, -44)
        .q(112, -35, 103, -31)
        .q(96, -28, 91, -34)
        .c(83, -8, 91, 13, 60, 20)
        .c(31, 24, -19, 23, -52, 20)
        .c(-79, 18, -80, 6, -85, -13)
        .q(-87, -20, -93, -24);
    a.fill(hull, redLac);
    Path rim(-83, -27);
    rim.c(-89, -21, -96, -28, -91, -33)
        .c(-86, -39, -75, -36, -70, -29)
        .c(-62, -13, -50, -10, -21, -11)
        .c(13, -12, 58, -10, 75, -36)
        .c(82, -47, 95, -54, 104, -45)
        .c(111, -37, 101, -29, 96, -34)
        .q(92, -39, 99, -40);
    a.ink(rim, 0x631a12, 7.12f);
    a.ink(rim, brass, 4.73f);
    a.ink(rim, 0xffefac, 1.12f);
    a.ink(Path(-82, -17)
              .c(-71, 1, -81, 18, -48, 20)
              .c(-21, 22, 37, 23, 62, 19)
              .c(94, 14, 81, -18, 94, -39),
          brass, 3.22f);
    a.ink(Path(-77, -14).c(-66, 7, -74, 13, -48, 15).q(9, 19, 59, 14).c(80, 11, 81, -7, 85, -21),
          0xe9923b, 1.3f);
    a.ink(Path(-69, -14).q(-47, 1, -15, -4).q(40, -2, 64, -15), 0xeb492e, 1.38f);
    for (int i = 0; i < 2; i++) {
        float sign = i ? 1 : -1;
        a.ink(Path(6 * sign, 8)
                  .c(20 * sign, -7, 37 * sign, 15, 54 * sign, 0)
                  .c(70 * sign, -13, 71 * sign, 9, 57 * sign, 9)
                  .q(49 * sign, 9, 54 * sign, 4),
              brass, 1.93f, .8f);
        a.ink(Path(21 * sign, 6).q(29 * sign, 14, 42 * sign, 9), brass, 1.56f, .12f);
        a.ink(Path(39 * sign, 6).q(35 * sign, 0, 31 * sign, 2), brass, 1.74f, .43f);
    }
    a.ov(0, 6, 8.1f, 8.1f, brass);
    a.ov(0, 6, 6.9f, 6.9f, 0x751219);
    for (int j = 0; j < 8; j++) {
        V st = axis(j * 45, 1.11), end = axis(j * 45, j % 2 ? 3.8f : 6.4f);
        a.ink(Path(st + V(0, 6)).l(end + V(0, 6)), 0xffd66d, 2.4f, .58f);
    }
    a.ov(0, 6, 1.91f, 1.91f, 0xfffbca);
    // Brass lantern suspended beneath the forward horn.
    a.ink(Path(-89, -31).q(-96, -33, -97, -21), brass, 1.52f);
    a.m = m.around({-97, -24}, -.27f + .11f * sinf(t * 7));
    a.fill(Path(-97, -24).l(-103, -19).l(-101, -9).l(-97, -6).l(-93, -9).l(-91, -19), 0x74341a);
    a.fill(Path(-102, -19).l(-92, -19).l(-94, -10).l(-100, -10),
           Stops(0xffb131, 0xfff7b1, 0xff9816));
    a.ink(Path(-103, -19).l(-91, -19), brass, 1.87f);
    a.ink(Path(-102, -10).l(-92, -10), brass, 1.87f);
    V lamp = a.m({-97, -15});
    a.unite(p);
    flare(p, lamp, C(1, .53, .11), 3.41f, 1.4f);
    p.glint(lamp.x, lamp.y, 13, C(1, .76, .33) * (.6f * (1 - .72f * moon(lamp.x, lamp.y))), 0);
    flare(p, m({0, 6}), C(1, .72, .26), 1.83f, 1.1f);
    flare(p, m({99, -40}), C(1, .62, .24), 1.44f, .74f);
    flare(p, m({-101, 16}), C(1, .67, .18), 1.54f, .89f);
}
inline float altitude(float x) {
    return 311 + .121f * (x - 960) + 16 * sinf((x - 970) * .0051f) - 10 * cosf((x - 140) * .004f);
}
inline float banking(float x) {
    return .12f + .082f * cosf((x - 970) * .0051f) + .04f * sinf((x - 140) * .004f);
}
inline float drift(float t) {
    float d = t - 35.50f;
    return 960 - d * (420 + 7.25f * d * d + 1.3f * d);
}
inline float mag(float t) {
    return .414f + .102f * bell((t - 35.63f) / 1.98f);
}
inline Mat sledmat(float t) {
    float x = drift(t) + 310.f * mag(t);
    return {{x, altitude(x) + 5.8f + 2.83f * sinf(t * 5.5f)},
            banking(x) + .018f * sinf(t * 4.14f),
            1.02f * mag(t)};
}
inline void reins(Pic &p, V f, V to, float fall, float time, int n) {
    float D = to.x - f.x;
    V bow1 = f + V(.3f * D, (to.y - f.y) * .34f + fall);
    V bow2 = f + V(.69f * D, (to.y - f.y) * .68f + fall + .75f * sinf(time * 8.f + n * 1.23f));
    int x0 = max(0, int(ceilf(f.x))), x1 = min(p.w, int(ceilf(to.x)));
    for (int i = x0; i < x1; i++) {
        float u = (i - f.x) / max(D, .02f);
        float z = cubic(f, bow1, bow2, to, u).x;
        u = sat(u + (i - z) / max(D, .02f));
        V pt = cubic(f, bow1, bow2, to, u);
        int x = i;
        float b = moon(pt.x, pt.y);
        float sparkle = sq(.50f + .5f * cosf(pt.x * .085f + time * 11.9f + n * 1.73f));
        C co = mix(C(.85f, .465f, .119f) * (.78f + .31f * sparkle), C(.046, .025, .032), b);
        int y = int(floorf(pt.y));
        for (int j = y - 1; j < y + 3; j++)
            if (j >= 0 && j < p.h) {
                float mask = sat(1.27f - abs(j - pt.y));
                if (mask > 0)
                    p(x, j) = mix(p(x, j), co, .95f * mask);
            }
    }
}
inline void train(Pic &p, float t, Mat m) {
    Rand r{73092451};
    float stop = 1 - smooth(37.96f, 38.58f, t);
    const C amber(1, .57, .16), cream(1, .858, .52), rose(1, .39, .16);
    // Reconstruct the path of the runners at the instant each fleck broke away.
    V track[421];
    for (int j = 0; j <= 420; j++) {
        float u = j / 420.f;
        Mat m0 = sledmat(t - u * 1.20f);
        track[j] = m0({85, 36});
        track[j].y += u * u * 52.f;
    }
    for (int j = 0; j < 650; j++) {
        float u = j / 650.f;
        int k = int(419 * u);
        V v = track[k] + (track[k + 1] - track[k]) * fract(u * 419.f);
        float a = 1.15f * u * TAU + .44f * sinf(4.1f * t + u * TAU);
        v.y += sinf(a) * 21 * u;
        float fade = stop * (1 - smooth(.024f, .78f, u)) * (1 - .75f * moon(v.x, v.y));
        float z = sinf(u * 11.f + t * 3.5f);
        if (fade > 0) {
            p.bulb(v.x, v.y, .77f, cream * (fade * .17f));
            p.bulb(v.x, v.y + z * 27 * u, .74f, amber * (fade * .145f));
            p.bulb(v.x, v.y + cosf(a) * 41 * u, .64f, cream * (fade * .124f));
            p.bulb(v.x, v.y, 4.15f, amber * (fade * .018f));
        }
    }
    for (int i = 0; i < 1360; i++) {
        float tempo = r(.82f, 1.19f);
        float u = fract((t - 29.32f) / 1.2f * tempo + r(0, 1));
        float w = u / tempo;
        float q = min(419.99f, w * 420);
        int k = int(q);
        V v = track[k] + (track[k + 1] - track[k]) * fract(q);
        float z = r.n(), phase = r(0, TAU), wing = r(-1.f, 1.f);
        float distance = r() < .21f ? 1.96f : .85f;
        v.y += z * (1.5f + 29 * w) * distance + sin(u * 6 + phase) * wing * (4 + 35 * w);
        v.x += r.n() * (5 + 27 * w);
        float flicker = .17f + .83f * sq(sq(.5f + .5f * sinf(phase + r(7, 19) * t)));
        float v0 =
            smooth(0, .035f, u) * (1 - smooth(.12f, .93f, u)) * stop * (1 - .78f * moon(v.x, v.y));
        float power = flicker * v0 * r(.45f, 1.76f);
        float rad = r(.36f, 1.28f);
        C col = mix(amber, cream, r());
        if (i % 26 == 0 && power > .005f)
            p.glint(v.x, v.y, rad * 8.f, col * power * 1.73f, .1f);
        else if (power > .01f)
            p.bulb(v.x, v.y, rad, col * power);
    }
    for (int j = 0; j < 2; j++) {
        V v = m({73, 38 - j * 6.f});
        flare(p, v, amber, 2.58f, 1.34f);
    }
}
inline void paint(Pic &p, float t) {
    if (t < 32.65f || t > 38.64f)
        return;
    float d = t - 35.50f, center = drift(t), scale = mag(t);
    float individual[4] = {1.04f, .962f, 1.01f, .984f};
    float times[4] = {0, -.151f, -.241f, -.46f};
    float displacement[4] = {-330, -183, -36, 111};
    float vertical[4] = {-1, -5, 1, -3};
    float stride[4];
    Mat crew[4];
    for (int i = 0; i < 4; i++) {
        float rhythm = d * 1.418f + .032f * sinf(d * 2.7f);
        float u = stride[i] = rhythm + times[i] + .025f * sinf(i * 1.46f + 3 * d) + .084f;
        float phase = u * TAU;
        float x = center + displacement[i] * scale + 1.8f * sinf(phase);
        float y = altitude(x) + vertical[i] * scale -
                  scale * (6.22f * cosf(phase + .07f) + .83f * cosf(phase * 2));
        float lean = banking(x) - .092f * sinf(phase + .13f);
        crew[i] = {{x, y}, lean, scale * individual[i]};
    }
    Mat carriage = sledmat(t);
    train(p, t, carriage);
    for (int i = 0; i < 4; i++) {
        V a = crew[i]({-7, -3});
        V b = i == 3 ? carriage({-65, -38 + 1.84f * sinf(t * 6.1f)}) : crew[i + 1]({-34, -17});
        V z = i == 3 ? carriage({-86, -22}) : crew[i + 1]({-26, -4});
        reins(p, a, b, (i == 3 ? 7.5f : 4.31f) + 2.2f * sinf(t * 5.f - i), t, i);
        reins(p, a + V(0, 2.5f), z, (i == 3 ? 10.2f : 6.44f) + 2.4f * sinf(5.62f * t - i), t,
              i + 4);
    }
    for (int i = 0; i < 4; i++)
        if (crew[i].o.x > -104 && crew[i].o.x < 2022) {
            Rand r{7981373u + unsigned(i) * 93131u};
            for (int j = 0; j < 52; j++) {
                float life = r(.25f, .66f), u = fract(t / life + r());
                float x = crew[i].o.x - 11 + u * life * 380 + r(-25, 18),
                      y = altitude(x) + 38 + r.n() * (6 + 14 * u) + u * 34;
                float pow = (1 - smooth(.12f, 1, u)) * smooth(0, .22f, u) * (1 - .80f * moon(x, y));
                C hue = mix(C(1, .51, .131f), C(1, .90, .65), r());
                p.bulb(x, y, r(.38f, 1.13f), hue * (pow * r(.21f, 1.08f)));
            }
            deer(p, crew[i], stride[i], i, t);
        }
    if (carriage.o.x > -157 && carriage.o.x < W + 157)
        vehicle(p, carriage, t);
}
} // namespace nocturne_sled
inline void sleigh(Pic &p, float t) {
    nocturne_sled::paint(p, t);
}
