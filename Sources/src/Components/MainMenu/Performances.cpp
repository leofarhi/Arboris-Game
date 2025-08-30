#include <Components/MainMenu.hpp>

#include <Sys/Settings.hpp>

void MainMenu::SetMenuPerformances()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();
    tilemap->OnRenderObject(Camera::main);

    std::string text[] = {"Sky : ", "Clock Speed : ", "Retour"};
    std::string additional_info[] = {"Color Gradient", "F1", ""};
    for (size_t i = 0; i < std::size(text); ++i)
    {
        Vector2<int> size = font_text->GetTextSize(text[i] + additional_info[i], 32);
        Vector2<int> p2(
            (window->Width() - size.x) / 2,
            (window->Height() - (size.y + 16) * (3)) / 2 + i * (size.y + 16) + 8
        );
        Button* button = new Button(text[i], p2.x, p2.y, size.x, size.y);
        button->SetDrawCallback([this, i](Button& btn) {
            std::string additional_info = "";
            if (i == 0) // Sky
            {
                additional_info = (Settings::Instance().skyType == SkyType::ColorGradient) ? "Color Gradient" : "Solid Color";
            }
            else if (i == 1) // Clock Speed
            {
                additional_info = "F" + std::to_string(Settings::Instance().clock_speed);
            }
            ButtonTextWithOutline(font_text.Get(), btn.text + additional_info, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 32, 1, btn.IsHovered());
        });
        button->SetClickCallback([this, i](Button& btn) {
            if (i == 0) // Sky
            {
                if (Settings::Instance().skyType == SkyType::ColorGradient)
                    Settings::Instance().skyType = SkyType::SolidColor;
                else
                    Settings::Instance().skyType = SkyType::ColorGradient;
            }
            else if (i == 1) // Clock Speed
            {
                Settings::Instance().clock_speed++;
                if (Settings::Instance().clock_speed > 5)
                    Settings::Instance().clock_speed = 1;
                #if defined(FXCG50)
                clock_set_speed(Settings::Instance().clock_speed);
                #endif
            }
            else if (i == 2) // Retour
            {
                SetMenuOptions();
                Button::SetCurrentSelected(1);
            }
        });
    }
    draw_menu = &MainMenu::OnRenderPerformances;
    Button::SetCurrentSelected(0); // Sélectionne le premier bouton par défaut
}

void MainMenu::OnRenderPerformances(Camera* camera)
{
    Window* window = Window::GetCurrentWindow();
    ButtonBox(window->Width() / 2 - 160, window->Height() / 2 - 75, 320, 150);
}