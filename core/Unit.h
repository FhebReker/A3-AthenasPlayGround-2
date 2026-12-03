#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Faction.h"
#include "UnitState.h"
#include "StatusEffect.h"
#include "UnitType.h"
#include "Position.h"


class Unit {
    // Member Variables
    protected:
        std::string m_unitID;
        Faction m_owner;
        int m_health = 0;
        int m_maxMovement = 0;
        Position m_position = {0,0};
        std::vector<StatusEffect> m_activeStatuses;
        UnitActionState m_actionState = UnitActionState::READY;
        const UnitType m_unitClass;

    public:
        // Implementation-Specific Methods
        virtual ~Unit() = default;
        virtual int calculateAttackRange() const = 0;
        virtual std::unique_ptr<Unit> clone() const = 0;
        virtual void executeSpecialAbility() = 0;

        // Getters
        std::string getUnitID() const;
        Faction getOwner() const;
        int getHealth() const;
        int getMaxMovement() const;
        UnitActionState getActionState() const;
        Position getPosition() const;
        UnitType getUnitClass() const;
        

        // Setters
        void setUnitID(const std::string& id);
        void setOwner(Faction owner);
        void setHealth(int health);
        void setMaxMovement(int maxMovement);
        void setActionState(UnitActionState state);
        void setPosition(Position pos);

        // General Unit Methods
        Unit(UnitType unitClass);
        void applyStatus(StatusEffect status);
        void takeDamage(int damageAmount);
        bool hasStatus(StatusEffect status) const;
        void clearStatuses();
        bool canMove();
        bool canAct();
        void markMoved();
        void markActed();
        void refreshTurn();
};