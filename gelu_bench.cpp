#include "acl/acl.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <chrono>
#include <vector>
#include <algorithm>
#include <string>

extern "C" void launch_gelu(void* x, void* y, uint32_t total, uint32_t ver, void* stream);

int main(int argc, char** argv) {
    uint32_t total = 65536;
    uint32_t version = 2;
    int warmup = 1, iters = 3;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--n" && i + 1 < argc) total = std::atoi(argv[++i]);
        else if (a == "--version" && i + 1 < argc) version = std::atoi(argv[++i]);
        else if (a == "--warmup" && i + 1 < argc) warmup = std::atoi(argv[++i]);
        else if (a == "--iters" && i + 1 < argc) iters = std::atoi(argv[++i]);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    aclrtStream stream;
    aclrtCreateStream(&stream);

    std::vector<float> h_x(total), h_y(total), h_ref(total);
    srand(42);
    for (uint32_t i = 0; i < total; ++i)
        h_x[i] = ((float)rand() / RAND_MAX) * 10.0f - 5.0f;
    for (uint32_t i = 0; i < total; ++i) {
        float v = h_x[i];
        h_ref[i] = 0.5f * v * (1.0f + std::erff(v * 0.70710678118f));
    }

    void *d_x = nullptr, *d_y = nullptr;
    aclrtMalloc(&d_x, total * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(&d_y, total * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(d_x, total * sizeof(float), h_x.data(),
                total * sizeof(float), ACL_MEMCPY_HOST_TO_DEVICE);

    for (int i = 0; i < warmup; ++i)
        launch_gelu(d_x, d_y, total, version, stream);
    aclrtSynchronizeStream(stream);

    std::vector<double> times(iters);
    for (int i = 0; i < iters; ++i) {
        auto t0 = std::chrono::high_resolution_clock::now();
        launch_gelu(d_x, d_y, total, version, stream);
        aclrtSynchronizeStream(stream);
        auto t1 = std::chrono::high_resolution_clock::now();
        times[i] = std::chrono::duration<double, std::milli>(t1 - t0).count();
    }
    std::sort(times.begin(), times.end());
    double med = (iters % 2) ? times[iters / 2]
                              : 0.5 * (times[iters / 2 - 1] + times[iters / 2]);

    aclrtMemcpy(h_y.data(), total * sizeof(float), d_y,
                total * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);
    double max_abs = 0, max_rel = 0;
    for (uint32_t i = 0; i < total; ++i) {
        double a = fabs((double)h_y[i] - (double)h_ref[i]);
        double r = a / std::max(1e-9, fabs((double)h_ref[i]));
        if (a > max_abs) max_abs = a;
        if (r > max_rel) max_rel = r;
    }

    double sec = med / 1000.0;
    double flops = 6.0 * total;
    double bytes = 2.0 * total * 4;
    double gflops = (flops / sec) / 1e9;
    double gbps = (bytes / sec) / 1e9;

    printf("version,n,time_ms,gflops,gbps,max_abs_err,max_rel_err\n");
    printf("%u,%u,%.6f,%.4f,%.4f,%.3e,%.3e\n",
           version, total, med, gflops, gbps, max_abs, max_rel);

    aclrtFree(d_x);
    aclrtFree(d_y);
    aclrtDestroyStream(stream);
    aclrtResetDevice(0);
    aclFinalize();
    return 0;
}
