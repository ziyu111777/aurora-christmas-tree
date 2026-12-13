void starTree(Pic &p, float t) {
    float time = pine::reveal(t), h = heightAt(time);
    float lum = pine::fade(t), intro = 1 - smooth(.39f, 1.52f, t);
    float gold = pine::warming(t);
    float wisps = band(12.4, 15.2, 19.9, 21.4, t);
    float alive = band(27, 30, 37.5, 40.4, t);
    float final = smooth(39, 48, t);
    float k = .83f - .64f * wisps - .61f * alive - .12f * final;
    if (intro > .003f)
        ribbon(p, t + 14, 1, intro * .97f, 0);
    if (t > 1.92f) {
        ribbon(p, time, h, k * lum, gold);
        if (t < 12.7f)
            magicDust(p, time, h, 1 - smooth(8.43f, 12.65f, t));
    }
    float start = band(1.49f, 1.72f, 1.93f, 2.1f, t);
    if (start > .001f) {
        V a = {X, 752 + 36 * smooth(1.83f, 2.12f, t)};
        crystal(p, a.x, a.y, 50, 0, start);
        comet(p, a, 29, 0, white, start);
    }
    if (t > 1.91f && t < 8.62f)
        mainstar(p, time, h, band(1.91f, 2.07f, 8.3f, 8.62f, t));
    float crown = (1 - smooth(.53f, .79f, t)) + smooth(8.23, 8.53, t);
    crown *= 1 - band(20.02f, 20.37f, 23.43f, 23.83f, t);
    if (crown > .001f) {
        float d = bell((t - .49f) / .20f) + bell((t - 8.37f) / .18f) +
                  .54f * bell((t - 15.4f) / .26f) + bell((t - 23.79f) / .28f) +
                  bell((t - 40.63f) / .28f) + bell((t - 48.10f) / .24f);
        float power = crown * (.94f + .05f * sinf(t * 2.6f)) * sqrtf(lum);
        float rad = 63.8f + 3.5f * sinf(t * 2.7f) + 7 * d;
        float y = Top + .62f * cosf(t * 3.04f);
        C c = mix(white, ivory, .13f + .76f * gold);
        p.bulb(X, y, 136, mix(C(.036, .20, .41), C(.39, .152, .038), gold) * (.68f * power));
        crystal(p, X, y, rad, .027f * sinf(t * 1.58f), power * 1.19f);
        comet(p, {X, y}, 26 + 12 * d, 0, c, power * (.64f + d * .37f));
        p.blob(X, y, 248 + 223 * d, 1.02f, c * (power * (.36f + .67f * d)));
        if (d > .009f) {
            p.bulb(X, y, 143, c * (d * .36f));
            p.glint(X, y, 275, ivory * (d * .98f), -.18f);
        }
    }
}
