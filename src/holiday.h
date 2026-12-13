struct Ornament {
    float x, y, d;
    int kind;
    float timestamp, tilt;
};
vector<Ornament> charms = {{-37, 330, 41, 0, 10.01f, -.23f},  {108, 414, 48, 0, 10.24f, .16f},
                           {-139, 574, 52, 0, 10.38f, -.17f}, {43, 572, 49, 0, 10.56f, .16f},
                           {-78, 701, 55, 0, 10.78f, -.08f},  {195, 653, 56, 0, 10.94f, .23f},
                           {-18, 222, 28, 1, 11.10f, .15f},   {23, 297, 29, 2, 11.23f, .19f},
                           {78, 321, 27, 3, 11.36f, .2f},     {-106, 362, 30, 1, 11.41f, -.2f},
                           {7, 434, 34, 1, 11.45f, .06f},     {-74, 452, 30, 3, 11.53f, -.18f},
                           {-145, 465, 31, 2, 11.66f, .04f},  {143, 490, 29, 1, 11.62f, .21f},
                           {200, 532, 34, 2, 11.72f, .09f},   {123, 545, 37, 3, 11.79f, .14f},
                           {-57, 555, 35, 2, 11.85f, -.02f},  {-201, 544, 31, 1, 11.9f, -.26f},
                           {-232, 609, 33, 3, 11.96f, -.24f}, {-253, 705, 35, 2, 12.09f, -.19f},
                           {-179, 685, 43, 1, 12.06f, .14f},  {-110, 622, 28, 3, 12.05f, -.14f},
                           {10, 688, 37, 3, 12.14f, .06f},    {101, 670, 39, 1, 12.22f, .11f},
                           {156, 731, 38, 2, 12.27f, .17f},   {263, 629, 32, 1, 12.33f, -.18f},
                           {42, 219, 30, 4, 12.5f, .1f},      {-74, 298, 36, 4, 12.6f, .18f},
                           {30, 354, 39, 4, 12.72f, .3f},     {-65, 390, 39, 4, 12.77f, .34f},
                           {69, 463, 38, 4, 12.85f, .08f},    {-184, 504, 43, 4, 12.90f, .03f},
                           {-18, 476, 37, 4, 12.97f, .13f},   {-158, 624, 45, 4, 13.06f, .32f},
                           {-31, 604, 42, 4, 13.14f, .06f},   {188, 579, 48, 4, 13.21f, -.18f},
                           {50, 743, 43, 4, 13.27f, .08f},    {-272, 647, 42, 4, 13.34f, -.23f}};
struct Tex {
    int n;
    vector<array<float, 4>> buf;
    void load(const string &filename) {
        n = 256;
        buf.resize(n * n);
        vector<unsigned char> data(n * n * 4);
        auto f = fopen(filename.c_str(), "rb");
        if (!f) {
            fprintf(stderr, "Missing %s\n", filename.c_str());
            exit(1);
        }
        if (fread(data.data(), 1, data.size(), f) != data.size()) {
            fprintf(stderr, "Truncated ornament: %s\n", filename.c_str());
            exit(1);
        }
        fclose(f);
        for (int i = 0; i < n * n; i++) {
            float a = data[i * 4 + 3] / 255.f;
            for (int j = 0; j < 3; j++)
                buf[i][j] = data[i * 4 + j] / 255.f * a;
            buf[i][3] = a;
        }
    }
    void reduce(const Tex &other) {
        n = other.n / 2;
        buf.resize(n * n);
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++) {
                auto ptr = &other.buf[2 * n * 2 * j + 2 * i];
                for (int u = 0; u < 4; u++)
                    buf[j * n + i][u] =
                        (ptr[0][u] + ptr[1][u] + ptr[n * 2][u] + ptr[n * 2 + 1][u]) * .25f;
            }
    }
    void put(Pic &p, float x, float y, float d, float rad, float alpha, float hot,
             bool flake = false) {
        if (d < 1)
            return;
        float c = cosf(rad) * n / d, s = sinf(rad) * n / d;
        int m = ceilf(d * .672f);
        for (int j = max(0, int(y - m)); j <= min(H - 1, int(y + m)); j++)
            for (int i = max(0, int(x - m)); i <= min(W - 1, int(x + m)); i++) {
                float u = (i - x) * c + (j - y) * s + n * .5f - .5f;
                float v = (j - y) * c - (i - x) * s + n * .5f - .5f;
                if (u < 0 || v < 0 || u >= n - 1 || v >= n - 1)
                    continue;
                int l = u, k = v;
                float a = u - l, b = v - k;
                auto ptr = &buf[l + k * n];
                float val[4];
                for (int m = 0; m < 4; m++)
                    val[m] = lerp1(lerp1(ptr[0][m], ptr[1][m], a),
                                   lerp1(ptr[n][m], ptr[n + 1][m], a), b);
                C col(val[0], val[1], val[2]);
                float energy = col.lum();
                C reflect = col * (1.05f + hot) + (white * (max(0.f, energy - .73f) * (.9f + hot)));
                if (flake)
                    reflect = col * (.94f + hot);
                p(i, j) = p(i, j) * (1 - alpha * val[3]) + reflect * alpha;
            }
    }
};
Tex icons[5][6];
int th, tw;
vector<float> typeimg;
void load() {
    int i = 0;
    for (string s : {"goldbell", "red", "green", "gold", "ice"}) {
        icons[i][0].load("orn/" + s + ".rgba");
        for (int j = 1; j < 6; j++)
            icons[i][j].reduce(icons[i][j - 1]);
        i++;
    }
    FILE *f = fopen("christmas.pgm", "rb");
    char hdr[128];
    if (!f || !fgets(hdr, 128, f) || strncmp(hdr, "P5", 2) != 0 ||
        fscanf(f, "%d %d", &tw, &th) != 2 || tw != 2048 || th != 332 || !fgets(hdr, 128, f) ||
        !fgets(hdr, 128, f)) {
        fprintf(stderr, "Invalid or missing assets/christmas.pgm\n");
        exit(1);
    }
    for (int i = 0; i < tw * th; i++)
        typeimg.push_back(fgetc(f) / 255.f);
    fclose(f);
}
void decor(Pic &p, float t, float power) {
    if (t < 9.75f)
        return;
    // Warm pin lights suspended just beyond the branches.
    Rand g{23771};
    for (int i = 0; i < 210; i++) {
        float h = g(0, .87f);
        float phi = g(-1.53f, 1.53f);
        float radius0 = radius(h) * g(.93f, 1.01f);
        float x = X + radius0 * sinf(phi),
              y = lerp1(Base, Top, h) + radius0 * .122f * cosf(phi) + g(-14, 11);
        float age = t - 9.8f - (1 - h) * 1.75f - g(0, 1.5f);
        float amp = smooth(0, .58f, age) * power;
        float fi = g(0, TAU);
        C warm = mix(C(1, .39, .05), ivory, g());
        float rad = g(1.f, 2.55f);
        float phase = .5f + .5f * cosf(t * g(2, 4) + fi);
        float beat = bell((y - 180.f - (t - 10) * 292.f) / 71.f);
        C c = warm * (amp * (.71f + .9f * phase + beat));
        if (amp > 0) {
            p.bulb(x, y, rad, c * 1.18f);
            p.bulb(x, y, rad * 3.2f, c * .26f);
            if (i % 5 == 0)
                p.glint(x, y, 10 + 7 * phase, c * .64f, .12f * sinf(fi));
        }
    }
    for (auto &o : charms) {
        if (!o.kind)
            continue;
        float delta = t - o.timestamp + .33f;
        if (delta < 0)
            continue;
        float phi = o.x * 1.92f + o.y * 4;
        float wave = .5f + .5f * sinf(phi + t * 2.7f);
        float flash = bell((delta - .27f) / .136f);
        float scale = ease(delta / .43f) + .105f * bell((delta - .26f) / .103f);
        float dr = o.d * scale * sqrtf(power) * (o.kind == 4 ? .61f : .54f),
              fade = power * smooth(0, .26f, delta);
        if (dr < 1)
            continue;
        float angle = o.tilt + .41f * cosf(delta * 7 + phi * .083f) * expf(-delta * 2.35f) +
                      .042f * sinf(phi + t * 1.84f);
        float x = X + o.x * 1.21f, y = o.y - 17 * (1 - scale);
        x -= sinf(angle) * dr * .31f;
        C hue = o.kind == 4
                    ? skyblue
                    : (o.kind == 1 ? C(1, .068, .075) : (o.kind == 2 ? C(.03, .98, .51) : gold));
        if (o.kind == 4 && fade > .01f) {
            for (int j = y - dr; j <= y + dr; j++)
                for (int i = x - dr; i <= x + dr; i++) {
                    float v = (sq(i - x) + sq(j - y)) / sq(dr);
                    float a = .26f * fade * expf(-v * 4.6f);
                    p(i, j) = mix(p(i, j), C(.001, .048, .18), a);
                }
        }
        hue = mix(hue, ivory, .24f);
        p.bulb(x, y, dr * .94f, hue * ((.18f * (.57f + wave) + .43f * flash) * power));
        if (false)
            p.line(x + sinf(angle) * dr * .43f, y - cosf(angle) * dr * .43f,
                   x + sinf(angle) * dr * .69f, y - cosf(angle) * dr * .69f, .63f,
                   ivory * (.51f * fade));
        int level = dr > 51 ? 2 : dr > 24 ? 3 : dr > 12 ? 4 : 5;
        icons[o.kind][level].put(p, x, y, dr, angle, fade * .85f,
                                 (o.kind == 4 ? .03f : -.02f) + .13f * wave + .45f * flash);
        p.bulb(x, y, dr * .31f, hue * (.39f * fade));
        if (o.kind != 4)
            p.glint(x - .26f * dr, y - .23f * dr, 9 + 9 * wave, ivory * (.75f * fade), .11f);
        float shine = spike(wave);
        float glimmer = (flash * 1.83f + .82f * shine) * power;
        if (glimmer > .005f) {
            float px = x - .156f * dr, py = y - (o.kind == 0 ? .075f : .169f) * dr;
            p.glint(px, py, dr * (.22f + .47f * glimmer), mix(white, ivory, .41f) * glimmer, angle);
        }
    }
}
void snow(Pic &p, float t, int layer) {
    Rand g{3993u + uint32_t(layer)};
    float power = .25f + .14f * smooth(1.76f, 3.1f, t) + .29f * smooth(19.6f, 25.45f, t);
    for (int i = 0; i < (layer == 0 ? 1370 : 337); i++) {
        float z = layer == 0 ? g(.14f, .58f) : g(.53f, 1.08f);
        float angle = g(0, TAU), omega = g(.71f, 1.93f), s = g(0, 1);
        float tim = t * g(.78f, 1.14f);
        float y = fract(g() + tim * (24 + z * z * 92) / 1260.f) * 1260 - 90;
        float x = fract(g() + (tim * (1 + 12 * z) + z * (31 * sinf(.72f * tim + angle) +
                                                         8 * sinf(omega * tim + angle))) /
                                  2110.f) *
                      2110 -
                  95;
        float intensity = (.56f + .34f * cosf(angle + t * omega * .57f)) * (layer ? .76f : .55f);
        float alpha = intensity * (.08f + power * .92f) *
                      (1 - .64f * smooth(780, 953, y) * smooth(668, 389, abs(x - X)));
        float rad = g(.85f, 2.8f) * z;
        if (x < -30 || x >= 1950 || y < -35 || y >= 1110)
            continue;
        if (layer && s < .164f) {
            float d = 21.5f * z;
            icons[4][4].put(p, x, y, d, angle + .42f * t * cosf(angle), alpha * .92f, .2f, true);
            p.bulb(x, y, z * 5.1f, skyblue * (alpha * .33f));
        } else if (layer && s < .34f) {
            p.bulb(x, y, rad * 4.3f, white * (alpha * .34f));
        } else {
            p.blob(x, y, rad, rad * 1.18f, white * (alpha * 1.33f));
            if (layer)
                p.bulb(x, y, rad * 2.84f, skyblue * (alpha * .15f));
        }
    }
}
float letter(float x, float y) {
    if (x < 0 || y < 0 || x >= tw - 1 || y >= th - 1)
        return 0;
    int i = x, j = y;
    auto p = typeimg.data() + i + j * tw;
    return lerp1(lerp1(p[0], p[1], x - i), lerp1(p[tw], p[tw + 1], x - i), y - j);
}
void title(Pic &p, float t) {
    if (t < 14.21f)
        return;
    float progress = smooth(14.23f, 16.63f, t);
    float width = 618, left = X - width * .5f, mid = 885 + 8 * (1 - progress), scale = tw / width;
    float sweep = lerp1(left - 85, left + width + 104, progress);
    float all = smooth(14.27f, 16.78f, t);
    float illuminate = .5f + .5f * cosf(t * 3.3f);
    for (int j = 815; j < 955; j++) {
        for (int i = 525; i < 1395; i++) {
            float dx = i - sweep;
            float fade = (.18f * all + .82f * smooth(87, -88, dx));
            if (fade < .001f)
                continue;
            float a = 0;
            for (float u : {-.31f, .0f, .31f})
                for (float v : {-.31f, 0.f, .31f})
                    a += letter((i + u - left) * scale, (j + v - mid) * scale + th * .5f);
            a *= fade / 9.f;
            if (a < .001f)
                continue;
            float heat = bell(dx / 59);
            float grad = .52f + .35f * cosf((j - 841) * .077f) + .14f * cosf((i - 12 * t) * .027f);
            C color = mix(C(1.01, .67, .26), C(1.42, 1.27, .97), grad);
            p(i, j) = p(i, j) * (1 - a) + color * ((.94f + .04f * illuminate + .6f * heat) * a);
        }
    }
    Rand g{733};
    for (int i = 0; i < 3700; i++) {
        float x = g(2, tw - 2), y = g(2, th - 2), phase = g(0, TAU);
        if (letter(x, y) < .5f)
            continue;
        float px = left + x / scale, py = mid + (y - th * .5f) / scale;
        float life = (sweep - px) / 132.f;
        if (life > -.5f && life < 1) {
            float d = 1 - smooth(-.51f, .52f, life);
            float k = bell(life * 2.6f);
            p.bulb(px + cosf(phase) * d * 39, py + sinf(phase) * d * 71, .91f, ivory * (1.05f * k));
            if (i % 9 == 0)
                p.glint(px, py, 14, ivory * (.84f * k), .26f);
        }
        if (i % 12 == 0) {
            float b = spike(.5f + .5f * sinf(phase + t * 2.1f)) * all;
            p.glint(px, py, 5 + 9 * b, ivory * (.89f * b), .18f);
        }
    }
    // Small, mirrored hand-drawn swashes in gold.
    float ornament = smooth(15.82f, 16.98f, t);
    if (ornament > 0)
        for (float side : {-1, 1}) {
            for (int i = 0; i < 360; i++) {
                float u = i / 360.f, x = 327 + 112 * u;
                float y = 886 + 6 * sinf(u * TAU - .6f) * (1 - u);
                float f = powf(sinf(pi * u), .67f);
                p.bulb(X + side * x, y, .82f, ivory * (ornament * f * .33f));
            }
            p.glint(X + side * 450, 886, 17, ivory * (ornament * .98f), 0);
            p.bulb(X + side * 450, 886, 6, gold * (ornament * .3f));
        }
}
