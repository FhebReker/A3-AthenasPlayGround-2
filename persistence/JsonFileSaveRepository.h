#pragma once
#include <string>
#include "../core/ISaveRepository.h"

class JsonFileSaveRepository : public ISaveRepository {
public:
    bool save(const std::string& destination, const GameSnapshot& snapshot) override;
    bool load(const std::string& source, GameSnapshot& snapshot) override;
};