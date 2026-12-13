#include "north.h"
Pic sky(W, L), mount(W, L), opacity(W, L);
struct Sstar {
    float x, y, k, r, f, d;
};
vector<Sstar> stars;
void atmosphere() {
    Rand r{883717};
    for (int j = 0; j < L; j++)
        for (int i = 0; i < W; i++) {
            float v = j / float(L), x = (i - X) / 960.f;
            float band = fbm(i * .0038f, j * .006f, 8),
                  dust = powf(abs(fbm(i * .0082f + 28, j * .009f, 6)), 2);
            float t = bell((v - .28f - x * .38f + .11f * band) / .21f);
            C c = mix(C(.009, .024, .112), C(.038, .17, .343), v * v);
            c += C(.095, .176, .24) * powf(v, 6.f);
            c += C(.12, .19, .32) * (.1f * t * (.52f + .4f * dust - .28f * band) + .026f * band);
            c += C(.16, .09, .22) * (.15f * bell((v - .26f + x * .23f) / .4f));
            c += C(.05, .14, .25) * (.24f * bell((x - .14f) / .57f) * bell((v - .50f) / .70f));
            sky(i, j) = c * (1 - .20f * sq(x));
        }
    for (int i = 0; i < 14600; i++) {
        float x = r(0, W), y = r(0, L);
        if (i >= 6900)
            y = 192 + (x - X) * .266f + 105 * r.n();
        float k = r(.04, .33) * r(.23, 1);
        C c = mix(blue, ivory, r() * .86f);
        sky.dot(x, y, c * k);
        if (i % 6 == 0)
            stars.push_back({x, y, r(.09, .48), r(.43, .88), r(.6, 2.8), r(0, 6.28)});
    }
    for (int i = 0; i < 68; i++)
        stars.push_back({r(0, W), r(0, L), r(.48, 1.22), r(.7, 1.19), r(.7, 2.2), r(0, 6.28)});
}
void landscape() {
    Rand r{535};
    const int m = 2, ww = m * W, hh = L * m;
    Pic hill(ww, hh), alpha(ww, hh);
    vector<float> h(ww), old(ww), miny(ww, hh);
    auto peak = [](float t, float p, float a, float u) {
        return max(0.f, (1 - fabsf((t - p) / u)) * a);
    };
    for (int l = 0; l < 2; l++) {
        for (int z = 0; z < 690; z++) {
            float v = z / 690.f;
            for (int i = 0; i < ww; i++) {
                float u = float(i) / m + z * .062f, x = abs(u - X) / X;
                float y = (l == 0 ? 42 : 23) + x * (l == 0 ? 68 : 41);
                if (!l)
                    y += max({peak(u, 248, 157, 335), peak(u, 485, 118, 200),
                              peak(u, 1473, 124, 303), peak(u, 1684, 191, 286),
                              peak(u, 1102, 30, 160), peak(u, 17, 160, 196),
                              peak(u, 1850, 108, 282)});
                else
                    y += max({peak(u, 69, 107, 430), peak(u, 565, 59, 355), peak(u, 1930, 132, 335),
                              peak(u, 1312, 43, 334)});
                float s = u / 161 + 56 * l, t = z / 321.f + 17 * l;
                float n = fbm(s, t, 7, .50), cut = fabsf(fbm(s * 1.52f + 29, t * 1.83f, 7, .52));
                y += (14 + 22 * x) * (n - .99f * cut);
                y *= max(.0f, (1.15f - abs(v - .25f) * 1.46f));
                h[i] = max(.0f, y);
            }
            if (z > 0)
                for (int i = 0; i < ww; i++) {
                    int a = clamp(i, 2, ww - 3);
                    float slope = (h[a + 2] - h[a - 2]) * .5f, sz = (h[i] - old[i]) * 1.55f;
                    float slope2 = (h[min(ww - 1, i + 16)] - h[max(0, i - 16)]) * .0625f;
                    float li = sat((.78f + .69f * slope * (i > ww / 2 ? -1 : 1) + .18f * sz) /
                                   sqrtf(1 + sq(slope) + sq(sz)));
                    float snow = smooth(.04, .9,
                                        .56f - .24f * abs(slope) - .12f * abs(sz) + .28f * r() +
                                            h[i] * .0024f + .22f * slope2);
                    int y = hh - roundf(h[i] * m);
                    int end = min(hh, hh - int(old[i] * m) + 1);
                    for (int j = max(0, y); j < end; j++) {
                        float ht = (hh - j) / float(m);
                        float lmu = li * (.18f + .82f * snow);
                        C c = mix(C(.034, .091, .184), C(.335, .587, .795), lmu * .74f);
                        if (l)
                            c = mix(C(.013, .055, .133), c, .38f);
                        float fog = (l ? .64f : .93f) * expf(-ht / (l ? 59 : 95));
                        c = mix(c, C(.205, .355, .548), fog);
                        hill(i, j) = c;
                        alpha(i, j) = C(1);
                    }
                }
            swap(old, h);
        }
    }
    auto paint = [&](int x, int y, C c) {
        if (unsigned(x) < ww && unsigned(y) < hh) {
            hill(x, y) = c;
            alpha(x, y) = C(1);
        }
    };
    for (int l = 0; l < 4; l++) {
        for (int i = 0; i < ww; i++) {
            float d = abs(i - ww * .5f) / (ww * .5f);
            float h1 =
                (1 - l * .244f) * (20 + d * 78 + 9 * noise(i * .006, 31 * l + 12) +
                                   10 * noise(i * .0012, 5 * l) + 4 * noise(i * .023, 11 * l));
            h1 += max(.0f, (d - .65f)) * l * 27;
            int bot = hh - h1;
            C c = mix(C(.048, .152, .27), C(.004, .018, .07), l * .31f);
            for (int j = bot; j < hh; j++)
                paint(i, j, c * (1 + .18f * noise(i * .04, j * .016f)));
            if (r() > .57f)
                continue;
            int len = (6 + l * 5) * (1 + d * d * 1.85f) * r(.24, 1.13);
            if (d > .86f && l == 3)
                len *= r(1, 1.8);
            float tilt = r(-.085, .085);
            C tc = c * r(.76, 1.12);
            for (int j = 0; j < len; j++) {
                float pct = j / float(len);
                int x = i + tilt * j, y = bot - len + j;
                float w = .175f * len * powf(pct, .85f) * r(.4, 1.1);
                paint(x, y, tc);
                for (int k = -w; k < w; k++) {
                    int yy = y + abs(k) * .63f + r(-1.1f, 1.8f);
                    paint(x + k, yy, tc + skyblue * ((r() > .914f ? .052f : .007f) * r()));
                }
            }
        }
    }
    mount.down(hill);
    opacity.down(alpha);
}
void aurora(Pic &p, float T) {
    for (int ii = -130; ii < W + 130; ii++) {
        float x = ii / float(W), w = x * 2 - 1;
        float yy = T * .143f;
        float center = .23f + .77f * smooth(.1f, .76f, abs(w));
        // Successive luminous folds seen in projection across the polar sky.
        for (int k = 0; k < 3; k++) {
            float u = x + (k == 0 ? -.003 : .0038) * T + .0028f * sinf(yy * 2 + x * 10);
            float a = u * 6.283f + (k * 4.2f);
            float n = noise(7 * u + k, yy * .48f + k * 4);
            float b = 0, str = 1;
            if (k == 0) {
                b = 305 + 103 * cosf(a - .72f) + 70 * sinf(2 * a - .60f) + 32 * n + 65 * w;
                str = 1;
            }
            if (k == 1) {
                b = 222 + 119 * sinf(a + 1.5f) + 59 * cosf(1.64f * a + 1.2f) + 24 * n - 59 * w;
                str = .54;
            }
            if (k == 2) {
                b = 401 + 60 * cosf(a * 1.7f + 1.4f) + 92 * sinf(a * 1.1f) + 26 * n + 40 * w;
                str = .34;
            }
            b += 22 * noise(18 * u + k * 22, yy * .7f) + 9 * noise(34 * u, yy + k * 7) +
                 2 * noise(81 * u, yy);
            float z = 278 * u + 2 * n + k * 48, ys = 1.23f * yy + k * 54;
            float rays = .64f + .35f * noise(z * .11f, ys) + .25f * noise(z * .29f, ys) +
                         .144f * noise(z, ys) + .088f * noise(z * 2.22f, ys) +
                         .049f * noise(z * 5.17f, ys);
            float low = .64f + .42f * noise(9 * u, yy + k) + .11f * n;
            float ampl = str * center * (.72f + .28f * cosf(8 * x + yy + k));
            float magenta = smooth(.35f, .87f, x + .23f * sinf(3 * a) + .2f * n);
            C tail = mix(C(.03, .62, .57), C(.085, .45, .77), magenta);
            C body = mix(C(.01, .52, .62), C(.17, .25, .66), magenta);
            C crown = mix(C(.09, .20, .50), C(.33, .10, .54), magenta);
            float love =
                smooth(3.5, 6.6, T) * (1 - smooth(8.4, 12, T)) + .79f * smooth(16.5, 21.8, T);
            float wave = .58f * bell((T - 2.03f - .46f * abs(w)) / .31f);
            float tint = .94f * smooth(.09f, 1.13f, x + .21f * sinf(8 * x - yy)) + .15f;
            float pulse = .39f + .53f * smooth(.69f, 1.55f, T) + .44f * wave -
                          .35f * smooth(2.63f, 3.97f, T) + .23f * smooth(5.5f, 7.5f, T) -
                          .46f * smooth(17.7f, 19.66f, T) + .12f * smooth(23.6f, 29, T);
            tail = mix(tail, C(.83, .19, .44), love * (.31f + tint * .61f));
            body = mix(body, C(.45, .05, .58), love * .81f);
            crown = mix(crown, C(.32, .11, .63), love);
            tail = mix(tail, C(.15, .93, .69), wave * .70f);
            ampl *= pulse;
            if (T < 19.8f) {
                float intro = smooth(4.79f, .82f, T);
                float middle = smooth(9.15f, 13.12f, T) * smooth(19.33f, 16.2f, T);
                float phase = bell((T - 15.37f - .97f * abs(w)) / .41f);
                ampl += str * center * (.31f * intro + middle * (.43f + .83f * phase));
                tail = mix(tail, mix(C(.06, .92, .85), C(1, .21, .52), smooth(-.88f, .90f, w)),
                           .36f * intro + .5f * middle);
            }
            if (T > 40) {
                float lift = smooth(41, 45, T);
                float a = bell((T - 48.02f - .87f * abs(w)) / .57f);
                float on = smooth(45, 48, T);
                float sides = smooth(-.54f, .72f, w);
                tail = mix(tail, mix(C(.01, .94, .95), C(1.0, .2, .48), sides), lift);
                body = mix(body, mix(C(.08, .38, .90), C(.51, .09, .53), sides), lift);
                b -= lift * (47 + 59 * cosf(T * .53f + w * 3.33f));
                ampl += str * (.14f + abs(w) * .63f) * lift * (.47f + 1.38f * a + .23f * on);
            }
            if (T > 22.2f) {
                float blue = smooth(22.2f, 24.3f, T) * smooth(45, 41, T);
                tail = mix(tail, C(.04, .82, .61), blue);
                body = mix(body, C(.02, .34, .68), blue);
                ampl *= 1 + .92f * bell((T - 25.9f) / 2.6f) + .69f * bell((T - 39.7f) / 2.94f);
            }
            float length = 1.05f + .42f * noise(z * .038f, yy + k) + .22f * low;
            float slant = .25f * w + .09f * sinf(a);
            for (int j = 0; j < min(L, int(b + 260)); j++) {
                float d = (b - j) / length;
                float sh = smooth(-37, 22, d);
                float e = ampl * sh * (.86f * rays + .14f * low);
                C c = tail * ((.54f * e + .23f * low * ampl) * bell((d - 12) / 42));
                c += body * ((e * .51f + low * .065f * ampl) * bell((d - 52) / 102));
                c += crown * (.56f * e * bell((d - 143) / 155));
                c += body * (.14f * ampl * low * bell(d / 114));
                float xf = ii + (j - 300) * slant * .65f;
                int i = floorf(xf);
                if (i >= 0 && i < W - 1) {
                    p(i, j) += c * (1 - (xf - i));
                    p(i + 1, j) += c * (xf - i);
                }
            }
        }
    }
}
void landscapeFrame(Pic &p, float t) {
    memcpy(p.rgb.data(), sky.rgb.data(), W * L * sizeof(C));
    northern(p, t);
    skywork::galaxy(p, t);
    for (auto &s : stars) {
        float f = .56f + .42f * cosf(s.f * t + s.d);
        if (s.k > .55) {
            C c = mix(skyblue, ivory, .37f + .32f * sinf(s.d)) * ((.4f + .5f * f) * s.k);
            p.glint(s.x, s.y, s.r * (6 + f * 5), c, .12f);
            p.bulb(s.x, s.y, 6, c * .11f);
        } else
            p.bulb(s.x, s.y, s.r, white * (f * s.k));
    }
    skywork::moon(p, t);
    fireworks(p, t);
    for (int i = 0; i < L * W; i++)
        if (opacity.rgb[i].r > 0)
            p.rgb[i] = p.rgb[i] * (1 - opacity.rgb[i].r) + mount.rgb[i];
    float pink = smooth(3.3f, 7.2f, t) * (1 - smooth(8.3f, 11.76f, t)) +
                 .73f * smooth(16.8f, 21.85f, t) * (1 - smooth(22.58f, 24.6f, t)) +
                 .42f * smooth(35.11f, 40.28f, t);
    float end = smooth(22.55f, 25.62f, t);
    float dark = 1 - .43f * smooth(18.2, 19.3, t) + .37f * end;
    for (int j = 0; j < L; j++)
        for (int i = 0; i < W; i++) {
            C &c = p(i, j);
            float x = (i - X) / 960, y = j / 686.f;
            c = c * C(1.02f, .926f, 1.03f);
            c += C(.32, .033, .20) * (pink * y * y * .38f * (1 - .57f * x * x)) *
                 (1 - opacity(i, j).r * .93f);
            c += C(.14f, .012f, .074f) * max(0.f, c.b - c.g) * pink;
            c *= dark * (.82f + .18f * smooth(0, 1, t)) * (.99f - .16f * x * x - .07f * sq(1 - y));
        }
    village(p, t);
    train(p, t);
    sleigh(p, t);
    for (int j = L; j < H; j++) {
        float h = j - L, v = h / 394;
        float scale = .35f + v * 1.75f;
        for (int i = 0; i < W; i++) {
            float x = (i - X) / scale;
            float q = 280 * logf(1 + h * .005f);
            float a = noise(x * .007f + t * .24f, q * .27f + t * .64f);
            float b = noise(x * .019f + 7, q * .58f + t * 1.04f) +
                      .6f * noise(x * .038f + 9, q * 1.35f - t * .79f);
            float z = a + .56f * b;
            float y = L - 2 - h * 1.12f + (h * .26f + 3) * z;
            C ref = p.sample(i + z * (1 + v * 10), min(float(L - 1), y));
            C c = C(.009, .035, .097) + ref * (.63f - .39f * v);
            if (t > 28.51f) {
                float sparkle = smooth(28.51f, 32.5f, t) * sq(sat(a + .47f * b + .27f));
                float beam = sat(
                    (p.sample(i + z * (3 + v * 13), float(L) - 43 - 27 * rintf(b)).r - .39f) * 2);
                c += C(.91, .56, .19) * (.42f * beam * sparkle * (1 - v));
            }

            c += C(.024, .105, .225) * ((.47f + .31f * z + .42f * sq(b)) * (1 - .58f * v));
            c += skyblue * (.18f * sq(sat(1.7f * z - 1.95f)) * (1 - .52f * v));
            p(i, j) = c * C(.96f, .91f, .86f) + C(.04, .005, .02) * (pink * (1 - v) * .59f);
        }
    }
}
