const C rose(1.18f, .15f, .40f), ice(.13f, .70f, 1.24f), sun(1.14f, .57f, .14f),
    pink(1.19f, .46f, .67f), pearl(1.05f, .89f, .83f);
struct V {
    float x, y;
    V operator+(V u) const { return {x + u.x, y + u.y}; }
    V operator-(V u) const { return {x - u.x, y - u.y}; }
    V operator*(float u) const { return {x * u, y * u}; }
    float len() const { return hypotf(x, y); }
    V perp() const { return {-y, x}; }
    V spin(float a) const { return {x * cosf(a) - y * sinf(a), x * sinf(a) + y * cosf(a)}; }
};
V mix(V a, V b, float t) {
    return a + (b - a) * t;
}
V curve(V a, V b, V c, V d, float t) {
    float v = 1 - t;
    return a * cube(v) + b * (3 * v * v * t) + c * (3 * t * t * v) + d * cube(t);
}
float band(float start, float on, float off, float end, float t) {
    return smooth(start, on, t) * smooth(end, off, t);
}
inline V polar(float phi) {
    return {cosf(phi), sinf(phi)};
}
void comet(Pic &p, V a, float r, float phi, C c, float k) {
    p.bulb(a.x, a.y, r * 3, c * (.08f * k));
    p.bulb(a.x, a.y, r * .87f, c * (.43f * k));
    p.bulb(a.x, a.y, r * .28f, c * (1.58f * k));
    p.bulb(a.x, a.y, r * .15f, white * (k * 2.75f));
    p.glint(a.x, a.y, 1.57f * r, c * (1.75f * k), phi);
    p.glint(a.x, a.y, r * 1.9f, white * (1.2f * k), .48f);
    p.blob(a.x, a.y, r * 3.7f, 1.04f, c * (.46f * k));
}
void pulse(Pic &p, V pos, C hue, float age, float size = 1) {
    if (age < -.38f || age > 1.2f)
        return;
    float k = bell(age / .124f);
    p.bulb(pos.x, pos.y, 282 * size, hue * (.46f * k));
    p.bulb(pos.x, pos.y, 99 * size, pearl * (.84f * k));
    p.blob(pos.x, pos.y, 687 * size, 1.3f, hue * (1.56f * k));
    p.blob(pos.x, pos.y, 513 * size, 8, hue * (.24f * k));
    p.glint(pos.x, pos.y, 561 * size, hue * (k * 1.8f), .12f);
    p.glint(pos.x, pos.y, 433 * size, white * (k * 1.5f), .83f);
    Rand g{328192};
    for (int i = 0; i < 161; i++) {
        float a = g(0, TAU);
        V e = polar(a);
        float r = g(115, 765) * size;
        float power = g(.017, .095) * bell((age - .068f) / .173f);
        V q = pos + e * (min(.86f, max(.0f, age * .62f)) * r);
        if (power > .002f)
            for (int j = 0; j < 9; j++) {
                V v0 = q + e * (j * r * .10f), v1 = q + e * ((j + 1) * r * .10f);
                p.line(v0.x, v0.y, v1.x, v1.y, .81f + .16f * j, hue * (power * (1 - j * .112f)));
            }
    }
}
void shower(Pic &p, V center, float age, float stretch, float force, C c1, C c2, int count = 4650) {
    if (age < 0 || age > 3.55f)
        return;
    Rand g{123821};
    for (int i = 0; i < count; i++) {
        float a = g(0, TAU), radius = force * (1 - .60f * sq(g())) * g(.23f, 1.57f);
        float z = g(.16f, 1.f), random = g(), t = age - g() * .146f;
        float v = g(.74f, 1.53f), start = g(0, .21f);
        float r = g(.64f, 2.21f);
        float phi = g(0, TAU);
        if (t <= .0f)
            continue;
        float q = t * v;
        float distance = radius * (1 - expf(-q * 1.93f) + start);
        float intensity = smooth(0, .045f, t) * (1 - smooth(.15f, 2.2f * z + .49f, t));
        V dir = polar(a);
        dir.x *= stretch;
        V pos = center + dir * distance + V{18 * cosf(phi + t * 1.8f), q * 125 * (q - .76f)};
        float flicker = .5f + .5f * cosf(phi + t * 8);
        C c = mix(c1, c2, random) *
              (intensity * (.11f + .47f * flicker + spike(flicker) * .56f) * (.41f + .51f * z));
        if (intensity > .02f) {
            if (t < .72f && i % 3 == 0) {
                V old = pos - dir * (.092f * radius * expf(-4 * q));
                p.line(pos.x, pos.y, old.x, old.y, .84f, c * .48f);
            }
            p.bulb(pos.x, pos.y, r * z, c);
            if (i % 39 == 0)
                p.glint(pos.x, pos.y, 15 * flicker, c, .22f + phi * .1f);
        }
    }
}
void flares(Pic &p, float t) {
    Rand g{812911};
    float e = .33f + bell((t - 1.4f) / 1.85f) + .52f * bell((t - 7.6f) / 1.25f) +
              .46f * bell((t - 21.3f) / 1.59f);
    for (int i = 0; i < 194; i++) {
        float x = g(-60, 1980), y = g(0, 1320), w = g(3.1, 22.f), d = g(.25f, 1.03f);
        float u = fract(y / 1320.f + t * d * .089f);
        x += 62 * cosf(t * .79f + u * TAU);
        y = u * 1320 - 120;
        float a = .5f + .5f * sinf(x * .006f + t * g(.5f, 1.91f));
        C c = mix(g() < .5f ? rose : ice, ivory, g(.06f, 1.f));
        float power = (.15f + .85f * smooth(300, 760, abs(x - X))) * (.21f + .78f * a) * .184f * e;
        p.bulb(x, y, w, c * power);
        if (i % 8 == 0)
            p.bulb(x, y, w * .18f, c * (2.9f * power));
    }
}
V meet(float t, int s) {
    float u = (.72f - t) / .72f;
    return {X + s * (535 * u + 84 * u * u),
            748 - 118 * u - 224 * sq(u) - 102 * cube(u) + s * 51 * sinf(u * 4)};
}
void opening(Pic &p, float t) {
    if (t > 3.59f)
        return;
    float breath = (.76f + .21f * cosf(t * 9)) * smooth(.84f, .52f, t);
    if (breath > .01f) {
        V star{X, 718 + 9 * cosf(t * 6)};
        p.bulb(X, star.y, 78, skyblue * (breath * .29f));
        crystal(p, X, star.y, 32 + 7 * breath, 0, breath);
        comet(p, star, 16, 0, white, breath);
    }
    float age = t - .72f;
    for (int s : {-1, 1}) {
        C c = s < 0 ? ice : rose;
        C v = s < 0 ? C(.67, .89, 1.25) : C(1.22, .71, .26);
        float lead = min(.72f, t);
        float k = 1 - smooth(.09f, .84f, age);
        V a = meet(lead, s);
        if (k > .002f) {
            // Silky, independent filaments around two converging stars.
            for (int j = 0; j < 19; j++) {
                float phi = TAU * j / 19 + .63f;
                C hue = mix(c, v, .43f + .36f * cosf(j * 2.f));
                for (int i = 0; i <= 700; i++) {
                    float b = i / 700.f, q = lead - b * .79f;
                    V head = meet(q, s), tangent = meet(q + .001f, s) - head;
                    float ds = tangent.len();
                    auto ortho = tangent.perp() * (1.f / (ds + .0001f));
                    float width = (4 + 97 * powf(b, .94f)) * (.64f + .36f * cosf(2 * phi + 1.42f));
                    float shift = width * sinf(phi + b * 6 + t * (s * 1.6f) + q * 2 + j * .86f);
                    V point = head + ortho * shift;
                    float taper = (1 - smooth(.095, .85f, b)) * k;
                    float rad = j % 5 == 0 ? 2.4f : 1.05f;
                    float power = (j % 5 == 0 ? .22f : .133f) * ds / rad * taper;
                    p.bulb(point.x, point.y, rad, hue * power);
                    if (j == 3 && i % 3 == 0)
                        p.bulb(head.x, head.y, 13 + 55 * b, c * (.026f * ds * taper));
                    if (j == 0)
                        p.bulb(head.x, head.y, 3, white * (.17f * taper * ds));
                }
            }
            Rand rand{uint32_t(3234 + s)};
            for (int j = 0; j < 7860; j++) {
                float b = rand() * rand(), dt = b * .85f;
                V P = meet(lead - dt, s);
                float phi = rand(0, TAU), w = rand(.0f, 1.04f);
                P = P + polar(phi) * ((9 + 265 * b) * rand.n() * .64f);
                P.y += 46 * b * (t + .36f);
                float f = rand(.35, 1.22) * k * (1 - smooth(.25, .87, b)) *
                          (.56f + .44f * sinf(8 * t + phi));
                C col = mix(c, ivory, rand()) * f;
                p.bulb(P.x, P.y, rand(.42f, 1.9f), col);
                if (j % 22 == 0)
                    p.glint(P.x, P.y, rand(4.f, 18.f), col, phi);
            }
            float size = 68 - 29 * lead;
            p.blob(a.x, 797, 137, 3.7f, c * (.36f * k));
            p.blob(a.x, 797, 38, 32, c * (.24f * k));
            comet(p, a, size, s * t * 1.8f, c, k);
            crystal(p, a.x, a.y, size * .91f, s * 1.4f * t, k * .89f);
        }
    }
    V crash{X, 748};
    pulse(p, crash, mix(white, pink, .36f), age, 1.08f);
    shower(p, crash, age, 1.11f, 637, ivory, ice, 9450);
    if (age > 0 && age < 1.67f) {
        float strength = smooth(0, .046f, age) * (1 - smooth(.16f, 1.67f, age));
        float top = 748 - 345 * ease(age / .57f);
        p.blob(X, top, 261, 218, C(.13, .32, .64) * strength);
        p.blob(X, (top + 748) / 2, 2.f, abs(748 - top) * .6f + 2, white * (1.34f * strength));
        p.blob(X, (top + 748) / 2, 17.2f, abs(748 - top) * .67f + 1, cyan * (.23f * strength));
        comet(p, {X, top}, 49, age * 1.64f, white, strength);
        for (int i = 0; i < 4100; i++) {
            float phi = i * TAU / 4100.f, r = 826 * ease(age / .94f), z = sin(phi);
            V a = crash + V{cosf(phi) * r, z * r * .56f};
            p.bulb(a.x, a.y, 1.2f, mix(white, rose, .38f) * (.23f * strength));
        }
    }
}
struct IcePoint {
    V point;
    float radius, shine, vanish, z, phi;
    C color;
};
vector<IcePoint> frozen;
void designIce() {
    Rand g{334};
    // One arm of a faceted, dendritic crystal.
    auto stroke = [&](V a, V b, float thick, float light, C color) {
        int count = (b - a).len() * 1.9f + 1;
        for (int i = 0; i < count; i++) {
            float t = (i + .5f) / count;
            V v = mix(a, b, t);
            frozen.push_back(
                {v, thick, light * (.78f + .33f * g()), g(), g(-1, 1), g(0, TAU), color});
        }
    };
    auto jewel = [&](V a, V b, float d, C color, float power) {
        V off = (b - a).perp() * (d / (b - a).len()), mid = mix(a, b, .57f);
        for (int side : {-1, 1}) {
            V c = mid + off * side;
            stroke(a, c, 1.05f, .35f * power, white);
            stroke(b, c, .79f, .49f * power, skyblue);
            int count = d * (b - a).len() * .72f;
            for (int j = 0; j < count; j++) {
                float u = g(), v = g();
                if (u + v > 1) {
                    v = 1 - v;
                    u = 1 - u;
                }
                V pos = a + (b - a) * u + (c - a) * v;
                float k = side > 0 ? .15f : .31f;
                C col = mix(color, white, .30f * u);
                frozen.push_back(
                    {pos, .87f, k * power * g(.42, 1.5f), g(), g(-1, 1), g(0, TAU), col});
            }
        }
        stroke(a, b, .80f, .44f * power, white);
    };
    jewel({0, 12}, {0, 292}, 13, ice, 1.09f);
    jewel({0, 208}, {0, 337}, 15, C(.31, .85, 1.1), 1.05f);
    for (int a : {-1, 1}) {
        for (int k = 0; k < 3; k++) {
            float y = 138 + k * 47, w = 107 - 30 * k;
            V start{0, y}, end{a * w, y + .59f * w};
            jewel(start, end, 8.6f - k * 1.4f, k == 1 ? pink : ice, .94f);
            V ax = end - start;
            if (k == 0) {
                jewel(start + ax * .54f, start + ax * .54f + V{0, 54}, 4.3f, skyblue, 1);
                stroke(start + ax * .67f, end + V{a * 28.f, -12}, .84f, .34f, ivory);
            }
        }
        V edge{a * 62.f, 105};
        V pt{0, 73};
        stroke({0, 17}, edge, .99f, .39f, white);
        stroke(pt, edge, 1.11f, .41f, ivory);
        stroke({0, 127}, edge, .85f, .34f, skyblue);
        jewel({a * 18.f, 30}, {a * 49.f, 85}, 8.1f, pink, .75f);
        jewel({a * 67.f, 116}, {a * 89.f, 154}, 5.5f, ivory, .83f);
        stroke({0, 167}, {a * 35.f, 146}, .86f, .52f, skyblue);
    }
}
void iceFlower(Pic &p, float t) {
    if (t < .93f || t > 5.2f)
        return;
    float rise = ease((t - .97f) / 1.29f);
    float release = smooth(3.19f, 4.16f, t);
    float turn = 1.27f * (1 - rise) + .295f * (t - 2.2f) + .54f * release;
    V center{X, 405 + 116 * (1 - rise) + 6 * sinf(3 * t)};
    float path = smooth(.975f, 2.53f, t);
    float tilt = .55f * (1 - rise) + .20f * sinf(1.9f * t);
    float shine = smooth(.97f, 1.39f, t) * (1 - smooth(3.24f, 4.28f, t));
    float sparkle = bell((t - 2.26f) / .19f);
    p.bulb(X, center.y, 428, C(.12, .25, .49) * (.35f * shine));
    for (int s = 0; s < 6; s++) {
        float phi = pi * s / 3 + turn;
        auto projection = [&](V a) {
            V q = a.spin(phi);
            float z = q.x * sinf(tilt) * .0021f;
            q.x *= cosf(tilt);
            q = q * (1 / (1 + z));
            return q * (.96f + .025f * cosf(t * 3));
        };
        float side = .5f + .5f * cosf(2.3f * t + phi);
        for (auto &n : frozen) {
            float r = n.point.len() / 337;
            float m = ease((rise * 1.46f - .41f * r - .045f * n.vanish));
            float f = sat((t - 3.35f + .18f * r - .205f * n.vanish) * .80f);
            float a = 1 - smooth(.0f, .89f, f);
            if (a == 0 || m < .1f)
                continue;
            V v = projection(n.point);
            float breath = .5f + .5f * cosf(n.phi + t * 4.f);
            V pos = center + v * (m * (.39f + .61f * rise));
            if (f > 0)
                pos = pos + v.spin(n.z * 1.46f) * ((1 - cube(1 - f)) * 1.81f) +
                      polar(n.phi) * (f * 174) + V{0, sq(f) * 231};
            float pulse = bell((r - fract((t - 1.1f) * 1.33f)) / .115f);
            C c = mix(n.color, ivory, .29f * side);
            c *= n.shine * m * m * a *
                 (.45f + .44f * side + .38f * breath + sparkle * .31f + .78f * pulse +
                  .88f * spike(breath));
            if (n.vanish < .0021f && breath > .7f)
                p.glint(pos.x, pos.y, 10 + 14 * spike(breath), c * 1.25f, phi);
            else
                p.bulb(pos.x, pos.y, n.radius, c);
        }
        for (int m = 0; m < 5; m++) {
            V q = center + projection({0, 72.f + 59 * m}) * rise;
            float b = .5f + .5f * cosf(phi + t * 3 - m * .78f);
            p.glint(q.x, q.y, 13 + b * 10, white * ((.42f + b) * shine), turn);
        }
        V tip = center + projection({0, 338}) * rise;
        comet(p, tip, 10 + 7 * side, turn, skyblue, shine * (.38f + .52f * side));
    }
    // Two fine, inclined orbits with individually drifting motes.
    float so = band(1.21f, 2.19f, 3.25f, 4.13f, t);
    if (so > .001f) {
        Rand g{79812};
        for (int s : {-1, 1}) {
            C accent = s == 1 ? pink : skyblue;
            float tilt = .46f * s + .19f * sinf(1.5f * t + s);
            float radius = rise * (482 + 63 * release);
            for (int i = 0; i < 4230; i++) {
                float a = TAU * i / 4230 + 1.13f * t * s;
                float z = sinf(a);
                float weight = sq(.5f + .5f * cosf(a - t * s * 2.1f));
                float j = (i % 3 == 0 ? g.n() * 17 : 0);
                V loc = center + V{radius * cosf(a) + j, z * (132 + .23f * j) + j}.spin(tilt);
                float k = weight + .48f * spike(.5f + .5f * cosf(a - t * s * 2.1f));
                p.bulb(loc.x, loc.y, i % 3 == 0 ? g(.4f, 1.73f) : .81f,
                       accent * (so * (.06f + .51f * k) * (.63f + .31f * z)));
                if (i % 305 == 0)
                    p.glint(loc.x, loc.y, 14, ivory * (so * (.42f + weight)), tilt);
            }
        }
    }
    crystal(p, X, center.y, 70 * min(1.f, rise * 1.5f), turn, .89f * shine);
    comet(p, center, 44, turn, white, shine * .61f);
    pulse(p, center, pink, t - 3.467f, .71f);
    shower(p, center, t - 3.43f, 1.26f, 432, pink, ivory, 5730);
}
