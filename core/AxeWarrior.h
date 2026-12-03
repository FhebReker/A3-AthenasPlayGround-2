#pragma once
#include "Unit.h"

class AxeWarrior : public Unit {
    public:
        AxeWarrior();
        int calculateAttackRange() const override;
        std::unique_ptr<Unit> clone() const override;
        void executeSpecialAbility() override;
};