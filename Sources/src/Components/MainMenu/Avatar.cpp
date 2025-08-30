#include <Components/MainMenu.hpp>

#include <Sys/Settings.hpp>
#include <Sys/Avatar.hpp>

void MainMenu::SetMenuAvatar()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();
    tilemap->OnRenderObject(Camera::main);

    std::string text[] = {"<", ">", "Retour"};
    Vector2<int> sizes[3] = {font_text->GetTextSize(text[0], 64), font_text->GetTextSize(text[1], 64), font_text->GetTextSize(text[2], 32)};
    Button* left = new Button(text[0], (window->Width() / 2) - 35 - sizes[0].x, (window->Height() / 2) - (sizes[0].y / 2), sizes[0].x, sizes[0].y);
    Button* right = new Button(text[1], (window->Width() / 2) + 35, (window->Height() / 2) - (sizes[1].y / 2), sizes[1].x, sizes[1].y);
    Button* back = new Button(text[2], (window->Width() / 2) - (sizes[2].x / 2), ((window->Height()* 7) / 8) - (sizes[2].y / 2), sizes[2].x, sizes[2].y);
    left->SetDrawCallback([this](Button& btn) {
        ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Red, Color::Black, 64, 1, btn.IsHovered());
    });
    right->SetDrawCallback([this](Button& btn) {
        ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Red, Color::Black, 64, 1, btn.IsHovered());
    });
    back->SetDrawCallback([this](Button& btn) {
        ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 32, 1, btn.IsHovered());
    });

    left->SetClickCallback([this](Button& btn) {
        // Handle left button click
        Settings& settings = Settings::Instance();
        if (settings.avatar_id == 0)
            settings.avatar_id = static_cast<int>(AVATAR_COUNT) - 1;
        else
            settings.avatar_id--;
    });
    right->SetClickCallback([this](Button& btn) {
        // Handle right button click
        Settings& settings = Settings::Instance();
        if (settings.avatar_id == static_cast<int>(AVATAR_COUNT) - 1)
            settings.avatar_id = 0;
        else
            settings.avatar_id++;
    });
    back->SetClickCallback([this](Button& btn) {
        SetMenuOptions();
        Button::SetCurrentSelected(0);
    });
    draw_menu = &MainMenu::OnRenderAvatar;
    Button::SetCurrentSelected(0); // Sélectionne le premier bouton par défaut
}

void MainMenu::OnRenderAvatar(Camera* camera)
{
    Window* window = Window::GetCurrentWindow();
    ButtonBox(window->Width() / 2 - 25, window->Height() / 2 - 25, 50, 50);
    Asset<Sprite> sp = AVATAR_SPRITE[Settings::Instance().avatar_id];
    sp.Load();
    Rect rect = sp->GetRect();
    rect.w /= 6;
    sp->GetTexture()->DrawSub((window->Width() - rect.w) / 2, (window->Height() - rect.h) / 2, rect);
}