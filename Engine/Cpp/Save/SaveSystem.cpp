#include "Save/SaveSystem.hpp"

#include <cmath>
#include <fstream>
#include <system_error>

namespace Gambit {
namespace {

constexpr char SAVE_MAGIC[8] = {
    'G', 'A', 'M', 'B', 'S', 'A', 'V', '1'
};

constexpr std::uint32_t SAVE_VERSION = 1;
constexpr std::uint32_t MAX_STRING_LENGTH = 64;
constexpr std::uint32_t MAX_INVENTORY_ITEMS = 32;

template <typename T>
bool writeValue(std::ofstream& file, const T& value) {
    file.write(
        reinterpret_cast<const char*>(&value),
        static_cast<std::streamsize>(sizeof(T))
    );

    return file.good();
}

template <typename T>
bool readValue(std::ifstream& file, T& value) {
    file.read(
        reinterpret_cast<char*>(&value),
        static_cast<std::streamsize>(sizeof(T))
    );

    return file.good();
}

bool writeString(std::ofstream& file, const std::string& value) {
    if (value.size() > MAX_STRING_LENGTH) {
        return false;
    }

    const auto length = static_cast<std::uint32_t>(value.size());

    return writeValue(file, length) &&
        (file.write(value.data(), length), file.good());
}

bool readString(std::ifstream& file, std::string& value) {
    std::uint32_t length = 0;

    if (!readValue(file, length) || length > MAX_STRING_LENGTH) {
        return false;
    }

    value.resize(length);

    if (length > 0) {
        file.read(value.data(), length);
    }

    return file.good();
}

bool validMode(SaveMode mode) {
    return mode == SaveMode::Solo ||
           mode == SaveMode::LAN ||
           mode == SaveMode::Online;
}

bool validData(const SaveData& data) {
    return validMode(data.mode) &&
        data.version == SAVE_VERSION &&
        data.level > 0 &&
        data.inventoryCount <= MAX_INVENTORY_ITEMS &&
        std::isfinite(data.health) &&
        std::isfinite(data.playerPosition.x) &&
        std::isfinite(data.playerPosition.y) &&
        std::isfinite(data.playerPosition.z) &&
        std::isfinite(data.checkpointPosition.x) &&
        std::isfinite(data.checkpointPosition.y) &&
        std::isfinite(data.checkpointPosition.z) &&
        std::isfinite(data.playTimeSeconds) &&
        data.health >= 0.0F &&
        data.playTimeSeconds >= 0.0;
}

bool writeVector(std::ofstream& file, const SaveVector3& value) {
    return writeValue(file, value.x) &&
           writeValue(file, value.y) &&
           writeValue(file, value.z);
}

bool readVector(std::ifstream& file, SaveVector3& value) {
    return readValue(file, value.x) &&
           readValue(file, value.y) &&
           readValue(file, value.z);
}

}

SaveSystem::SaveSystem(
    const std::filesystem::path& storageDirectory
) : rootDirectory(storageDirectory) {
}

bool SaveSystem::initialize() {
    std::error_code error;

    std::filesystem::create_directories(
        getModeDirectory(SaveMode::Solo), error
    );

    if (error) {
        return false;
    }

    std::filesystem::create_directories(
        getModeDirectory(SaveMode::LAN), error
    );

    if (error) {
        return false;
    }

    std::filesystem::create_directories(
        getModeDirectory(SaveMode::Online), error
    );

    return !error;
}

std::filesystem::path SaveSystem::getModeDirectory(
    SaveMode mode
) const {
    switch (mode) {
        case SaveMode::Solo:
            return rootDirectory / "solo";

        case SaveMode::LAN:
            return rootDirectory / "lan";

        case SaveMode::Online:
            return rootDirectory / "online";
    }

    return rootDirectory / "invalid";
}

bool SaveSystem::isValidSlotId(
    const std::string& slotId
) const {
    if (slotId.empty() || slotId.size() > MAX_STRING_LENGTH) {
        return false;
    }

    for (unsigned char character : slotId) {
        const bool valid =
            (character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') ||
            character == '-' ||
            character == '_';

        if (!valid) {
            return false;
        }
    }

    return true;
}

bool SaveSystem::save(const SaveData& data) {
    if (!validData(data) || !isValidSlotId(data.slotId)) {
        return false;
    }

    if (!initialize()) {
        return false;
    }

    const auto directory = getModeDirectory(data.mode);
    const auto destination = directory / (data.slotId + ".sav");
    const auto temporary = directory / (data.slotId + ".tmp");

    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    bool success =
        file.write(SAVE_MAGIC, sizeof(SAVE_MAGIC)).good() &&
        writeValue(file, SAVE_VERSION) &&
        writeValue(file, data.mode) &&
        writeString(file, data.slotId) &&
        writeValue(file, data.level) &&
        writeValue(file, data.experience) &&
        writeValue(file, data.health) &&
        writeVector(file, data.playerPosition) &&
        writeVector(file, data.checkpointPosition) &&
        writeValue(file, data.playTimeSeconds) &&
        writeValue(file, data.inventoryCount);

    for (std::uint32_t i = 0;
         success && i < data.inventoryCount;
         ++i) {
        success =
            writeValue(file, data.inventory[i].itemId) &&
            writeValue(file, data.inventory[i].quantity);
    }

    file.flush();
    success = success && file.good();
    file.close();

    if (!success) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return false;
    }

    std::error_code error;
    std::filesystem::rename(temporary, destination, error);

    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return false;
    }

    return true;
}

bool SaveSystem::load(
    SaveMode mode,
    const std::string& slotId,
    SaveData& output
) const {
    if (!validMode(mode) || !isValidSlotId(slotId)) {
        return false;
    }

    const auto path = getModeDirectory(mode) / (slotId + ".sav");

    std::ifstream file(path, std::ios::binary);

    if (!file.is_open()) {
        return false;
    }

    char magic[sizeof(SAVE_MAGIC)]{};

    file.read(magic, sizeof(magic));

    if (!file.good() ||
        std::string(magic, sizeof(magic)) !=
        std::string(SAVE_MAGIC, sizeof(SAVE_MAGIC))) {
        return false;
    }

    SaveData loaded;

    if (!readValue(file, loaded.version) ||
        !readValue(file, loaded.mode) ||
        !readString(file, loaded.slotId) ||
        !readValue(file, loaded.level) ||
        !readValue(file, loaded.experience) ||
        !readValue(file, loaded.health) ||
        !readVector(file, loaded.playerPosition) ||
        !readVector(file, loaded.checkpointPosition) ||
        !readValue(file, loaded.playTimeSeconds) ||
        !readValue(file, loaded.inventoryCount)) {
        return false;
    }

    if (loaded.mode != mode ||
        loaded.slotId != slotId ||
        loaded.version != SAVE_VERSION ||
        loaded.inventoryCount > MAX_INVENTORY_ITEMS) {
        return false;
    }

    for (std::uint32_t i = 0; i < loaded.inventoryCount; ++i) {
        if (!readValue(file, loaded.inventory[i].itemId) ||
            !readValue(file, loaded.inventory[i].quantity)) {
            return false;
        }
    }

    if (!validData(loaded)) {
        return false;
    }

    output = loaded;
    return true;
}

std::vector<SaveSlotInfo> SaveSystem::list(
    SaveMode mode
) const {
    std::vector<SaveSlotInfo> slots;

    if (!validMode(mode)) {
        return slots;
    }

    std::error_code error;
    const auto directory = getModeDirectory(mode);

    if (!std::filesystem::exists(directory, error) || error) {
        return slots;
    }

    for (const auto& entry :
         std::filesystem::directory_iterator(directory, error)) {
        if (error) {
            break;
        }

        if (!entry.is_regular_file() ||
            entry.path().extension() != ".sav") {
            continue;
        }

        slots.push_back({
            entry.path().stem().string(),
            mode,
            entry.file_size(error)
        });

        if (error) {
            error.clear();
        }
    }

    return slots;
}

bool SaveSystem::remove(
    SaveMode mode,
    const std::string& slotId
) {
    if (!validMode(mode) || !isValidSlotId(slotId)) {
        return false;
    }

    std::error_code error;

    const bool removed = std::filesystem::remove(
        getModeDirectory(mode) / (slotId + ".sav"),
        error
    );

    return removed && !error;
}

}
