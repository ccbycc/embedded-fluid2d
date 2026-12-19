#include <doom_fire/doom_fire.h>
#include <fluid2d/fluid_solver.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

int stepsFromArguments(int argc, char** argv) {
    if (argc < 2) {
        return 10000;
    }
    const int steps = std::atoi(argv[1]);
    return steps > 0 ? steps : 10000;
}

void printRate(const char* name, std::size_t workspace_bytes, int steps,
               double elapsed_ms) {
    const double microseconds_per_step = elapsed_ms * 1000.0 / steps;
    const double steps_per_second = steps * 1000.0 / elapsed_ms;
    std::printf("%s workspace_bytes=%zu steps=%d total_ms=%.3f "
                "us_per_step=%.3f steps_per_second=%.1f\n",
                name, workspace_bytes, steps, elapsed_ms,
                microseconds_per_step, steps_per_second);
}

}  // namespace

int main(int argc, char** argv) {
    const int steps = stepsFromArguments(argc, argv);

    {
        fluid2d::Config config;
        const std::size_t workspace_bytes =
            fluid2d::FluidSolver::requiredMemory(config);
        if (workspace_bytes == 0U) {
            std::fprintf(stderr, "fluid2d: invalid default configuration\n");
            return 1;
        }

        std::vector<unsigned char> workspace(workspace_bytes);
        fluid2d::FluidSolver solver;
        if (solver.initialize(config, workspace.data(), workspace.size()) !=
            fluid2d::Status::Ok) {
            std::fprintf(stderr, "fluid2d: initialization failed\n");
            return 1;
        }
        solver.setGravity(0.35f, 0.75f);

        volatile float sink = 0.0f;
        const auto start = Clock::now();
        for (int frame = 0; frame < steps; ++frame) {
            if (solver.step(1.0f / 30.0f) != fluid2d::Status::Ok) {
                std::fprintf(stderr, "fluid2d: step failed at %d\n", frame);
                return 1;
            }
            const fluid2d::ParticleView particles = solver.particles();
            if (particles.count > 0U) {
                sink += particles.positions_xy[0];
            }
        }
        const auto end = Clock::now();
        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(end - start).count();
        printRate("fluid2d", workspace_bytes, steps, elapsed_ms);
        if (sink == -1.0f) {
            std::printf("unused sink: %.1f\n", static_cast<double>(sink));
        }
    }

    {
        doom_fire::Config config;
        const std::size_t workspace_bytes =
            doom_fire::DoomFire::requiredMemory(config);
        if (workspace_bytes == 0U) {
            std::fprintf(stderr, "doom_fire: invalid default configuration\n");
            return 1;
        }

        std::vector<unsigned char> workspace(workspace_bytes);
        doom_fire::DoomFire fire;
        if (fire.initialize(config, workspace.data(), workspace.size(),
                            0x12345678U) != doom_fire::Status::Ok) {
            std::fprintf(stderr, "doom_fire: initialization failed\n");
            return 1;
        }

        volatile float sink = 0.0f;
        const auto start = Clock::now();
        for (int frame = 0; frame < steps; ++frame) {
            const float gravity_x =
                static_cast<float>((frame % 21) - 10) * 0.25f;
            const std::uint32_t time_ms =
                1000U + static_cast<std::uint32_t>(frame) * 33U;
            if (fire.step(gravity_x, time_ms) != doom_fire::Status::Ok) {
                std::fprintf(stderr, "doom_fire: step failed at %d\n", frame);
                return 1;
            }
            const doom_fire::HeatView heat = fire.heatGrid();
            if (heat.width > 0U && heat.height > 0U) {
                sink += heat.values[0];
            }
        }
        const auto end = Clock::now();
        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(end - start).count();
        printRate("doom_fire", workspace_bytes, steps, elapsed_ms);
        if (sink == -1.0f) {
            std::printf("unused sink: %.1f\n", static_cast<double>(sink));
        }
    }

    return 0;
}
