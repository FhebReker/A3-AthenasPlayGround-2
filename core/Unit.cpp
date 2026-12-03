#include "Unit.h"

// Getters
std::string Unit::getUnitID() const {return m_unitID;}
Faction Unit::getOwner() const {return m_owner;}
int Unit::getHealth() const {return m_health;}
int Unit::getMaxMovement() const {return m_maxMovement;}
UnitActionState Unit::getActionState() const {return m_actionState;}
Position Unit::getPosition() const {return m_position;}
UnitType Unit::getUnitClass() const {return m_unitClass;}

// Setters
void Unit::setUnitID(const std::string& id) {m_unitID = id;}
void Unit::setOwner(Faction owner) {m_owner = owner;}
void Unit::setHealth(int health) {m_health = health;}
void Unit::setMaxMovement(int maxMovement) {m_maxMovement = maxMovement;}
void Unit::setActionState(UnitActionState state) {m_actionState = state; }
void Unit::setPosition(Position pos) {m_position = pos;}

// General Unit Methods
Unit::Unit(UnitType unitClass) : m_unitClass(unitClass) {}
void Unit::applyStatus(StatusEffect status) {m_activeStatuses.push_back(status);}
void Unit::takeDamage(int damageAmount) {
    m_health -= damageAmount;
    if (m_health <= 0) m_health = 0;
}
bool Unit::hasStatus(StatusEffect status) const {
    for (const auto& activeStatus : m_activeStatuses) {
        if (activeStatus == status) return true;
    }

    return false;
}
bool Unit::canMove() {return m_actionState == UnitActionState::READY;}
bool Unit::canAct() {return m_actionState == UnitActionState::READY ||  m_actionState == UnitActionState::MOVED;}
void Unit::markMoved() {m_actionState = UnitActionState::MOVED;}
void Unit::markActed() {m_actionState = UnitActionState::ACTED;}
void Unit::refreshTurn() {if (m_actionState != UnitActionState::DEFEATED) m_actionState = UnitActionState::READY;}