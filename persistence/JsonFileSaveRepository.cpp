#include "JsonFileSaveRepository.h"
#include <fstream>
#include <sstream>

bool JsonFileSaveRepository::save(const std::string& destination, const GameSnapshot& snapshot) {
    if (destination.empty()) return false;

    std::ofstream outFile(destination);
    if (!outFile.is_open()) return false;

    outFile << "{\n";
    outFile << "  \"currentTurn\": " << snapshot.currentTurn << ",\n";
    outFile << "  \"turnCount\": " << snapshot.turnCount << ",\n";
    outFile << "  \"matchState\": " << snapshot.matchState << ",\n";
    outFile << "  \"units\": [\n";

    for (size_t i = 0; i < snapshot.units.size(); ++i) {
        const auto& u = snapshot.units[i];
        outFile << "    {\n";
        outFile << "      \"unitClass\": " << u.unitClass << ",\n";
        outFile << "      \"ownerFaction\": " << u.ownerFaction << ",\n";
        outFile << "      \"health\": " << u.health << ",\n";
        outFile << "      \"actionState\": " << u.actionState << ",\n";
        outFile << "      \"x\": " << u.position.x << ",\n";
        outFile << "      \"y\": " << u.position.y << "\n";
        outFile << "    }" << (i + 1 < snapshot.units.size() ? "," : "") << "\n";
    }

    outFile << "  ]\n";
    outFile << "}\n";

    outFile.close();
    return true;
}

bool JsonFileSaveRepository::load(const std::string& source, GameSnapshot& snapshot) {
    std::ifstream inFile(source);
    if (!inFile.is_open()) return false;

    GameSnapshot tempSnapshot;
    std::string line;
    UnitSnapshot currentUnit{};
    bool insideUnits = false, unitStarted = false;

    auto extractInt = [](const std::string& str) -> int {
        size_t colonPos = str.find(':');
        if (colonPos == std::string::npos) return 0;
        std::string valStr = str.substr(colonPos + 1);
        while (!valStr.empty() && (valStr.back() == ',' || valStr.back() == ' ' || valStr.back() == '\r')) {
            valStr.pop_back();
        }
        return std::stoi(valStr);
    };

    while (std::getline(inFile, line)) {
        if (line.find("\"units\"") != std::string::npos) {
            insideUnits = true;
            continue;
        }

        if (!insideUnits) {
            if (line.find("\"currentTurn\"") != std::string::npos) {
                tempSnapshot.currentTurn = extractInt(line);
            } else if (line.find("\"turnCount\"") != std::string::npos) {
                tempSnapshot.turnCount = extractInt(line);
            } else if (line.find("\"matchState\"") != std::string::npos) {
                tempSnapshot.matchState = extractInt(line);
            }
        } else {
            if (line.find("\"unitClass\"") != std::string::npos) {
                currentUnit.unitClass = extractInt(line);
                unitStarted = true;
            } else if (line.find("\"ownerFaction\"") != std::string::npos) {
                currentUnit.ownerFaction = extractInt(line);
            } else if (line.find("\"health\"") != std::string::npos) {
                currentUnit.health = extractInt(line);
            } else if (line.find("\"actionState\"") != std::string::npos) {
                currentUnit.actionState = extractInt(line);
            } else if (line.find("\"x\"") != std::string::npos) {
                currentUnit.position.x = extractInt(line);
            } else if (line.find("\"y\"") != std::string::npos) {
                currentUnit.position.y = extractInt(line);
            } else if (line.find("}") != std::string::npos && line.find("]") == std::string::npos && unitStarted) {
                tempSnapshot.units.push_back(currentUnit);
                currentUnit = UnitSnapshot{};
                unitStarted = false;
            }
        }
    }

    inFile.close();
    snapshot = tempSnapshot;
    return true;
}