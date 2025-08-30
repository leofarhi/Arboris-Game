#include <Components/MainMenu.hpp>


void MainMenu::SetMenuMain()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();
    tilemap->OnRenderObject(Camera::main);
    std::string title = "Arboris";
    Vector2<int> size = font_title->GetTextSize(title, 64);
    Vector2<int> position((window->Width() - size.x) / 2, (window->Height() - size.y) / 5);
    DrawTextWithOutline(font_title.Get(), title, position.x, position.y - 5, Color::Black, Color::Black, 64, 2);
    DrawTextWithOutline(font_title.Get(), title, position.x, position.y, Color::Green, Color::White, 64, 2);
    std::string text[] = {"Jouer","Options","Quitter"};

    for (size_t i = 0; i < std::size(text); ++i)
    {
        Vector2<int> size = font_text->GetTextSize(text[i], 32);
        Vector2<int> p2(
            (window->Width() - size.x) / 2,
            ((window->Height() - size.y) * 4) / 7 + static_cast<int>(i * 34)
        );
        Button* button = new Button(text[i], p2.x, p2.y, size.x, size.y);
        button->SetDrawCallback([this, i](Button& btn) {
            ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 32, 1, btn.IsHovered());
        });
        button->SetClickCallback([this, i](Button& btn) {
            if (i == 0) // Jouer
            {
                SetMenuLevels();
                Button::SetCurrentSelected(0);
            }
            else if (i == 1) // Options
                SetMenuOptions();
            else if (i == 2) // Quitter
                App::GetMainWindow()->Close();
        });
    }
    draw_menu = &MainMenu::OnRenderMenuMain;
}

void MainMenu::OnRenderMenuMain(Camera* camera)
{
    static Color textcolor = Color::Green;
    static Color targetColor = Color::Cyan;
    static fixed12_32 elapsed = 3.0; // temps accumulé depuis le dernier switch

    if (camera)
    {
        // récupérer le delta time (en secondes flottantes)
        fixed12_32 dt = fixed12_32(static_cast<int>(App::instance->time.DeltaTime())) / 1000000;
        elapsed += dt;

        // vitesse d’interpolation (1 / secondes pour atteindre la cible)
        float lerpSpeed = 2.0f; // plus grand = plus rapide
        float t = static_cast<float>(dt) * lerpSpeed;

        // --- interpolation lissée vers la couleur cible ---
        textcolor.SetR(textcolor.R() + (targetColor.R() - textcolor.R()) * t);
        textcolor.SetG(textcolor.G() + (targetColor.G() - textcolor.G()) * t);
        textcolor.SetB(textcolor.B() + (targetColor.B() - textcolor.B()) * t);

        // changer la cible toutes les X secondes
        fixed12_32 duration = 3.0f; // durée en secondes avant de basculer
        if (elapsed >= duration) {
            elapsed = 0;
            if (targetColor == Color::Cyan)
                targetColor = Color::Green;
            else
                targetColor = Color::Cyan;
        }

        // affichage
        std::string title = "Arboris";
        Vector2<int> size = font_title->GetTextSize(title, 64);
        Window* window = Window::GetCurrentWindow();
        Vector2<int> position((window->Width() - size.x) / 2, (window->Height() - size.y) / 5);
        font_title->DrawText(title, position.x, position.y, textcolor, 64);
    }
}