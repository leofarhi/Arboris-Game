#include <Sys/Window.hpp>
#include <iostream>
#include <Particule/Core/System/References/Input.hpp>
#include <Sys/Button.hpp>

GameWindow::GameWindow(int width, int height, const std::string& title) : Window(width, height, title), sceneManager()
{
#if defined(__WINDOWS__) || defined(__linux__)
    backBuffer = SDL_CreateTexture(renderer, sdl2::SDL_PIXELFORMAT_RGBA8888, sdl2::SDL_TEXTUREACCESS_TARGET, 396, 224);
    sdl2::SDL_RenderSetLogicalSize(renderer, 396, 224);
    sdl2::SDL_SetRenderTarget(renderer, backBuffer);
    //sdl2::SDL_RenderSetIntegerScale(renderer, sdl2::SDL_TRUE);
    //sdl2::SDL_SetEventFilter(filterEvent, this);
#endif
}

GameWindow::~GameWindow()
{
    #if defined(__WINDOWS__) || defined(__linux__)
        sdl2::SDL_DestroyTexture(backBuffer);
    #endif
}

void GameWindow::OnStart()
{
    sceneManager.LoadScene(0);
}

void GameWindow::OnUpdate()
{
    /*#if defined(FXCG50)
        if (keypressed(KEY_ACON))
        {
            gint_osmenu();
            sleep_ms(100);
            cleareventflips();
            clearevents();
        }
    #endif*/
    //printf("%d\n", App::instance->FPS());
    if (sceneManager.isRunning())
        sceneManager.MainLoop();
    else
        this->Close();
    Button::Update();
}

void GameWindow::OnDraw()
{
    //Clear();
    sceneManager.Draw();
    Display();
}

Inputs::Pointer GameWindow::GetMousePointer()
{
    Inputs::Pointer mousePointer;
    mousePointer.pos = Vector2<int>(Width()/2, Height()/2);
    #if defined(__WINDOWS__) || defined(__linux__)
    const Inputs::Input<Inputs::Pointer>* mouseInput = GetInput(Inputs::Pointer, "MOUSE");
    if (!mouseInput)
        return mousePointer;
    Vector2<int> position = mouseInput->Position();
    int width, height;
    sdl2::SDL_GetWindowSize(this->window, &width, &height);
    // Taille "logique" (ton rendu réduit)
    const float baseW = static_cast<float>(this->Width());
    const float baseH = static_cast<float>(this->Height());

    // Taille fenêtre réelle
    const float winW = static_cast<float>(width);
    const float winH = static_cast<float>(height);

    // Échelle qui respecte le ratio (on prend le plus petit facteur)
    const float scale = std::min(winW / baseW, winH / baseH);

    // Taille réelle du viewport de rendu (sans les bandes noires)
    const float vpW = baseW * scale;
    const float vpH = baseH * scale;

    // Offsets des bandes noires (letterboxing)
    const float offX = (winW - vpW) * 0.5f;
    const float offY = (winH - vpH) * 0.5f;

    // Conversion fenêtre -> logique, en tenant compte des bandes noires
    const float lx = (static_cast<float>(position.x) - offX) * (baseW / vpW);
    const float ly = (static_cast<float>(position.y) - offY) * (baseH / vpH);

    position.x = static_cast<int>(lx);
    position.y = static_cast<int>(ly);
    mousePointer.pos = position;
    mousePointer.scroll = mouseInput->Scroll();
    for (int i = 0; i < static_cast<int>(Inputs::PointerButton::Count); i++)
        mousePointer.buttons[i] = mouseInput->Button(static_cast<Inputs::PointerButton>(i));
    #elif defined(FXCG50)
    if (keypressed(KEY_TAN))
        mousePointer.scroll.y = 1;
    else if (keypressed(KEY_COS))
        mousePointer.scroll.y = -1;
    mousePointer.buttons[(int)Inputs::PointerButton::Left].down = keypressed(KEY_F4);
    mousePointer.buttons[(int)Inputs::PointerButton::Left].pressed = keydown(KEY_F4);
    mousePointer.buttons[(int)Inputs::PointerButton::Left].up = keyreleased(KEY_F4);
    mousePointer.buttons[(int)Inputs::PointerButton::Middle].down = keypressed(KEY_F5);
    mousePointer.buttons[(int)Inputs::PointerButton::Middle].pressed = keydown(KEY_F5);
    mousePointer.buttons[(int)Inputs::PointerButton::Middle].up = keyreleased(KEY_F5);
    mousePointer.buttons[(int)Inputs::PointerButton::Right].down = keypressed(KEY_F6);
    mousePointer.buttons[(int)Inputs::PointerButton::Right].pressed = keydown(KEY_F6);
    mousePointer.buttons[(int)Inputs::PointerButton::Right].up = keyreleased(KEY_F6);
    #endif

    return mousePointer;
}