namespace pine {
const C silver(.61, .86, 1.21), warm(1.24, .654, .172), roseGold(1.16, .304, .235),
    aqua(.12, .88, 1.24);
struct Bough {
    float h, rad, phi, level, offset, roll, depth, tip;
};
struct Leaf {
    float x, y, z, u, along, w, c, phase, rate, f, ang, spread, salt;
    unsigned type;
};
struct Limb {
    Bough b;
    vector<Leaf> pts;
};
vector<Limb> crown;
size_t total = 0;
void build() {
    Rand r{60049};
    // Subwhorls of drooping limbs, all the way from the core to the curled tips.
    for (int k = 0; k < 18; k++) {
        float h = .013f + k * .0564f;
        int n = round(10 + 13 * (1 - h));
        float a0 = k * 2.4f;
        for (int j = 0; j < n; j++) {
            float phi = a0 + (j + r(-.26f, .26f)) * TAU / n, sz = radius(h) * r(.941f, 1.05f);
            float l = sz / R;
            Bough b{h,
                    sz,
                    phi,
                    lerp1(Base, Top + 34, h) + r.n() * 6,
                    r(-.14f, .14f) * sz,
                    r(0, TAU),
                    sz / R,
                    r(.6, 1.52)};
            crown.push_back({b, {}});
            auto &all = crown.back().pts;
            float dp = r(.35f, 1.f);
            auto put = [&](float u, float xt, float yt, float zt, float local, float value,
                           unsigned cls = 0) {
                float lift = (32 + 81 * powf(l, .77f)) * sq(1 - u);
                float curl = powf(u, 7.3f) * (8 + 13 * l) * b.tip;
                float sag = (8 + 13 * l) * sinf(4.7f * u + b.roll) * u;
                float y = b.level - lift - curl + sag + yt;
                float x = b.rad * u + xt;
                float z = b.offset * (u * u - .52f * u) + zt;
                float m = r();
                float w = r(.48f, 1.16f);
                float roll = r(0, TAU);
                unsigned kind = cls;
                if (kind == 0) {
                    if (m > .951f)
                        kind = 1;
                    if (m > .9945f)
                        kind = 2;
                    if (m > .99899f)
                        kind = 3;
                }
                if (kind == 1) {
                    w = r(.72f, 1.54f);
                    value = r(.27f, .79f);
                }
                if (kind == 2) {
                    w = r(1.23f, 2.11f);
                    value = r(.66f, 1.58f);
                }
                if (kind == 3) {
                    w = r(1.37f, 2.22f);
                    value = r(.72f, 1.89f);
                }
                if (kind >= 4) {
                    w = r(.76f, 1.37f);
                    value *= .31f;
                }
                all.push_back({x, y, z, u, local, w, value, roll, r(1.19, 4.1), r(), r(-1, 1), r(),
                               r(), kind});
                total++;
            };
            int count = 8 + int(sz * .11f);
            for (int m = 1; m <= count; m++) {
                float u0 = .115f + .876f * (m + r(-.45f, .13f)) / count;
                float s = (m % 2) ? 1.f : -1.f;
                float lg = (8 + sz * .164f) * (1.17f - u0 * .77f) * r(.72, 1.07f);
                float tilt = r(-.73f, .51f);
                int n1 = 3 + int(lg * .39f);
                // The axial filament is continuous, with clustered points emerging in sprays.
                for (int n = 0; n < n1; n++) {
                    float v = (n + .5f) / n1;
                    float nx = lg * v * .44f, ny = lg * v * (tilt - .62f + .44f * sinf(pi * v)),
                          nz = s * lg * v * .64f;
                    float tl = r(2.2f, 6 + lg * .20f) * (1 - v * .57f);
                    float theta = r(0, TAU);
                    int needles = n % 2 == 0 ? 2 : 1;
                    for (int sp = 0; sp < needles; sp++) {
                        float a = theta + sp * pi;
                        float x = nx + tl * .54f, y = ny + cosf(a) * tl * .65f - tl * .52f,
                              z = nz + sinf(a) * tl * .63f;
                        float k = r(.116f, .39f) * (.31f + .68f * u0) * (.68f + .37f * dp);
                        put(u0, x, y, z, v, k);
                        if (n % 2 == 0 && sp == 0)
                            put(u0, nx, ny, nz, v, k * .69f);
                    }
                }
                if (m % 3 == 0)
                    put(u0, 0, -2, 0, .03f, .72f, 1);
            }
            if (j % 2 == 0)
                put(1, 0, -1, 0, 1, .78, 2);
        }
    }
}
float reveal(float t) {
    return 2.13f + (t - 1.92f) * 1.13f;
}
float warming(float t) {
    return smooth(22.51f, 24.62f, t) * smooth(33.39f, 28.7f, t) + smooth(38.21f, 41.34f, t);
}
float fade(float t) {
    return 1 - .86f * band(20.24f, 22.25f, 22.53f, 22.91f, t);
}
void vignette(Pic &p, float t) {
    float v = .74f + .22f * smooth(2, 8, t) + .49f * band(27, 30, 37.5, 39, t);
    float k = .68f - .64f * band(.61f, 1.54f, 2.81f, 7.6f, t);
    for (int y = 118; y < 790; y++) {
        float r = 42 + radius(sat((Base - y) / (Base - Top)));
        for (int i = max(0, int(X - 1.43f * r)); i < X + 1.43f * r; i++) {
            float dx = abs((i - X) / r);
            float adj = .047f * noise((i - X) * .011f, y * .081f);
            float amt =
                smooth(1.078f + adj, .55f, dx) * k * smooth(135, 414, y) * smooth(790, 735, y);
            p(i, y) *= 1 - amt * v * (.52f + .40f * smooth(485, 655, y));
        }
    }
}
void mantle(Pic &p, float t) {
    float u0 = reveal(t), h0 = heightAt(u0);
    float flare = bell((t - .491f) / .236f);
    float fIntro = 1 - smooth(.51f, 1.78f, t);
    float solid = smooth(6.81f, 11.73f, t);
    float violet = band(12.3f, 16.5f, 21.8f, 22.7f, t);
    float fir = band(26.97f, 31.36f, 36.9f, 40.88f, t);
    float focus = band(20.38f, 22.16f, 22.52f, 23.26f, t);
    float warmfirst = band(22.55f, 24.24f, 27.93f, 32.05f, t);
    float wedding = smooth(37.31f, 41.3f, t);
    float finale = smooth(46.72f, 49.19f, t);
    float motion =
        .156f * t + .91f * smooth(15, 20, t) + .37f * smooth(37, 42, t) + .59f * smooth(43, 48, t);
    float flash = bell((t - 22.78f) / .34f);
    for (const auto &item : crown) {
        auto &b = item.b;
        float h = b.h;
        float wave = bell((t - 8.34f - (1 - h) * 2.47f) / .64f) +
                     .66f * bell((t - 15.43f - h * 1.43f) / .41f) +
                     .65f * bell((t - 40.62f - (1 - h) * 1.47f) / .46f);
        float grad = .6f + .4f * cosf(11 * h - 1.72f * t);
        float op = band(15.17f + h * 1.29f, 16.47f + h * 1.1f, 19.84f, 21.5f, t);
        float blow = bell((t - 22.56f - h * 1.28f) / .34f) +
                     .63f * bell((t - 48.06f - (1 - h) * .80f) / .32f);
        float y0 = Top + (1 - h) * (Base - Top);
        float t0 = when(b.h * .976f);
        float age = u0 - t0;
        float angle =
            b.phi + motion + .052f * cosf(3 * h + t * .7f) + .18f * op * cosf(h * 5.61f + t * .93f);
        float si = sinf(angle), cs = cosf(angle);
        float front = .5f + .5f * cs;
        float blueWave = smooth(9.f + .79f * h, 14.27f + h, t);
        C base = mix(C(.13f, .53f, 1.31f), C(.22f, .91f, 1.34f), grad);
        base = mix(base, C(.26f, .44f, 1.19f), blueWave * .41f);
        base = mix(base,
                   mix(C(.18, .58, 1.37), C(1.21, .145, .53),
                       .47f + .52f * sinf(7.7f * h - 2.31f * t + angle)),
                   violet);
        base = mix(base, C(1.23f, .45f, .103f), warmfirst);
        base = mix(base, mix(C(.032, .32, .23), C(.081, .81, .62), grad), fir);
        base = mix(base, mix(C(.94, .266, .048), C(1.32, .71, .21), grad), wedding);
        base = mix(base, C(.22, .56, 1.05), finale * (.08f + .20f * grad));
        float wind =
            1.f + .049f * wave + .065f * op + .109f * blow - .069f * focus + .035f * finale;
        float aa = front * (1.22f + front * .61f) * .52f + .091f;
        float clear =
            (1 - .81f * focus) * (1 - .17f * op - .12f * fir - .11f * wedding - .04f * finale);
        float fresh = 1 + .059f * sinf(2.19f * t + 6 * h);
        for (auto &v : item.pts) {
            float a = v.phase + t * v.rate;
            float m = .5f + .5f * cosf(a);
            float glisten = spike(m);
            float pulse = t0 + .02f + v.spread * .36f + .38f * v.u;
            float birth = smooth(pulse - .17f, pulse + .66f, u0);
            float sketch =
                1 - smooth(.45f + h * .21f + v.spread * .14f, 1.78f - .29f * h + .24f * v.salt, t);
            float strength = max(sketch, birth);
            float collapse =
                band(.48f + h * .18f, 1.68f - .12f * h + v.spread * .21f, 2.03f, 2.32f, t);
            bool silhouette = v.type == 1 && v.u > .69f && v.f > .41f;
            if (strength < .003f && !silhouette)
                continue;
            float dr = (1 - birth) * (1 - sketch);
            float ext =
                wind * (.934f + .088f * solid + .099f * sketch + .115f * (1 - solid) * birth);
            float off = v.ang * (1.9f + 7 * op);
            float xx = (v.x * si + v.z * cs) * ext, zz = (v.x * cs - v.z * si) * ext;
            float y = v.y + zz * .10f + 1.55f * m + off - (wave + blow) * (4 + 6 * v.along);
            float x = xx;
            if (t < 2.35f) {
                float s = collapse;
                if (!silhouette) {
                    x = x * (1 - s) + sinf(pi * s) * (113 * cosf(a + 11 * h) + 32 * v.ang);
                    y = lerp1(y, 756 + 6 * v.ang, s) - 108 * sinf(s * pi) * cosf(a);
                }
            } else if (dr > .001f && !silhouette) {
                x += dr * (si * (86 + 144 * v.salt) + 39 * cosf(a + dr * 4));
                y += dr * (v.ang * 98 - 31 + sinf(a) * 46);
            }
            if (silhouette && strength < .99f) {
                strength += .22f * (1 - strength);
                x = lerp1(v.x * si + v.z * cs, x, strength);
            }
            x += X;
            float soft = v.type == 0 ? .79f : .95f;
            float edge = .31f + .96f * v.u * v.u;
            float vertical = .74f + .96f * h;
            float glow = aa * strength * v.c * clear * fresh * edge * vertical;
            glow *= .53f + .46f * m + .51f * glisten + .78f * wave + .89f * blow + .79f * flare;
            float size = v.w * (.92f + .12f * front + .04f * finale);
            C c = mix(base, silver, .19f * v.f);
            if (v.type == 0) {
                c = mix(c, white, .19f * sq(v.f));
                glow *= .83f + .23f * solid;
            } else if (v.type == 1) {
                c = mix(c, mix(silver, ivory, warmfirst + wedding), .30f + .48f * v.f);
            } else {
                c = mix(white, C(1.32, .54, .135), v.f);
                if (fir + .61f * wedding > .001f) {
                    C berry = v.f < .24f   ? C(1.36, .045, .08)
                              : v.f < .41f ? C(.035, 1.04, .63)
                                           : ivory;
                    c = mix(c, berry, fir + (.48f + .24f * finale) * wedding);
                }
                glow *= .86f;
            }
            C lit = c * glow;
            p.bulb(x, y, size, lit);
            if (v.type > 1) {
                p.bulb(x, y, size * 3.53f, lit * (.097f + .081f * glisten));
                if (v.type == 3 || glisten > .55f)
                    p.glint(x, y, 7 + 14 * glisten, lit * (.26f + .56f * glisten),
                            .23f + .02f * cosf(a));
            }
        }
    }
}
} // namespace pine
