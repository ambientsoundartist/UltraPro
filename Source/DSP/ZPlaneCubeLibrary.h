#pragma once

#include "ZPlaneFilter.h"
#include <vector>
#include <algorithm>

namespace up94 {

// Defined in ZPlaneFilterCatalog288.cpp
// Clean-room catalog of all 289 UltraProteus filters (F000 Null Filter through F288 AllPoleDst2)
// in the exact order of the 1994 Operation Manual (FI434 Rev. A, pp. 178-234).
void populateFull288FilterCatalog(std::vector<ZPlaneCube>& cubes);

class ZPlaneCubeLibrary {
public:
    ZPlaneCubeLibrary() { populateFull288FilterCatalog(cubes); }

    const std::vector<ZPlaneCube>& getCubes() const noexcept { return cubes; }
    int getNumCubes() const noexcept { return static_cast<int>(cubes.size()); }
    const ZPlaneCube* getCube(int index) const noexcept {
        if (cubes.empty()) return nullptr;
        return &cubes[std::clamp(index, 0, static_cast<int>(cubes.size()) - 1)];
    }

private:
    std::vector<ZPlaneCube> cubes;
};

} // namespace up94
