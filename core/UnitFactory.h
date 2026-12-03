#pragma once

#include <memory>
#include "Unit.h"
#include "UnitType.h"
#include "Faction.h"

class UnitFactory {
    public:
        static std::unique_ptr<Unit> createUnit(UnitType type, Faction owner, Position pos);
};