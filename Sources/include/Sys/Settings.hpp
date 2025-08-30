#pragma once
#include <string>
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

enum class SkyType
{
    ColorGradient = 0,
    SolidColor = 1
};


class Settings {
public:
    static inline const std::string settings_path = std::string(EXTERNAL_ASSET_PATH)+"/settings.bin";
    int avatar_id = 0;
    SkyType skyType = SkyType::ColorGradient;
    int clock_speed = 1;

    Settings(): avatar_id(0), skyType(SkyType::ColorGradient), clock_speed(1){}

    ~Settings() = default;

    static Settings& Instance()
    {
        static Settings instance;
        return instance;
    }
    static inline void SaveSettings()
    {
        File* file = File::Open(Settings::settings_path, FileMode::Write);
        if (file)
        {
            file->Write<int>(Settings::Instance().avatar_id);
            file->Write<int>(static_cast<int>(Settings::Instance().skyType));
            file->Write<int>(Settings::Instance().clock_speed);
            File::Close(file);
        }
    }
    static inline void LoadSettings()
    {
        File* file = File::Open(Settings::settings_path, FileMode::Read);
        if (file)
        {
            file->Read<int>(Settings::Instance().avatar_id);
            int skyTypeInt;
            file->Read<int>(skyTypeInt);
            Settings::Instance().skyType = static_cast<SkyType>(skyTypeInt);
            file->Read<int>(Settings::Instance().clock_speed);
            File::Close(file);
            #if defined(FXCG50)
            clock_set_speed(Settings::Instance().clock_speed);
            #endif
        }
    }
};
