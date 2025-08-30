#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>
#include <Particule/Core/Inputs/Input.hpp>


using namespace Particule::Core;
using namespace Particule::Engine;

class GameWindow: public Window
{
private:
    #if defined(__WINDOWS__) || defined(__linux__)
    sdl2::SDL_Texture* backBuffer;
    #endif
public:
    SceneManager sceneManager;
    GameWindow(int width, int height, const std::string& title);

    ~GameWindow() override;
    void OnStart() override;

    void OnUpdate() override;

    void OnDraw() override;

    #if defined(__WINDOWS__) || defined(__linux__)
    inline void Display() override
    {
        sdl2::SDL_RenderSetLogicalSize(this->renderer, 396, 224);
        sdl2::SDL_SetRenderTarget(this->renderer, NULL);
        sdl2::SDL_RenderCopy(this->renderer, backBuffer, NULL, NULL);
        sdl2::SDL_RenderPresent(this->renderer);
        sdl2::SDL_SetRenderTarget(this->renderer, backBuffer);
        Window::Display();
    }
    inline int Width() override { return 396; }
    inline int Height() override { return 224; } 
    #endif

    Inputs::Pointer GetMousePointer();
};