// Scientific surface inputs: NASA/GSFC Scientific Visualization Studio, CGI Moon Kit.
// LROC color 2025, LOLA elevation (16 pixels/degree, uint16 half metres +20000).
// https://svs.gsfc.nasa.gov/4720/
#include "../src/base.h"
struct Vec {
    float x, y, z;
    Vec operator+(Vec v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vec operator-(Vec v) const { return {x - v.x, y - v.y, z - v.z}; }
    Vec operator*(float f) const { return {x * f, y * f, z * f}; }
    float dot(Vec v) const { return x * v.x + y * v.y + z * v.z; }
    Vec normalized() const { return *this * (1.f / sqrtf(dot(*this) + 1e-9f)); }
    Vec rot(float t) const { return {x * cosf(t) - y * sinf(t), x * sinf(t) + y * cosf(t), z}; }
    Vec lat(float t) const { return {x, y * cosf(t) - z * sinf(t), y * sinf(t) + z * cosf(t)}; }
    Vec lon(float t) const { return {x * cosf(t) - z * sinf(t), y, z * cosf(t) + x * sinf(t)}; }
    Vec oriented() const { return rot(-.158f).lat(-.028f).lon(-.056f); }
};
struct Source {
    int w, h, n;
    vector<uint16_t> data;
    void load(const char *fn, int W, int H, int N) {
        w = W;
        h = H;
        n = N;
        data.resize(w * h * n);
        FILE *f = fopen(fn, "rb");
        if (!f || fread(data.data(), 2, data.size(), f) != data.size()) {
            fprintf(stderr, "Data file missing: %s\n", fn);
            exit(1);
        }
        fclose(f);
    }
    float at(float u, float v, int ch = 0) const {
        float x = clamp(u * w - .5f, 0.f, w - 1.01f), y = clamp(v * h - .5f, 0.f, h - 1.01f);
        int i = x, j = y;
        float f = x - i, g = y - j;
        const uint16_t *q = &data[(i + j * w) * n + ch];
        return lerp1(lerp1(q[0], q[n], f), lerp1(q[n * w], q[n * w + n], f), g);
    }
};
Source moonColor, moonRelief;
constexpr int sizeN = 1152;
Vec eye = Vec{0, 0, 1}.oriented(), sunlight = Vec{.15f, .113f, 1.f}.normalized().oriented();
void globe() {
    Pic texture(sizeN, sizeN);
    float rad = (sizeN - 8) * .5f;
    for (int y = 0; y < sizeN; y++)
        for (int x = 0; x < sizeN; x++) {
            float px = (x + .5f - .5f * sizeN) / rad, py = -(y + .5f - .5f * sizeN) / rad;
            float r = hypotf(px, py);
            if (r > 1.009f)
                continue;
            float z = sqrtf(max(0.f, 1 - r * r));
            Vec unit = Vec{px, py, z}.normalized().oriented();
            float lon = atan2f(unit.x, unit.z), lat = asinf(unit.y);
            float u = .5f + lon / TAU, v = .5f - lat / pi;
            auto elev = [](float u, float v) { return (moonRelief.at(u, v) - 20000) * .0005f; };
            Vec east = {cosf(lon), 0, -sinf(lon)},
                north = {-sinf(lat) * sinf(lon), cosf(lat), -sinf(lat) * cosf(lon)};
            float delta = .79f / moonRelief.w;
            float dx = (elev(u + delta, v) - elev(u - delta, v)) /
                       (2 * 1737.4f * TAU * delta * max(.12f, cosf(lat)));
            float dy =
                (elev(u, v - delta * 2) - elev(u, v + delta * 2)) / (2 * 1737.4f * TAU * delta);
            Vec normal = (unit - east * (dx * 1.49f) - north * (dy * 1.49f)).normalized();
            float nds = normal.dot(sunlight), ndf = normal.dot(eye);
            float reflected = 2.f * max(.0f, nds) / (max(0.f, ndf) + max(0.f, nds) + .016f);
            float slope = clamp((nds - unit.dot(sunlight)) * .39f, -.32f, .22f);
            float light = .86f * clamp(reflected, .027f, 1.37f) + .14f * max(0.f, nds) + slope;
            float alb = (.27f * moonColor.at(u, v, 0) + .60f * moonColor.at(u, v, 1) +
                         .13f * moonColor.at(u, v, 2)) /
                        65535.f;
            float shade = .447f + (alb - .703f) * .91f;
            shade *= .30f + .70f * light;
            float rough = elev(u, v) * .00057f;
            float alpha = smooth(1.0014f + rough, .9986f + rough, r);
            texture(x, y) = C(shade, alb, alpha);
        }
    Pic diffusion = texture;
    for (int i = 0; i < 9; i++)
        diffusion.blur();
    FILE *f = fopen("lunar-surface.dat", "wb");
    for (int i = 0; i < sizeN * sizeN; i++) {
        C q = texture.rgb[i];
        C l = diffusion.rgb[i];
        float k = q.r + clamp((q.r - l.r) * .51f, -.071f, .068f);
        float c = q.b;
        unsigned char d[2] = {static_cast<unsigned char>(clamp(k, 0.f, 1.f) * 255 + .5f),
                              static_cast<unsigned char>(clamp(c, 0.f, 1.f) * 255 + .5f)};
        fwrite(d, 2, 1, f);
    }
    fclose(f);
}
int main() {
    moonColor.load("25.bin", 4096, 2048, 3);
    moonRelief.load("dem.bin", 5760, 2880, 1);
    globe();
}
