// A swallowtail wing is built of radial cells. The forewing and hindwing
// meet at the thorax, each plane hinges at the body during flight.
struct Bpoint {
    V p;
    float hue, light, size;
    int rim;
};
vector<Bpoint> butterfly;
V wingtip(float u, int panel) {
    if (!panel) {
        if (u < .49f)
            return curve({6, -6}, {16, -43}, {87, -96}, {111, -84}, u / .49f);
        return curve({111, -84}, {111, -34}, {72, 8}, {6, 8}, (u - .49f) / .51f) +
               V{1.9f, 2.2f} * sinf(85 * u);
    }
    V p = curve({9, 3}, {94, -6}, {95, 80}, {5, 50}, u);
    float tip = bell((u - .633f) / .032f);
    return p + V{16, 49} * tip + V{1.4f, 2.f} * sinf(u * 46.f);
}
void buildButterfly() {
    Rand rng{6102};
    for (int panel = 0; panel < 2; panel++) {
        int samples = panel ? 380 : 550;
        for (int i = 0; i < samples; i++) {
            float u = i / float(samples);
            V end = wingtip(u, panel);
            float len = end.len();
            butterfly.push_back({end, .92f, .58f, .87f, 1});
            if (i % 2 == 0)
                butterfly.push_back({end * .895f, .44f, .32f, .67f, 1});
            if (i % 15 == 0) {
                for (float d = .29f; d < .99f; d += 1.36f / len) {
                    V pt = end * d;
                    pt.x += sinf(pi * d) * 5;
                    butterfly.push_back({pt, .62f, .31f, .72f, 1});
                }
            }
            if (i % 29 == 0)
                butterfly.push_back({end * .79f, 1, .82f, 1.8f, 1});
            if (i % 2 == 0)
                continue;
            for (int j = 0; j < len * .33f; j++) {
                float d = sqrtf(rng());
                V pt = end * d;
                float l = .086f + .151f * sq(sinf(d * 9 + u * .51f));
                l *= smooth(.02f, .44f, d);
                l *= .39f + .61f * (1 - smooth(.73f, .78f, d));
                float hue = .21f + .48f * sq(cosf(d * 3.91f + u * 2));
                butterfly.push_back({pt, hue, l * rng(.36f, 1.15f), 1.11f, 0});
            }
        }
    }
}
V heart(float v) {
    if (v < .398f)
        return curve({0, 284}, {109, 26}, {406, 87}, {406, 315}, v / .398f);
    return curve({406, 315}, {406, 517}, {128, 620}, {0, 731}, (v - .398f) / .602f);
}
V dance(float t, int s) {
    float u = 0;
    V r;
    float h = 0;
    if (t < 4.49f) {
        u = sat((t - 3.46f) / 1.03f);
        r = curve({0, 405}, {98, 86}, {593, 161}, {528, 405}, u);
        h = 61 * u;
    } else if (t < 5.60f) {
        u = sat((t - 4.49f) / 1.11f);
        r = curve({528, 405}, {453, 755}, {-463, 637}, {-521, 398}, u);
        h = 61 * cosf(u * pi) + 92 * sinf(u * pi);
    } else if (t < 6.4f) {
        u = sat((t - 5.6f) / .8f);
        r = curve({-521, 398}, {-585, 110}, {-105, 39}, {-15, 284}, u);
        h = -61 * (1 - u);
    } else {
        u = sat((t - 6.4f) / 1.83f);
        r = heart(u);
        r.x = -r.x - 15 * (1 - u);
        h = 0;
    }
    return {X + r.x * s, r.y + h * s};
}
void fly(Pic &p, float t, int s) {
    float fade = band(3.46f, 3.92f, 7.91f, 8.24f, t);
    if (fade < .002f)
        return;
    V cen = dance(t, s);
    float change = cosf((t - 3.46f) * 3.18f);
    float sz = (.82f + .24f * sinf((t - 3.52f) * pi / 1.1f) * s) * (.53f + .47f * fade);
    sz *= 1 - .70f * bell((t - 6.399f) / .164f);
    float angle = .74f * sinf((t - 3.46f) * 3.15f) * s;
    if (t > 6.24f)
        angle = lerp1(angle, s * (.36f + .51f * cosf((t - 6.5f) * 3.36f)), smooth(6.24, 6.6, t));
    float yaw = .34f * cosf((t - 4.02f) * 2.9f) * s;
    C hue = s == -1 ? C(.05, .53, 1.21) : C(1.16, .12, .45);
    C edge = s == -1 ? C(.38, 1.05, 1.11) : C(1.14, .58, .21);
    float wave = cosf(t * 13.6f + .52f * cosf(4.03f * t) + s * .35f);
    float dihedral = .22f + .86f * wave;
    p.bulb(cen.x, cen.y, 75, hue * (.19f * fade));
    for (int side : {-1, 1}) {
        for (auto &b : butterfly) {
            float a = dihedral + .245f * side * yaw + .0028f * b.p.y;
            float z = b.p.x * sinf(a);
            float u = side * b.p.x * cosf(a);
            V pos = cen + V{u + yaw * z, b.p.y - z * .33f}.spin(angle) * (sz / (1 + z * .0015f));
            C color = mix(hue, edge, b.hue);
            if (b.rim)
                color = mix(color, white, b.hue * .62f);
            float lit = b.light * (.91f + .33f * sin(b.p.x * .069f + t * 6.6f) + .12f * wave);
            p.bulb(pos.x, pos.y, b.size * max(.68f, sz), color * (lit * fade));
        }
        V last = cen;
        for (int j = 0; j < 22; j++) {
            float v = j / 21.f;
            V pos = cen + V{side * 23 * v * v, -v * 48}.spin(angle) * sz;
            p.line(last.x, last.y, pos.x, pos.y, .77f, ivory * (.77f * fade));
            last = pos;
        }
        p.bulb(last.x, last.y, 1.67f, ivory * fade);
    }
    V a = cen + V{0, -19}.spin(angle) * sz, b = cen + V{0, 35}.spin(angle) * sz;
    p.line(a.x, a.y, b.x, b.y, 2.6f, white * fade);
    comet(p, cen, 13, angle, edge, fade);
}
void drawDance(Pic &p, float t) {
    if (t < 3.43f || t > 10.7f)
        return;
    float end = min(t, 8.23f);
    float u = sat((end - 6.4f) / 1.83f);
    float love = band(6.37f, 7.75f, 8.61f, 9.79f, t);
    float beat = .67f * bell((t - 8.28f) / .13f) + .78f * bell((t - 8.65f) / .21f);
    for (int s : {-1, 1}) {
        C c = s == -1 ? ice : rose, a = s == -1 ? white : ivory;
        Rand random{uint32_t(20303 + 1234 * s)};
        if (t < 9.05f) {
            for (int i = 0; i <= 1630; i++) {
                float age = i * .00093f + t - end, tt = t - age;
                if (tt < 3.46f)
                    break;
                V v = dance(tt, s), dv = dance(tt + .00093f, s) - v;
                float ds = dv.len();
                V norm = dv.perp() * (1 / (ds + .0001f));
                float life = 1 - smooth(.02f, 1.14f, age);
                float amp = life * smooth(3.46f, 3.74f, tt) * smooth(8.85f, 8.15f, t);
                float f = (.27f + .73f * life);
                V pos = v + norm * (4 * cosf(age * 15 + t * 2));
                p.bulb(pos.x, pos.y, 1.43f, mix(a, c, .37f) * (ds * amp * .35f));
                if (i % 3 == 0)
                    p.bulb(pos.x, pos.y, 13, c * (ds * amp * .046f));
                for (int j = 0; j < 5; j++) {
                    float phase = j * TAU / 5;
                    float offset = (4 + age * 37) * sinf(phase + age * (7 + j * .37f) + t * 2);
                    V q = v + norm * offset;
                    p.bulb(q.x, q.y, .79f, mix(a, c, j * .246f) * (.36f * amp * ds * f));
                }
            }
        }
        // The trails keep a memory of the last turn of the dance.
        for (int i = 0; i < 17355; i++) {
            float tt = random(3.47f, 8.23f), age = t - tt;
            float d = random.n(), o = random.n(), k = random(.3f, 1.6f), q = random(0, TAU),
                  mag = random(.3f, 1.41f);
            if (age < 0 || age > 3)
                continue;
            V v = dance(tt, s);
            float anchored = smooth(6.27f, 6.8f, tt);
            float dissolve = smooth(8.67f, 9.68f, t);
            float w = (.56f + .44f * sinf(q + mag * t * 5));
            float l = lerp1(smooth(1.65f, .22f, age), 1 - dissolve, anchored);
            float f = 17 + age * lerp1(56, 5, anchored) + dissolve * 133;
            v = v + V{d * f + 9 * cosf(q + age * 3), o * f + age * age * 36 * (1 - anchored)};
            if (anchored > 0)
                v = mix(v, V{X + 74 * d, 765 + o * 26}, dissolve * anchored);
            C col = mix(a, c, .46f + .53f * cosf(q)) * (l * (.15f + .59f * w + .49f * spike(w)));
            p.bulb(v.x, v.y, k, col);
            if (i % 36 == 0)
                p.glint(v.x, v.y, 11, col * .72f, .5f * s);
        }
        if (u > 0 && t < 10.f) {
            float dx = smooth(8.56f, 9.87f, t);
            for (int i = 0; i < u * 1750; i++) {
                float v = i / 1750.f;
                V h = heart(v);
                h.x *= -s;
                float k = 1 + .042f * beat;
                V pos = V{X, 402} + (h - V{0, 402}) * k;
                float age = t - (6.4f + v * 1.83f);
                float sx = smooth(8.79f + .12f * v, 9.56f + .18f * v, t);
                pos = mix(pos, {X, 772}, sx);
                float energy = smooth(0, .23f, age) * smooth(1, .10f, sx) *
                               (.75f + .21f * sinf(v * 29 - t * 2) + .55f * beat);
                float shine = spike(.5f + .5f * cosf(19 * v - 5 * t));
                for (int j = 0; j < 4; j++) {
                    float r = 5 + 8 * j;
                    float offset = TAU * j / 4 + v * 16 + t * 1.62f;
                    V gl = pos + polar(offset) * (r * (.54f + .46f * sinf(6 * v - t * 1.2f)));
                    p.bulb(gl.x, gl.y, .81f, mix(c, a, .36f) * (.16f * energy));
                }
                p.bulb(pos.x, pos.y, 1.86f, mix(c, a, .62f) * (.43f * energy));
                if (i % 4 == 0)
                    p.bulb(pos.x, pos.y, 14, c * ((.047f + .039f * shine) * energy));
                if (i % 136 == 0)
                    p.glint(pos.x, pos.y, 8 + 12 * shine, a * (.97f * energy), .11f);
            }
        }
        fly(p, t, s);
    }
    if (t > 6.28f && t < 8.98f) {
        float link = band(6.28f, 6.45f, 8.77f, 8.96f, t);
        comet(p, {X, 284 - 4 * beat}, 10 + 19 * bell((t - 6.4f) / .105f), 0, ivory, link);
    }
    if (t > 7.66f) {
        float k = band(7.98f, 8.27f, 9.18f, 9.48f, t);
        V center{X, 731 - 34 * bell((t - 8.81f) / .32f)};
        pulse(p, {X, 732}, pink, t - 8.26f, .53f);
        shower(p, {X, 720}, t - 8.24f, 1.25f, 246, ivory, pink, 2480);
        p.bulb(X, 439, 265, C(.63, .05, .21) * (.23f * beat));
        if (t < 9.27f) {
            float hold = smooth(8.86f, 9.2f, t);
            k *= smooth(9.27f, 9.18f, t);
            center.y = lerp1(center.y, 779.7f, hold);
            crystal(p, center.x, center.y, 47 * (.68f + .32f * k), .21f * sinf((t - 9.2f) * 3), k);
            comet(p, center, 28, 0, white, k);
        }
    }
}
