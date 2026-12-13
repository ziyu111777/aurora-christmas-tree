#pragma once
// Antialiased full moon. Camera-aligned terrain cache from glacial.cpp.
// NASA/GSFC Scientific Visualization Studio / LROC / LOLA, CGI Moon Kit.
// https://svs.gsfc.nasa.gov/4720/
namespace celestial_luna {
constexpr int n = 1152;
inline Pic surface(1, 1);
inline void prepare() {
    FILE *f = fopen("lunar-surface.dat", "rb");
    vector<uint8_t> data(2 * n * n);
    if (!f || fread(data.data(), 1, data.size(), f) != data.size()) {
        fprintf(stderr, "Cannot read assets/lunar-surface.dat. Run render.py from the project.\n");
        exit(1);
    }
    fclose(f);
    surface = Pic(n, n);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            size_t k = 2 * (y * n + x);
            float l = data[k] / 255.f;
            float a = data[k + 1] / 255.f;
            float u = (x + .5f - .5f * n) / (.5f * n - 4), v = (y + .5f - .5f * n) / (.5f * n - 4);
            float r = sqrtf(sq(u) + sq(v));
            float fringe = .074f * bell((r - .991f) / .013f);
            float scatter = .019f + .047f * max(0.f, v);
            float albedo = .203f + .729f * l + fringe;
            C tint = mix(C(1.007f, .975f, .896f), C(1.055f, .957f, .750f), .55f + .45f * v);
            C c = tint * albedo + C(.45f, .62f, 1) * scatter;
            surface(x, y) = C(c.r, c.g, a);
        }
}
} // namespace celestial_luna
inline void lunaInit() {
    celestial_luna::prepare();
}
inline void luna(Pic &p, float x, float y, float radius, float opacity) {
    if (radius <= 1.f || opacity <= .0001f)
        return;
    const Pic &src = celestial_luna::surface;
    float s = src.w * .5f - .5f;
    float d = (src.w - 8) * .5f / radius;
    float w = .24f * d;
    float a = sat(opacity);
    int l = max(0, int(x - radius - 3)), r = min(p.w - 1, int(x + radius + 3)),
        t = max(0, int(y - radius - 3)), b = min(p.h - 1, int(y + radius + 3));
    for (int i = t; i <= b; i++) {
        float v = s + (i - y) * d;
        float vy = (i - y) / radius;
        for (int j = l; j <= r; j++) {
            float u = s + (j - x) * d;
            if (sq(u - s) + sq(v - s) > sq(s))
                continue;
            C c = (src.sample(u - w, v - w) + src.sample(u + w, v - w) + src.sample(u - w, v + w) +
                   src.sample(u + w, v + w)) *
                  .25f;
            float alpha = c.b * a;
            float blue = c.g * (.856f - .064f * vy) + .020f;
            p(j, i) = mix(p(j, i), C(c.r, c.g, blue), alpha);
        }
    }
}
