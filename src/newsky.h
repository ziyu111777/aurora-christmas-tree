#include "luna.h"
#include "miniature.h"
#include "village.h"
#include "train.h"
namespace skywork {
Pic night(W, L);
void voidinit() {
    Rand g{53351};
    for (int j = 0; j < L; j++)
        for (int i = 0; i < W; i++) {
            float x = (i - X) * .0011f, y = (j - 307) * .0012f;
            float a = fbm(x * 3.91f - 26, y * 6.23f, 8, .51f),
                  b = fbm(x * 6 + 17, y * 12 - 17, 8, .57f);
            float density = bell((y + .31f * x + .068f * a + .06f * sinf(x * 3.23f)) / .144f);
            C c = mix(C(.07, .26, .51), C(.46, .19, .36), sat(.33f + .47f * b + .24f * a));
            night(i, j) = c * (density * sat(.6f - .29f * a + .33f * b) * .35f);
        }
    for (int i = 0; i < 23423; i++) {
        float x = g(0, W);
        float y = 305 + (X - x) * .30 + g.n() * 88 - 40 * sinf((x - X) * .0037f);
        C col = mix(skyblue, ivory, g());
        night.dot(x, y, col * (.39f * sq(g())));
    }
}
void galaxy(Pic &p, float t) {
    float k = .19f + 1.28f * bell((t - .67f) / 1.68f) + .23f * bell((t - 6.2f) / 1.27f) +
              .82f * bell((t - 25.8f) / 3.97f) + .72f * smooth(34.5f, 38.2f, t);
    for (int j = 0; j < L; j++)
        for (int i = 0; i < W; i++)
            p(i, j) += night(i, j) * k;
}
void moon(Pic &p, float t) {
    if (t < 23.5f || t > 45.f)
        return;
    float rise = smooth(23.5f, 35.5f, t);
    float y = 714 - 474 * rise - 50 * smooth(35.6f, 45.f, t);
    float g = smooth(23.8f, 28.4f, t) * smooth(45, 37.75f, t);
    float radius = 85 + 28 * (1 - rise);
    float k = g * (.54f + .16f * smooth(32.7f, 36.5f, t));
    float mx = 381 + 80 * (1 - rise);
    p.bulb(mx, y, 236, C(.073f, .133f, .22f) * k);
    p.bulb(mx, y, radius * 1.28f, C(.24f, .17f, .071f) * k);
    luna(p, mx, y, radius, k);
    // Drifting optically thin clouds scatter the moonlight.
    if (g > 0.002f)
        for (int j = 174; j < L; j += 2)
            for (int i = 0; i < W; i += 2) {
                float q = (i - X) * .0018f - t * .031f + 9;
                float h = (j - 358.f) * .0148f;
                float band = bell((h + .86f * sinf(q * 1.4f) - 1.6f) / 1.08f) +
                             .63f * bell((h - .4f * sinf(q * 3.f) + 1.36f) / .59f);
                if (band < .012f)
                    continue;
                float d = fbm(q * 2 + 4, h * 1.57f, 6, .53f);
                float haze = smooth(-.64f, 1.01f, d + .048f) * band * .35f * k;
                float glow = bell((i - X) / 532.f);
                C c = C(.112, .17, .27) + C(.19, .16, .09) * glow;
                for (int a = 0; a <= 1; a++)
                    for (int b = 0; b <= 1; b++)
                        p(i + a, j + b) = mix(p(i + a, j + b), c, haze);
            }
}
void mist(Pic &p, float t) {
    float age = t - 22.57f;
    float air = .30f + .67f * bell((t - 23.8f) / 2.23f) + .57f * bell((t - 34.2f) / 3.17f);
    Rand g{471};
    for (int i = 0; i < 57; i++) {
        float x = g(-370, 2220) + sin(t * .215f + i * .99f) * 83;
        float y = g(678, 731) + 6 * cosf(t * .39f + 2.f * i);
        p.blob(x, y, g(83, 252), g(6, 24), C(.25, .42, .65) * (g(.012, .054) * air));
    }
}
} // namespace skywork
