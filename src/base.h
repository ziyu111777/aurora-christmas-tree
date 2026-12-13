#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <thread>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <array>
#include <condition_variable>
using namespace std;
constexpr float pi = 3.141592653589793f, TAU = pi * 2;
constexpr int W = 1920, H = 1080, L = 686;
constexpr float X = W / 2, Base = 743, Top = 103, R = 426, ground = 799;
float sat(float x) {
    return min(1.f, max(0.f, x));
}
float sq(float x) {
    return x * x;
}
float cube(float x) {
    return x * x * x;
}
float smooth(float a, float b, float v) {
    v = sat((v - a) / (b - a));
    return sq(v) * (3 - 2 * v);
}
float lerp1(float a, float b, float s) {
    return a + (b - a) * s;
}
float fract(float x) {
    return x - floorf(x);
}
float ease(float x) {
    return 1 - cube(1 - sat(x));
}
float bell(float x) {
    return expf(-x * x);
}
float spike(float x) {
    x = sat(x);
    return sq(sq(sq(sq(x))));
}
struct Rand {
    uint32_t a;
    uint32_t get() {
        a ^= a << 13;
        a ^= a >> 17;
        a ^= a << 5;
        return a;
    }
    float operator()() { return (get() >> 8) * 5.9604644775390625e-8f; }
    float operator()(float x, float y) { return x + (y - x) * (*this)(); }
    float n() { return ((*this)() + (*this)() + (*this)() + (*this)() - 2) * 1.73205f; }
};
float ns[512 * 512];
float noise(float x, float y = 0) {
    int i = floorf(x), j = floorf(y);
    float a = x - i, b = y - j;
    a = a * a * (3 - 2 * a);
    b = b * b * (3 - 2 * b);
    int j0 = (j & 511) * 512, j1 = ((j + 1) & 511) * 512;
    i &= 511;
    int k = (i + 1) & 511;
    return lerp1(lerp1(ns[i + j0], ns[k + j0], a), lerp1(ns[i + j1], ns[k + j1], a), b);
}
float fbm(float x, float y, int n, float p = .52f) {
    float a = 1, b = 0;
    for (int i = 0; i < n; i++) {
        b += a * noise(x, y);
        float t = x;
        x = 1.72f * x + 1.11f * y + 27.3f;
        y = -1.11f * t + 1.72f * y + 56.7f;
        a *= p;
    }
    return b;
}
struct C {
    float r, g, b;
    C() : r(0), g(0), b(0) {}
    C(float x) : r(x), g(x), b(x) {}
    C(float x, float y, float z) : r(x), g(y), b(z) {}
    C operator+(C v) const { return C(r + v.r, g + v.g, b + v.b); }
    C operator-(C v) const { return C(r - v.r, g - v.g, b - v.b); }
    C operator*(C v) const { return C(r * v.r, g * v.g, b * v.b); }
    C operator*(float v) const { return C(r * v, g * v, b * v); }
    C &operator+=(C v) {
        r += v.r;
        g += v.g;
        b += v.b;
        return *this;
    }
    C &operator*=(float v) {
        r *= v;
        g *= v;
        b *= v;
        return *this;
    }
    float lum() const { return r * .27f + g * .59f + b * .14f; }
    float mx() const { return max(max(r, g), b); }
};
constexpr float eps = 1e-5f;
C mix(C x, C y, float t) {
    return x + (y - x) * t;
}
const C blue(.26, .56, 1), skyblue(.52, .84, 1.15), white(.91, 1, 1.15), gold(1, .64, .21),
    ivory(1.1, .91, .62), cyan(.22, .95, 1);
struct Pic {
    int w, h;
    vector<C> rgb;
    Pic(int width = W, int height = H) : w(width), h(height), rgb(width * height) {}
    C &operator()(int x, int y) { return rgb[x + y * w]; }
    C sample(float x, float y) const {
        x = max(0.f, min(x, w - 1.01f));
        y = max(0.f, min(y, h - 1.01f));
        int i = x, j = y;
        auto k = rgb.data() + i + w * j;
        return mix(mix(k[0], k[1], x - i), mix(k[w], k[w + 1], x - i), y - j);
    }
    void add(int x, int y, C c) {
        if (unsigned(x) < w && unsigned(y) < h)
            (*this)(x, y) += c;
    }
    void dot(float x, float y, C c) {
        if (x < 0 || y < 0 || x >= w - 1 || y >= h - 1)
            return;
        int i = x, j = y;
        float f = x - i, g = y - j;
        C *p = &(*this)(i, j);
        p[0] += c * ((1 - f) * (1 - g));
        p[1] += c * (f * (1 - g));
        p[w] += c * ((1 - f) * g);
        p[w + 1] += c * (f * g);
    }
    void blob(float x, float y, float a, float b, C c, float s = 0) {
        if (a < .8f && b < .8f) {
            dot(x, y, c * (3.14f * a * b));
            return;
        }
        float ia = 1 / (a * a), ib = 1 / (b * b);
        int yl = max(0, (int)ceilf(y - b * 2.8)), yh = min(h - 1, int(y + b * 2.8));
        for (int j = yl; j <= yh; j++) {
            float dy = j - y, fy = sq(dy) * ib, px = x + s * dy;
            float tw = a * sqrtf(max(0.f, 7.5f - fy));
            int first = max(0, int(ceilf(px - tw))), end = min(w - 1, int(px + tw));
            for (int i = first; i <= end; i++) {
                float d = fy + sq(i - px) * ia;
                float f = 1.f - d * .0625f;
                (*this)(i, j) += c * sq(sq(sq(sq(f))));
            }
        }
    }
    void bulb(float x, float y, float a, C c) { blob(x, y, a, a, c); }
    void line(float x1, float y1, float x2, float y2, float radius, C c) {
        float dx = x2 - x1, dy = y2 - y1, dt = hypotf(dx, dy);
        int k = ceilf(dt / max(.72f, radius * .8f));
        if (k == 0)
            return;
        float r = 1.f / k;
        c *= dt * r / (1.76f * radius);
        for (int i = 0; i < k; i++) {
            float u = (i + .5f) * r;
            bulb(x1 + u * dx, y1 + u * dy, radius, c);
        }
    }
    void glint(float x, float y, float r, C c, float rot = 0) {
        bulb(x, y, r * .25f, c * .58f);
        bulb(x, y, max(.85f, r * .081f), c * 1.35f);
        float cs = cosf(rot), sn = sinf(rot);
        for (int j = 0; j < 4; j++) {
            float l = r * (j % 2 == 0 ? 1.f : .76f);
            for (int k = 0; k < l; k++) {
                float f = k / l;
                dot(x + cs * k, y + sn * k, c * (.88f * cube(1 - f)));
            }
            float t = cs;
            cs = -sn;
            sn = t;
        }
    }
    void down(const Pic &p) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                auto q = &p.rgb[2 * x + y * p.w * 2];
                (*this)(x, y) = (q[0] + q[1] + q[p.w] + q[p.w + 1]) * .25f;
            }
    }
    void blur() {
        vector<C> b(w * h);
        for (int y = 0; y < h; y++)
            for (int i = 0; i < w; i++) {
                int k = i + w * y;
                b[k] = (rgb[k] * 6 + (rgb[k + (i < w - 1)] + rgb[k - (i > 0)]) * 4 +
                        rgb[k + (i < w - 2 ? 2 : 0)] + rgb[k - (i > 1 ? 2 : 0)]) *
                       .0625f;
            }
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                int k = i + w * j;
                rgb[k] = (b[k] * 6 + (b[k + w * (j < h - 1)] + b[k - w * (j > 0)]) * 4 +
                          b[k + (j < h - 2 ? 2 * w : 0)] + b[k - (j > 1 ? 2 * w : 0)]) *
                         .0625f;
            }
    }
};
void glow(Pic &p) {
    Pic a(W / 2, H / 2);
    a.down(p);
    for (auto &c : a.rgb) {
        float l = c.mx();
        c *= max(0.f, min(1.f, 1 - .33f / (l + .000001f)));
    }
    vector<Pic> layers;
    layers.emplace_back(std::move(a));
    for (int k = 1; k < 7; k++) {
        Pic b(layers.back().w / 2, layers.back().h / 2);
        b.down(layers.back());
        layers.emplace_back(std::move(b));
    }
    float strength[] = {.35, .32, .41, .42, .46, .55, .70};
    for (int i = 6; i >= 0; i--) {
        auto &b = layers[i];
        b.blur();
        for (auto &c : b.rgb)
            c *= strength[i];
        auto &d = i ? layers[i - 1] : p;
        for (int y = 0; y < d.h; y++)
            for (int x = 0; x < d.w; x++)
                d(x, y) += b.sample(x * .5f - .25f, y * .5f - .25f);
    }
}
float tone(float x) {
    x = max(0.f, x);
    if (x < .72f)
        return x;
    return 1 - .28f / (1 + (x - .72f) * 3.57143f);
}
void pack(Pic &p, vector<uint8_t> &buf, int k) {
    buf.resize(W * H * 3);
    for (int i = 0; i < W * H; i++) {
        auto a = p.rgb[i];
        float d = .5f + ns[(i * 737 + (k % 8) * 97) & 262143] * .76f;
        buf[i * 3] = min(255.f, tone(a.r) * 255 + d);
        buf[i * 3 + 1] = min(255.f, tone(a.g) * 255 + d);
        buf[i * 3 + 2] = min(255.f, tone(a.b) * 255 + d);
    }
}
void init() {
    Rand r{51717};
    for (auto &v : ns)
        v = r(-1, 1);
}
