#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Gambit {

enum class SaveMode : std::uint32_t {
    Solo = 0,
    LAN = 1,
    Online = 2
};

struct SaveVector3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

struct SavedItem {
    std::uint32_t itemId = 0;
    std::uint32_t quantity = 0;
};

struct SaveData {
    std::uint32_t version = 1;
    SaveMode mode = SaveMode::Solo;

    std::string slotId;

    std::uint32_t level = 1;
    std::uint64_t experience = 0;
    float health = 100.0F;

    SaveVector3 playerPosition;
    SaveVector3 checkpointPosition;

    double playTimeSeconds = 0.0;

    std::uint32_t inventoryCount = 0;
    std::array<SavedItem, 32> inventory{};
};

struct SaveSlotInfo {
    std::string slotId;
    SaveMode mode;
    std::uint64_t fileSize = 0;
};

class SaveSystem {
public:
    explicit SaveSystem(
        const std::filesystem::path& storageDirectory = "gambit_saves"
    );

    bool initialize();

    bool save(const SaveData& data);

    bool load(
        SaveMode mode,
        const std::string& slotId,
        SaveData& output
    ) const;

    std::vector<SaveSlotInfo> list(SaveMode mode) const;

    bool remove(SaveMode mode, const std::string& slotId);

private:
    std::filesystem::path rootDirectory;

    std::filesystem::path getModeDirectory(SaveMode mode) const;

    bool isValidSlotId(const std::string& slotId) const;
};

}
