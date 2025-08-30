#include <Components/MainMenu.hpp>
#include <Sys/Level.hpp>

#if defined(_WIN32) || defined(_WIN64) || defined(__WINDOWS__) || defined(__linux__)
#include <Particule/Core/System/sdl2.hpp>
using namespace sdl2;
#include <cctype>

#include <cctype> // pour std::tolower et std::isalnum

char MainMenu::GetTextInput()
{
    Window* window = Window::GetCurrentWindow();

    for (auto& event : window->events) {
        if (event.type == SDL_TEXTINPUT) {
            char c = event.text.text[0];

            // Vérifie si alphanumérique
            if (std::isalnum(static_cast<unsigned char>(c))) {
                // Retourne en minuscule
                return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
        }
        else if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_RETURN:    return '\n'; // Entrée
                case SDLK_BACKSPACE: return '\b'; // Suppression (Backspace)
                default: break;
            }
        }
    }

    return '\0'; // rien détecté
}

#elif defined(FXCG50)

static int key_id(int keycode)
{
	uint col = (keycode & 0x0f) - 1;
	uint row = 9 - ((keycode & 0xf0) >> 4);

	if(col > 5 || row > 8) return -1;
	return 6 * row + col;
}

static uint8_t map_flat[30] = {
	 0,    0,    0,    0,    0,    0,
	'7',  '8',  '9',   0,    0,    0,
	'4',  '5',  '6',   0,    0,   0,
	'1',  '2',  '3',   0,    0,   0,
	'0',    0,    0,   0,   0,    0,
};

static uint8_t map_alpha[36] = {
	'a',  'b',  'c',  'd',  'e',  'f',
	'g',  'h',  'i',  'j',  'k',  'l',
	'm',  'n',  'o',   0,    0,    0,
	'p',  'q',  'r',  's',  't',   0,
	'u',  'v',  'w',  'x',  'y',   0,
	'z',   0,    0,    0,    0,    0,
};

uint32_t keymap_translate(int key, bool shift, bool alpha)
{
	int id = key_id(key);
	if(id < 0) return 0;

	if(!shift && !alpha) {
		/* The first 4 rows have no useful characters */
		return (id < 24) ? 0 : map_flat[id - 24];
	}
	if(shift && !alpha) {
		if(key == KEY_MUL) return '{';
		if(key == KEY_DIV) return '}';
		if(key == KEY_ADD) return '[';
		if(key == KEY_SUB) return ']';
		if(key == KEY_DOT) return '=';
		if(key == KEY_EXP) return 0x3c0; // 'π'
	}
	if(!shift && alpha) {
		/* The first 3 rows have no useful characters */
		return (id < 18) ? 0 : map_alpha[id - 18];
	}
	if(shift && alpha) {
		int c = keymap_translate(key, false, true);
		return (c >= 'a' && c <= 'z') ? (c & ~0x20) : c;
	}

	return 0;
}

char MainMenu::GetTextInput()
{
    if (keypressed(KEY_DEL))
        return '\b';
    bool alpha = keydown(KEY_ALPHA);
    for (int i = 0; i < 256; i++) {
        if (keypressed(i)) {
            char c = keymap_translate(i, false, alpha);
            if (c != 0)
                return c;
        }
    }
    return '\0';
}
#else
char MainMenu::GetTextInput()
{
    return '\0';
}
#endif

void MainMenu::SetMenuNewLevel()
{
    Button::ClearAllButtons();
    Window* window = Window::GetCurrentWindow();
    window->Clear();
    tilemap->OnRenderObject(Camera::main);
    draw_menu = &MainMenu::OnRenderNewLevel;
    input_text_level = "";

    const std::string titre = "Nom du niveau";
    const Vector2<int> titre_size = font_text->GetTextSize(titre, 32);
    DrawTextWithOutline(font_text.Get(), titre,
        (window->Width() - titre_size.x) / 2 + 3,
        (window->Height() / 7) - (titre_size.y / 2),
        Color::Black, Color::Black, 32, 1);
    DrawTextWithOutline(font_text.Get(), titre,
        (window->Width() - titre_size.x) / 2,
        (window->Height() / 7) - (titre_size.y / 2),
        Color::White, Color::Black, 32, 1);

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
        SetMenuLevels();
        Button::SetCurrentSelected(1);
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
        ValidateLevelName();
    });
}


void MainMenu::OnRenderNewLevel(Camera* camera)
{
    Window* window = Window::GetCurrentWindow();
    ButtonBox(window->Width() / 2 - 110, window->Height() / 2 - 18, 220, 36);    
    Vector2<int> size = font_text->GetTextSize(input_text_level, 32);
    font_text->DrawText(input_text_level, (window->Width() - size.x) / 2, (window->Height() - size.y) / 2, Color::White, 32);
}

void MainMenu::ValidateLevelName()
{
    if (input_text_level.empty())
    {
        return;
    }
    // Vérifier si le niveau existe déjà
    std::string filename = input_text_level + ".lvl";
    if (std::find(level_files.begin(), level_files.end(), filename) != level_files.end()) {
        level_file = filename;
        SceneManager::sceneManager->ChangeScene("GameEditor");
    } else {
        // Le niveau n'existe pas, créer le fichier
        CreateLevel(filename);
        level_files.push_back(filename);
        SceneManager::sceneManager->ChangeScene("GameEditor");
    }
}