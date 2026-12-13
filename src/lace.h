// Each spray grows on a curved spine. Short offshoots bifurcate towards the tip.
namespace lace {
struct Seed {
    float x, y, z, u, r, p, f, size;
    int tag;
};
struct Twig {
    float h, angle, len, rise, phase;
    vector<Seed> v;
};
vector<Twig> arcs;
void setup() {
    Rand g{45281};
    for (int level = 0; level < 10; level++) {
        float h = .017f + .102f * level, R0 = radius(h);
        int n = 13 - level / 2;
        for (int s = 0; s < n; s++) {
            float angle = s * TAU / n + level * 1.43f + g(-.088f, .088f);
            float r = R0 * g(.962f, 1.06f), dy = 41 + 74 * (1 - h), yaw = g(-.18f, .18f);
            arcs.push_back({h, angle, r, dy, g(0, TAU), {}});
            auto &data = arcs.back().v;
            auto main = [&](float u, float x, float y, float z, float tag, float power) {
                float v = .21f + .79f * u;
                float xx = v * r + x;
                float yy =
                    lerp1(Base, Top + 8, h) - dy * sq(1 - v) - powf(v, 6.f) * (.22f * dy) + y;
                float zz = v * v * r * yaw + z;
                data.push_back({xx, yy, zz, u, power, g(0, TAU), g(), g(.63f, 1.21f), (int)tag});
            };
            for (int i = 0; i < int(.64f * r); i++)
                main(i / (.64f * r), 0, g.n() * .45f, 0, 0, .31f);
            int count = 8 + int(r * .039f);
            for (int i = 0; i < count; i++) {
                float u = .011f + .971f * (i + .55f) / count;
                for (int dir : {-1, 1}) {
                    float tall = (13 + 30 * (1 - h)) * g(.74, 1.29f) * (1 - u * .32f);
                    float x0 = tall * g(.53f, 1.01f) * (1 - u * u);
                    float z0 = dir * tall * g(.49f, 1.11f);
                    float y0 = -tall * g(.42f, 1.06f);
                    if (dir < 0)
                        y0 += .37f * tall;
                    for (int k = 0; k < int(tall * .65f); k++) {
                        float v = k / (tall * .65f);
                        main(u, v * x0, v * y0 + .26f * tall * sinf(v * pi), v * z0, 1, .23f);
                        if (k % 5 == 0) {
                            for (int l = 1; l <= 5; l++) {
                                float m = .044f * l;
                                main(u, v * x0 + .5f * x0 * m,
                                     v * y0 + .26f * tall * sinf(v * pi) - m * tall,
                                     v * z0 + .6f * m * z0, 2, .19f);
                            }
                        }
                    }
                    main(u, x0, y0, z0, i % 4 == 2 ? 4 : 3, .66f);
                }
            }
            main(1, 0, 0, 0, 5, 1.22f);
        }
    }
}
void filigree(Pic &p, float t) {
    float show = band(8.13f, 9.04f, 14.62f, 16.97f, t) + band(24, 27, 33.24f, 36.f, t) * .37f +
                 smooth(38.38f, 42.61f, t) * .68f + smooth(1.5f, .5f, t) * .99f;
    float rose = band(11.4f, 14.97f, 16.47f, 19.f, t);
    float amber = smooth(35, 41, t);
    if (show < .001f)
        return;
    float motion =
        .156f * t + .91f * smooth(15, 20, t) + .37f * smooth(37, 42, t) + .59f * smooth(43, 48, t);
    for (auto &b : arcs) {
        float a = b.angle + motion;
        float si = sinf(a), co = cosf(a);
        float front = .5f + .5f * co;
        float power = show * (.074f + .9f * front) * (1.f + .34f * b.h);
        float grow = t < 2    ? 1 - smooth(.54f, .97f + .4f * b.h, t)
                     : t < 21 ? sat((t - 8.21f - 2.63f * (1 - b.h)) / .91f)
                              : 1;
        if (grow <= 0)
            continue;
        float k = bell((t - 15.4f - b.h * .98f) / .234f) +
                  .69f * bell((t - 48.1f - (1 - b.h) * .92f) / .32f);
        C cold = mix(C(.32, .78, 1.24), white, .37f + .17f * front);
        C c = mix(cold, C(1.03, .49, .94), rose);
        c = mix(c, mix(C(1.19, .58, .17), ivory, .34f + .26f * front), .99f * amber);
        c *= power;
        float extend = 1 + .064f * k + .016f * sinf(b.phase + t);
        float swell = 1 + (.052f + .14f * k) * cosf(t * 2 + b.phase);
        for (auto &v : b.v) {
            if (v.u >= grow)
                continue;
            float age = (grow - v.u);
            float s = smooth(0, .12f, age + .12f * smooth(.89f, 1, grow));
            float burst = bell((age - .081f) / .09f) * smooth(1.01f, .94f, grow);
            float x = (v.x * si + v.z * co) * extend;
            float z = v.x * co - v.z * si;
            float y =
                v.y + .097f * z - 8 * cube(v.u) * (swell * .73f + k) + 1.2f * cosf(v.p + 2 * t);
            float w = .5f + .5f * cosf(v.p + t * 3.6f);
            float glint = spike(w);
            C e = c * (s * v.r * (.69f + .39f * w + 1.22f * burst + .48f * glint + .49f * k));
            p.bulb(X + x, y, v.size, e);
            if (v.tag > 2) {
                p.bulb(X + x, y, v.size * 2.88f, e * .22f);
                if (v.tag > 3 && w > .53f)
                    p.glint(X + x, y, 6 + 13 * glint, e * (.59f + .54f * glint), .14f);
                if (v.tag == 5) {
                    p.bulb(X + x, y, 9, e * .31f);
                    if (amber > .08f || t < 15.6f) {
                        float l = s * (6 + 13 * v.f) * (t < 15 ? .82f : amber);
                        p.line(X + x, y, X + x + 1.f, y + l, .764f, e * .32f);
                        p.glint(X + x + 1, y + l, 8 + 6 * w, e * .96f);
                    }
                }
            }
        }
    }
}
} // namespace lace
