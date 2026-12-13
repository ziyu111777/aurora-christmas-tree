#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "base.h"
#include "pyro.h"
#include "newsky.h"
#include "landscape.h"
#include "magic.h"
#include "water.h"
#include "holiday.h"
#include "story.h"
#include "duet.h"
#include "light.h"
#include "midnight.h"
#include "spin.h"
#include "lace.h"
#include "rays.h"
#include "crescendo.h"
#include "greeting.h"
// 按从远到近的顺序绘制。最后把树和灯火投到湖面，再补前景雪花。
void paintFrame(Pic &p, float t) {
    landscapeFrame(p, t);
    skywork::mist(p, t);
    water(p, t);
    snow(p, t, 0);
    background(p, t);
    pine::vignette(p, t);
    pine::mantle(p, t);
    lace::filigree(p, t);
    starTree(p, t);
    foreground(p, t);
    mirror(p, t);
    snow(p, t, 1);
    flares(p, t);
    perspective(p, t);
}
void frame(vector<uint8_t> &f, float t) {
    Pic p;
    paintFrame(p, t);
    // 开头光迹移动较快，额外采样前后两个时刻以减轻跳动。
    float motion = t > .44f && t < 2.04f ? .31f : t > 2 && t < 7.86f ? .25f : 0;
    if (motion > 0) {
        Pic b;
        paintFrame(b, t - motion / 60);
        Pic c;
        paintFrame(c, t + motion / 60);
        for (int j = 0; j < W * H; j++)
            p.rgb[j] = p.rgb[j] * .40f + (b.rgb[j] + c.rgb[j]) * .30f;
    }
    greeting::endCard(p, t);
    glow(p);
    pack(p, f, roundf(t * 60));
}
int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    if (argc != 5) {
        fprintf(stderr, "Usage: tree start_frame end_frame_exclusive workers mask.raw\n");
        return 2;
    }
    int f0 = atoi(argv[1]), f1 = atoi(argv[2]), n = atoi(argv[3]);
    if (f0 < 0 || f1 <= f0 || f1 > 3240 || n < 1 || n > 32)
        return 2;
    greeting::loadmask(argv[4]);
    init();
    atmosphere();
    landscape();
    pine::build();
    lace::setup();
    load();
    buildButterfly();
    skywork::voidinit();
    lunaInit();
    villageInit();
    trainInit();
    fprintf(stderr, "Loaded %zu particles.\n", pine::total);
    // 多线程并行计算，严格按帧序将 RGB24 像素流交给 FFmpeg。
    auto start = chrono::steady_clock::now();
    vector<thread> workers;
    mutex m;
    condition_variable cv;
    int cur = f0;
    for (int j = 0; j < n; j++) {
        workers.emplace_back([&, j]() {
            vector<uint8_t> f;
            for (int i = f0 + j; i < f1; i += n) {
                frame(f, i / 60.f);
                {
                    unique_lock<mutex> lock(m);
                    cv.wait(lock, [&] { return cur == i; });
                    if (fwrite(f.data(), 1, f.size(), stdout) != f.size())
                        exit(1);
                    ++cur;
                    if ((i + 1) % 30 == 0 || i == f1 - 1)
                        fprintf(
                            stderr, "%d/%d  %.2fs\n", i + 1 - f0, f1 - f0,
                            chrono::duration<double>(chrono::steady_clock::now() - start).count());
                }
                cv.notify_all();
            }
        });
    }
    for (auto &t : workers)
        t.join();
}
