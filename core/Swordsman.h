#pragma once
#include "Unit.h"

class Swordsman : public Unit {
    public:
        Swordsman();
        int calculateAttackRange() const override;
        std::unique_ptr<Unit> clone() const override;
        void executeSpecialAbility() override;
};