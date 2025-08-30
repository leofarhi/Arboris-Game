#include <Components/MainMenu.hpp>
#include <Sys/Settings.hpp>

void MainMenu::SetMenuOptions()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();
    tilemap->OnRenderObject(Camera::main);
    ButtonBox(window->Width() / 2 - 125, window->Height() / 2 - 75, 250, 150);

    std::string text[] = {"Avatar", "Performances", "Retour"};
    for (size_t i = 0; i < std::size(text); ++i)
    {
        Vector2<int> size = font_text->GetTextSize(text[i], 32);
        Vector2<int> p2(
            (window->Width() - size.x) / 2,
            (window->Height() - (size.y + 16) * (3)) / 2 + i * (size.y + 16) + 8
        );
        Button* button = new Button(text[i], p2.x, p2.y, size.x, size.y);
        button->SetDrawCallback([this, i](Button& btn) {
            ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 32, 1, btn.IsHovered());
        });
        button->SetClickCallback([this, i](Button& btn) {
            if (i == 0) // Avatar
            {
                SetMenuAvatar();
                Button::SetCurrentSelected(2);
            }
            else if (i == 1) // Performances
            {
                SetMenuPerformances();
                Button::SetCurrentSelected(0);
            }
            else if (i == 2) // Retour
            {
                Settings::SaveSettings();
                SetMenuMain();
                Button::SetCurrentSelected(1);
            }
        });
    }
    #if !defined(FXCG50)
    // Disable "Performances" button on non-FXCG50
    Button::Buttons()[1]->interactive = false;
    Button::Buttons()[1]->visible = false;
    #endif
    draw_menu = nullptr;
    Button::SetCurrentSelected(0); // Sélectionne le premier bouton par défaut
}