namespace show {
void fan(Pic &p, float t) {
    float strength = band(14.37f, 15.83f, 20.19f, 21.7f, t);
    if (strength < .001f)
        return;
    // A woven, translucent ribbon with a curved and luminous hem. The rear turns are occluded.
    for (int i = 0; i < 3110; i++) {
        float u = i / 3109.f;
        float h = u;
        float a = TAU * 3.37f * h - 1.59f * t + .31f * sinf(9 * u - 1.67f * t);
        float d = .5f + .5f * cosf(a);
        float depth = smooth(.13f, .68f, d);
        float size = radius(h) * (1.064f + .088f * cosf(11 * h - 1.54f * t)) + 11;
        float lit = strength * smooth(-.3f, .04f, h - .23f * (t - 20.21f)) * smooth(1.f, .91f, h);
        lit *= smooth(0, .23f, 1.21f * (t - 14.6f) - h) * smooth(.0f, .03f, h);
        float brightness = lit * (.13f + .87f * depth);
        float taper = powf(1 - h, .79f) * smooth(0, .058f, h);
        float p1 = sinf(a), p2 = cosf(a);
        float y = lerp1(Base, Top, h) + size * .102f * p2;
        float q = sin(t * 1.99f + u * 18);
        float tw = .71f * cosf(a * 1.7f + t * 3.21f);
        C hue = mix(C(1.22, .09, .34), C(.28, .22, 1.32), .5f + .46f * q);
        float speed =
            max(.09f, hypotf(.00702f * p2 * size - .16f * p1, .206f + .00059f * p1 * size));
        for (int k = 0; k <= 28; k++) {
            float v = k / 28.f - .5f;
            float sag = 56 * taper * v;
            float x = X + p1 * (size + sag * tw) + sag * tw * .25f;
            float yy =
                y + sag * (.83f + .32f * q) + sag * .45f * sinf(a * 2.7f + t * 3.1f + v * 2.9f);
            float power = speed * brightness;
            if (k % 28 == 0) {
                p.bulb(x, yy, 1.16f, mix(hue, ivory, .73f) * (.52f * power));
                p.bulb(x, yy, 6, hue * (.067f * power));
                if (i % 69 == 0)
                    p.glint(x, yy, 16, white * (brightness * .68f), .26f);
            } else {
                float hot =
                    .04f + .109f * bell((v + .42f) / .09f) + .086f * bell((v - .33f) / .064f);
                p.bulb(x, yy, 1.31f, mix(hue, pink, v + .5f) * (hot * power));
            }
        }
    }
}
void jewels(Pic &p, float t) {
    float alive = band(25.1f, 29.89f, 38.81f, 41.56f, t);
    float late = .69f * smooth(47.19f, 49.35f, t);
    if (alive + late > .005f)
        decor(p, 9.85f + 1.12f * (t - 25.22f), alive + late);
    // A string of pearl lights hangs from each pair of branch tips.
    float st = alive + .48f * smooth(39.33f, 45.f, t);
    if (st < .002f)
        return;
    for (int k = 0; k < 7; k++) {
        float h = .061f + .125f * k;
        float len = radius(h);
        float a = t * .164f + 2.13f * k;
        float n = 9 - k * .56f;
        float power = st * smooth(24.2f + 3 * h, 27.f + 2.6f * h, t);
        for (int i = 0; i < 560; i++) {
            float phi = i * pi / 558 - 1.568f;
            float u = fract((phi - a) / TAU * n);
            float underneath = 4 * u * (1 - u);
            float size = (1 - .62f * h);
            float x = X + len * sinf(phi) * (.967f - .05f * underneath);
            float y =
                lerp1(Base - 28, Top, h) + cosf(phi) * .10f * len + size * (64 * underneath - 15);
            float d = .26f + .74f * cosf(phi);
            float hot = .5f + .5f * cosf(5 * a - 11 * phi + k);
            float light = d * power * (.37f + .62f * hot);
            p.bulb(x, y, .73f, ivory * (light * .47f * size));
            if (i % 11 == 0) {
                p.bulb(x, y, 2.14f, ivory * (light * 1.65f));
                p.bulb(x, y, 6, sun * (.28f * light));
            }
            if (i % 55 == 0)
                p.glint(x, y, 15, ivory * (.69f * light));
        }
    }
}
void river(Pic &p, float t, bool home) {
    float start = home ? 36.84f : 23.44f;
    float span = home ? 4.19f : 7.31f;
    if (t < start || t > start + span)
        return;
    Rand g{uint32_t(home ? 3111 : 8476)};
    for (int s : {-1, 1}) {
        for (int i = 0; i < 16036; i++) {
            float place = g(.27f, 1.0f);
            float stamp = g(.0f, home ? .82f : 2.46f);
            float turn = g(), seed = g(), width = g(.44f, 1.52f), phase = g(0, TAU);
            float dx = g.n(), dy = g.n();
            float layer = (i % 8) / 7.f;
            float along = t - start - stamp;
            float birth =
                home ? start + .10f * (i % 8) + 2.17f * stamp : start + stamp + .67f * place;
            float duration = home ? min(40.67f - birth - .21f * turn, 1.75f + 1.0f * seed)
                                  : 2.31f + 1.48f * place;
            float u = (t - birth) / duration;
            if (u < 0 || u > 1)
                continue;
            float v = home ? u : 1 - u;
            V b = {X + s * (259 + 700 * place), 594 + 64 * dx};
            V top = home ? V{X, Top} : V{X + s * 227 * turn, 229 + 405 * layer};
            V q = curve(b, {X + s * (943 + 125 * layer), 589 - 511 * layer},
                        {X + s * (635.f - 112.f * layer), 76 + 341 * layer}, top, v);
            float ws = home ? 5 + 31 * turn : 14 + 58 * turn;
            float power =
                band(0, .12f, .88f, 1, u) * (.23f + .62f * sq(.5f + .5f * sinf(t * 5.13f + phase)));
            q.x += (7 * cosf(phase + u * 5) + ws * dx) * sinf(pi * v);
            q.y += (ws * dy + 10 * sinf(t * 1.21f + phase)) * sinf(pi * v);
            C c = mix(home ? gold : ivory, home ? white : gold, seed) * power;
            p.bulb(q.x, q.y, width, c * (home ? .39f : .65f));
            if (i % 45 == 0) {
                p.bulb(q.x, q.y, width * 5, c * .13f);
                p.glint(q.x, q.y, 16, c * 1.21f, .13f);
            }
        }
    }
}
void tracers(Pic &p, float t) {
    if (t > 7.63f)
        return;
    Rand g{84182};
    // The outer particles travel into the helix, initially along paths nearly parallel to the
    // water.
    for (int i = 0; i < 13265; i++) {
        float h = g(.0f, .91f), ax = g(.23f, 1.f), a = g(.0f, TAU), angle = g(), r = g(.56f, 1.69f);
        float dx = g.n(), dy = g.n();
        float begin = 1.91f + (when(h) - 2.13f) / 1.13f;
        float age = begin - t;
        float s = i % 2 ? -1.f : 1.f;
        if (age < 0 || age > 1.88f)
            continue;
        float u = age / 1.88f;
        float v = 1 - cube(1 - u);
        auto pt = flight(h);
        V q = curve({pt.x, pt.y}, {X + s * 581, 564 - 433 * h}, {X + s * 673, 211 + 437 * ax},
                    {X + s * (687 + ax * 418), 828.f - 925 * angle}, u);
        q.x += dx * (16 + 67 * u);
        q.y += dy * (9 + 97 * u);
        float k =
            .65f * band(.02f, .24f, 6.2f, 7.57f, t) * smooth(1, .54f, u) * smooth(.0f, .25f, u);
        C c = mix(pine::silver, ivory, angle) * k;
        p.bulb(q.x, q.y, r, c * (.52f + .33f * sinf(a + 4 * t)));
        if (i % 7 == 0)
            p.line(q.x, q.y, q.x + s * 14, q.y - 4, .78f, c * .38f);
        if (i % 29 == 0)
            p.glint(q.x, q.y, 14, c, .29f);
    }
}
} // namespace show
void rainOfLight(Pic &, float);
void culmination(Pic &, float);
void background(Pic &p, float t) {
    rainOfLight(p, t);
    starsweep(p, t);
    if (t < 3.f) {
        pulse(p, {X, Top}, white, t - .54f, .51f);
        shower(p, {X, Top + 115}, t - .53f, 1.62f, 503, skyblue, ivory, 3526);
        pulse(p, {X, 758}, skyblue, t - 1.84f, .49f);
    }
    if (t > 19.72f && t < 22.9f) {
        float darkness = band(20.93f, 22.22f, 22.52f, 22.85f, t);
        for (auto &c : p.rgb)
            c *= 1 - .76f * darkness;
    }
    show::river(p, t, false);
    show::river(p, t, true);
    show::tracers(p, t);
}
void foreground(Pic &p, float t) {
    show::jewels(p, t);
    show::fan(p, t);
    if (t < 1.84f && t > .46f) {
        float u = smooth(.56f, 1.66f, t);
        float y = lerp1(Top, 750, u);
        float k = band(.528f, .731f, 1.53f, 1.713f, t);
        crystal(p, X, y, 57, 1.047f * u, k);
        comet(p, {X, y}, 23, 0, white, k);
        p.blob(X, y - 77 * u, 2.31f, 68, skyblue * (k * .61f));
    }
    if (t < 12.f) {
        pulse(p, {X, Top}, white, t - 8.34f, .46f);
        shower(p, {X, Top + 6}, t - 8.34f, 1.89f, 425, skyblue, white, 4390);
    }
    if (t > 15.18f && t < 18.4f)
        shower(p, {X, Top + 70}, t - 15.4f, 1.61f, 361, pink, ivory, 2340);
    culmination(p, t);
}
