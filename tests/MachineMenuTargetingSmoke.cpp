#include "industrial_frontier/renderer/MachineMenuTargeting.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace industrial_frontier;
int main()
{
    const MachineTargetBounds crusher{0.0f,0.0f,4.0f,1.65f,-0.07f,2.35f,1.65f,0.0f};
    const MachineTargetRay front{0.0f,1.0f,0.0f,0.0f,0.0f,1.0f};
    const float face=MachineMenuTargeting::IntersectionDistance(front,crusher,6.0f);
    assert(face > 2.3f && face < 2.4f);
    const MachineTargetRay edge{1.49f,1.0f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(edge,crusher,6.0f) > 0.0f);
    const MachineTargetRay outside{2.0f,1.0f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(outside,crusher,6.0f) < 0.0f);
    const MachineTargetBounds sluice{0.0f,0.0f,4.0f,1.03f,-0.43f,0.65f,1.88f,0.0f};
    const MachineTargetRay low{0.55f,0.30f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(low,sluice,6.0f) > 0.0f);
    const MachineTargetBounds rotated{0.0f,0.0f,4.0f,1.03f,-0.43f,0.65f,1.88f,1.570796326f};
    const MachineTargetRay rotateEdge{1.4f,0.2f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(rotateEdge,rotated,6.0f) >= 0.0f);
    const MachineTargetRay tooHigh{0.0f,3.0f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(tooHigh,crusher,6.0f) < 0.0f);
    assert(MachineMenuTargeting::IntersectionDistance(front,crusher,2.0f) < 0.0f);
    const MachineTargetRay nearGround{0.0f,1.68f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::IntersectionDistance(nearGround,sluice,6.0f) < 0.0f);
    assert(MachineMenuTargeting::AssistedDistance(nearGround,sluice,6.0f) > 0.0f);
    const MachineTargetRay offCenter{0.0f,1.68f,0.0f,0.1f,-0.05f,1.0f};
    assert(MachineMenuTargeting::AssistedDistance(offCenter,sluice,6.0f) > 0.0f);
    const MachineTargetRay lookAway{0.0f,1.68f,0.0f,0.0f,0.0f,-1.0f};
    assert(MachineMenuTargeting::AssistedDistance(lookAway,sluice,6.0f) < 0.0f);
    const MachineTargetRay veryFar{0.0f,1.68f,0.0f,0.0f,0.0f,1.0f};
    assert(MachineMenuTargeting::AssistedDistance(veryFar,sluice,2.0f) < 0.0f);
    const MachineTargetBounds campfire{0.0f,0.0f,4.0f,1.15f,-0.12f,1.45f,1.15f,0.0f};
    const MachineTargetBounds furnace{0.0f,0.0f,4.0f,1.35f,-0.08f,2.45f,1.35f,0.0f};
    const MachineTargetBounds mill{0.0f,0.0f,4.0f,1.37f,-0.08f,2.30f,1.37f,0.0f};
    assert(MachineMenuTargeting::AssistedDistance(nearGround,campfire,6.0f) > 0.0f);
    assert(MachineMenuTargeting::IntersectionDistance(nearGround,furnace,6.0f) > 0.0f);
    assert(MachineMenuTargeting::IntersectionDistance(nearGround,mill,6.0f) > 0.0f);
    assert(MachineMenuTargeting::IntersectionDistance(nearGround,crusher,6.0f) > 0.0f);
    assert(MachineMenuTargeting::AssistedDistance(nearGround,sluice,6.0f) > 0.0f);
    std::cout<<"Machine targeting passed: exact, assisted low machines, rotation, back-facing and range exclusions\n";
}
