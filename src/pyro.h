#pragma once
// Render directly into the sky pass, before mountain occlusion and water reflection.
namespace midnight_pyro {
struct Shell {
    float t, x, y, radius, duration, lift, drift;
    int count;
    unsigned seed;
    C outside, pistil, ashes;
};
inline void split(Pic &p, float time, const Shell &s, float strength) {
    const float a = time - s.t;
    if (a < -s.lift || a > s.duration + 1.40f || strength <= 0)
        return;
    const C flame(1, .79, .47), whiteHot(1, .93, .79);
    const float scale = s.radius / 243.f;
    const bool large = s.radius > 160;
    const float intensity = strength * (large ? 1.f : .87f);
    const float wind = .72f * s.drift;
    // Rising comet. Its plume comprises free-falling cinders of different lifetimes.
    if (a < .79f) {
        Rand r{s.seed ^ 0xcd6832c4u};
        float length = 540 - s.y;
        float dx = s.drift * 2.46f;
        auto ascent = [&](float u) {
            return s.x + dx * (1 - u) + 3.1f * sinf(6.283f * u) * sq(1 - u) + u * (1 - u) * s.drift;
        };
        auto altitude = [&](float u) { return s.y + length * (1 - u) * (1 - .52f * u); };
        int k = large ? 430 : 247;
        float u = sat(1 + a / s.lift);
        for (int i = 0; i < k; i++) {
            float q = (i + r()) / k;
            if (q > u)
                break;
            float age = a + (1 - q) * s.lift;
            float speed = r(-1, 1);
            float x = ascent(q) + (.22f + age * (8.f + abs(speed) * 6)) * r.n() + wind * age;
            float y = altitude(q) + r.n() * (1 + age * 9) + age * (64 * age - 23);
            float fade = 1 - smooth(.03f, r(.16f, .72f), age);
            float v = r(.5, 1) * (.24f + sq(.5f + .5f * sinf(r(0, 6.28f) + a * 24))) *
                      smooth(.02f, .15f, q) * fade;
            C col = mix(s.ashes, whiteHot, sq(sat(1 - age * 7))) * intensity;
            if (v > .003f)
                p.bulb(x, y, .59f + .38f * sq(speed), col * (v * 1.48f));
        }
        if (a < 0) {
            C head = whiteHot * (intensity * smooth(0, .16f, u));
            for (int j = 0; j < 42; j++) {
                float w = max(0.f, u - j * .0014f);
                p.bulb(ascent(w), altitude(w), 1.23f, head * ((1 - j / 42.f) * .54f));
            }
            p.bulb(ascent(u), altitude(u), 3.f, head * .65f);
            p.bulb(ascent(u), altitude(u), 14.f, s.ashes * (head.r * .16f));
            p.glint(ascent(u), altitude(u), 10.f, head * .95f, .18f);
            return;
        }
    }
    // Warm scattered light suspended around the ignition point.
    float ignition = bell((a - .032f) / .10f);
    if (a < .38f) {
        p.bulb(s.x, s.y, 10 + 59 * a, whiteHot * (ignition * .90f * intensity));
        p.bulb(s.x, s.y, 43 + 78 * a, s.ashes * (ignition * .36f * intensity));
        p.glint(s.x, s.y, 39 * scale + 12, whiteHot * (ignition * 5 * intensity), .17f);
    }
    float mist = smooth(0, .16f, a) * (1 - smooth(.3f, s.duration + .45f, a));
    if (mist > 0) {
        Rand rr{s.seed ^ 0x9811d703u};
        C tint = mix(s.outside, s.pistil, .42f);
        float d = s.radius * (1 - expf(-1.80f * a));
        p.bulb(s.x + wind * a, s.y + 12 * a, .59f * s.radius, tint * (.042f * mist * intensity));
        for (int j = 0; j < 15; j++) {
            float ang = rr(0, TAU), rad = d * rr(.07f, .75f);
            float x = s.x + cosf(ang) * rad + wind * a, y = s.y + sinf(ang) * rad + 14 * a * a;
            float w = rr(.073f, .245f) * s.radius + 6 * a;
            p.blob(x, y, w * 1.34f, w,
                   mix(s.ashes, tint, rr()) * (mist * rr(.004f, .024f) * intensity),
                   rr(-.64f, .64f));
        }
    }
    // Outer chrysanthemum and a smaller, independently timed central blossom.
    // Each burning star keeps moving while small detached embers decelerate more rapidly.
    int outer = s.count, mid = outer + int(outer * .46f), small = mid + int(outer * .59f);
    float yAccel = large ? 34.f : 23.f;
    float drift = wind * .55f;
    for (int j = 0; j < small; j++) {
        Rand rng{s.seed ^ (0x9e3779b9u * unsigned(j + 3))};
        bool core = j >= outer && j < mid, dust = j >= mid;
        float delay = core ? rng(.040f, .124f) : dust ? rng(.008f, .125f) : rng(-.002f, .033f);
        float u = a - delay;
        float life = s.duration * rng(.77f, 1.12f) * (core ? .65f : dust ? .88f : 1.f);
        if (u <= 0 || u >= life + 1.35f)
            continue;
        float leading = rng();
        bool streamer = !core && !dust && leading < .375f;
        float z = core   ? rng(-1, 1)
                  : dust ? rng(-1, .85f)
                         : (float(j) + rng()) / outer * 1.965f - .983f;
        float angle = 2.399963f * j + rng(-.106f, .106f) + (s.seed % 1243) * .05f;
        float dirX = cosf(angle), dirY = sinf(angle);
        float r = s.radius * sqrtf(1.f - z * z) * rng(.885f, 1.093f);
        if (core)
            r *= rng(.30f, .56f);
        else if (dust)
            r *= rng(.37f, 1.10f);
        float vx = dirX * r, vy = dirY * r * .977f;
        float breeze = drift + rng(-8, 8);
        float bendX = rng(-5, 5), bendY = rng(-3, 3);
        float k = rng(1.65f, 2.46f) * (large ? 1.f : 1.19f) * (core ? 1.19f : 1);
        float acc = yAccel * rng(.75f, 1.16f) * (core ? .71f : 1.f);
        float phase = rng(0, TAU);
        float drag = expf(-k * u), path = 1 - drag;
        float warped = sinf(u * 3.2f + phase) - sinf(phase);
        float xx = s.x + breeze * u + vx * path + bendX * warped * path;
        float yy = s.y + vy * path + acc * u * u + bendY * warped * path;
        float speedX = vx * k * drag + breeze + 3.2f * bendX * cosf(u * 3.2f + phase) * path;
        float speedY = vy * k * drag + 2.f * acc * u + 3.2f * bendY * cosf(u * 3.2f + phase) * path;
        float rel = u / life;
        float brightness = (.88f + .19f * z) * rng(.63f, 1.19f) * intensity;
        float burn = smooth(0, .050f, u) * (1 - smooth(.57f, 1.f, rel)) * .8f +
                     .20f * (1 - smooth(.13f, .81f, rel));
        float spark = .5f + .5f * cosf(phase + rng(12, 27) * u);
        float blink = sq(sq(spark));
        bool strobe = rng() < .176f;
        float light = brightness * burn * (strobe ? .24f + 1.42f * blink : .71f + .44f * sq(spark));
        C fire = core ? s.pistil : dust ? mix(s.pistil, s.outside, rng()) : s.outside;
        if (!core && !dust && rng() < .24f)
            fire = mix(fire, whiteHot, rng(.44f, .93f));
        C ash = streamer ? mix(s.ashes, flame, .53f) : mix(s.ashes, fire, .40f);
        C head = mix(fire, ash, smooth(.40f, 1, rel) * .55f);
        head = mix(head, whiteHot, .28f * (1 - smooth(.03f, .35f, u)));
        float width = rng(.82f, 1.42f) * (dust ? .76f : core ? .95f : 1.06f);
        if (light > .001f) {
            // Short shutter exposure in the direction of travel.
            float shutter = min(u, .0155f) * (dust ? .42f : 1.f);
            float length = hypotf(speedX, speedY) * shutter;
            int n = min(14, int(length / 1.05f) + 1);
            C tip = head * (light * (dust ? 1.36f : 2.3f));
            for (int b = 0; b < n; b++) {
                float offset = (b + .5f) / n;
                p.bulb(xx - speedX * shutter * offset, yy - speedY * shutter * offset, width,
                       tip * ((1.53f - 1.05f * offset) * (1.f / n + .18f)));
            }
            if (!dust) {
                p.bulb(xx, yy, width * 3.24f, head * (light * .24f));
                if (strobe)
                    p.glint(xx, yy, 9.f, head * (blink * light * 1.12f), -.2f);
            }
        }
        if (dust)
            continue;
        float tailLife = streamer ? 1.18f : core ? .48f : .73f;
        int num = (large ? 158 : 104) * (streamer ? 2.f : core ? .59f : 1.f);
        float weight = (streamer ? 1.60f
                        : core   ? .70f
                                 : 1.15f) *
                       (.12f + .88f * smooth(.06f, .42f, u));
        for (int i = 0; i < num; i++) {
            // Each emission is immutable across frames, including inactive intervals.
            float frac = (i + .55f) / num, tm = life * (.34f * frac + .66f * sq(frac));
            if (tm > u)
                break;
            if (u - tm > tailLife + .055f)
                continue;
            Rand g{s.seed ^ (0xe9f5ab17u * (j + 111)) ^ (0x95e9819fu * (i + 15))};
            tm += life * g(-.49f, .49f) * (.34f + 1.32f * frac) / num;
            float age = u - tm, lifetime = tailLife * g(streamer ? .75f : .44f, 1.04f);
            if (age < 0 || age > lifetime)
                continue;
            float rise = 1 - expf(-k * tm);
            float slower = g(12, 24);
            float advect = (1 - expf(-age * slower)) / slower;
            float dist = rise + advect * k * (1 - rise) * g(.17f, .79f);
            float spread = (.109f + age * g(3.f, 10.f)) * (streamer ? .33f : .68f);
            float local = (sinf(tm * 3.2f + phase) - sinf(phase)) * rise;
            float x = s.x + vx * dist + breeze * u + local * bendX + spread * g.n();
            float y = s.y + vy * dist + acc * tm * tm +
                      age * (acc * (.64f * tm + age * .56f) + g(-4, 5)) + local * bendY +
                      spread * g.n();
            float ratio = age / lifetime;
            float v = brightness * g(.54f, 1.29f) * weight * (1 - smooth(.57f, 1.f, tm / life)) *
                      smooth(0, .13f, tm);
            v *= smooth(0, .028f, age) * (1 - smooth(.06f, 1, ratio));
            float flash = .5f + .5f * sinf(g(0, TAU) + g(16, 39) * age);
            v *= .32f + 1.04f * sq(sq(flash));
            if (v < .006f)
                continue;
            C trail = mix(fire, ash, smooth(0, .39f, ratio));
            float rad = g(.58f, 1.07f);
            p.bulb(x, y, rad, trail * v);
            if (v > .44f && g() < .16f)
                p.bulb(x, y, rad * 2.7f, trail * (v * .153f));
        }
    }
}
} // namespace midnight_pyro
inline void fireworks(Pic &p, float t) {
    if (t < 40.6f || t >= 51.95f)
        return;
    using namespace midnight_pyro;
    const C champagne(1, .62, .21), silver(1, .92, .86), ice(.40, .70, 1), bud(1, .26, .45),
        rose(1, .39, .46), honey(1, .48, .13), frost(.58, .79, 1);
    const Shell show[] = {
        {41.1f, 333, 247, 192, 2.03f, .50f, 11, 117, 311823u, champagne, bud, honey},
        {41.36f, 1610, 257, 198, 1.93f, .57f, -10, 109, 84339u, frost, rose, champagne},
        {47.82f, 1404, 142, 116, 1.36f, .42f, -7, 73, 30301u, rose, silver, honey},
        {48.27f, 497, 138, 132, 1.41f, .43f, 8, 73, 40128u, ice, champagne, frost},
        {48.58f, 246, 179, 195, 2.23f, .63f, 8, 114, 632551u, rose, frost, champagne},
        {48.8f, 1671, 178, 192, 2.25f, .67f, -5, 124, 51362u, champagne, ice, honey},
        {50.16f, 600, 159, 95, 2.02f, .47f, 6, 72, 713851u, silver, rose, champagne},
        {50.57f, 1282, 201, 106, 2.03f, .48f, -7, 74, 19173u, rose, frost, honey}};
    for (const auto &s : show)
        split(p, t, s, .63f * (1 - smooth(51.32f, 51.9f, t)));
}
