#pragma once
namespace snowveil {
struct Emission {
    float oxygen, plasma, violet;
};
// Smooth falloff below the high-altitude red stratum and the edge of the green light.
struct Spectrum {
    Emission e[2048];
    Spectrum() {
        for (int k = 0; k < 2048; k++) {
            float d = (k - 464) * .5f;
            const float a = smooth(-22, 27, d);
            e[k] = {.43f * bell((d - 18) / 37.f) * a + .132f * bell((d - 16) / 84.f) +
                        .068f * bell(d / 14.f),
                    .41f * bell((d - 65) / 93.f) * a + .098f * bell((d - 60) / 138.f),
                    .37f * bell((d - 184) / 145.f) * a + .064f * bell((d - 214) / 243.f)};
        }
    }
};
struct Shaft {
    float h, v;
    C lower, mid, high;
};
inline float window(float a, float b, float c, float d, float t) {
    return smooth(a, b, t) * smooth(d, c, t);
}
inline void draw(Pic &p, float t) {
    static const Spectrum spectrum;
    const float green = window(5.3f, 10.4f, 14.5f, 19.7f, t);
    const float heart = window(13.3f, 19.3f, 21.1f, 24.4f, t);
    const float after = window(22.6f, 26.3f, 37.7f, 43.2f, t);
    const float last = smooth(37.3f, 45.8f, t);
    const float closing = smooth(49.0f, 53.9f, t);
    const float swell = .70f - .28f * window(.95f, 2.19f, 3.18f, 6.54f, t) + .11f * green +
                        .11f * heart - .22f * window(20.3f, 22.2f, 22.5f, 23.6f, t) - .24f * after +
                        .06f * last - .24f * closing;
    const float wave[5] = {t - .55f, t - 8.32f, t - 15.36f, t - 22.57f, t - 48.04f};
    // Acceleration during the waves is integrated in time, so the folds never jerk back.
    const float clock = t + 1.3f * smooth(.4f, 2.31f, t) + 1.65f * smooth(8.3f, 11.4f, t) +
                        1.1f * smooth(15.3f, 17.1f, t) + 2.4f * smooth(22.4f, 25.1f, t) +
                        1.87f * smooth(47.8f, 50.0f, t);
    const float s = clock * .138f;
    constexpr int extra = 182;
    Shaft row[W + extra * 2 + 1];
    for (int layer = 0; layer < 3; layer++) {
        const float l = layer, dx = layer == 0 ? .148f : layer == 1 ? .268f : .45f;
        const float depth = layer == 0 ? 1.f : layer == 1 ? .72f : .55f;
        const float stretch = layer == 0 ? 1.f : layer == 1 ? .53f : .32f;
        for (int i = -extra; i <= W + extra; i++) {
            float x = (i - X) / X, r = fabsf(x);
            float rad = smooth(.14f, .66f, r);
            float flash = bell((wave[3] - .78f * r) / .52f);
            float snow = bell((wave[0] - .65f * r) / .50f) + bell((wave[1] - .71f * r) / .51f) +
                         bell((wave[2] - .79f * r) / .55f) + bell((wave[4] - .77f * r) / .69f);
            float u =
                x +
                (.132f * sinf(s * .94f + l * 4.12f) + .029f * sinf(2.42f * s + 2.12f * x + 2 * l)) *
                    (1 - .13f * l) +
                2.55f * l;
            float fold =
                .73f * sinf(u * 7.8f + s * .53f) + .46f * sinf(u * 14.12f - s * .53f + 2.6f * l);
            float wind = .58f * noise(3.3f * u + 7.5f, 1.64f * s - 4.8f * l) +
                         .15f * noise(12.3f * u + 4.f, .91f * s);
            float pos = u * 1.8f + .041f * fold + .071f * wind;
            float grain = noise(9.6f * pos, s * 1.2f) + .38f * noise(22.5f * pos + 76, s * 1.23f) +
                          .16f * noise(51.f * pos, 1.58f * s);
            float base = 110 + 205 * r + 55 * l + 31 * sinf(3.6f * x - .53f * s + l);
            float h = base + (83 * fold + 36 * wind + 11 * grain) * depth +
                      24 * sinf(9.2f * u - 1.3f * s);
            h -= 21 * snow + 18 * flash;
            float pulse = swell + .42f * flash + .22f * snow + .15f * last + .032f * after;
            pulse += .09f * bell(wave[0] / 1.52f);
            float along = .68f + .43f * noise(5.3f * pos + 12, 1.f * s) + .16f * grain +
                          .12f * sinf(3.83f * pos + 1.7f * s);
            float w = pos * 36.1f + s * (layer == 1 ? .37f : -.21f);
            float hair = .26f * noise(w + 2.3f, 1.82f * s) + .18f * noise(3.41f * w, 1.22f * s) +
                         .117f * noise(6.73f * w + 12, 2.71f * s) +
                         .059f * noise(13.37f * w, 2.2f * s);
            float str = stretch * pulse * (.018f + .982f * rad) * max(.13f, along) *
                        (.85f + .21f * noise(x * 5 + 32 * l, s * .72f));
            float len = depth * (1.02f + .28f * noise(4.3f * pos + 36, s * .63f) + .13f * grain +
                                 .16f * hair);
            float color =
                sat(.47f + .26f * sinf(u * 6.1f - .9f * s + 2.6f * l) + .17f * wind + .30f * x);
            float side = smooth(-.85f, .81f, x);
            color = lerp1(color, side, .45f * last + .23f * green);
            float pink = heart * (.63f + .25f * color) + last * (.02f + .56f * color);
            C low = mix(C(.035f, .66f, .91f), C(.065f, .36f, .79f), color);
            low = mix(low, C(.02f, .95f, .62f), green * (.96f - .36f * color));
            low = mix(low, C(.034f, .68f, .74f), .71f * after);
            low = mix(low, C(.84f, .245f, .61f), pink);
            low = mix(low, C(.09f, .71f, .91f), last * .79f * (1 - side));
            low = mix(low, C(1.f, .596f, .24f), flash * .93f + snow * last * .32f);
            C mid = mix(C(.025f, .46f, .77f), C(.29f, .176f, .68f), color);
            mid = mix(mid, C(.16f, .71f, .64f), green * (.69f - .44f * color));
            mid = mix(mid, C(.53f, .12f, .57f), pink * .79f);
            mid = mix(mid, C(.078f, .34f, .62f), after);
            mid = mix(mid, C(.94f, .49f, .17f), flash * .76f);
            C upper = mix(C(.063f, .167f, .52f), C(.337f, .10f, .48f), color);
            upper = mix(upper, C(.52f, .16f, .56f), pink * .74f);
            upper = mix(upper, C(.044f, .224f, .46f), after * .61f);
            row[i + extra] = {h, 2.f / max(.37f, len), low * (str * (.91f + .37f * hair)),
                              mid * (str * (.88f + hair)),
                              upper * (str * max(.11f, .95f + 1.87f * hair))};
        }
        // All field lines point to the same station at the magnetic zenith.
        for (int j = 0; j < 614; j++) {
            const float bottom = smooth(614, 499, j);
            float q = 1 + (244 - j) * (dx / X);
            int left = max(0, int(X - (X + extra - 2) / q));
            int right = min(W, W - left);
            C *dest = p.rgb.data() + j * W;
            for (int i = left; i < right; i++) {
                float pos = (i - X) * q + X + extra;
                int k = int(pos);
                float f = pos - k;
                auto &a = row[k];
                auto &b = row[k + 1];
                float h = lerp1(a.h, b.h, f);
                if (j > h + 196)
                    continue;
                float v = lerp1(a.v, b.v, f);
                float off = (h - j) * v + 464.f;
                int z = int(off);
                if (unsigned(z) >= 2047)
                    continue;
                float g = off - z;
                auto top = spectrum.e[z];
                auto edge = spectrum.e[z + 1];
                float red = lerp1(top.violet, edge.violet, g);
                float green = lerp1(top.oxygen, edge.oxygen, g);
                float purple = lerp1(top.plasma, edge.plasma, g);
                C c = mix(a.high, b.high, f) * red + mix(a.lower, b.lower, f) * green +
                      mix(a.mid, b.mid, f) * purple;
                dest[i] += c * bottom;
            }
        }
    }
}
} // namespace snowveil
inline void northern(Pic &p, float t) {
    snowveil::draw(p, t);
}
