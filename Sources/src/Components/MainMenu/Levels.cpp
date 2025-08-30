#include <Components/MainMenu.hpp>
#include <Particule/Core/System/Redefine.hpp>

#include <iostream>
#include <Sys/FsApi.hpp>
#include <Sys/Level.hpp>

void MainMenu::SetupLevelFiles()
{
    level_files.clear();
    if (!FsApi::ExistsDirectory(levels_path))
        FsApi::CreateDirectory(levels_path);
    FsApi::ForEachEntry(levels_path, [this](const FsDirEntry& e) {
        if (e.isRegular && e.extension == ".lvl") {
            level_files.push_back(e.name);
        }
    });
    // Trier les fichiers de niveau par nom
    std::sort(level_files.begin(), level_files.end());
}

void MainMenu::SetMenuLevels()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();

    const std::string back_text = "Retour";
    const Vector2<int> back_size = font_text->GetTextSize(back_text, 32);
    const std::string create_text = "Créer";
    const Vector2<int> create_size = font_text->GetTextSize(create_text, 32);
    const int space_btn = 32;

    Button* back_btn = new Button(back_text,
        (window->Width() - (back_size.x + create_size.x + space_btn)) / 2,
        ((window->Height()* 7) / 8) - (back_size.y / 2),
        back_size.x, back_size.y);
    back_btn->SetDrawCallback([this](Button& btn) {
        ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y,
                                Color::Green, Color::Black, 32, 1, btn.IsHovered());
    });
    back_btn->SetClickCallback([this](Button& btn) {
        SetMenuMain();
        Button::SetCurrentSelected(0);
    });

    
    Button* create_btn = new Button(create_text,
        (window->Width() - (back_size.x + create_size.x + space_btn)) / 2 + back_size.x + space_btn,
        ((window->Height()* 7) / 8) - (create_size.y / 2),
        create_size.x, create_size.y);
    create_btn->SetDrawCallback([this](Button& btn) {
        ButtonTextWithOutline(font_text.Get(), btn.text, btn.rect.x, btn.rect.y,
                                Color::Green, Color::Black, 32, 1, btn.IsHovered());
    });
    create_btn->SetClickCallback([this](Button& btn) {
        SetMenuNewLevel();
        Button::SetCurrentSelected(1);
    });

    draw_menu = &MainMenu::OnRenderLevels;

    int nb_case = level_files.size();
    const int max_col = 13;
    const int space = 5;

    nb_case = std::clamp(nb_case, 0, max_col * 4);

    if (nb_case <= 0 || max_col <= 0) return;

    const int W = window->Width();
    const int H = window->Height();

    // Taille d'une case
    const int cellW = 25;
    const int cellH = 25;

    // Nombre réel de colonnes/ lignes
    const int cols = std::max(1, std::min(nb_case, max_col));
    const int rows = (nb_case + cols - 1) / cols;

    // Taille totale de la grille (sans étirement, espacement fixe)
    const int totalW = cols * cellW + (cols - 1) * space;
    const int totalH = rows * cellH + (rows - 1) * space;

    // Origine pour centrer
    const int startX = (W - totalW) / 2;
    const int startY = (H - totalH) / 2;

    // Placement des cases
    for (int i = 0; i < nb_case; ++i)
    {
        const int r = i / cols;
        const int c = i % cols;

        const int x = startX + c * (cellW + space);
        int y = startY + r * (cellH + space);

        y -= window->Height() / 8;

        Button* btn = new Button("", x, y, cellW, cellH);
        btn->SetDrawCallback([this, i](Button& btn) {
            ButtonBox(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h);
            std::string txt = std::to_string(i + 1);
            Vector2<int> size = font_text->GetTextSize(txt, 16);
            bool hovered = btn.IsHovered();
            if (hovered)
            {
                current_level_name = level_files[i];
                //remove .lvl
                current_level_name = current_level_name.substr(0, current_level_name.size() - 4);
            }
            ButtonTextWithOutline(font_text.Get(), txt, btn.rect.x + (btn.rect.w - size.x) / 2, btn.rect.y + (btn.rect.h - size.y) / 2,
                                    Color::Green, Color::Black, 16, 1, hovered);
        });
        std::string filename = level_files[i];
        btn->SetClickCallback([this, filename](Button& btn) {
            level_file = filename;
            SceneManager::sceneManager->ChangeScene("GameScene");
        });
    }

}


void MainMenu::OnRenderLevels(Camera* camera)
{
    tilemap->OnRenderObject(Camera::main);
    Window* window = Window::GetCurrentWindow();
    Vector2<int> text_size = font_little_text->GetTextSize(current_level_name, 8);
    DrawTextWithOutline(font_little_text.Get(), current_level_name, (window->Width() - text_size.x) / 2, ((window->Height()* 7) / 8) - 40, Color::White, Color::Black, 8, 1);
}