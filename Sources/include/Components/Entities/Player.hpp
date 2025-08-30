#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Particule/Core/System/References/Input.hpp>
#include <iostream>

#include "../IsoEntity.hpp"
#include "../Tilemap.hpp"

using namespace Particule::Core;
using namespace Particule::Engine;

class Player : public Component
{
public:
    Tilemap*   tilemap = nullptr;
    IsoEntity* isoEntity = nullptr;

    int  direction_sprite = 0;
    bool flippedX = false;

    fixed12_32 deltaTime = 0.0f;
    int currentSpriteIndex = 0;
    Asset<Sprite> sprite_sheet;
    Sprite sprites[8];

    // --- Physique / collider ---
    fixed12_32 colHalfX = fixed12_32(0.25f);
    fixed12_32 colHalfZ = fixed12_32(0.25f);

    fixed12_32 gravity = fixed12_32(35.0f);
    fixed12_32 velY    = fixed12_32(0.0f);

    int maxStepUp = 1;

    // Clearance tête : interdit si un bloc entre y+1 .. y+4
    int headClearMin = 1;
    int headClearMax = 4;

    Player(GameObject& gameObject) : Component(gameObject) {}

    void Start() override
    {
        isoEntity = gameObject.GetComponent<IsoEntity>();
        tilemap   = gameObject.GetScene()->FindGameObject("Map")->GetComponent<Tilemap>();
        isoEntity->SetSprite(&sprites[0], Vector2<int>(sprites[0].GetRect().w/2, 0));
        Vector3<fixed12_32> projectedPos = isoEntity->GetProjectedPosition(Vector2<int>(16, 8));
        this->gameObject.transform.position = Vector3<fixed12_32>(projectedPos.x, -projectedPos.y, projectedPos.z);
        Camera::main->gameObject.transform.position = this->targetCameraPosition();
    }

    inline Vector3<fixed12_32> targetCameraPosition() const
    {
        Window* window = Window::GetCurrentWindow();
        return Vector3<fixed12_32>(
            (-window->Width() / 2) + fixed12_32(gameObject.transform.position.x) + 16,
            (window->Height() / 2) + fixed12_32(gameObject.transform.position.y) - 16,
            0
        );
    }

    void SetSpriteSheet(Asset<Sprite> spriteSheet)
    {
        sprite_sheet = spriteSheet;
        Rect r = spriteSheet->GetRect();
        int H = r.h;
        int W = r.w / 6;
        sprites[0] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x, r.y, W, H));
        sprites[1] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + W, r.y, W, H));
        sprites[2] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + 2 * W, r.y, W, H));
        sprites[3] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + W, r.y, W, H));

        sprites[4] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + 3 * W, r.y, W, H));
        sprites[5] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + 4 * W, r.y, W, H));
        sprites[6] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + 5 * W, r.y, W, H));
        sprites[7] = Sprite(sprite_sheet->GetAssetTexture(), Rect(r.x + 4 * W, r.y, W, H));
    }

    void Update() override
    {
        fixed12_32 dt    = fixed12_32(static_cast<int>(App::instance->time.DeltaTime())) / 1000000;
        fixed12_32 speed = fixed12_32(5) * dt;

        int frame = std::abs(static_cast<int>(deltaTime / fixed12_32(0.1f)) % 4);
        deltaTime += dt;

        // Rotation caméra
        if (GetInput(Inputs::Button, "VIEW_CHANGE")->IsDown())
        {
            Tilemap::SetRotation(Tilemap::GetRotation() + 1);
            Vector3<fixed12_32> projectedPos = isoEntity->GetProjectedPosition(Vector2<int>(16, 8));
            this->gameObject.transform.position = Vector3<fixed12_32>(projectedPos.x, -projectedPos.y, projectedPos.z);
            Camera::main->gameObject.transform.position = targetCameraPosition();
        }
        const int rot = (Tilemap::GetRotation() & 3);

        // Récup position logique actuelle
        Vector3<fixed12_32> isoPos = isoEntity->GetIsoPosition();

        // 1) Entrées & direction visuelle
        int dxr, dzr;
        HandleInput(dxr, dzr, frame);

        // 2) Remap caméra -> logique
        int dx, dz;
        CameraToLogic(rot, dxr, dzr, dx, dz);

        // 3) Mouvement horizontal avec slide + step up (+ clearance tête)
        MoveHorizontalWithSteps(isoPos, dx, dz, speed);

        // 4) Gravité + snap au sol (free-fall)
        ApplyGravityAndSnap(isoPos, dt);

        // 4bis) Dégâts si on MARCHE sur une case dangereuse
        if (IsGrounded(isoPos.x, isoPos.z, isoPos.y) && AnySupportCausesDamage(static_cast<int>(isoPos.y.floor()), isoPos.x, isoPos.z))
            SceneManager::sceneManager->ChangeScene("GameOver");

        // 5) Visuels
        currentSpriteIndex = frame + (this->direction_sprite * 4);
        isoEntity->SetSprite(&sprites[currentSpriteIndex], Vector2<int>(sprites[currentSpriteIndex].GetRect().w/2, 0));
        isoEntity->SetFlipX(flippedX);
        Vector3<int> isoPosInt = Vector3<int>(
            static_cast<int>(isoPos.x.floor()),
            static_cast<int>(isoPos.y.floor()),
            static_cast<int>(isoPos.z.floor())
        );
        if (!(isoPosInt.x == 0 || isoPosInt.z == 0 || isoPosInt.x == tilemap->Width() - 1 || isoPosInt.z == tilemap->Depth() - 1))
            isoEntity->SetIsoPosition(isoPos);

        // 6) Position écran depuis l'isométrie
        Vector3<fixed12_32> projectedPos = isoEntity->GetProjectedPosition(Vector2<int>(16, 8));
        this->gameObject.transform.position = Vector3<fixed12_32>(projectedPos.x, -projectedPos.y, projectedPos.z);

        // 7) Smooth camera follow
        Vector3<fixed12_32> target = targetCameraPosition();
        Camera* cam = Camera::main;
        cam->gameObject.transform.position = (target - Vector3<fixed12_32>(cam->gameObject.transform.position)) * fixed12_32(0.05f) + Vector3<fixed12_32>(cam->gameObject.transform.position);
    }

private:
    // -------------------------------------------------
    // HELPERS TILES (propriétés)
    // -------------------------------------------------
    enum class SupportType { None, Walkable, NonWalkable };

    inline bool TileBlocks(int xi, int yi, int zi) const
    {
        if (yi < 0 || yi >= static_cast<int>(tilemap->Height())) return false;
        if (xi < 0 || zi < 0 || xi >= static_cast<int>(tilemap->Width()) || zi >= static_cast<int>(tilemap->Depth())) return false;

        const int tileID = tilemap->GetTile(xi, yi, zi);
        if (tileID == 0) return false;
        auto cfg = tilemap->GetTileConfig(tileID);
        return (cfg && !cfg->IsCrossable()); // solide si non-crossable
    }

    // Type de support sous les pieds (ySupport = y-1)
    SupportType GetSupportTypeAt(int yFeet, fixed12_32 cx, fixed12_32 cz) const
    {
        int ySupport = yFeet - 1;

        int xMin = static_cast<int>((cx - colHalfX).floor());
        int xMax = static_cast<int>((cx + colHalfX).floor());
        int zMin = static_cast<int>((cz - colHalfZ).floor());
        int zMax = static_cast<int>((cz + colHalfZ).floor());

        if (xMin < 0) xMin = 0;
        if (zMin < 0) zMin = 0;
        if (xMax >= static_cast<int>(tilemap->Width())) xMax = static_cast<int>(tilemap->Width()) - 1;
        if (zMax >= static_cast<int>(tilemap->Depth())) zMax = static_cast<int>(tilemap->Depth()) - 1;
        if (ySupport < 0 || ySupport >= static_cast<int>(tilemap->Height())) return SupportType::None;

        bool anySupport = false;
        bool anyWalk    = false;
        bool anyNonWalk = false;

        for (int xi = xMin; xi <= xMax; ++xi)
        for (int zi = zMin; zi <= zMax; ++zi)
        {
            const int tileID = tilemap->GetTile(xi, ySupport, zi);
            if (tileID == 0) continue;

            auto cfg = tilemap->GetTileConfig(tileID);
            if (!cfg) continue;
            if (cfg->IsCrossable()) continue;

            anySupport = true;
            if (cfg->IsWalkable()) anyWalk = true; else anyNonWalk = true;
        }

        if (!anySupport) return SupportType::None;
        if (anyNonWalk)  return SupportType::NonWalkable;
        if (anyWalk)     return SupportType::Walkable;
        return SupportType::None;
    }

    // Step-up autorisé si AU MOINS UNE tuile de support (à y+1-1) est StepStair et non-crossable.
    bool SupportsAllowStepUp(int yFeetAfterStep, fixed12_32 cx, fixed12_32 cz) const
    {
        const int ySupport = yFeetAfterStep - 1;

        int xMin = static_cast<int>((cx - colHalfX).floor());
        int xMax = static_cast<int>((cx + colHalfX).floor());
        int zMin = static_cast<int>((cz - colHalfZ).floor());
        int zMax = static_cast<int>((cz + colHalfZ).floor());

        if (xMin < 0) xMin = 0;
        if (zMin < 0) zMin = 0;
        if (xMax >= static_cast<int>(tilemap->Width())) xMax = static_cast<int>(tilemap->Width()) - 1;
        if (zMax >= static_cast<int>(tilemap->Depth())) zMax = static_cast<int>(tilemap->Depth()) - 1;
        if (ySupport < 0 || ySupport >= static_cast<int>(tilemap->Height())) return false;

        bool hasStepStair = false;

        for (int xi = xMin; xi <= xMax; ++xi)
        for (int zi = zMin; zi <= zMax; ++zi)
        {
            const int tileID = tilemap->GetTile(xi, ySupport, zi);
            if (tileID == 0) continue; // vide = on ignore
            auto cfg = tilemap->GetTileConfig(tileID);
            if (!cfg)       continue;
            if (cfg->IsCrossable()) continue;   // pas un support "plein"

            if (cfg->IsStepStair()) {
                hasStepStair = true;
                break;
            }
        }
        return hasStepStair;
    }

    bool AnySupportCausesDamage(int yFeet, fixed12_32 cx, fixed12_32 cz) const
    {
        int ySupport = yFeet - 1;

        int xMin = static_cast<int>((cx - colHalfX).floor());
        int xMax = static_cast<int>((cx + colHalfX).floor());
        int zMin = static_cast<int>((cz - colHalfZ).floor());
        int zMax = static_cast<int>((cz + colHalfZ).floor());

        if (xMin < 0) xMin = 0;
        if (zMin < 0) zMin = 0;
        if (xMax >= static_cast<int>(tilemap->Width())) xMax = static_cast<int>(tilemap->Width()) - 1;
        if (zMax >= static_cast<int>(tilemap->Depth())) zMax = static_cast<int>(tilemap->Depth()) - 1;
        if (ySupport < 0 || ySupport >= static_cast<int>(tilemap->Height())) return false;

        for (int xi = xMin; xi <= xMax; ++xi)
        for (int zi = zMin; zi <= zMax; ++zi)
        {
            const int tileID = tilemap->GetTile(xi, ySupport, zi);
            if (tileID == 0) continue;
            auto cfg = tilemap->GetTileConfig(tileID);
            if (!cfg || cfg->IsCrossable()) continue;
            if (cfg->CausesDamage()) return true;
        }
        return false;
    }

    // -------------------------------------------------
    // INPUT
    // -------------------------------------------------
    void HandleInput(int& dxr, int& dzr, int& frame)
    {
        dxr = dzr = 0;

        const bool up    = GetInput(Inputs::Button, "UP")->IsPressed();
        const bool down  = GetInput(Inputs::Button, "DOWN")->IsPressed();
        const bool left  = GetInput(Inputs::Button, "LEFT")->IsPressed();
        const bool right = GetInput(Inputs::Button, "RIGHT")->IsPressed();

        if (up) {
            dzr = +1;
            flippedX = true;
            this->direction_sprite = 1;
        }
        else if (down) {
            dzr = -1;
            flippedX = false;
            this->direction_sprite = 0;
        }
        else if (left) {
            dxr = -1;
            flippedX = false;
            this->direction_sprite = 1;
        }
        else if (right) {
            dxr = +1;
            flippedX = true;
            this->direction_sprite = 0;
        }
        else {
            deltaTime = 0.0f;
            frame = 1;
        }
    }

    void CameraToLogic(int rot, int dxr, int dzr, int& dx, int& dz)
    {
        switch (rot) {
        default:
        case 0: dx =  dxr;  dz =  dzr;  break; // 0°
        case 1: dx = -dzr;  dz =  dxr;  break; // 90° CW
        case 2: dx = -dxr;  dz = -dzr;  break; // 180°
        case 3: dx =  dzr;  dz = -dxr;  break; // 270° CW
        }
    }

    // -------------------------------------------------
    // COLLISION HELPERS (en coordonnées logiques)
    // -------------------------------------------------
    bool AnySolidAtRect(int y, fixed12_32 cx, fixed12_32 cz) const
    {
        int xMin = static_cast<int>((cx - colHalfX).floor());
        int xMax = static_cast<int>((cx + colHalfX).floor());
        int zMin = static_cast<int>((cz - colHalfZ).floor());
        int zMax = static_cast<int>((cz + colHalfZ).floor());

        if (xMin < 0) xMin = 0;
        if (zMin < 0) zMin = 0;
        if (xMax >= static_cast<int>(tilemap->Width())) xMax = static_cast<int>(tilemap->Width()) - 1;
        if (zMax >= static_cast<int>(tilemap->Depth())) zMax = static_cast<int>(tilemap->Depth()) - 1;
        if (y < 0 || y >= static_cast<int>(tilemap->Height())) return false;

        for (int xi = xMin; xi <= xMax; ++xi)
            for (int zi = zMin; zi <= zMax; ++zi)
                if (TileBlocks(xi, y, zi))
                    return true;
        return false;
    }

    bool CeilingBlocked(int baseY, fixed12_32 cx, fixed12_32 cz) const
    {
        const int yStart = baseY + headClearMin;
        const int yEnd   = baseY + headClearMax;
        for (int yy = yStart; yy <= yEnd; ++yy)
            if (AnySolidAtRect(yy, cx, cz))
                return true;
        return false;
    }

    bool IsGrounded(fixed12_32 cx, fixed12_32 cz, fixed12_32 yFloat) const
    {
        const int y = static_cast<int>(yFloat.floor());
        return AnySolidAtRect(y - 1, cx, cz);
    }

    // -------------------------------------------------
    // MOUVEMENT HORIZONTAL + STEP UP
    // -------------------------------------------------
    void MoveHorizontalWithSteps(Vector3<fixed12_32>& isoPos, int dx, int dz, fixed12_32 speed)
    {
        const fixed12_32 moveX = speed * dx;
        const fixed12_32 moveZ = speed * dz;

        fixed12_32 nx = isoPos.x + moveX;
        fixed12_32 nz = isoPos.z + moveZ;

        const int yBase = static_cast<int>(isoPos.y.floor());
        const bool currentlyGrounded = IsGrounded(isoPos.x, isoPos.z, isoPos.y);

        auto canStandAt = [&](int y, fixed12_32 cx, fixed12_32 cz) -> bool {
            if (AnySolidAtRect(y, cx, cz)) return false;    // corps libre
            if (CeilingBlocked(y, cx, cz)) return false;    // tête libre
            return true;
        };

        auto canEnterFromOutside = [&](int y, fixed12_32 fromX, fixed12_32 fromZ, fixed12_32 toX, fixed12_32 toZ) -> bool {
            if (!currentlyGrounded) return true; // en l'air : ne bloque pas l'entrée
            SupportType cur = GetSupportTypeAt(y, fromX, fromZ);
            SupportType dst = GetSupportTypeAt(y, toX,   toZ);
            if (dst == SupportType::NonWalkable && (cur == SupportType::Walkable || cur == SupportType::None))
                return false;
            return true;
        };

        // 1) essai plein déplacement au même y
        if (canStandAt(yBase, nx, nz) && canEnterFromOutside(yBase, isoPos.x, isoPos.z, nx, nz)) {
            isoPos.x = nx; isoPos.z = nz;
            return;
        }

        // 2) tentative "step up" (max 1) sur le plein déplacement
        if (maxStepUp >= 1 && canStandAt(yBase + 1, nx, nz)
            && SupportsAllowStepUp(yBase + 1, nx, nz)) {
            isoPos.y += fixed12_32(1);
            isoPos.x  = nx;
            isoPos.z  = nz;
            return;
        }

        // 3) slide X seul (même y)
        bool moved = false;
        if (canStandAt(yBase, nx, isoPos.z) && canEnterFromOutside(yBase, isoPos.x, isoPos.z, nx, isoPos.z)) {
            isoPos.x = nx; moved = true;
        } else if (maxStepUp >= 1 && canStandAt(yBase + 1, nx, isoPos.z)
                   && SupportsAllowStepUp(yBase + 1, nx, isoPos.z)) {
            isoPos.y += fixed12_32(1);
            isoPos.x  = nx; moved = true;
        }

        // 4) slide Z seul (même y)
        if (canStandAt(static_cast<int>(isoPos.y.floor()), isoPos.x, nz)
            && canEnterFromOutside(static_cast<int>(isoPos.y.floor()), isoPos.x, isoPos.z, isoPos.x, nz)) {
            isoPos.z = nz; moved = true;
        } else if (maxStepUp >= 1 && canStandAt(static_cast<int>(isoPos.y.floor()) + 1, isoPos.x, nz)
                   && SupportsAllowStepUp(static_cast<int>(isoPos.y.floor()) + 1, isoPos.x, nz)) {
            isoPos.y += fixed12_32(1);
            isoPos.z  = nz; moved = true;
        }

        (void)moved;
    }

    // -------------------------------------------------
    // GRAVITÉ + FREE FALL
    // -------------------------------------------------
    void ApplyGravityAndSnap(Vector3<fixed12_32>& isoPos, fixed12_32 dt)
    {
        if (!IsGrounded(isoPos.x, isoPos.z, isoPos.y)) {
            velY -= gravity * dt;
            isoPos.y += velY * dt;

            int yBelow = static_cast<int>(isoPos.y.floor()) - 1;
            while (AnySolidAtRect(yBelow + 1, isoPos.x, isoPos.z)) {
                isoPos.y = fixed12_32(yBelow + 1);
                yBelow = static_cast<int>(isoPos.y.floor()) - 1;
            }

            if (IsGrounded(isoPos.x, isoPos.z, isoPos.y) && velY < fixed12_32(0))
                velY = fixed12_32(0);
        }
        else {
            isoPos.y = fixed12_32(static_cast<int>(isoPos.y.floor()));
            velY = fixed12_32(0);
        }

        if (isoPos.y < fixed12_32(0)) {
            isoPos.y = fixed12_32(0);
            velY = fixed12_32(0);
        }
        const int maxY = static_cast<int>(tilemap->Height()) - 1;
        if (isoPos.y > fixed12_32(maxY)) {
            isoPos.y = fixed12_32(maxY);
            velY = fixed12_32(0);
        }
    }
};
