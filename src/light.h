void perspective(Pic &p, float t) {
    // Near-field snow and debris catch the light from a short outward impulse.
    for (float birth : {.52f, 1.87f, 8.35f, 15.41f, 22.57f, 40.67f, 48.07f}) {
        float dt = t - birth;
        if (dt < .0f || dt > 1.60f)
            continue;
        float intensity = band(.0f, .12f, .47f, 1.43f, dt);
        Rand rnd{731191};
        V origin = {X, birth < 1                  ? 123.f
                       : birth < 3                ? 756.f
                       : birth < 16 || birth > 35 ? 103.f
                                                  : 525.f};
        intensity *= birth < 1 ? .77f : birth < 2 ? .41f : .56f;
        for (int i = 0; i < 1124; i++) {
            float phi = rnd(0, TAU), d = rnd(.23f, 1.32f), r = rnd(.35f, 1.4f);
            float z = d * .58f;
            float dist = (.057f + dt) * 1100 * d * 1.28f;
            float l = (dt + .057f) * (14 + 20 * d) * r;
            V dir = polar(phi);
            V q = origin + dir * dist;
            if (q.x < -50 || q.x > 1970 || q.y < -50 || q.y > 1130)
                continue;
            float f = intensity * smooth(50, 430, dist);
            float sparkle = .5f + .5f * cosf(dt * 12 + i);
            C c =
                mix(skyblue, ivory, .5f + .5f * cosf(1.3f * i)) * ((.27f + .53f * sq(sparkle)) * f);
            float a = 1 + 2 * d * dt;
            if (i % 13 == 0)
                p.bulb(q.x, q.y, 4 * a, c * .244f);
            else {
                float s = l * .38f;
                for (int j = 0; j < s; j++) {
                    float k = j / s;
                    V v = q - dir * (k * l);
                    p.bulb(v.x, v.y, r * a, c * ((1 - k) * .59f));
                }
            }
        }
    }
}
void starsweep(Pic &p, float t) {
    if (t > 18.9f)
        return;
    Rand rnd{177633};
    for (int n = 0; n < 174; n++) {
        int side = n % 2 == 0 ? 1 : -1;
        float birth = n < 34 ? rnd(-.62f, .33f) : n < 56 ? rnd(1.08f, 2.55f) : rnd(9.59f, 17.78f);
        float speed = rnd(418, 1050), r = rnd(.42f, 1.31f);
        V start = {X + side * rnd(670, 1390), rnd(-296, 209)};
        float angle = rnd(.27f, 1.08f);
        V dir = {-side * cosf(angle), sinf(angle)};
        float age = t - birth, life = rnd(.72f, 1.42f);
        if (age < 0 || age > life)
            continue;
        V pos = start + dir * (age * speed);
        float k = (n % 8 == 0 ? .82f : .37f) * sq(r) * band(0, .11f, life * .52f, life, age) *
                  smooth(270, 501, abs(pos.x - X)) * smooth(593, 355, pos.y);
        if (k < .003f)
            continue;
        C c = mix(side == 1 ? pink : skyblue, white, .32f);
        for (int j = 0; j < 210; j++) {
            float u = j / 210.f;
            V q = pos - dir * (u * (92 + speed * .12f));
            p.bulb(q.x, q.y, r * .81f, c * (k * sq(1 - u) * .51f));
        }
        p.bulb(pos.x, pos.y, 3 * r, c * (.49f * k));
        if (n % 3 == 0)
            p.glint(pos.x, pos.y, 11 * r, c * k);
    }
}
void stream(Pic &p, float t) {
    float u = band(14.88f, 15.5f, 15.61f, 17.24f, t);
    float a = band(22.21f, 22.59f, 22.72f, 25.84f, t);
    float third = .29f * band(19.32f, 19.94f, 21.12f, 21.91f, t);
    float amp = u + a + .63f * third;
    if (amp < .002f)
        return;
    V center{X, third > 0 ? 463.f : 119.f};
    for (int j = 0; j < 326; j++) {
        float phi = j * 2.399963f + t * .119f;
        float length = 315 + 278 * cosf(17.1f * j + t * 1.33f);
        V d = polar(phi);
        float lum = amp * (.012f + .024f * sq(sinf(j * 134.f))) *
                    (.55f + .33f * cosf(j * 6.98f + t * 3.18f));
        C c = mix(blue, ivory, a + .3f * third) * lum;
        for (int i = 0; i < 26; i++) {
            float u = i / 26.f;
            V l = center + d * (length * u), r = center + d * (length * (u + 1.f / 26));
            float w = 1.6f + u * 6;
            p.line(l.x, l.y, r.x, r.y, w, c * sq(1 - u));
        }
    }
}
V returnPath(float u, int side) {
    V q = curve({18, 153}, {148, 478}, {901, 482}, {606, 901}, sat(u));
    return {X + side * q.x, q.y};
}
void reprise(Pic &p, float t) {
    if (t < 25.27f)
        return;
    for (int side : {-1, 1}) {
        float dt = t - 25.54f - side * .24f;
        float u = smooth(.0f, 2.48f, dt);
        if (u <= 0)
            continue;
        float final = smooth(.83f, 1, u);
        float phi = dt * 9 + side;
        float fade = smooth(.0f, .20f, u);
        C hue = side == 1 ? pink : skyblue, edge = side == 1 ? ivory : cyan;
        V pos = returnPath(u, side) + V{6 * sinf(dt * 2.4f), 9 * sinf(dt * 2.83f)} * final;
        float tilt = side * (.43f * cosf(u * 3.7f) + .10f * sinf(t * 2));
        float dihedral = .25f + .76f * cosf(phi * (1 - .035f * final));
        float size = .353f * (.76f + .22f * u) * fade;
        for (int lr : {-1, 1}) {
            for (int i = 0; i < butterfly.size(); i += 2) {
                auto &b = butterfly[i];
                float a = dihedral + .003f * b.p.y;
                float z = b.p.x * sinf(a);
                V q = pos + V{b.p.x * lr * cosf(a) + z * .21f, b.p.y + .18f * z}.spin(tilt) * size;
                C light = mix(hue, edge, b.hue * .50f);
                p.bulb(q.x, q.y, .54f, light * (b.light * .59f * fade));
            }
        }
        comet(p, pos, 9, tilt, hue, .86f * fade);
        float tail = fade * (1 - smooth(1.66f, 2.8f, dt));
        if (tail > .003f)
            for (int i = 0; i < 912; i++) {
                float v = i / 912.f;
                V q = returnPath(u - .47f * v, side) +
                      polar(i * 3.8f) * (v * (7 + 14 * cosf(i * 17.71f)));
                p.bulb(q.x, q.y, .85f,
                       hue * (.71f * tail * (1 - v) * smooth(.0f, .10f, u - .47f * v)));
            }
    }
}
