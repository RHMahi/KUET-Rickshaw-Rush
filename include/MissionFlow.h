#ifndef MISSION_FLOW_H
#define MISSION_FLOW_H

#include <cstddef>

namespace KUET {

    // True when idx names one of the story missions (0 .. count-1).
    // After the last mission is finished the index moves past the end, and
    // anything that indexes the mission/passenger lists must check this first.
    inline bool isStoryMissionIndex(int idx, std::size_t count) {
        return idx >= 0 && static_cast<std::size_t>(idx) < count;
    }

}

#endif
