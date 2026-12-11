#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct Particle {
    float x, y, z;
    float vx, vy, vz;
    std::uint32_t color;
};

struct SoA {
    std::vector<float> x, y, z, vx, vy, vz;
    std::vector<std::uint32_t> color;

    explicit SoA(std::size_t n)
        : x(n), y(n), z(n), vx(n), vy(n), vz(n), color(n) {}
};

void step_aos(std::vector<Particle>& p) {
    for (auto& v : p) {
        v.x += v.vx;
        v.y += v.vy;
        v.z += v.vz;
    }
}

void step_soa(SoA& p) {
    for (std::size_t i = 0; i < p.x.size(); ++i) {
        p.x[i] += p.vx[i];
        p.y[i] += p.vy[i];
        p.z[i] += p.vz[i];
    }
}

template<class F>
double measure(F f) {
    const auto begin = std::chrono::steady_clock::now();
    f();
    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main(int argc, char** argv) {
    const std::size_t n =
        argc > 1 ? std::stoull(argv[1]) : 10000000;

    std::vector<Particle> aos(n);
    SoA soa(n);

    for (std::size_t i = 0; i < n; ++i) {
        const float v = static_cast<float>(i % 1000);
        aos[i] = {v, v + 1, v + 2, 0.25f, 0.5f, 0.75f, 0xffffffu};

        soa.x[i] = aos[i].x;
        soa.y[i] = aos[i].y;
        soa.z[i] = aos[i].z;
        soa.vx[i] = aos[i].vx;
        soa.vy[i] = aos[i].vy;
        soa.vz[i] = aos[i].vz;
        soa.color[i] = aos[i].color;
    }

    step_aos(aos);
    step_soa(soa);

    std::vector<double> ta, ts;
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "N: " << n
              << "\nParticle size: " << sizeof(Particle) << '\n';

    for (int run = 0; run < 5; ++run) {
        double a, s;

        if (run % 2 == 0) {
            a = measure([&] { step_aos(aos); });
            s = measure([&] { step_soa(soa); });
        } else {
            s = measure([&] { step_soa(soa); });
            a = measure([&] { step_aos(aos); });
        }

        ta.push_back(a);
        ts.push_back(s);
        std::cout << "Run " << run + 1
                  << ": AoS=" << a << " ms, SoA=" << s << " ms\n";
    }

    double ca = 0, cs = 0;
    for (std::size_t i = 0; i < n; ++i) {
        ca += static_cast<double>(aos[i].x) + aos[i].y + aos[i].z;
        cs += static_cast<double>(soa.x[i]) + soa.y[i] + soa.z[i];
    }

    std::cout << "AoS median: " << median(ta) << " ms\n";
    std::cout << "SoA median: " << median(ts) << " ms\n";
    std::cout << "Speedup AoS/SoA: " << median(ta) / median(ts) << '\n';
    std::cout << "Checksums: " << ca << " " << cs << '\n';

    return ca == cs ? 0 : 1;
}
