#pragma once

#include "storage/TripRecord.h"

namespace corolla {

// Trip persistence in NVS. Callers must rate-limit save() (flash wear).
class TripStore {
public:
    void begin();
    bool load(TripRecord& record) const;
    bool save(const TripRecord& record) const;
};

}  // namespace corolla
