#pragma once
namespace winter_rail {
constexpr int startY = 484, endY = 686;
struct Ink {
    C c;
    float a = 0;
    void paint(C v, float w = 1) {
        c = mix(c, v, w);
        a = lerp1(a, 1, w);
    }
    void over(C &dst, float opacity = 1) const { dst = dst * (1 - a * opacity) + c * opacity; }
};
struct Scenery {
    Ink back, fore;
    C amber, toplight;
};
static vector<Scenery> place;
static const C honey(1.07f, .605f, .18f), cream(1.19f, .91f, .495f), shade(.008f, .019f, .046f),
    shadow(.003f, .008f, .026f);
inline float track(float x) {
    return 635 + 9 * sq((x - 966) * .00160f) + .005f * (x - 960);
}
inline float ridgeDist(int x) {
    return abs(x - 960.f);
}
inline float shoulder(float u) {
    return 207 + 2.03f * (u - 589.f);
}
inline float awake(float d, float t) {
    return .014f + .986f * smooth(28.73f, 29.09f, t - d * .0041f);
}
inline Scenery &at(int x, int y) {
    return place[x + (y - startY) * W];
}
inline void pine(int x, int y, int height, Rand &g, float fog, float blueRim) {
    float lean = g(-.055f, .055f);
    C d = mix(C(.001f, .006f, .017f), C(.04f, .092f, .17f), fog);
    for (int j = 0; j < height; j++) {
        float t = j / float(height);
        float w = height * (.008f + .198f * t) * g(.55f, 1.f) * (.85f + .15f * sinf(j * .69f));
        int cx = x + j * lean;
        for (int i = -w; i <= w; i++) {
            int xx = cx + i,
                yy = y - height + j + int(abs(i) * (.33f + .41f * (1 - t)) + g(-.7f, .7f));
            if (xx < 0 || xx >= W || yy < startY || yy >= endY)
                continue;
            float grit = g();
            C c = d * (1 - .33f * t + .17f * grit);
            if (grit > .69f)
                c += skyblue * (.039f * grit * blueRim);
            auto &a = at(xx, yy);
            a.fore.paint(c);
            a.toplight = honey * ((1 - t) * max(0.f, grit - .94f));
        }
    }
}
inline float hash2(int x, int y) {
    uint32_t a = (x * 193763u) ^ (y * 3680761u);
    a = (a ^ (a >> 16)) * 0x45d9f3b;
    a = (a ^ (a >> 16)) * 0x45d9f3b;
    return ((a ^ (a >> 16)) >> 8) * (1.f / 16777216);
}
struct TwigLamp {
    float x, y, phase;
    C c;
};
static vector<TwigLamp> winlights;
inline void treeFront(float x, float bottom, float height, Rand &g, float rim, bool fairy) {
    float radius = .244f * height;
    const C snow(.31f, .57f, .81f);
    for (int i = 0; i < int(height); i++) {
        int y = bottom - i;
        float thick = (1 - i / height) * .027f * height;
        for (int k = -thick; k <= thick; k++)
            if (y < 686)
                at(x + k, y).fore.paint(C(.011f, .021f, .05f));
    }
    for (int arm = 0; arm < 18; arm++) {
        float v = (arm + .45f) / 18;
        float y = bottom - height + height * .875f * v;
        float breadth = radius * (.07f + .90f * v) * g(.81, 1.11);
        for (int side : {-1, 1}) {
            for (int branch = 0; branch < 4; branch++) {
                float w = breadth * g(.63f, 1.11f) * cosf(.325f * branch);
                float h = 5 + height * (.045f + .10f * v) * g(.52f, 1.13f);
                float flake = side * (x - 960) < 0 ? .84f : .56f;
                for (int j = 0; j < w * 2.3f; j++) {
                    float u = j / (w * 2.3f), tx = x + u * side * w;
                    float ty =
                        y + h * (u * (1.39f - .55f * u)) - .08f * height / 100 + 1.56f * branch;
                    float fuzz = g(.45f, 1.15f);
                    float coat = .56f + g(.12f, .9f) * (.4f + .5f * cosf(u * 13 + arm * 1.58f));
                    for (int k = -3; k < 4; k++) {
                        int xp = roundf(tx + k * .3f * side);
                        int yp = roundf(ty + fuzz * k + g(-.82f, .8f));
                        if (yp < startY || yp >= endY)
                            continue;
                        float sparkle = g(.25f, 1.24f);
                        float alpha = sat((-.73f - k) * .68f);
                        C c = mix(C(.005f, .023f, .068f) * sparkle,
                                  snow * (sparkle * rim * coat * flake * (.31f + u * .46f)), alpha);
                        auto &a = at(xp, yp);
                        a.fore.paint(c, .92f);
                        a.toplight =
                            honey * ((.37f + .53f * u) * (.07f + .32f * alpha) * sparkle * .46f);
                    }
                }
            }
        }
    }
    if (fairy) {
        for (int j = 0; j < 45; j++) {
            float u = .06f + j * .0187f;
            float a = TAU * u * 5.2f;
            if (cosf(a) < -.17f)
                continue;
            float tx = x + radius * u * .88f * sinf(a);
            float ty = bottom - height + u * height + 1.9f * cosf(a) + g(-1.5, 1.5f);
            C c = j % 5 == 0 ? C(1, .145f, .019f) : cream;
            winlights.push_back({tx, ty, g(0, TAU), c});
        }
    }
}

inline void viaduct() {
    winlights.clear();

    place.assign((endY - startY) * W, {});
    Rand rand{713799};
    for (int x = 208; x < W - 208; x++) {
        float u = ridgeDist(x), r = track(x), d = fract((x - 960.f + 49) / 98.f) * 98 - 49,
              jitter = noise(x * .062f, 71);
        for (int y = int(r) - 17; y < endY; y++) {
            float q = y - r, g = rand(), n = noise(x * .1f, y * .3f);
            auto &o = at(x, y);
            // Quiet blue stone in the shadow of the valley.
            float ox = (d / 40.f), oy = (y - 685) / 37.f, arc = (hypotf(ox, oy) - 1) * 38;
            float shadowArc = (hypotf((d + 5.5f) / 40.f, (y - 689) / 37.f) - 1) * 38;
            float capY = 1.f + .46f * jitter + .32f * n;
            if (u < 344 && q > capY) {
                float ash = hash2(int((x + int(y / 4) % 2 * 4) / 9), y / 4);
                float k = (.055f + .025f * ash + .01f * n + .019f * g);
                if (int(x + (y / 4) % 2 * 4) % 9 == 0 || y % 4 == 0)
                    k *= .83f;
                float angle = atan2f(ox, -oy);
                C c = C(.33f, .55f, .94f) * k;
                C reflected = honey * (.022f * expf(-abs(d + 13) * .025f));
                if (arc < 5.6f) {
                    float a = fract(angle * 6.71f + .5f);
                    float stone = .084f + .024f * g + .019f * cosf(angle * 37.5f);
                    if (a < .15f)
                        stone *= .55f;
                    if (arc > 4.4f)
                        stone *= 1.52f;
                    c = skyblue * (stone * .77f);
                    reflected = honey * (.038f + .021f * g);
                }
                if (arc < 0) {
                    c = C(.016f, .027f, .061f);
                    reflected = honey * .011f;
                }
                if (q < 8) {
                    c = shade * (1.7f + .53f * n);
                    reflected = honey * .028f;
                }
                if (q < 5.3f)
                    c = skyblue * (.14f + .023f * g);
                if (q < 3.4f)
                    c = skyblue * (.23f + .049f * n);
                if (abs(d) > 44 && q > 7) {
                    float a = abs(d) - 44;
                    c = C(.045f, .088f, .14f) *
                        (.42f + .36f * g + .29f * noise(x * .26f, y * .27f));
                    reflected = honey * (a < 1.6f ? .041f : .017f);
                    if (q < 12)
                        c = skyblue * (.13f + .018f * n);
                    if (q < 9)
                        c = skyblue * .26f;
                    if (y > 680)
                        c = skyblue * (.06f + .06f * n);
                }
                float visible = smooth(-1.3f, -.15f, max(arc, shadowArc));
                o.back.paint(c, visible);
                o.amber = reflected * visible;
            }
            // Snow covered embankments.
            float rim = 348 + 12 * noise(.032f * y, 7) - .71f * max(0.f, q - 8);
            if (u > rim - 15 && q > capY) {
                float hillside = fbm(x * .032f, y * .086f, 5);
                float a = smooth(rim - 15, rim + 2, u);
                C snow = C(.048f, .096f, .167f) * (.79f + .28f * hillside);
                snow += skyblue * (.047f * bell((q - 9 + 4 * hillside) / 5.4f));
                if (q < 4)
                    snow += skyblue * .086f;
                o.back.paint(snow, a);
                o.amber = mix(o.amber, honey * (.038f + .027f * hillside), a);
            }
            if (q > -.61f && q < capY + .6f) {
                o.back.paint(q < 0 ? C(.11, .16, .23) : C(.019, .031, .055));
                o.amber = honey * (.054f * g);
            }
            if (q < 1.8f && q > -.55f) {
                o.fore.paint(shade);
                o.toplight = honey * .053f;
            }
            if (q >= 1.8f && q < 3.75f + n * .45f) {
                o.fore.paint(C(.082, .145, .23) * (.87f + .17f * g));
                o.toplight = honey * .077f;
            }
            // Rail posts cast faint shadows against the snow.
            if (u < 390 && q > -.6f - 3.5f && q < 1 && (int(x) % 10 == 0 || q < -3.25f)) {
                o.fore.paint(C(.015, .032, .052), .74f);
                o.toplight = honey * .029f;
            }
        }
    }
    // Drifts break up the ends of the bridge long before the rails meet the woods.
    Rand p{477133};
    for (int side : {-1, 1}) {
        for (int nu = 315; nu < 743; nu++) {
            int x = 960 + side * nu;
            float valley = smooth(310, 431, nu), cut = smooth(574, 645, nu);
            float edge = 686 - valley * (25 + 7 * noise(.033f * x, 42) +
                                         19 * noise(.0121f * x, 55) + 3 * noise(.11f * x, 28));
            float outer = smooth(559, 664, nu) * smooth(780, 690, nu);
            float hill = 641 + 13 * noise(.025f * x, 32);
            edge = lerp1(edge, hill, cut);
            float slope = smooth(565, 648, nu);
            float veg = min(686.f, edge + 12 - 8 * noise(x * .081f, 95));
            if ((p() < .48f && nu > 351) || nu > 562) {
                float tall = valley * (9 + p(0, 18) + 86 * slope * p(.65f, .95f));
                if (nu > 633)
                    tall *= smooth(709, 632, nu);
                if (nu > 615 && nu < 642)
                    tall = max(tall, 86.f);
                pine(x, veg, int(tall), p, p(.08f, .39f), p(.63f, 1.35f));
            }
            for (int y = edge; y < 686; y++) {
                auto &a = at(x, y);
                float t = sat((y - edge) / (686 - edge));
                float shade = .186f * (1 - .73f * t) + .043f * fbm(.04f * x, y * .15f, 4);
                C c = skyblue * shade;
                c += skyblue * (.104f * expf(-t * 12));
                float fade = smooth(719, 644, nu);
                a.fore.paint(c, fade);
                a.toplight = honey * (fade * (.053f - .043f * t));
            }
        }
        for (int k = 0; k < 75; k++) {
            float nu = p(377, 723), x = 960 + side * nu;
            float h = p(8, 30);
            if (nu > 531)
                h += 82 * smooth(526, 637, nu) * smooth(737, 622, nu);
            pine(x, p(677, 693), h * p(.63f, 1.11f), p, p(.01f, .26f), p(.58f, 1.23f));
        }
    }

    for (int side : {-1, 1}) {
        for (int j = 0; j < 5; j++) {
            float offset = (j - 2) * 29.f;
            float x = 960 + side * (635 + offset + p(-3, 6));
            float h = 149 - abs(offset) * 1.38f + p(-5, 12);
            treeFront(x, 683, h, p, p(.63f, .98f), j == 2);
        }
        treeFront(960 + side * 680, 690, p(88, 116), p, 1.16f, false);
        treeFront(960 + side * 589, 686, p(76, 101), p, .89f, true);
        treeFront(960 + side * 636, 698, p(83, 95), p, .78f, false);
        for (int n = 0; n < 23; n++) {
            float x = p(367, 587);
            float height = (x - 367) * .11f + 7;
            treeFront(960 + side * x, 689, height * p(.56f, 1.18f), p, .87f, false);
        }
    }
}
struct Paint {
    static constexpr int SS = 3, ww = 826, hh = 86;
    vector<Ink> m;
    Paint() : m(ww * hh * SS * SS) {}
    inline Ink &cell(int i, int j) { return m[i + j * ww * SS]; }
    inline void rect(float x, float y, float w, float h, C c, float a = 1) {
        int i0 = max(0, int(roundf(x * SS))), i1 = min(ww * SS, int(roundf((x + w) * SS)));
        for (int j = max(0, int(roundf(y * SS))); j < min(hh * SS, int(roundf((y + h) * SS))); j++)
            for (int i = i0; i < i1; i++)
                cell(i, j).paint(c, a);
    }
    inline void line(float x0, float y0, float x1, float y1, float d, C c, float a = 1) {
        float x = x1 - x0, y = y1 - y0, L = x * x + y * y + .0001f;
        int i0 = max(0, int((min(x0, x1) - d) * SS)),
            i1 = min(ww * SS, int((max(x0, x1) + d) * SS) + 1);
        for (int j = max(0, int((min(y0, y1) - d) * SS));
             j < min(hh * SS, int((max(y0, y1) + d) * SS) + 1); j++)
            for (int i = i0; i < i1; i++) {
                float px = (i + .5f) / SS - x0, py = (j + .5f) / SS - y0,
                      r = sat((px * x + py * y) / L);
                if (sq(px - r * x) + sq(py - r * y) < sq(d * .5f))
                    cell(i, j).paint(c, a);
            }
    }
    inline void disc(float x, float y, float w, float h, C c, float a = 1) {
        int i0 = max(0, int((x - w) * SS)), i1 = min(ww * SS, int((x + w) * SS) + 1);
        for (int j = max(0, int((y - h) * SS)); j < min(hh * SS, int((y + h) * SS) + 1); j++)
            for (int i = i0; i < i1; i++)
                if (sq(((i + .5f) / SS - x) / w) + sq(((j + .5f) / SS - y) / h) <= 1.f)
                    cell(i, j).paint(c, a);
    }
    inline void polygon(std::initializer_list<array<float, 2>> z, C c) {
        auto v = z.begin();
        int n = z.size();
        float top = hh, btm = 0;
        for (auto a : z) {
            top = min(top, a[1]);
            btm = max(btm, a[1]);
        }
        for (int j = max(0, int(top * SS)); j < min(hh * SS, int(btm * SS) + 1); j++) {
            float y = (j + .5f) / SS, lo = ww, hi = 0;
            for (int i = 0; i < n; i++) {
                auto a = v[i], b = v[(i + 1) % n];
                if ((a[1] > y) == (b[1] > y))
                    continue;
                float t = (y - a[1]) / (b[1] - a[1]);
                float x = a[0] + t * (b[0] - a[0]);
                lo = min(lo, x);
                hi = max(hi, x);
            }
            if (hi > lo)
                rect(lo, j / float(SS), hi - lo, .334f, c);
        }
    }
    inline void cylinder(float x, float y, float w, float h, C color) {
        for (int i = 0; i < ceilf(h * SS); i++) {
            float u = (i + .5f) / (SS * h);
            C c = color * (.33f + .68f * sin(pi * powf(u, .61f))) +
                  C(.32, .51, .83) * (.32f * bell((u - .14f) / .098f)) +
                  honey * (.198f * bell((u - .83f) / .089f));
            rect(x, y + i / (float)SS, w, 1.f / SS, c);
        }
    }
};
static const C brass(.66, .35, .102), polish(.973, .69, .298), scarlet(.48, .040, .051),
    metal(.16, .24, .32), red(.23, .018, .032);
static Paint *wagon = nullptr;
inline void wheel(Paint &p, float x, float r, float theta, bool big) {
    float y = 82 - r;
    p.disc(x, y, r, r, C(.02, .027, .046));
    p.disc(x, y, r - .6f, r - .6f, big ? brass : metal * .78f);
    p.disc(x, y, r - 1.27f, r - 1.27f, big ? red : shadow);
    p.disc(x, y, r - 2.56f, r - 2.56f, shadow);
    int n = big ? 13 : 8;
    for (int j = 0; j < n; j++) {
        float a = theta + j * TAU / n;
        float u = cosf(a), v = sinf(a);
        p.line(x, y, x + (r - 2.f) * u, y + (r - 2.f) * v, big ? 1.11f : .83f,
               big ? scarlet : metal * .58f);
    }
    p.disc(x, y, r * .271f, r * .271f, big ? brass : metal);
    p.disc(x, y, r * .15f, r * .15f, big ? polish : shade);
}
inline void coach(Paint &p, float x, int n) {
    C base = n == 1 ? C(.012, .201, .152) : scarlet * .81f;
    C trim = n == 1 ? C(.006, .066, .069) : red;
    p.rect(x - 7, 60, 176, 3.6f, shade);
    p.rect(x - 5, 63, 170, 2, metal * .63f);
    p.rect(x - 2, 64, 164, 4, shadow);
    p.rect(x, 65, 160, .87, brass);
    p.rect(x + 44, 67, 73, 8, shade);
    p.rect(x + 45, 69, 71, 1, metal * .68f);
    for (float w : {12.f, 28.f, 130.f, 147.f})
        wheel(p, x + w, 7.7f, 0, false);
    for (float w : {3.f, 123.f}) {
        p.rect(x + w, 68, 33, 5, shade);
        p.rect(x + w, 69, 33, .7f, metal);
        p.rect(x + w + 1, 71, 31, 1, metal * .54f);
    }
    p.rect(x - 4, 29, 167, 34, shadow);
    p.rect(x, 31, 160, 31, base);
    p.rect(x + 1, 32, 158, 3, trim);
    p.rect(x, 33, 160, .65f, polish);
    p.rect(x, 52, 160, .77, polish * .89f);
    p.rect(x, 60, 160, .74f, brass);
    p.rect(x + 3, 54, 154, 5, trim);
    Rand g{uint32_t(4983 + n)};
    for (int j = 0; j <= 10; j++) {
        float xi = x + 3 + 14.18f * j;
        C light = mix(C(1.11, .384, .086), C(1.30, .91, .43), g(.24f, .83f));
        p.rect(xi - .65f, 34.5f, 13.5f, 17, brass);
        p.rect(xi, 35, 12.13f, 16, trim);
        p.rect(xi + .81f, 36.3f, 10.45f, 13.2f, light);
        p.rect(xi + .81f, 36.3f, 10.45f, 2.1f, polish * .58f);
        p.rect(xi + .81f, 38.4f, 10.45f, 2.7f, light * 1.12f);
        p.polygon({{xi + .8f, 36.4f},
                   {xi + 4.f, 36.4f},
                   {xi + 2.03f, 44.f},
                   {xi + 2.3f, 49.5f},
                   {xi + .8f, 49.5f}},
                  C(.58, .172, .041));
        if (g() > .41f) {
            float sx = xi + g(4.f, 9.f);
            p.disc(sx, 46, 1.51f, 1.77f, trim);
            p.disc(sx, 49, 2.68f, 1.86f, trim);
        }
        p.rect(xi + 5.57f, 36.1f, .7f, 14, trim);
        p.rect(xi + .5f, 39.72f, 11.2f, .7f, trim);
        p.rect(xi, 53, 12.8f, .45f, brass);
        p.rect(xi + .94f, 54, 10.3f, 3.77f, base * 1.13f);
        p.rect(xi + 1.9f, 54.38f, 8.45f, 2.54f, base * .74f);
    }
    for (float a : {0.f, 160.f}) {
        p.rect(x + a, 33, .8f, 28, polish);
        p.rect(x + a + 1.8f, 33, .75f, 28, brass);
    }
    p.cylinder(x - 2, 23, 164, 9, metal * .92f);
    p.rect(x - 3, 30.7f, 166, .87f, shadow);
    p.rect(x, 23, 159, 1.6f, C(.31, .43, .60));
    p.rect(x + 14, 21, 132, 3, shade);
    p.rect(x + 14, 20, 132, 1.33f, C(.38, .51, .63));
    for (int j = 0; j < 32; j++) {
        float x0 = x + 5 * j + 1.55f;
        p.disc(x0, 31.84f, 1, .73f, j % 5 == 1 ? C(.79, .04, .04) : cream * 1.12f);
    }
    p.disc(x + 80, 56.55f, 4.2f, 2.74f, polish);
    p.disc(x + 80, 56.55f, 3.4f, 2.1f, trim);
    p.line(x + 78, 56.55f, x + 82, 56.55f, .7f, polish);
}
inline void engine(Paint &p) {
    Rand rng{1121};
    p.rect(505, 60, 297, 6, shadow);
    p.rect(517, 42, 85, 19, red);
    p.rect(517, 34, 80, 24, C(.056, .072, .107));
    p.polygon({{519, 38}, {526, 32}, {575, 29}, {593, 34}, {593, 40}}, shade);
    for (int i = 0; i < 157; i++) {
        float x = rng(520, 594), y = rng(28, 37) - 4 * sinf((x - 520) * pi / 74);
        p.disc(x, y, 2.f, 1.7f, metal * rng(.1f, .73f));
    }
    p.rect(516, 35, 84, 25, red);
    p.rect(518, 36, 80, 2, brass);
    p.rect(518, 39, 80, 18, scarlet * .83);
    p.rect(519, 57, 79, .83, brass);
    for (int i = 532; i < 590; i += 13) {
        p.rect(i, 38, 1, 19, red);
        p.rect(i + 1, 38, .45, 19, brass);
    }
    p.disc(557, 47, 15, 7, brass);
    p.disc(557, 47, 14, 6, red);
    for (float k : {-1.f, 1.f}) {
        p.line(557 + k * 6, 46, 557 + k * 11, 45, .68f, polish);
        p.line(557 + k * 6, 48, 557 + k * 10, 47, .67f, polish);
    }
    for (int i = 0; i < 4; i++) {
        float a = i * pi / 4;
        p.line(557 - 3.5f * sinf(a), 47 - 3.5f * cosf(a), 557 + 3.5f * sinf(a), 47 + 3.5f * cosf(a),
               .76, cream);
    }
    for (float x : {526.f, 542.f, 574.f, 590.f, 618.f, 634.f})
        wheel(p, x, 7.8f, 0, false);
    for (int x : {520, 568, 614}) {
        p.rect(x, 68, 28, 5, shade);
        p.rect(x, 68.4f, 28, .9f, metal);
    }
    // Short red cab, double glazings with amber lamplight.
    p.rect(609, 20, 54, 42, shade);
    p.rect(610, 23, 52, 38, scarlet);
    p.rect(613, 24, 46, 26, red);
    for (int x = 616; x < 652; x += 22) {
        p.rect(x, 25, 19, 22, polish);
        p.rect(x + 1, 26, 17, 20, shade);
        p.rect(x + 2, 27, 15, 18, cream * 1.08f);
        p.rect(x + 2, 27, 15, 2, brass);
        p.rect(x + 2, 39, 15, 6, honey);
        p.rect(x + 8.5f, 27, .91f, 18, red);
        p.rect(x + 2, 31, 15, 1, red);
    }
    p.disc(643, 36, 2.55, 2.8, shade);
    p.disc(643, 43, 4.2f, 4.2, shade);
    p.rect(640, 33, 7, 1.1, shade);
    p.rect(610, 48, 52, 1, polish);
    p.rect(610, 59, 52, .77, brass);
    p.cylinder(604, 16, 62, 6, red);
    p.rect(604, 19, 62, 1.2, brass);
    p.rect(606, 15.8f, 58, 1.18f, skyblue * .59f);
    p.rect(611, 15, 48, 1, metal);
    for (float x :
         {607.f, 612.f, 617.f, 622.f, 627.f, 632.f, 637.f, 642.f, 647.f, 652.f, 657.f, 662.f})
        p.disc(x, 21, 1, .83, cream);
    p.cylinder(663, 55, 135, 5, scarlet);
    p.rect(610, 61, 193, 1.21f, polish);
    // Boiler, copper steam dome, black smokebox and tall flared stack.
    p.polygon({{662, 34}, {669, 29}, {776, 29}, {790, 35}, {790, 48}, {784, 55}, {662, 55}},
              shadow);
    p.cylinder(661, 29, 97, 27, C(.42f, .03f, .04f));
    for (int x = 667; x < 759; x += 19) {
        p.cylinder(x, 29, 3, 27, brass);
        p.rect(x + 1, 32, .69f, 19, polish);
        p.rect(x + 3, 32, 1.12f, 19, shade);
    }
    p.cylinder(753, 28, 30, 28, C(.051, .066, .098));
    p.disc(782, 42, 4, 13.4, metal * .64);
    p.cylinder(752, 28, 2.53, 28, brass);
    p.cylinder(776, 28, 1.4f, 28, brass);
    for (int x : {691, 728}) {
        p.disc(x, 20, 7.6f, 6, brass);
        p.rect(x - 7, 20, 14, 9, brass);
        p.rect(x - 5, 18, 1.86, 10, polish);
        p.rect(x + 2, 18, 3.28, 11, honey * .37);
        p.rect(x - 9, 27, 18, 2, shade);
        p.rect(x - 8, 26, 16, 1, polish);
    }
    p.rect(674, 19, 2, 11, polish);
    p.rect(673, 18, 5, 2, brass);
    p.rect(710, 21, 1.4, 9, brass);
    p.disc(710, 23, 2.75, 3.5, polish);
    p.rect(706, 25, 8, 1.3f, polish);
    p.rect(758, 13, 13, 16, shadow);
    p.rect(760, 13, 1.65, 15, metal * .57);
    p.polygon({{753, 4}, {775, 4}, {774, 10}, {769, 18}, {759, 18}, {754, 10}}, shade);
    p.rect(752, 4, 24, 2.66f, shadow);
    p.rect(754, 7, 20, 1, brass);
    p.rect(758, 18, 13, 1.65f, brass);
    p.rect(757, 26, 15, 2, polish);
    p.line(661, 46.4, 778, 46.4, 1.83f, shade);
    p.line(661, 45.8, 778, 45.8, .77f, polish);
    for (int x = 669; x < 776; x += 8)
        p.disc(x, 53.8, 1.15f, 1.06f, cream);
    for (int x = 524; x < 596; x += 6)
        p.disc(x, 35, 1, .86f, cream);
    p.rect(780, 34, 12, 9, shade);
    p.disc(790, 38.15, 2.4, 4.15, cream * 1.81f);
    p.disc(791, 38, 1.6f, 3.44f, white * 2.8f);
    p.rect(786, 53, 13, 6, red);
    p.rect(799, 55, 5, 3, metal);
    p.polygon({{790, 61}, {800, 62}, {818, 79}, {783, 79}}, red);
    for (int x = 787; x <= 800; x += 4)
        p.line(x, 62, x + (x - 787) * 1.17f, 78, 1.58, scarlet);
    p.rect(784, 78, 34, 1.4, polish);
    for (float x : {765.f, 781.f})
        wheel(p, x, 7.72, 0, false);
}
inline void drivers(Paint &p, float offset) {
    float angle = offset / 13.85f;
    float ax = cosf(angle) * 6.45f, ay = sinf(angle) * 6.45f;
    for (float x : {666.f, 696.f, 726.f})
        wheel(p, x, 13.85f, angle, true);
    p.rect(748, 62, 18, 9, shade);
    p.cylinder(749, 61, 16, 10, brass * .72f);
    p.rect(747, 62, 2, 9, metal);
    p.rect(761, 62, 2, 9, shade);
    float y = 68.15f + ay;
    p.line(666 + ax, y, 726 + ax, y, 3.71f, shade);
    p.line(666 + ax, y - .5f, 726 + ax, y - .5f, 1.93f, polish * .88f);
    p.line(696 + ax, y, 749, 65, 2.8f, metal);
    p.line(696 + ax, y - .6f, 749, 64.4f, 1, cream);
    for (float x : {666.f, 696.f, 726.f}) {
        p.disc(x + ax, y, 2.13, 2.13, brass);
        p.disc(x + ax, y, .9, .9, polish);
    }
}
inline float vis(float x) {
    return smooth(636, 579, ridgeDist(x));
}
inline void distanceGlow(Pic &p, float x, float y, float w, float h, C tint) {
    for (int j = max(0, int(y - h * 2.4)); j < min(endY, int(y + h * 2.4f) + 1); j++) {
        float amp = bell((j - y) / h);
        for (int i = max(0, int(x - w * 2.4)); i < min(W, int(x + w * 2.4f) + 1); i++) {
            p(i, j) += tint * (amp * bell((i - x) / w));
        }
    }
}
inline void vapor(Pic &p, float time, float x0, float rate) {
    float d = 78;
    Rand rnd{882116};
    for (int i = 0; i < 158; i++) {
        float birth = 29.94f + i * .031f, age = time - birth;
        float x = x0 + 764 - rate * age, y = track(x) - d;
        float density = rnd(.69f, .96f), lift = rnd(128, 144), drift = rnd(21, 67),
              ph = rnd(.1f, 9.5f);
        float piece = rnd(17.f, 35.f);
        if (age < 0 || age > 1.68f || x < 345 || x > 1570)
            continue;
        float fade = vis(x) * smooth(1.56f, .12f, age);
        x -= drift * age + sin(ph + age * 3.4f) * 9 * age;
        y -= lift * log1pf(age);
        for (int n = 0; n < 9; n++) {
            float radius = (5.80f + piece * age) * (.74f + .38f * cosf(ph + n));
            float angle = (n * 2.61f + ph + age * 1.83f);
            float xx = x + cosf(angle) * (4 + age * 19);
            float yy = y + sinf(angle) * (2 + age * 17);
            float alpha = .177f * density * fade;
            float hue = .52f + .42f * cosf(angle + pi * .5f);
            C col = mix(C(.095f, .111f, .157f), C(.46f, .603f, .766f), hue);
            col += honey * (.11f * bell(age / .14f));
            for (int j = int(yy - 1.5f * radius); j <= yy + 1.5f * radius; j++) {
                float dy = (j - yy) / radius;
                for (int k = int(xx - 1.86f * radius); k <= xx + 1.86f * radius; k++) {
                    float dx = (k - xx) / radius * .78f;
                    float a = 1.f - .64f * (dx * dx + dy * dy);
                    if (a <= 0)
                        continue;
                    float perlin = .78f + .31f * noise(dx * 2 + ph, dy * 2 + age * 3);
                    p(k, j) = mix(p(k, j), col, sq(a) * alpha * perlin);
                }
            }
        }
    }
}
inline void trainFrame(Pic &p, float time) {
    constexpr float rate = (1220.f + 812.f) / 6.2f;
    float x0 = 350.f - 816.f + rate * (time - 30.f);
    float head = x0 + 791, cy = track(head) - 43.8f;
    float light = vis(head);
    vapor(p, time, x0, rate);
    if (head > 230 && head < 1700) {
        for (int i = head; i < head + 191; i++) {
            float u = i - head;
            float w = 2.9f + .21f * u;
            for (int j = cy - w * 1.43f; j < min(686.f, cy + w * 1.43f); j++) {
                float slope = (j - cy - .08f * u) / w;
                float hue = bell(1.32f * slope) * sq(1 - u / 191);
                p(i, j) += cream * (.41f * hue * light);
            }
        }
    }
    if (time > 36.27f)
        return;
    // Local, supersampled rolling gear, read-only coach and engine textures.
    Paint layer;
    drivers(layer, x0);
    constexpr int N = Paint::SS;
    for (int i = max(312, int(x0)); i < min(1609, int(x0 + 826)); i++) {
        float alpha = vis(i);
        if (alpha == 0)
            continue;
        float sx = i - x0;
        float y0 = track(i) - 82;
        float headlight = bell((i - head - 32) / 66) * light;
        for (int j = int(y0) - 1; j < int(y0 + 97); j++) {
            float sy = j - y0;
            if (sy >= 2 && sy < 84) {
                int xx = roundf(sx * N), yy = roundf(sy * N);
                if (xx >= 0 && xx < 825 * N && yy >= 0 && yy < 85 * N) {
                    Ink color;
                    for (int jj = 0; jj < N; jj++)
                        for (int ii = 0; ii < N; ii++) {
                            auto &base = wagon->cell(xx + ii, yy + jj);
                            auto &over = layer.cell(xx + ii, yy + jj);
                            auto &sample = over.a > 0 ? over : base;
                            color.c += sample.c;
                            color.a += sample.a;
                        }
                    color.c *= 1.f / (N * N);
                    color.a *= 1.f / (N * N);
                    color.over(p(i, j), alpha);
                }
            }
            if (sy > 80 && sy < 96) {
                float hot = 0;
                if (sx > 0 && sx < 515)
                    hot = .19f + .035f * cosf(sx * .443);
                else if (sx > 512 && sx < 768)
                    hot = .038f + .093f * bell((sx - 631) / 22);
                p(i, j) += honey * (alpha * hot * bell((sy - 84) / 6) +
                                    .18f * headlight * bell((sy - 82) / 8));
            }
        }
    }
    for (int j = 0; j < 3; j++) {
        float center = x0 + j * 168 + 88;
        distanceGlow(p, center, track(center) - 39, 82, 20, honey * (.058f * vis(center)));
    }
    if (light > .0001f) {
        distanceGlow(p, head, cy, 13, 11, honey * (.6f * light));
        distanceGlow(p, head, cy, 37, 2.33f, cream * (.37f * light));
        p.glint(head, cy, 13, cream * light, .14f);
    }
}
inline void bridgeLights(Pic &p, float t) {
    Rand rnd{601644};
    for (int i = 0; i <= 8; i++) {
        float x = 960 + (i - 4) * 98.f + 49.f, y = track(x);
        if (x > 1348)
            continue;
        float a = awake(abs(x - 960), t);
        float b = a * (.93f + .065f * cosf(t * 1.75f + rnd(0, 6.3)));
        for (int j = roundf(y - 13); j < y; j++)
            p(x, j) = shade;
        p.line(x - 1.7f, y - 14, x + 1.7f, y - 14, .8f, metal * .70f);
        if (a > .06f) {
            p.bulb(x, y - 11.5, 1.21f, cream * (1.04f * b));
            p.bulb(x, y - 11.5, 4.2f, honey * (.31f * b));
            distanceGlow(p, x, y - 10.f, 13, 14, honey * (.12f * b));
            distanceGlow(p, x, y + 3, 12, 3, honey * (.26f * b));
            distanceGlow(p, x, y + 18, 5, 17, honey * (.096f * b));
        }
        if (i == 7)
            continue;
        for (int k = 1; k < 22; k++) {
            float u = k / 22.f, xx = x + 98 * u, yy = track(xx) + 3.2f + 3.5f * sinf(pi * u);
            float v = .65f + .35f * cosf(2.11f * t + rnd(0, TAU));
            p.bulb(xx, yy, .82f, honey * (a * (.43f + .31f * v)));
        }
    }
}
} // namespace winter_rail
inline void trainInit() {
    using namespace winter_rail;
    viaduct();
    static Paint tmp;
    for (int i = 0; i < 3; i++)
        coach(tmp, 8 + 168 * i, i);
    engine(tmp);
    wagon = &tmp;
}
inline void train(Pic &p, float t) {
    using namespace winter_rail;
    for (int i = 211; i < W - 211; i++) {
        float a = awake(ridgeDist(i), t);
        for (int j = 612; j < endY; j++) {
            auto &b = at(i, j);
            float fade = smooth(656, 589, ridgeDist(i));
            b.back.over(p(i, j), fade);
            p(i, j) += b.amber * (a * fade);
        }
    }
    if (t >= 29.80f && t < 36.36f)
        trainFrame(p, t);
    for (int i = 211; i < W - 211; i++) {
        float a = awake(ridgeDist(i), t);
        for (int j = startY; j < endY; j++) {
            auto &b = at(i, j);
            if (b.fore.a > 0) {
                b.fore.over(p(i, j));
                p(i, j) += b.toplight * a;
            }
        }
    }
    bridgeLights(p, t);
    for (const auto &v : winlights) {
        float on = awake(abs(v.x - X), t) * (.68f + .32f * cosf(v.phase + t * 1.82f));
        if (on < .055f)
            continue;
        p.bulb(v.x, v.y, .82f, v.c * (on * 1.33f));
        p.bulb(v.x, v.y, 3.14f, v.c * (on * .27f));
    }
}
