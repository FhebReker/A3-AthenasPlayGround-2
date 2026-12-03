#pragma once
#include "Unit.h"

class HorseKnight : public Unit {
    public:
        HorseKnight();
        int calculateAttackRange() const override;
        std::unique_ptr<Unit> clone() const override;
        void executeSpecialAbility() override;
};