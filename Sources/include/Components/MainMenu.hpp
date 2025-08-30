#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Particule/Core/System/References/Input.hpp>
#include <Particule/Core/System/References/Resource.hpp>
#include <iostream>
#include <vector>

#include "Tilemap.hpp"
#include <Sys/Button.hpp>
#include <Sys/Style.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

class MainMenu : public Component
{
private:
    void (MainMenu::*draw_menu)(Camera* camera) = nullptr;
    std::vector<std::string> level_files;
public:
    static inline std::string current_level_name = "";
    std::string input_text_level;
    Tilemap*   tilemap = nullptr;
    Asset<Font> font_title;
    Asset<Font> font_text;
    Asset<Font> font_little_text;
    MainMenu(GameObject& gameObject, Tilemap* tilemap, int font_title_id, int font_text_id, int font_little_text_id) :
    Component(gameObject), level_files(0), input_text_level(""), tilemap(tilemap), font_title(font_title_id), font_text(font_text_id), font_little_text(font_little_text_id) {}

    void Start() override{
        static bool initialized = false;
        #if defined(FXCG50)
        Button::EnableArrow(true);
        #else
        Button::EnableArrow(false);
        #endif
        for (uint32_t x = 0; x < tilemap->Width(); ++x)
            for (uint32_t z = 0; z < tilemap->Depth(); ++z)
                tilemap->SetTile((rand() % 22)+3, x, 0, z, false);
                //tilemap->SetTile(rand() % tilemap->AvailableBlockCount() + 1, x, 0, z, false);
        tilemap->RecomputeAll();
        tilemap->gameObject.SetActive(false);
        SetupLevelFiles();
        if (initialized)
            SetMenuLevels();
        else
            SetMenuMain();
        Button::SetCurrentSelected(0); // Sélectionne le premier bouton par défaut
        initialized = true;
    };
    void Update() override
    {
        if (draw_menu == &MainMenu::OnRenderNewLevel)
        {
            char c = GetTextInput();
            switch (c) {
                case '\b': // Backspace
                    if (!input_text_level.empty()) {
                        input_text_level.pop_back();
                    }
                    break;
                case '\n': // Entrée
                    ValidateLevelName();
                    break;
                case '\0': // Pas de saisie
                    break;
                default:
                    if (input_text_level.size() < 8) { // Limite de taille pour le nom du niveau
                        input_text_level += c;
                    }
                    break;
            }
        }
    };

    void OnDestroy() override
    {
        Button::ClearAllButtons();
    }

    void OnRenderObject(Camera* camera) override
    {
        if (draw_menu)
            (this->*draw_menu)(camera);
        Button::DrawAllButtons();
    }

    void SetMenuMain();
    void OnRenderMenuMain(Camera* camera);

    void SetMenuOptions();

    void SetMenuPerformances();
    void OnRenderPerformances(Camera* camera);

    void SetMenuAvatar();
    void OnRenderAvatar(Camera* camera);

    void SetupLevelFiles();
    void SetMenuLevels();
    void OnRenderLevels(Camera* camera);

    void SetMenuNewLevel();
    void OnRenderNewLevel(Camera* camera);
    char GetTextInput();
    void ValidateLevelName();
};