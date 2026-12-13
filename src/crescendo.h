namespace eve {
void cascades(Pic &p, float t, bool reprise) {
    float start = reprise ? 41.56f : 22.54f;
    float dt = t - start;
    if (dt < 0 || dt > (reprise ? 8.14f : 4.84f))
        return;
    Rand rng{uint32_t(reprise ? 531538 : 382175)};
    float duration = reprise ? 5.17f : 1.24f;
    float warmth = band(42.45f, 44.81f, 48.1f, 50.77f, t);
    // Shower after shower spills outwards from specific tiers of the fir.
    for (int side : {-1, 1}) {
        for (int n = 0; n < 66; n++) {
            float k = n / 65.f;
            int tier = (n % 10);
            float h = reprise ? .047f + .099f * tier : .078f + .075f * tier;
            float emission = reprise ? .036f * n + .17f * tier + rng(-.18f, .15f)
                                     : .093f * tier + rng(-.03f, .15f);
            float reach = rng(.22f, 1.f);
            float x0 = (radius(h) * rng(.68f, .98f));
            float y0 = lerp1(Base, Top, h) + rng(-19, 19);
            float height = (reprise ? 118.f : 232.f) + rng(.36f, .92f) * (reprise ? 212.f : 342.f);
            float extent = (reprise ? 125.f : 280.f) + reach * (reprise ? 431.f : 626.f);
            float vel = rng(.64f, 1.14f);
            float wind = rng(-20, 20);
            float density = rng(.35f, .88f);
            float strength = rng(.48f, 1.05f);
            float tint = rng();
            C c = mix(C(1.25f, .43f, .066f), ivory, .08f + .86f * tint);
            if (reprise)
                c = mix(c, side < 0 ? skyblue : pink, .33f * (1 - warmth) + .03f * n / 66.f);
            float s = dt - emission;
            float tau = reprise ? 2.94f : 1.011f;
            if (s < 0 || s > 3.74f + tau)
                continue;
            Rand g{uint32_t(n * 96701u + 48317u + side * 933)};
            int samples = reprise ? 476 : 352;
            for (int i = 0; i < samples; i++) {
                float age = s - (i + g()) / samples * tau;
                float nu = g(), m = g(), phi = g(0, TAU), rnd = g(.57f, 1.52f),
                      scatter = g(.23f, 1);
                float dx = g.n(), dy = g.n();
                if (age < 0)
                    continue;
                float z = age * vel;
                float drag = (1 - expf(-z * 1.38f));
                float u = z * .99f;
                float x = x0 + extent * drag + dx * (2.63f + 17 * u) * scatter + wind * sinf(u * 3);
                float y = y0 - height * (.77f * u - .52f * u * u) + 123 * u * u +
                          dy * (2 + 15 * u) * scatter;
                float lum = smooth(0, .116f, u) * smooth(2.71f, .83f, u) * smooth(783, 690, y) *
                            smooth(30, 86, y) * smooth(961, 840, x);
                if (x > 963 || y > 785 || y < 0 || lum <= .002f)
                    continue;
                float strength0 =
                    density * lum * (.21f + .61f * sq(.51f + .49f * cosf(7 * t + phi))) * strength;
                C col = mix(c, white, .39f * m) * (strength0 * (reprise ? .87f : 1.08f));
                float xx = X + x * side;
                p.bulb(xx, y, rnd, col);
                if (i % 17 == 0)
                    p.glint(xx, y, 11, col * 1.53f, .22f);
                if (i % 6 == 0) {
                    float vx = side * (1 - drag) * extent * 1.38f,
                          vy = height * (1.04f * u - .77f) + 246 * u;
                    p.line(xx, y, xx - .015f * vx, y - .015f * vy, .73f, col * .66f);
                }
            }
        }
    }
}
void salute(Pic &p, float dt, bool last) {
    if (dt < 0 || dt > 4.89f)
        return;
    Rand g{uint32_t(last ? 329925 : 218813)};
    for (int j = 0; j < 11387; j++) {
        float q = g(), m = g(), w = g(.48f, 1.67f), a = g(0, TAU), d = g(.41f, 1.08f);
        float start = g(0, .82f), phi = g(0, TAU), n = g.n();
        float s = dt - start;
        if (s <= 0)
            continue;
        float radius = (1 - expf(-s * 2.21f)) * d;
        float y = (last ? Top : 520) + sinf(a) * radius * 429 + 52 * s * s + 43 * n * sqrtf(s);
        float x = X + cosf(a) * radius * 1103 + 37 * n * s;
        float k = band(0, .09f, 1.f, 3.94f, s) * smooth(792.f, 625.f, y) * smooth(0, 57, y);
        k *= .32f + .68f * smooth(113.f, 340.f, abs(x - X));
        if (k < .002f || x < 0 || x > W || y > 789)
            continue;
        float blink = .5f + .5f * cosf(s * 7.2f + phi);
        C c = mix(mix(sun, white, q), skyblue, .26f * m) *
              (k * (.14f + .48f * blink + .83f * spike(blink)));
        p.bulb(x, y, w, c);
        if (j % 17 == 0)
            p.bulb(x, y, w * 3.1f, c * .17f);
        if (j % 59 == 0)
            p.glint(x, y, 12 + 11 * blink, c, .14f);
    }
}
void seaShimmer(Pic &p, float t) {
    float k = band(22.62f, 23.65f, 27, 30, t) + smooth(37.6f, 41.f, t);
    if (k < .001f)
        return;
    Rand g{346053};
    for (int i = 0; i < 4651; i++) {
        float x = g(7, 1912);
        float y = g(686, 1085);
        float rad = g(.69f, 1.74f);
        float flash = spike(.5f + .5f * sinf(g(0, TAU) + t * g(1.58f, 5.26f)));
        float power = (.15f + .72f * flash) * (1 - smooth(709, 1157, y)) * .79f;
        float w = smooth(7, 260, abs(x - X)) * (.66f + .51f * bell((abs(x - X) - 366) / 222));
        float wave = 1 + 2 * bell((t - 48.28f - .0012f * abs(x - X) - .003f * (y - 715)) / .51f);
        float strong = k * power * w * wave;
        C c = mix(ivory, gold, g()) * strong;
        if (strong < .072f)
            continue;
        p.blob(x + 4 * sinf(t + y), y, rad * 2.71f, rad * .63f, c);
        if (i % 11 == 0)
            p.glint(x + 4 * sinf(t + y), y, 11, c * 1.32f, .05f);
    }
}
void radiance(Pic &p, float t) {
    float q = t - 48.07f;
    if (q < -.62f || q > 3.6f)
        return;
    float k = band(-.61f, .01f, .18f, 2.86f, q);
    Rand g{2468073};
    V star{X, Top};
    for (int i = 0; i < 165; i++) {
        float phi = g(-.33f, 3.47f) + .047f * q;
        float length = g(320, 1189);
        float r = g(2, 7);
        float strength = g(.008f, .043f) * k;
        C color = mix(white, gold, g()) * strength;
        V dir = polar(phi);
        for (int j = 0; j < 39; j++) {
            float f = (j + .01f) / 39;
            V v = star + dir * (length * f);
            p.bulb(v.x, v.y, (1 + 4.71f * f) * r, color * (1 - f));
        }
    }
}
} // namespace eve
void rainOfLight(Pic &p, float t) {
    eve::cascades(p, t, false);
    eve::cascades(p, t, true);
    eve::salute(p, t - 22.6f, false);
    eve::salute(p, t - 48.02f, true);
    eve::seaShimmer(p, t);
    eve::radiance(p, t);
}
void culmination(Pic &p, float t) {
    if (t >= 20.01f && t < 25.8f) {
        float height = band(20.19f, 21.96f, 22.56f, 23.61f, t);
        float dim = band(20.09f, 20.37f, 23.41f, 23.77f, t);
        // The last light runs down the central stem; its reflection lights all the branches in
        // turn.
        V spot{X, Top + 649 * height};
        if (dim > .001f) {
            comet(p, spot, 22, .23f, ivory, dim);
            crystal(p, spot.x, spot.y, 39, .16f, dim);
            p.blob(X, spot.y - 34, 1.21f, 91, ivory * (.42f * dim));
        }
        float d = t - 22.605f;
        pulse(p, {X, 741}, ivory, d, .91f);
        float hot = bell(d / .183f);
        p.blob(X, 571, 19, 269, gold * (hot * .44f));
        p.blob(X, 683, 273, 68, ivory * (hot * .41f));
        if (d > 0) {
            float u = sat(d / 1.18f);
            float yy = lerp1(748.f, Top, u);
            float decay = band(0, .16f, .86f, 1.33f, d);
            p.blob(X, yy, 86 + 218 * (1 - u), 57, gold * (.34f * decay));
            p.blob(X, yy, 115 + 513 * (1 - u), 1.36f, ivory * (.66f * decay));
        }
    }
    if (t > 37.7f) {
        pulse(p, {X, Top}, ivory, t - 40.64f, .52f);
        shower(p, {X, Top}, t - 40.61f, 1.57f, 338, sun, ivory, 3451);
        pulse(p, {X, Top}, ivory, t - 48.08f, .64f);
    }
}
