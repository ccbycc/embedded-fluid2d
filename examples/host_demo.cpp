#include <doom_fire/doom_fire.h>
#include <fluid2d/fluid_solver.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

bool writePgm(const std::string& path, const float* values, std::size_t width,
              std::size_t height, std::size_t stride, float scale,
              bool x_major) {
    std::ofstream output(path.c_str(), std::ios::binary);
    if (!output) return false;
    output << "P5\n" << width << " " << height << "\n255\n";
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const std::size_t index = x_major ? x * stride + y
                                              : y * stride + x;
            const float normalized =
                scale > 0.0f ? values[index] / scale : 0.0f;
            const float clamped = std::max(0.0f, std::min(1.0f, normalized));
            const unsigned char pixel = static_cast<unsigned char>(
                clamped * 255.0f + 0.5f);
            output.write(reinterpret_cast<const char*>(&pixel), 1);
        }
    }
    return static_cast<bool>(output);
}

bool writeFluidCsv(const std::string& path,
                   const fluid2d::ParticleView& particles) {
    std::ofstream output(path.c_str());
    if (!output) return false;
    output << "index,x,y,vx,vy\n";
    for (std::size_t i = 0; i < particles.count; ++i) {
        output << i << ',' << particles.positions_xy[2U * i] << ','
               << particles.positions_xy[2U * i + 1U] << ','
               << particles.velocities_xy[2U * i] << ','
               << particles.velocities_xy[2U * i + 1U] << '\n';
    }
    return static_cast<bool>(output);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string prefix = argc > 1 ? argv[1] : "embedded_fluid2d_demo";
    const int frames = argc > 2 ? std::max(1, std::atoi(argv[2])) : 120;

    fluid2d::Config fluid_config;
    const std::size_t fluid_bytes =
        fluid2d::FluidSolver::requiredMemory(fluid_config);
    std::vector<unsigned char> fluid_workspace(fluid_bytes);
    fluid2d::FluidSolver fluid;
    if (fluid.initialize(fluid_config, fluid_workspace.data(),
                         fluid_workspace.size()) != fluid2d::Status::Ok) {
        return 1;
    }
    fluid.setGravity(0.35f, 0.75f);
    for (int frame = 0; frame < frames; ++frame) {
        if (fluid.step(1.0f / 30.0f) != fluid2d::Status::Ok) return 1;
    }
    const fluid2d::GridView density = fluid.densityGrid();
    if (!writePgm(prefix + "_fluid_density.pgm", density.values, density.width,
                  density.height, density.stride, density.rest_density, true) ||
        !writeFluidCsv(prefix + "_fluid_particles.csv", fluid.particles())) {
        return 1;
    }

    doom_fire::Config fire_config;
    const std::size_t fire_bytes =
        doom_fire::DoomFire::requiredMemory(fire_config);
    std::vector<unsigned char> fire_workspace(fire_bytes);
    doom_fire::DoomFire fire;
    if (fire.initialize(fire_config, fire_workspace.data(),
                        fire_workspace.size(), 0x12345678U) !=
        doom_fire::Status::Ok) {
        return 1;
    }
    for (int frame = 0; frame < frames; ++frame) {
        const float gravity_x =
            static_cast<float>((frame % 21) - 10) * 0.25f;
        if (fire.step(gravity_x,
                      1000U + static_cast<std::uint32_t>(frame) * 33U) !=
            doom_fire::Status::Ok) {
            return 1;
        }
    }
    const doom_fire::HeatView heat = fire.heatGrid();
    return writePgm(prefix + "_fire_heat.pgm", heat.values, heat.width,
                    heat.height, heat.stride, heat.max_heat, false)
               ? 0
               : 1;
}
