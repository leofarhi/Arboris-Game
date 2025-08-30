#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <vector>
#include <cstdint>
#include <iostream>
#include <algorithm>

using namespace Particule::Core;
using namespace Particule::Engine;

class IsoEntity : public Component
{
public:
    static std::vector<IsoEntity*>& All();

    enum class Direction
    {
        North,   // +Z
        South,   // -Z
        East,    // +X
        West     // -X
    };


private:
    Asset<Sprite> sprite_;
    Vector2<int>  anchor_{0, 0};
    Vector3<fixed12_32> isoPos_{ fixed12_32(0), fixed12_32(0), fixed12_32(0) };
    Vector2<int>  size_{0, 0};             // Taille logique affichée (par défaut = rect source)
    bool flippedX_ = false;           // Flips X (pour sprites)

    void rot_map_fixed(const fixed12_32& x, const fixed12_32& z,
                              fixed12_32& xr, fixed12_32& zr) const;

    int id_ = 0;
public:
    void SetId(int id) noexcept { id_ = id; }
    int GetId() const noexcept { return id_; }

    explicit IsoEntity(GameObject& go) : Component(go) { All().push_back(this); }
    ~IsoEntity() override
    {
        auto& v = All();
        for (size_t i = 0; i < v.size(); ++i) { if (v[i] == this) { v[i] = v.back(); v.pop_back(); break; } }
    }

    // -----------------------------
    // Configuration & accès
    // -----------------------------
    inline void SetSprite(Asset<Sprite> sprite, Vector2<int> anchorBottom) noexcept
    {
        this->sprite_ = sprite;
        this->anchor_ = anchorBottom;
        if (this->sprite_.IsValid()) { const Rect r = this->sprite_->GetRect(); this->size_.x = r.w; this->size_.y = r.h; }
        else { this->size_.x = this->size_.y = 0; }
    }

    inline void SetFlipX(bool flip) noexcept { flippedX_ = flip; }
    inline bool GetFlipX() const noexcept { return flippedX_; }

    inline void SetIsoPosition(const Vector3<fixed12_32>& iso) noexcept { isoPos_ = iso; }
    inline const Vector3<fixed12_32>& GetIsoPosition() const noexcept { return isoPos_; }
    inline Vector3<fixed12_32>       GetIsoPosition()       noexcept { return isoPos_; }

    inline void SetSize(const Vector2<int>& spriteSize) noexcept { size_ = spriteSize; }
    inline const Vector2<int>& GetSize() const noexcept { return size_; }

    inline Vector2<int>  AnchorBottom() const noexcept { return anchor_; }
    inline Asset<Sprite> GetSprite()     const noexcept { return sprite_; }

    // Rect source actuel dans le spritesheet
    inline void GetSourceRect(int& sx, int& sy, int& sw, int& sh) const noexcept
    {
        if (!sprite_.IsValid()) { sx = sy = sw = sh = 0; return; }
        const Rect src = sprite_->GetRect();
        sx = src.x; sy = src.y; sw = src.w; sh = src.h;
    }

    // -----------------------------
    // Cellule de rattachement
    // -----------------------------
    inline Vector3<int> BaseCell() const noexcept
    {
        return { static_cast<int>(isoPos_.x.floor()),
                 static_cast<int>(isoPos_.y.floor()),
                 static_cast<int>(isoPos_.z.floor()) };
    }

    // -----------------------------------------------------------
    // Projections "globales" (sans caméra / sans map transform)
    // -> On renvoie le *pied* au centre-bas du losange, pas le top-left.
    //    2:1 iso standard => demi-losange = (+stepX, +stepY).
    // -----------------------------------------------------------
    Vector3<fixed12_32> GetProjectedFootPosition(const Vector2<int>& steps) const noexcept;

    // (B) Projection TOP-LEFT destination (ancrage appliqué)
    //     => si on veut directement des coords "dessin" globales.
    inline Vector3<fixed12_32> GetProjectedPosition(const Vector2<int>& steps) const noexcept
    {
        const Vector3<fixed12_32> foot = GetProjectedFootPosition(steps);
        const int sprH = sprite_.IsValid() ? sprite_->GetRect().h : size_.y;

        // top-left = foot - (anchor.x, sprH - anchor.y)
        const fixed12_32 dstX = foot.x - fixed12_32(anchor_.x);
        const fixed12_32 dstY = foot.y - fixed12_32(sprH - anchor_.y);
        return { dstX, dstY, fixed12_32(0) };
    }

    // -----------------------------------------------------------
    // Projection ÉCRAN (avec caméra + offset de la tilemap)
    // -> Renvoie le *pied* en pixels écran (centre-bas du losange).
    // -----------------------------------------------------------
    void ScreenFootXY(const Camera* cam,
                         int mapPosX, int mapPosY,
                         const Vector2<int>& steps,
                         int& outX, int& outY) const noexcept;


    // Top-left destination (ancrage appliqué) en écran
    inline void ScreenDestXY(const Camera* cam,
                             int mapPosX, int mapPosY,
                             const Vector2<int>& steps,
                             int& outX, int& outY) const noexcept
    {
        int footX, footY; ScreenFootXY(cam, mapPosX, mapPosY, steps, footX, footY);
        DestFromFoot(footX, footY, outX, outY);
    }

    // -----------------------------------------------------------
    // AABB écran via taille logique (GetSize) + ancrage
    // -----------------------------------------------------------
    inline bool IsOnScreen(int L, int T, int R, int B,
                           int footX, int footY) const noexcept
    {
        const Vector2<int> sz = size_; // GetSize()
        const int dstX = footX - anchor_.x;
        const int dstY = footY - (sz.y - anchor_.y);
        const int r = dstX + sz.x;
        const int b = dstY + sz.y;
        return !(r <= L || dstX >= R || b <= T || dstY >= B);
    }

    // Conversion pied -> destination top-left avec ancrage
    inline void DestFromFoot(int footX, int footY, int& dstX, int& dstY) const noexcept
    {
        const Vector2<int> sz = size_;
        dstX = footX - anchor_.x;
        dstY = footY - (sz.y - anchor_.y);
    }

    // Dessin plein à partir du pied
    inline bool DrawAtFoot(int footX, int footY) const
    {
        if (!sprite_.IsValid()) return false;
        int dstX, dstY; DestFromFoot(footX, footY, dstX, dstY);
        if (flippedX_)
        {
            Sprite tmp(*sprite_.Get());
            const Rect rect = tmp.GetRect(); // sprite d'origine (coords globales)
            tmp.SetRect(Rect(rect.x, rect.y, -rect.w, rect.h));
            tmp.Draw(dstX, dstY);
        }
        else
        sprite_->Draw(dstX, dstY);
        return true;
    }

    // Dessin d’un sous-rect (slicing) — déporté ici
    inline void DrawSubSprite(int srcX, int srcY, int srcW, int srcH,
                              int dstX, int dstY) const noexcept
    {
        if (!sprite_.IsValid() || srcW <= 0 || srcH <= 0) return;
        Sprite tmp(*sprite_.Get());
        const Rect rect = tmp.GetRect(); // sprite d'origine (coords globales)

        if (flippedX_) {
            // Offset local de la sous-zone dans le sprite d'origine
            const int off = srcX - rect.x;
            // Offset après miroir dans le sprite d'origine
            const int mir = rect.w - (off + srcW);
            // Flip horizontal de la sous-zone (on part du bord droit)
            tmp.SetRect(Rect(rect.x + mir, srcY, -srcW, srcH));
        } else {
            tmp.SetRect(Rect(srcX, srcY, srcW, srcH));
        }

        tmp.Draw(dstX, dstY);
    }

    Color GetColorSprite(int localX, int localY) const noexcept;
};
