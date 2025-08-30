// Button.hpp
#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>
#include <functional>
#include <string>
#include <vector>

using namespace Particule::Core;
using namespace Particule::Engine;

class Button {
private:
    std::function<void(Button&)> drawCallback;
    std::function<void(Button&)> clickCallback;

    static int  current_selected;
    static bool enabled_arrow;

    static void AddButton(Button* b);
    static void RemoveButton(Button* b);

public:
    std::string text;
    Rect rect;
    bool interactive;
    bool visible;

    Button(const std::string& text, int x, int y, int w, int h);
    ~Button();

    void Draw();
    void SetDrawCallback(std::function<void(Button&)> fn);
    void SetClickCallback(std::function<void(Button&)> fn);
    bool IsHovered() const;
    bool IsClicked() const;

    static void Update();
    static void DrawAllButtons();

    static void EnableArrow(bool enable);
    static bool IsArrowEnabled();
    static int  GetCurrentSelected();
    static void SetCurrentSelected(int index);

    static void ClearAllButtons();

    static std::vector<Button*>& Buttons();
};
