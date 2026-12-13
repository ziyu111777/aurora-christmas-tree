void mirror(Pic &p, float t) {
    Pic a(W / 2, H / 2);
    a.down(p);
    a.blur();
    Pic b(W / 4, H / 4);
    b.down(a);
    b.blur();
    for (int j = 790; j < H; j++) {
        float h = j - 790, v = h / 290.f;
        float fade = smooth(0, 19, h) * (1 - smooth(12, 364, h)) *
                     (1 - .65f * smooth(47.8f, 49.84f, t) * smooth(27, 116, h));
        float scale = .89f + .0029f * h;
        for (int i = 0; i < 1920; i++) {
            float x = i - X;
            float m = 111 * logf(1 + h * .01f);
            float n = noise(x * .026f / scale, m * 1.21f + t * 1.46f);
            float r = noise(x * .006f / scale + 5, m * .53f + t * .86f) + .45f * n;
            float y = 794 - h * (1.48f + v * .83f) + (h * .43f + 13) * r + 8 * n;
            float sx = i + (4 + h * .153f) * n;
            C sample =
                mix(a.sample(.5f * sx, .5f * y), b.sample(.25f * sx, .25f * y), .52f + .48f * v);
            float bright = sat(sample.mx() * 3.4f - .89f);
            p(i, j) +=
                sample * ((1 - .17f * smooth(29.4f, 32.f, t)) * (.46f + .092f * n + .32f * sq(r)) *
                          fade * bright * (1 - smooth(865, 1100, abs(x))));
        }
    }
}
void water(Pic &p, float t) {
    float h = smooth(1.4, 7.6, t);
    float power = .18f + .47f * h + .7f * bell((t - 1.8f) / .64f) +
                  .75f * bell((t - 8.39f) / .96f) + .55f * bell((t - 22.6f) / .66f);
    power *= 1 - .86f * smooth(20.2f, 22.37f, t) * smooth(22.79f, 22.43f, t);
    C waterColor = mix(skyblue, ivory, smooth(18.65f, 22.9f, t));
    p.blob(X, 797, 162 + 119 * power, 12, waterColor * (.15f * power));
    p.blob(X, 796, 96 + 162 * power, 1.43f, waterColor * (.26f * power));
    p.blob(X, 798, 340, 31, C(.035, .11, .22) * power);
    // A first echo at lift-off and a second set of waves as the last ornaments illuminate.
    for (int i = 0; i < 38; i++) {
        float birth = i < 4    ? -.54f + i * .73f
                      : i < 8  ? 8.29f + (i - 4) * .31f
                      : i < 12 ? 15.34f + (i - 8) * .42f
                      : i < 17 ? 22.56f + (i - 12) * .39f
                      : i < 25 ? 26.14f + (i - 17) * 1.46f
                               : 38.3f + (i - 25) * 1.07f;
        float dt = t - birth;
        if (dt < 0 || dt > 4.8f)
            continue;
        float radius = (i < 8 ? 32 : 96) +
                       (i < 4   ? 490
                        : i < 8 ? 335
                                : 277) *
                           dt -
                       (i < 4 ? 42 : 21) * dt * dt;
        float k = (i < 3 ? .74f : 1.f) * smooth(0, .20f, dt) * (1 - smooth(1.07, 4.52, dt));
        float sd = 1.17f + dt * .37f;
        float asp = .083f;
        int bound = min(int(radius + 70), 960);
        for (int x = 960 - bound; x < 960 + bound; x++) {
            float u = (x - X) / radius;
            float y0 = sqrtf(max(0.f, 1 - u * u)) * radius * asp;
            for (int j = 0; j <= 1; j++) {
                float v = (j ? 1 : -1);
                float f =
                    (.51f + .28f * noise(x * .013, t + j * 7) + .13f * noise(x * .041, t * 2)) * k *
                    .84f;
                float bloom = asp * radius;
                float thickness = sd * .97f;
                C c = mix(waterColor, white, .28f + u * u * .60f) * (f * (j ? 1 : .36f));
                float displace = .51f * noise(x * .028f, t * 1.73f + j * 7);
                for (int dy = max(j, int(y0 - 24)); dy < y0 + 25; dy++) {
                    float s = dy / bloom;
                    float delta = (sqrtf(u * u + s * s) - 1) * bloom /
                                  sqrtf(.051f + u * u * asp * asp + s * s);
                    float d = (delta - displace) / thickness;
                    float q = bell(d) + .209f * bell(d * .255f);
                    if (i % 3 == 0)
                        q += .315f * bell(d * 1.12f - 3.45f);
                    p(x, 798 + v * dy) += c * q;
                }
            }
        }
    }
    Rand g{7737};
    for (int i = 0; i < 1300; i++) {
        float phase = g(0, TAU), k = g(.3f, 1.37f), amp = g(.28, 1);
        float y = 799 + g.n() * 13 * power, x = X + g.n() * (104 + 130 * power);
        float f = spike(.5f + .5f * cosf(t * k * 3 + phase)) * amp *
                  (1 - .63f * smooth(21.f, 22.51f, t) * smooth(22.79f, 22.50f, t));
        if (f > .04f) {
            p.blob(x, y, 3.7f * k, k * .59f, waterColor * (f * power));
            if (i % 9 == 0)
                p.glint(x, y, 6 + 9 * f, white * (.87f * f));
        }
    }
}
