#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <random>

#include "../../IsoEntity.hpp"
#include "../../Tilemap.hpp"

using namespace Particule::Core;
using namespace Particule::Engine;

class Slime : public Component
{
private:
    Tilemap*   tilemap   = nullptr;
    IsoEntity* isoEntity = nullptr;

    Asset<Sprite> sprite_sheet;
    Sprite sprites[8];

    // --- Animation / visuel ---
    int  direction_sprite = 0;   // 0 = "bas/droite" ; 1 = "haut/gauche"
    bool flippedX         = false;
    fixed12_32 deltaTime  = 0.0f;
    int currentSpriteIndex = 0;

    // --- Errance bornée ---
    Vector3<int>  homeCell{0,0,0};   // cellule de spawn (entiers)
    int           baseY = 0;         // niveau de marche (sol = baseY-1)
    Vector3<fixed12_32> targetIsoPos{0,0,0}; // Objectif courant (centre de cellule)
    bool         hasTarget = false;

    // Vitesses / tempos
    fixed12_32 moveSpeed = fixed12_32(0.5f);  // tuiles/s
    fixed12_32 arriveEps = fixed12_32(0.02f); // seuil d'arrivée
    fixed12_32 pauseTimer = fixed12_32(0.0f); // petites pauses pour paraître "naturel"
    fixed12_32 minPause   = fixed12_32(0.2f);
    fixed12_32 maxPause   = fixed12_32(0.7f);

    // --- Chute / gravité ---
    bool        isFalling = false;
    fixed12_32  velY      = fixed12_32(0.0f);
    fixed12_32  gravity   = fixed12_32(35.0f); // tuiles / s^2

    // RNG
    std::mt19937 rng{ std::random_device{}() };

public:
    Slime(GameObject& gameObject, IsoEntity* isoEntity) noexcept;
    virtual ~Slime();

    void SetSpriteSheet(Asset<Sprite> spriteSheet);

    void Start() override;
    void Update() override;

private:
    static float SqrtApprox(float v);

    bool InBounds(int x, int y, int z) const;
    int  TileAt(int x, int y, int z) const;
    bool HasSupportAt(int x, int y, int z) const;
    bool CanEnterCell(int tx, int tz) const;

    void ClampToHome(Vector3<fixed12_32>& p) const;
    Vector3<int> TargetCell() const;
    bool IsCellWithinHomeRadius(const Vector3<int>& cell, int radius) const;

    void PickNewTarget();
    void SmallPause();
    void ApplyFacingFromDirection(const Vector3<fixed12_32>& d);
    void ApplyVisuals(int frame);
    void SnapToGround(Vector3<fixed12_32>& isoPos);
    void TakeDamage();
};
