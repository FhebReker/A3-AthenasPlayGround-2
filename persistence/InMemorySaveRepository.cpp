#include "InMemorySaveRepository.h"

bool InMemorySaveRepository::save(const std::string& destination, const GameSnapshot& snapshot) {
    if (destination.empty()) return false;
    m_storage[destination] = snapshot;
    return true;
}

bool InMemorySaveRepository::load(const std::string& source, GameSnapshot& snapshot) {
    auto it = m_storage.find(source);
    if (it == m_storage.end()) {
        return false;
    }
    snapshot = it->second;
    return true;
}