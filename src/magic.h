constexpr float turns = 5.6f;
struct Path {
    float x, y, z;
};
float when(float h) {
    return 2.13f + 7.27f * (.155f * sqrtf(h) + .845f * (1.29f * h - .29f * h * h));
}
float heightAt(float t) {
    float lo = 0, hi = 1;
    if (t < 2.13f)
        return 0;
    if (t > 9.4f)
        return 1;
    for (int k = 0; k < 18; k++) {
        float m = (hi + lo) * .5f;
        if (when(m) < t)
            lo = m;
        else
            hi = m;
    }
    return (lo + hi) * .5f;
}
float radius(float h) {
    return R * powf(sat(1.f - h), 1.135f);
}
Path flight(float h, float bias = 0, float shift = 0) {
    float a = TAU * (turns * h + .035f * sinf(h * 5 * pi)) + bias;
    float r = radius(h) + shift, z = cosf(a), x = r * sinf(a);
    float curve = 1 - .095f * h;
    return {X + x, lerp1(Base, Top, h) + r * (.109f * z - .052f * sinf(a)) * curve, z};
}
void crystal(Pic &p, float x, float y, float r, float angle, float shine) {
    float ca = cosf(angle), sa = sinf(angle);
    int d = r + 3;
    for (int i = max(0, int(x - d)); i < min(W, int(x + d + 1)); i++)
        for (int j = max(0, int(y - d)); j < min(H, int(y + d + 1)); j++) {
            C c{};
            for (float oy : {-.25f, .25f})
                for (float ox : {-.25f, .25f}) {
                    float dx = i - x + ox, dy = j - y + oy;
                    float u = (dx * ca + dy * sa) / r, v = (-dy * ca + dx * sa) / r;
                    float a = atan2f(u, -v), aq = floorf(.5f + a * 3 / pi), phi = a - aq * pi / 3;
                    float len = hypotf(u, v), f = len * (cosf(phi) + abs(sinf(phi)) * 3.71f);
                    if (f < 1) {
                        float ridge = cosf(aq * 2.84f + angle * 1.8f + .9f + (phi > 0 ? 2 : 0));
                        C facet = mix(C(.20, .43, .78), C(.91, 1, 1.08), .5f + .5f * ridge);
                        float intensity = .66f + .6f * len;
                        float rim = smooth(.878f, .98f, f) + .86f * bell((f - .61f) / .032f) +
                                    .58f * bell(len * phi * r / 1.2f);
                        if (f < .57f)
                            facet = mix(facet, white, .7f);
                        c += facet * intensity + white * (rim + .1f + .5f * bell((len) / .24f));
                    } else if (f < 1.07f)
                        c += skyblue * (1 - (f - 1) * 14);
                }
            p(i, j) += c * (shine * .197f);
        }
}
void mainstar(Pic &p, float t, float h, float factor) {
    float start = smooth(2.05, 2.97, t), end = smooth(9.02, 9.46, t);
    float phase = 1.8f * t - 1.0f;
    float pulse = .5f + .5f * sinf(phase * 1.96f);
    float flash = bell((t - 9.44f) / .245f) + .44f * bell((t - 2.16f) / .18f);
    Path pt = flight(h);
    float x = pt.x, y = pt.y;
    float r =
        (43 + 6.2f * pulse) * (1 - start) + 30 * start + end * (30 + 2.5f * pulse) + 10 * flash;
    float k = (.92f + flash * .91f + .25f * pulse) * factor;
    r *= sqrtf(factor);
    if (r < .5f)
        return;
    float spin = lerp1(.11f * sinf(phase), TAU * h, start);
    spin = lerp1(spin, TAU, end);
    p.bulb(x, y, r * 2.28f, C(.062, .20, .44) * (.78f * k));
    p.bulb(x, y, r * .72f, C(.16, .39, .71) * (.63f * k));
    p.bulb(x, y, r * .37f, skyblue * ((.27f + .55f * flash) * factor));
    crystal(p, x, y, r, spin, k);
    p.glint(x, y, r * .81f, white * ((1.78f + .37f * pulse) * factor), spin);
    for (int j = 0; j < 6; j++) {
        float a = spin + j * pi / 3;
        float q = x + r * sinf(a), w = y - r * cosf(a);
        p.bulb(q, w, r * .073f,
               white * (.19f + .54f * flash + .58f * spike(.5f + .5f * cosf(j * 2.37f - t * 3))));
        p.line(q, w, x + r * 1.5f * sinf(a), y - 1.5f * r * cosf(a), .82f,
               white * (.075f + .33f * flash));
    }
    float st = (1 + flash * 3) * factor;
    p.blob(x, y, r * (1.95f + flash * 2), .84f, skyblue * ((.42f + .22f * pulse) * st));
    p.blob(x, y, r * 2.4f, 4.4f, blue * .19f * st);
    p.blob(x, y, .90f, r * 1.85f, white * (.23f * st));
    if (flash > .01f) {
        p.bulb(x, y, 156, skyblue * (flash * .38f));
        p.glint(x, y, 236, white * (flash * 1.13f), .64f);
        p.glint(x, y, 281, white * (flash * 1.05f), -.24f);
    }
}
// Light caught in the needles, swept into place by the passing star.
struct Particle {
    float x, y, z, birth, r, k, phase, freq, wx, wy, kind;
    C color;
};
vector<Particle> tree;
void maketree() {
    Rand rng{338366};
    for (int layer = 0; layer < 15; layer++) {
        float ht = .011f + .0642f * layer, rr = radius(ht);
        int count = roundf(10 + 23.f * sqrtf(1 - ht));
        for (int i = 0; i < count; i++) {
            float angle = (i + rng(-.36, .36)) * TAU / count + layer * .64f;
            float rad = rr * rng(.84f, 1.025f) * (.958f + .04f * cosf(i * 2.4f));
            float up = 24 + 64 * powf(1 - ht, .6f);
            float yaw = rng(-.24f, .24f), drop = rng(-10, 12) * sqrtf(1 - ht);
            int n = 19 + rad * .16f;
            auto pos = [&](float u, float off, float rise) {
                float a = angle + yaw * u;
                float z = (rad * u * cosf(a) - off * sinf(a));
                float x = (rad * u * sinf(a) + off * cosf(a));
                float y = lerp1(Base, Top, ht) - up * powf(1 - u, 1.45f) + .122f * z + drop * u -
                          6 * powf(u, 10.f) - rise;
                return Path{X + x, y, z};
            };
            for (int l = 0; l < n; l++) {
                float u = .16f + .84f * sqrtf((l + .5f) / n);
                int sub = l % 4 == 0 ? 7 : 3;
                float sgn = (l & 1) ? 1 : -1;
                float width = (rad * .12f + 4) * (.26f + .74f * (1 - u)) * rng(.65f, 1.35f);
                for (int j = 0; j < sub; j++) {
                    float a = j / float(sub);
                    auto pt =
                        pos(min(1.f, u + (1 - u) * a * .14f), a * sgn * width, a * width * .33f);
                    pt.x += rng.n() * (j == 0 ? .8f : 2.f);
                    pt.y += rng.n() * 1.55f;
                    float deep = .5f + .5f * pt.z / rr;
                    float k = rng(.08f, .46f) * (.21f + .79f * deep * deep);
                    float r = rng(.47f, 1.29f), kind = 0;
                    C c = mix(C(.05, .48, .95), C(.37, .92, 1.07), rng());
                    if (l % 3 == 0)
                        c = mix(c, white, .35f);
                    float light = rng();
                    if (light < .058f) {
                        kind = 1;
                        k = rng(.41f, 1.32f) * (.29f + .78f * deep);
                        r = rng(.74f, 1.82f);
                        c = mix(skyblue, white, rng());
                    }
                    if (light < .0095f) {
                        kind = 2;
                        k = rng(.72f, 1.8f) * (.21f + .95f * deep);
                        r = rng(1.05f, 2.45f);
                        c = rng() < .77f ? ivory : cyan;
                    }
                    if (light < .002f) {
                        kind = 3;
                        k = rng(.77f, 1.73f) * (.37f + .84f * deep);
                        r = rng(1.1f, 1.9f);
                        c = rng() < .5f ? ivory : white;
                    }
                    float birth = when(ht * .976f) + rng(.025f, .58f) +
                                  .22f * (.5f - .5f * cosf(angle - .9f));
                    float dr = rng(62, 216);
                    tree.push_back({pt.x, pt.y, pt.z, birth, r, k, rng(0, TAU), rng(1.1f, 4.2f),
                                    dr * sinf(angle) + rng.n() * 23, rng(-63, 64), kind, c});
                }
            }
        }
    }
}
void ribbon(Pic &p, float t, float hh, float factor, float goldness) {
    if (hh <= 0)
        return;
    // The first filament marks the trajectory, the others braid around it.
    int steps = 8400;
    int end = ceilf(steps * hh);
    float vibrate = .5f + .5f * sinf(t * 2.27f);
    for (int i = 0; i < end; i++) {
        float h = min(hh, (i + .5f) / steps), age = t - when(h);
        auto q = flight(h);
        auto z = flight(h + 1.f / steps);
        float ds = hypotf(z.x - q.x, z.y - q.y);
        float front = smooth(-.54f, .57f, q.z);
        float trail = expf(min(0.f, -age * 2.3f));
        float head = bell(age / .09f);
        float lit = smooth(0, 1.4f, age);
        float strength = lerp1(.82f, .049f + .85f * front, lit);
        float tail = (1 + trail * 1.18f) * strength;
        float scale = 1 - .31f * h;
        float sw = smooth(2.1f, 2.71f, t);
        float w = (.8f + sw * .85f + .54f * trail + .14f * vibrate) * scale;
        float wave = 1 + .18f * sinf(24 * h - t * 2.9f) +
                     .50f * bell((fract(1.43f * h - t * .27f) - .5f) / .082f);
        float edge = smooth(0, .008, h) * smooth(1, .95, h);
        float d = ds * edge * tail * wave * factor;
        p.bulb(q.x, q.y, w, mix(white, ivory, goldness) * (d * (1.06f + head * .57f) / w));
        p.bulb(q.x, q.y, 5.8f * scale, mix(skyblue, gold, goldness) * (d * .041f / scale));
        if ((i & 3) == 0)
            p.bulb(q.x, q.y, 14.7f * scale, mix(blue, gold, goldness) * (d * .026f / scale));
        for (int j = 0; j < 3; j++) {
            float bias = TAU * j / 3 + 122 * h + 1.2f * sinf(h * 17 - t * 1.32f) + t * .73f;
            float oa = (4 + 3.8f * cosf(h * 47 - j * 6.8f)) * (1 + trail) * scale;
            float delta = cosf(bias) * oa;
            float xx = q.x + delta * (z.y - q.y) / (ds + .002f),
                  yy = q.y - delta * (z.x - q.x) / (ds + .002f);
            p.bulb(xx, yy, .69f,
                   mix(white, mix(cyan, ivory, goldness), j * .21f) * (d * (.27f + .49f * trail)));
        }
    }
}
void magicDust(Pic &p, float t, float h, float factor) {
    Rand g{190099};
    for (int i = 0; i < 22400; i++) {
        float u = g();
        float age = t - when(u);
        float size = g(.29f, 1.59f);
        float vel = g(.39f, 1.8f);
        float xoff = g.n(), yoff = g.n(), ang = g(0, TAU), f = g(1.9f, 6.1f);
        float bright = sq(g());
        bool loose = i % 5 < 2;
        if (age < 0 || (age > 2.25f && loose))
            continue;
        auto q = flight(u);
        float burst = 1 - expf(-age * 3);
        float wave = .5f + .5f * sinf(ang + t * f);
        float amp = loose ? 1.45f * (1 - smooth(.2f, 2.25f, age))
                          : (.13f + smooth(-.89f, .67f, q.z) * .87f) * (.70f + .31f * wave);
        amp *= factor;
        if (!loose)
            amp *= .88f - .45f * u;
        float width =
            loose ? (4 + age * 26 * vel) : ((1 - .56f * u) * (2.9f + 14 * bright) * burst);
        float x = q.x + (xoff + (wave - .5f) * .25f) * width;
        float y = q.y + yoff * width + (loose ? (age * age * 18) : 1.3f * cosf(ang + .4f * t));
        C c = mix(skyblue, white, .65f * wave) *
              ((.22f + .35f * bright + .39f * wave + .74f * spike(wave)) * amp);
        p.bulb(x, y, size, c);
        if (i % 41 == 1)
            p.glint(x, y, 4 + 10 * spike(wave), c, .55f * sinf(ang));
    }
    for (int i = 0; i < 720; i++) {
        float xoff = g.n(), yoff = g.n(), phase = g(0, TAU);
        float stage = g(.0, .62f), w = g(.31f, 1.34f);
        float life = t - stage;
        float k = (1 - smooth(2.2f, 3.93f, t)) * (.17f + spike(.5f + .5f * cosf(t * 3 + phase)));
        float x = X + xoff * (91 + 38 * smooth(1.93f, 3.55f, t)) + 8 * cosf(t * .86f + phase),
              y = 729 + 44 * yoff + 10 * sinf(phase + t * .83f) - life * 5;
        if (k > .01f) {
            p.bulb(x, y, w, white * k);
            if (i % 26 == 0)
                p.glint(x, y, 9, white * k, .23f);
        }
    }
    float a = t - 9.35f;
    if (a > 0 && a < 2.3f) {
        for (int i = 0; i < 1190; i++) {
            float rad = (1 - expf(-a * 2)) * g(40, 249) * g(), ang = g(0, TAU);
            float x = X + rad * cosf(ang), y = Top + rad * sinf(ang) + 26 * sq(a);
            float v = .5f + .5f * sinf(t * g(3, 8) + ang * 7);
            float amp = (1 - smooth(.22f, 2.3f, a)) * (.18f + .79f * v);
            p.bulb(x, y, g(.47f, 1.73f), mix(white, ivory, g()) * amp);
        }
    }
}
