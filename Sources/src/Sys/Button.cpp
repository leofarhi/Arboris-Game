// Button.cpp
#include <Sys/Button.hpp>
#include <Particule/Core/System/References/Input.hpp>
#include <Sys/Window.hpp>

#include <algorithm>
#include <limits>
#include <cmath>
#include <vector>

// --------- Liste globale (unique, non-static) ----------
static std::vector<Button*> gButtons(1);

// --------- Statics ----------
int  Button::current_selected = -1;
bool Button::enabled_arrow    = true;

// --------- Accès à la liste ----------
std::vector<Button*>& Button::Buttons()               { return gButtons; }

// --------- Ctor / Dtor ----------
Button::Button(const std::string& text_, int x, int y, int w, int h)
    : text(text_), rect{x, y, w, h}, interactive(true), visible(true) {
    drawCallback  = nullptr;
    clickCallback = nullptr;
    gButtons.push_back(this);
}

Button::~Button() {
    gButtons.erase(std::remove(gButtons.begin(), gButtons.end(), this), gButtons.end());
}

// --------- Setters ----------
void Button::SetDrawCallback(std::function<void(Button&)> fn)  { drawCallback  = std::move(fn); }
void Button::SetClickCallback(std::function<void(Button&)> fn) { clickCallback = std::move(fn); }

// --------- Helpers statiques ----------
void Button::EnableArrow(bool enable) { enabled_arrow = enable; }
bool Button::IsArrowEnabled()         { return enabled_arrow;   }
int  Button::GetCurrentSelected()     { return current_selected; }

void Button::SetCurrentSelected(int index) {
    if (index < 0 || index >= static_cast<int>(gButtons.size())) return;
    current_selected = index;
}

void Button::ClearAllButtons() {
    for (size_t i = gButtons.size(); i-- > 0; )
        delete gButtons[i];
    
    gButtons.clear();
    current_selected = -1;
}


// --------- Interaction ----------
bool Button::IsHovered() const {
    if (!interactive) return false;

    const Inputs::Input<Inputs::Pointer>* mouseInput = GetInput(Inputs::Pointer, "MOUSE");
    if (mouseInput) {
        auto* win = static_cast<GameWindow*>(Window::GetCurrentWindow());
        if (!win) return false;
        Inputs::Pointer mousePointer = win->GetMousePointer();
        Vector2<int> mousePos = mousePointer.pos;
        return (mousePos.x >= rect.x && mousePos.x <= rect.x + rect.w &&
                mousePos.y >= rect.y && mousePos.y <= rect.y + rect.h);
    } else {
        if (current_selected < 0 || current_selected >= (int)gButtons.size()) return false;
        return (gButtons[current_selected] == this);
    }
}

bool Button::IsClicked() const {
    if (!IsHovered()) return false;

    const auto* mouseInput = GetInput(Inputs::Pointer, "MOUSE");
    if (mouseInput) {
        return mouseInput->Button(Inputs::PointerButton::Left).down;
    } else {
        auto validateInput = GetInput(Inputs::Button, "VALIDATE");
        return (validateInput && validateInput->IsDown());
    }
}

// --------- Dessin ----------
void Button::Draw() {
    if (!visible) return;
    if (drawCallback) { drawCallback(*this); return; }
    // dessin par défaut éventuel
}

void Button::DrawAllButtons() {
    for (Button* b : gButtons) {
        if (!b) continue;
        if (std::find(gButtons.begin(), gButtons.end(), b) == gButtons.end()) continue;

        if (b->visible) b->Draw();
    }
}

// --------- Update (navigation + clics) ----------
void Button::Update() {

    // Nettoyage des nullptrs si jamais
    gButtons.erase(std::remove(gButtons.begin(), gButtons.end(), nullptr), gButtons.end());
    // 1) Clics — snapshot, car les callbacks peuvent modifier la liste
    {
        for (Button* btn : gButtons) {
            if (!btn) continue;
            if (std::find(gButtons.begin(), gButtons.end(), btn) == gButtons.end()) continue;

            if (btn->visible && btn->interactive && btn->IsClicked()) {
                if (btn->clickCallback) btn->clickCallback(*btn);
                break; // un seul clic par frame
            }
        }
    }

    // 2) Navigation
    if (!enabled_arrow) { current_selected = -1; return; }

    const int N = (int)gButtons.size();
    if (N == 0) { current_selected = -1; return; }
    if (current_selected < 0 || current_selected >= N) current_selected = 0;

    const auto upInp    = GetInput(Inputs::Button, "UP");
    const auto downInp  = GetInput(Inputs::Button, "DOWN");
    const auto leftInp  = GetInput(Inputs::Button, "LEFT");
    const auto rightInp = GetInput(Inputs::Button, "RIGHT");

    const bool up    = (upInp    && upInp->IsDown());
    const bool down  = (downInp  && downInp->IsDown());
    const bool left  = (leftInp  && leftInp->IsDown());
    const bool right = (rightInp && rightInp->IsDown());
    if (!(up || down || left || right)) return;

    enum class Dir { None, Up, Down, Left, Right };
    Dir dir = Dir::None;
    if      (up)    dir = Dir::Up;
    else if (down)  dir = Dir::Down;
    else if (left)  dir = Dir::Left;
    else if (right) dir = Dir::Right;

    auto centerX = [](const Rect& r) { return r.x + r.w * 0.5f; };
    auto centerY = [](const Rect& r) { return r.y + r.h * 0.5f; };

    Button* curBtn = gButtons[current_selected];
    if (!curBtn) return;

    const Rect  r0  = curBtn->rect;
    const float c0x = centerX(r0);
    const float c0y = centerY(r0);

    const float EPS       = 1e-4f;
    const float CONE_TAN  = 1.73205f; // ~ tan(60°)

    // Lexicographic best
    int   best        = current_selected;
    float bestPrimary = std::numeric_limits<float>::infinity(); // primaryKey
    float bestAngle   = std::numeric_limits<float>::infinity(); // perp/parallel
    float bestLateral = std::numeric_limits<float>::infinity();
    float bestDist2   = std::numeric_limits<float>::infinity();

    const int N2 = (int)gButtons.size();
    for (int i = 0; i < N2; ++i) {
        if (i == current_selected) continue;
        Button* b = gButtons[i];
        if (!b || !b->visible || !b->interactive) continue;

        const Rect  r  = b->rect;
        const float cx = centerX(r);
        const float cy = centerY(r);

        // Vecteur centre->centre
        const float vx = cx - c0x;
        const float vy = cy - c0y;

        // Composantes selon la direction
        float parallelCenter = 0.f;
        float perpCenter     = 0.f;

        // Gaps entre bords (primaire & latéral)
        float primaryGap = 0.f;
        float lateralGap = 0.f;

        bool inFront = false;
        switch (dir) {
            case Dir::Right:
                inFront = (vx > 0.f);
                if (!inFront) continue;
                parallelCenter =  vx;
                perpCenter     =  std::abs(vy);
                primaryGap     =  std::max(0.0f, float(r.x) - float(r0.x + r0.w));
                lateralGap     =  std::max(0.0f, std::abs(cy - c0y) - (r.h + r0.h) * 0.5f);
                break;
            case Dir::Left:
                inFront = (vx < 0.f);
                if (!inFront) continue;
                parallelCenter = -vx; // positif vers l'avant
                perpCenter     =  std::abs(vy);
                primaryGap     =  std::max(0.0f, float(r0.x) - float(r.x + r.w));
                lateralGap     =  std::max(0.0f, std::abs(cy - c0y) - (r.h + r0.h) * 0.5f);
                break;
            case Dir::Down:
                inFront = (vy > 0.f);
                if (!inFront) continue;
                parallelCenter =  vy;
                perpCenter     =  std::abs(vx);
                primaryGap     =  std::max(0.0f, float(r.y) - float(r0.y + r0.h));
                lateralGap     =  std::max(0.0f, std::abs(cx - c0x) - (r.w + r0.w) * 0.5f);
                break;
            case Dir::Up:
                inFront = (vy < 0.f);
                if (!inFront) continue;
                parallelCenter = -vy;
                perpCenter     =  std::abs(vx);
                primaryGap     =  std::max(0.0f, float(r0.y) - float(r.y + r.h));
                lateralGap     =  std::max(0.0f, std::abs(cx - c0x) - (r.w + r0.w) * 0.5f);
                break;
            default: break;
        }

        // Alignement (plus petit = plus aligné)
        const float angleScore = perpCenter / (parallelCenter + EPS);

        // Rejeter si trop "de côté"
        if (angleScore > CONE_TAN) continue;

        // Distance (si tout égal), sans compter l'interpénétration
        const float dxGap = std::max(0.0f, std::abs(cx - c0x) - (r.w + r0.w) * 0.5f);
        const float dyGap = std::max(0.0f, std::abs(cy - c0y) - (r.h + r0.h) * 0.5f);
        const float dist2 = dxGap * dxGap + dyGap * dyGap;

        // Clé primaire: si séparés -> gap bord-à-bord ; sinon -> projection "forward"
        const float primaryKey = (primaryGap > EPS) ? primaryGap : parallelCenter;

        const bool better =
            (primaryKey + EPS < bestPrimary) ||                                   // 1) le plus proche en avant
            (std::abs(primaryKey - bestPrimary) <= EPS && (
                (angleScore + EPS < bestAngle) ||                                 // 2) le plus aligné
                (std::abs(angleScore - bestAngle) <= EPS && (
                    (lateralGap + EPS < bestLateral) ||                           // 3) le moins de dérive latérale
                    (std::abs(lateralGap - bestLateral) <= EPS && (dist2 + EPS < bestDist2)) // 4) puis distance
                ))
            ));

        if (better) {
            best        = i;
            bestPrimary = primaryKey;
            bestAngle   = angleScore;
            bestLateral = lateralGap;
            bestDist2   = dist2;
        }
    }

    if (best != current_selected &&
        std::isfinite(bestPrimary) && std::isfinite(bestAngle))
    {
        current_selected = best;
    }

}