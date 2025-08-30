#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Sys/Style.hpp>
#include <Sys/Button.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

class LevelClear : public Component
{
private:
    fixed12_32 count;
    Asset<Font> font_text;
    Button* back_btn;
public:
    LevelClear(GameObject& go) : Component(go), count(0)
    {
        font_text = Asset<Font>(GetResourceID("assets/fonts/Fantaisieartistique.ttf"));
        back_btn = nullptr;
    }

    void Start() override
    {
        Window* window = Window::GetCurrentWindow();
        Button::ClearAllButtons();
        Button::SetCurrentSelected(0);
        const std::string back_text = "OK";
        const Vector2<int> back_size = font_text->GetTextSize(back_text, 32);

        back_btn = new Button(back_text,
            (window->Width() - back_size.x) / 2,
            ((window->Height()* 7) / 8) - (back_size.y / 2),
            back_size.x, back_size.y);
        back_btn->SetDrawCallback([this](Button& btn) {
            ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y,
                                    Color::Green, Color::Black, 32, 1, btn.IsHovered());
        });
        back_btn->SetClickCallback([this](Button& btn) {
            SceneManager::sceneManager->ChangeScene("MainMenu");
            Button::SetCurrentSelected(0);
        });
        back_btn->visible = false;
        back_btn->interactive = false;
    }

    void Update() override
    {
        Window* window = Window::GetCurrentWindow();
        if (!window) return;

        const int W = window->Width();
        const int H = window->Height();
        const int max_value = W * H;          // nombre total de pixels à remplir
        if (count >= 100)
        {
            back_btn->visible = true;
            back_btn->interactive = true;
        }
    }

    void OnRenderImage(Camera* /*camera*/) override
    {
        Window* window = Window::GetCurrentWindow();
        if (!window) return;

        const int W = window->Width();
        const int H = window->Height();
        const int max_value = W * H;          // nombre total de pixels à remplir

        fixed12_32 dt = fixed12_32(static_cast<int>(App::instance->time.DeltaTime())) / 1000000; 
        fixed12_32 step = dt * 75;
        if (step <= 0) step = fixed12_32(0.01);              // éviter de rester bloqué si step tombe à 0
        count += step;
        if (count > 100) count = 100;

        // Convertit le pourcentage global en nombre de pixels "déjà remplis"
        const long long filled_pixels_total = (static_cast<long long>(max_value) * static_cast<int>(count)) / 100;

        // Paramétrage des colonnes
        const int columns = 10;
        const int baseColW = W / columns;     // largeur des 9 premières colonnes
        int x = 0;

        long long remaining = filled_pixels_total;

        for (int i = 0; i < columns; ++i)
        {
            // gérer un éventuel reste de division pour la dernière colonne
            const int colW = (i == columns - 1) ? (W - x) : baseColW;
            const long long colArea = static_cast<long long>(colW) * H;

            if (remaining <= 0)
            {
                // Rien à remplir dans cette colonne (et les suivantes)
                x += colW;
                continue;
            }

            if (remaining >= colArea)
            {
                // Colonne entièrement remplie
                DrawRectFilled(x, 0, colW, H, Color::Red);
                remaining -= colArea;
            }
            else
            {
                // Colonne partiellement remplie : du haut vers le bas
                // La hauteur remplie = pixels_restants / largeur_colonne
                int hFilled = static_cast<int>(remaining / (colW > 0 ? colW : 1));
                if (hFilled > 0)
                {
                    DrawRectFilled(x, 0, colW, hFilled, Color::Red);
                }
                remaining = 0; // plus rien à peindre après cette colonne
            }

            x += colW;
        }

        std::string text = "Niveau terminé !";
        Vector2<int> size = font_text->GetTextSize(text, 32);
        DrawTextWithOutline(font_text.Get(), text, (W - size.x) / 2, (H / 6) - (size.y / 2), Color::Red, Color::White, 32, 1);
        Button::DrawAllButtons();
    }

};