#include <fstream>
namespace greeting {
const int gw = 1152, gh = 98;
unsigned char ink[gw * gh];
void loadmask(const char *name) {
    ifstream fh(name, ios::binary);
    fh.read((char *)ink, sizeof ink);
    if (!fh || fh.gcount() != sizeof ink) {
        fprintf(stderr, "incomplete mask\n");
        exit(1);
    }
}
float alpha(int x, float y) {
    if (x < 0 || x >= gw || y < 0 || y >= gh - 1)
        return 0;
    int b = int(y);
    return lerp1(ink[b * gw + x], ink[(b + 1) * gw + x], y - b) / 255.f;
}
void endCard(Pic &p, float t) {
    if (t < 48.075f)
        return;
    float fall = smooth(48.075f, 48.95f, t);
    float first = smooth(49.29f, 50.22f, t);
    for (int j = 765; j < 1080; j++)
        for (int i = 260; i < 1661; i++) {
            float shade = bell((i - X) / 595.f) * smooth(785, 900, j);
            p(i, j) *= 1 - .72f * shade * fall;
        }
    title(p, 14.23f + (t - 48.26f) * 1.46f);
    if (t <= 49.28f)
        return;
    // A soft warm highlight follows the sentence. The settled letters keep an ivory centre.
    float light = lerp1(-23, 1173, smooth(49.37f, 51.16f, t));
    float moment = bell((t - 51.44f) / .58f);
    for (int i = 0; i < gw; i++) {
        float u = i / (gw - 1.f);
        float k = smooth(49.23f + .71f * u, 49.99f + .71f * u, t);
        if (k < .0002f)
            continue;
        float offset = 9 * sq(1 - k);
        float shine = bell((i - light) / 82.f);
        int x = 960 - gw / 2 + i;
        for (int j = 0; j < gh; j++) {
            float v = j - offset;
            float a = alpha(i, v);
            if (a < .006f)
                continue;
            int y = 989 + j - gh / 2;
            float dye = .69f + .15f * sinf(.062f * j + .31f) + .033f * cosf(.014f * i + 1.7f * t);
            C c = mix(C(1.19f, .788f, .41f), C(1.122f, 1.062f, .938f), dye);
            c += gold * (.065f * moment + .37f * shine);
            p(x, y) = mix(p(x, y), c, a * k);
        }
    }
    Rand g{43230};
    for (int i = 0; i < 1105; i++) {
        float xx = g(20, 1132), yy = g(12, 85), a = g(0, TAU), w = g(.65f, 1.27f);
        if (alpha(xx, yy) < .45f)
            continue;
        float glow = bell((xx - light) / 69.f);
        if (glow < .001f)
            continue;
        float d = smooth(-71, 78, xx - light);
        float x = 960 - gw * .5f + xx + 14 * d * sinf(a),
              y = 989 + yy - gh * .5f + 19 * d * cosf(a);
        p.bulb(x, y, w, ivory * (glow * .67f));
        if (i % 19 == 0)
            p.glint(x, y, 8, gold * glow, .11f);
    }
}
} // namespace greeting
