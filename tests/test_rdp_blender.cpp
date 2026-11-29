#include "shared/rt64_blender.h"

#include <cstdio>
#include <cstdlib>

using interop::Blender;
using interop::OtherMode;

void require(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}

int main() {
    // Quick Race car reflection: pixel * fog alpha + framebuffer * one.
    const OtherMode reflection{0x055a4345, 0x08ac40};
    const auto requirements = Blender::checkEmulationRequirements(reflection);
    require(requirements.approximateEmulation == Blender::Approximation::FramebufferAdditive,
            "The car reflection needs an additive framebuffer blend");
    require(Blender::usesAlphaBlend(reflection), "The additive blend needs the dual-source alpha output");

    // Clearing B in both cycles selects ordinary 1-A framebuffer blending.
    const OtherMode translucent{reflection.L & ~0x000A0000u, reflection.H};
    require(Blender::usesAlphaBlend(translucent) &&
                Blender::checkEmulationRequirements(translucent).simpleEmulation,
            "Ordinary translucency should use the existing alpha blend");

    const OtherMode two_cycle{reflection.L & ~FORCE_BL, reflection.H | G_CYC_2CYCLE};
    require(Blender::checkEmulationRequirements(two_cycle).approximateEmulation !=
                Blender::Approximation::FramebufferAdditive,
            "A two-cycle mode with only its first cycle blended cannot use the one-cycle approximation");
}
