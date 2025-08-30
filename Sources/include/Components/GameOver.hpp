#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Sys/Style.hpp>
#include <Sys/Button.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

class GameOver : public Component
{
private:
    fixed12_32 count;
    Asset<Font> font_title;
    Asset<Font> font_text;
    Button* back_btn;
public:
    GameOver(GameObject& go) : Component(go), count(0)
    {
        font_title = Asset<Font>(GetResourceID("assets/fonts/Fantaisieartistique.ttf"));
        font_text = Asset<Font>(GetResourceID("assets/fonts/Nineteen.ttf"));
        back_btn = nullptr;
    }

    void Start() override
    {
        Window* window = Window::GetCurrentWindow();
        Button::ClearAllButtons();
        Button::SetCurrentSelected(0);
        std::string texts[3] = { "Rejouer", "Editer", "Quitter" };
        for (size_t i = 0; i < 3; i++)
        {
            Vector2<int> size = font_text->GetTextSize(texts[i], 8);
            Button* btn = new Button(texts[i],  // Texte du bouton
                (window->Width() - size.x) / 2,
                (window->Height() - (size.y + 12) * 3) / 2 + i * (size.y + 12)  + ( window->Height() / 4),
                size.x, size.y);
            btn->SetDrawCallback([this, i](Button& btn) {
                ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 8, 1, btn.IsHovered());
            });
            btn->SetClickCallback([this, i](Button& btn){
                if (i == 0) //Rejouer
                    SceneManager::sceneManager->ChangeScene("GameScene");
                else if (i == 1) //Editer
                    SceneManager::sceneManager->ChangeScene("GameEditor");
                else if (i == 2) //Quitter
                    SceneManager::sceneManager->ChangeScene("MainMenu");
            });
        }
    }

    void OnRenderImage(Camera* /*camera*/) override
    {
        Window* window = Window::GetCurrentWindow();
        if (!window) return;
        const int W = window->Width();
        const int H = window->Height();
        std::string text = "Game Over";
        Vector2<int> size = font_title->GetTextSize(text, 32);
        DrawTextWithOutline(font_title.Get(), text, (W - size.x) / 2, (H / 5) - (size.y / 2), Color::Red, Color::White, 32, 1);
        ButtonBox(window->Width() / 2 - 50, window->Height() / 2 - 46 + ( window->Height() / 4), 100, 80);
        Button::DrawAllButtons();
    }

};