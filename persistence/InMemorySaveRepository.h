#pragma once
#include <unordered_map>
#include <string>
#include "../core/ISaveRepository.h"

class InMemorySaveRepository : public ISaveRepository {
private:
    std::unordered_map<std::string, GameSnapshot> m_storage;

public:
    bool save(const std::string& destination, const GameSnapshot& snapshot) override;
    bool load(const std::string& source, GameSnapshot& snapshot) override;
};