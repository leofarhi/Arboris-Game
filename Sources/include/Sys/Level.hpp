#pragma once
#include <iostream>
#include <string>
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Components/Game.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

#pragma pack(push, 1)
struct Packet {
    uint8_t  id;
    uint8_t  sx, sy, sz;
    uint8_t  wx, wy, wz;

    inline void Save(File* file) {
        file->Write<uint8_t>(id);
        file->Write<uint8_t>(sx);
        file->Write<uint8_t>(sy);
        file->Write<uint8_t>(sz);
        file->Write<uint8_t>(wx);
        file->Write<uint8_t>(wy);
        file->Write<uint8_t>(wz);
    }

    inline void Load(File* file) {
        file->Read<uint8_t>(id);
        file->Read<uint8_t>(sx);
        file->Read<uint8_t>(sy);
        file->Read<uint8_t>(sz);
        file->Read<uint8_t>(wx);
        file->Read<uint8_t>(wy);
        file->Read<uint8_t>(wz);
    }
};
#pragma pack(pop)
static_assert(sizeof(Packet) == 1 + 6*1, "Packet must be exactly bytes");

const std::string levels_path = std::string(EXTERNAL_ASSET_PATH)+"/lvl";

extern std::string level_file;

void LoadLevel(const std::string& file_name);

void SaveLevel(const std::string& file_name);

void CreateLevel(const std::string& file_name);