#include "Scenes/SceneRegistry.h"

namespace vge {

// Only the shaders. The C++ scenes are in the development build, see Targets/Dev/SceneList.cpp.
std::vector<SceneEntry> getCppScenes() {
    return {};
}

std::string getDefaultSceneName() {
    return "random";
}

}  // namespace vge
