#include <Components/Entities/Monsters/Slime.hpp>
#include <Components/Game.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

using namespace Particule::Core;
using namespace Particule::Engine;

// -------------------------
// Ctor / Dtor
// -------------------------
Slime::Slime(GameObject& gameObject, IsoEntity* isoEntity) noexcept
    : Component(gameObject), isoEntity(isoEntity) {}

Slime::~Slime() = default;

// -------------------------
// Public
// -------------------------
void Slime::SetSpriteSheet(Asset<Sprite> spriteSheet)
{
    sprite_sheet = spriteSheet;
    sprite_sheet.Load();
    Rect r = spriteSheet->GetRect();
    int H = r.h;
    int W = r.w / 6;
    sprites[0] = Sprite(sprite_sheet->GetAssetTexture(), Rect(0, 0, W, H));
    sprites[1] = Sprite(sprite_sheet->GetAssetTexture(), Rect(W, 0, W, H));
    sprites[2] = Sprite(sprite_sheet->GetAssetTexture(), Rect(2 * W, 0, W, H));
    sprites[3] = Sprite(sprite_sheet->GetAssetTexture(), Rect(W, 0, W, H));

    sprites[4] = Sprite(sprite_sheet->GetAssetTexture(), Rect(3 * W, 0, W, H));
    sprites[5] = Sprite(sprite_sheet->GetAssetTexture(), Rect(4 * W, 0, W, H));
    sprites[6] = Sprite(sprite_sheet->GetAssetTexture(), Rect(5 * W, 0, W, H));
    sprites[7] = Sprite(sprite_sheet->GetAssetTexture(), Rect(4 * W, 0, W, H));
}

void Slime::Start()
{
    tilemap = gameObject.GetScene()->FindGameObject("Map")->GetComponent<Tilemap>();
    isoEntity->SetSprite(&sprites[0], Vector2<int>(sprites[0].GetRect().w/2, 4));

    // 1) Position iso actuelle
    Vector3<fixed12_32> isoPos = isoEntity->GetIsoPosition();

    // 2) Snap propre au sol sous ses pieds (si spawn dans les airs)
    SnapToGround(isoPos);

    // 3) Enregistre la cellule "maison" et niveau de marche
    homeCell = Vector3<int>(
        static_cast<int>(isoPos.x.floor()),
        static_cast<int>(isoPos.y.floor()),
        static_cast<int>(isoPos.z.floor())
    );
    baseY = homeCell.y;

    // 4) Place l'entité
    isoEntity->SetIsoPosition(isoPos);

    // 5) Choisit un premier objectif dans le carré 3x3 autour du home (incluant la cellule centrale)
    PickNewTarget();
}

void Slime::Update()
{
    if (Game::instance->IsPaused() || Game::instance->IsEditing())
        return;
    Vector3<fixed12_32> temp = (Game::instance->player->isoEntity->GetIsoPosition() - isoEntity->GetIsoPosition());
    fixed12_32 distance = fixed12_32::sqrt(temp.x * temp.x + temp.y * temp.y + temp.z * temp.z);
    if (distance < fixed12_32(0.75))
        SceneManager::sceneManager->ChangeScene("GameOver");

    // --- Temps / anim ---
    fixed12_32 dt = fixed12_32(static_cast<int>(App::instance->time.DeltaTime())) / 1000000;

    int frame = std::abs(static_cast<int>(deltaTime / fixed12_32(0.1f)) % 4);
    deltaTime += dt;

    // Position courante
    Vector3<fixed12_32> isoPos = isoEntity->GetIsoPosition();

    // --- Détection du support (si le bloc sous les pieds disparaît, on tombe)
    {
        const int cx = static_cast<int>(isoPos.x.floor());
        const int cz = static_cast<int>(isoPos.z.floor());
        const int cy = static_cast<int>(isoPos.y.floor());
        if (!isFalling && !HasSupportAt(cx, cy, cz)) {
            isFalling = true;
            velY = fixed12_32(0);
        }
    }

    // --- Phase de chute : pas de mouvement horizontal, uniquement gravité
    if (isFalling)
    {
        velY -= gravity * dt;      // accélère vers le bas
        isoPos.y += velY * dt;     // avance verticalement

        if (isoPos.y < fixed12_32(0)) {
            TakeDamage();
            return;
        }

        // --- Collision chute sur bloc non Walkable -> TakeDamage
        {
            const int fx = static_cast<int>(isoPos.x.floor());
            const int fz = static_cast<int>(isoPos.z.floor());
            const int fy = static_cast<int>(isoPos.y.floor());

            // Si on "entre" dans un bloc non-crossable & non-walkable au niveau des pieds
            int feetId = TileAt(fx, fy, fz);
            if (feetId != 0) {
                auto feetCfg = tilemap->GetTileConfig(feetId);
                if (feetCfg && !feetCfg->IsCrossable() && !feetCfg->IsWalkable()) {
                    TakeDamage();
                    return;
                }
            }

            // Si on "atterrit" sur un support non-walkable (solide mais non marchable)
            int supId = (fy - 1 >= 0) ? TileAt(fx, fy - 1, fz) : 0;
            if (supId != 0) {
                auto supCfg = tilemap->GetTileConfig(supId);
                if (supCfg && !supCfg->IsCrossable() && !supCfg->IsWalkable()) {
                    TakeDamage();
                    return;
                }
            }
        }


        // Vérifie si on a (re)trouvé un support sous les pieds
        const int cx = static_cast<int>(isoPos.x.floor());
        const int cz = static_cast<int>(isoPos.z.floor());
        int cy = static_cast<int>(isoPos.y.floor());

        if (HasSupportAt(cx, cy, cz)) {
            // Snap propre au niveau de marche
            isoPos.y = fixed12_32(cy);
            baseY    = cy;
            homeCell = Vector3<int>(cx, cy, cz);

            isoEntity->SetIsoPosition(isoPos);
            velY = fixed12_32(0);
            isFalling = false;

            // Reset de la destination depuis la position d'atterrissage
            SmallPause();
            PickNewTarget();

            // (pas de check dégâts en phase chute)
            ApplyVisuals(frame);
            return; // Fin d'Update : pas de déplacement horizontal cette frame
        }

        // Pas encore au sol : applique la position verticale et affiche
        isoEntity->SetIsoPosition(isoPos);
        // (pas de check dégâts en phase chute)
        ApplyVisuals(frame);
        return; // On ne traite pas le mouvement horizontal en chute
    }

    // --- Mouvement naturel : courtes pauses entre 2 objectifs ---
    if (pauseTimer > fixed12_32(0)) {
        pauseTimer -= dt;
        frame = 1; // anim "idle"

        // Vérif dégâts sous les pieds pendant la pause
        {
            const int cx = static_cast<int>(isoPos.x.floor());
            const int cz = static_cast<int>(isoPos.z.floor());
            const int supportId = TileAt(cx, baseY-1, cz);
            if (supportId != 0) {
                auto cfg = tilemap->GetTileConfig(supportId);
                if (cfg && !cfg->IsCrossable() && cfg->CausesDamage()) {
                    TakeDamage();
                }
            }
        }

        ApplyVisuals(frame);
        return;
    }

    // Assure qu'on reste bien au niveau baseY (le Slime ne saute pas et ne tombe pas hors phase chute)
    isoPos.y = fixed12_32(baseY);

    // Si pas d’objectif valide, en choisir un
    if (!hasTarget || !IsCellWithinHomeRadius(TargetCell(), 1)) {
        PickNewTarget();

        // Vérif dégâts même si on vient de changer de cible
        const int cx = static_cast<int>(isoPos.x.floor());
        const int cz = static_cast<int>(isoPos.z.floor());
        const int supportId = TileAt(cx, baseY-1, cz);
        if (supportId != 0) {
            auto cfg = tilemap->GetTileConfig(supportId);
            if (cfg && !cfg->IsCrossable() && cfg->CausesDamage()) {
                TakeDamage();
            }
        }
    }

    // Si on a atteint l’objectif (distance faible), petite pause puis nouvel objectif
    Vector3<fixed12_32> toTarget = targetIsoPos - isoPos;
    fixed12_32 dist2 = toTarget.x * toTarget.x + toTarget.z * toTarget.z;
    if (dist2 <= arriveEps * arriveEps) {
        SmallPause();
        PickNewTarget();

        // Vérif dégâts quand on s'arrête sur une case
        {
            const int cx = static_cast<int>(isoPos.x.floor());
            const int cz = static_cast<int>(isoPos.z.floor());
            const int supportId = TileAt(cx, baseY-1, cz);
            if (supportId != 0) {
                auto cfg = tilemap->GetTileConfig(supportId);
                if (cfg && !cfg->IsCrossable() && cfg->CausesDamage()) {
                    TakeDamage();
                }
            }
        }

        frame = 1; // idle pendant la frame du switch
        ApplyVisuals(frame);
        return;
    }

    // Direction de déplacement (normalisée approximativement en tuile/s)
    fixed12_32 len = fixed12_32(SqrtApprox(static_cast<float>(dist2)));
    Vector3<fixed12_32> dir{
        (len > fixed12_32(0)) ? (toTarget.x / len) : fixed12_32(0),
        fixed12_32(0),
        (len > fixed12_32(0)) ? (toTarget.z / len) : fixed12_32(0)
    };

    // Vitesse
    Vector3<fixed12_32> step = dir * (moveSpeed * dt);

    // Avant de bouger, vérifie qu'on ne va pas traverser un bloc devant (y ou y+1),
    // et qu'il y a bien du sol sous la case d'arrivée (pas dans le vide).
    Vector3<fixed12_32> next = isoPos;
    next.x += step.x;
    next.z += step.z;

    // Clamp pour rester dans le carré de rayon 1 autour du home (Chebyshev)
    ClampToHome(next);

    // Si le pas est trop petit (proche), on force directement sur la cellule cible pour éviter les micro-balayages
    if ((next - isoPos).x * (next - isoPos).x + (next - isoPos).z * (next - isoPos).z < fixed12_32(0.0001f))
        next = targetIsoPos;

    // Validation collision “simple point” (tuile-centre) + règles demandées
    Vector3<int> nextCell = Vector3<int>(
        static_cast<int>(next.x.floor()),
        baseY,
        static_cast<int>(next.z.floor())
    );

    // Anti-corner cutting : un mouvement diagonal doit avoir un accès orthogonal
    int curX = static_cast<int>(isoPos.x.floor());
    int curZ = static_cast<int>(isoPos.z.floor());
    bool allowMove = CanEnterCell(nextCell.x, nextCell.z);
    if (allowMove && nextCell.x != curX && nextCell.z != curZ) {
        // au moins l’un des deux pas orthogonaux doit être valide
        bool sideAccess =
            CanEnterCell(nextCell.x, curZ) ||
            CanEnterCell(curX,       nextCell.z);
        allowMove = sideAccess;
    }

    if (allowMove) {
        // Déplacement accepté
        ApplyFacingFromDirection(targetIsoPos - isoPos);

        isoPos.x = next.x;
        isoPos.z = next.z;
        isoEntity->SetIsoPosition(isoPos);
    } else {
        // Bloqué : nouvelle cible
        SmallPause();
        PickNewTarget();
    }

    // Vérif dégâts sous les pieds (frame de mouvement normale)
    {
        const int cx = static_cast<int>(isoPos.x.floor());
        const int cz = static_cast<int>(isoPos.z.floor());
        const int supportId = TileAt(cx, baseY-1, cz);
        if (supportId != 0) {
            auto cfg = tilemap->GetTileConfig(supportId);
            if (cfg && !cfg->IsCrossable() && cfg->CausesDamage()) {
                TakeDamage();
            }
        }
    }

    // Animation
    currentSpriteIndex = frame + (this->direction_sprite * 4);
    isoEntity->SetSprite(&sprites[currentSpriteIndex], Vector2<int>(sprites[currentSpriteIndex].GetRect().w/2, 4));
    isoEntity->SetFlipX(flippedX);
}

// -------------------------
// Helpers (private)
// -------------------------

float Slime::SqrtApprox(float v) {
    return v <= 0.f ? 0.f : std::sqrt(v);
}

bool Slime::InBounds(int x, int y, int z) const {
    return x >= 0 && z >= 0 &&
           x < static_cast<int>(tilemap->Width()) &&
           z < static_cast<int>(tilemap->Depth()) &&
           y >= 0 && y < static_cast<int>(tilemap->Height());
}

int Slime::TileAt(int x, int y, int z) const {
    if (!InBounds(x,y,z)) return 0;
    return tilemap->GetTile(x,y,z);
}

// Support : il faut un bloc sous les pieds (y-1), et la case des pieds (y) vide (crossable)
// + le support doit être Walkable (sinon on ne peut pas s’y tenir/entrer)
bool Slime::HasSupportAt(int x, int y, int z) const {
    if (!InBounds(x, y-1, z)) return false;

    // Pieds occupés par un bloc non-crossable ?
    {
        const int feet = TileAt(x, y, z);
        if (feet != 0) {
            auto cfg = tilemap->GetTileConfig(feet);
            if (cfg && !cfg->IsCrossable()) return false; // crossable = vide
        }
    }

    // Support : doit exister, être non-crossable et Walkable
    const int sup = TileAt(x, y-1, z);
    if (sup == 0) return false;
    auto scfg = tilemap->GetTileConfig(sup);
    if (!scfg) return false;
    if (scfg->IsCrossable()) return false;  // pas un vrai support
    if (!scfg->IsWalkable()) return false;  // on ne "tient" pas dessus
    return true;
}

// Interdit si "bloc devant au même y" OU "bloc devant à y+1" (non-crossable seulement)
// + interdit les pas sans support Walkable
bool Slime::CanEnterCell(int tx, int tz) const {
    // Rester sur le palier baseY
    if (!InBounds(tx, baseY, tz)) return false;

    // Bloc au même y ? (non crossable seulement)
    {
        const int id = TileAt(tx, baseY, tz);
        if (id != 0) {
            auto cfg = tilemap->GetTileConfig(id);
            if (cfg && !cfg->IsCrossable()) return false; // crossable = vide
        }
    }

    // Bloc un cran au-dessus (y+1) ? (non crossable seulement)
    if (InBounds(tx, baseY+1, tz)) {
        const int idUp = TileAt(tx, baseY+1, tz);
        if (idUp != 0) {
            auto cfgUp = tilemap->GetTileConfig(idUp);
            if (cfgUp && !cfgUp->IsCrossable()) return false; // crossable = vide
        }
    }

    // Sol sous les pieds (baseY-1) : doit être un support Walkable
    if (!HasSupportAt(tx, baseY, tz)) return false;

    return true;
}

// Limite le point "p" pour qu’il reste dans le carré 3×3 centré sur home (rayon Chebyshev = 1)
void Slime::ClampToHome(Vector3<fixed12_32>& p) const {
    fixed12_32 minX = fixed12_32(homeCell.x - 1);
    fixed12_32 maxX = fixed12_32(homeCell.x + 1 + fixed12_32(0.999f)); // tolérance
    fixed12_32 minZ = fixed12_32(homeCell.z - 1);
    fixed12_32 maxZ = fixed12_32(homeCell.z + 1 + fixed12_32(0.999f));
    if (p.x < minX) p.x = minX;
    if (p.x > maxX) p.x = maxX;
    if (p.z < minZ) p.z = minZ;
    if (p.z > maxZ) p.z = maxZ;
    p.y = fixed12_32(baseY);
}

// Cellule cible courante
Vector3<int> Slime::TargetCell() const {
    return Vector3<int>(
        static_cast<int>(targetIsoPos.x.floor()),
        baseY,
        static_cast<int>(targetIsoPos.z.floor())
    );
}

bool Slime::IsCellWithinHomeRadius(const Vector3<int>& cell, int radius) const {
    const int dx = std::abs(cell.x - homeCell.x);
    const int dz = std::abs(cell.z - homeCell.z);
    return std::max(dx, dz) <= radius;
}

// Choisit une nouvelle cellule dans le carré 3x3 (incluant rester sur place),
// en filtrant celles accessibles par nos règles.
void Slime::PickNewTarget()
{
    struct C { int dx, dz; };
    static const C choices[9] = {
        {-1,-1},{0,-1},{1,-1},
        {-1, 0},{0, 0},{1, 0},
        {-1, 1},{0, 1},{1, 1}
    };

    C bag[9];
    std::copy(std::begin(choices), std::end(choices), bag);

    // Fisher–Yates avec std::rand() + rejection sampling
    for (int i = 8; i > 0; --i) {
        const int range = i + 1;
        const int limit = RAND_MAX - (RAND_MAX % range);
        int r;
        do { r = std::rand(); } while (r > limit);
        const int j = r % range;
        std::swap(bag[i], bag[j]);
    }

    for (const auto& c : bag) {
        const int tx = homeCell.x + c.dx;
        const int tz = homeCell.z + c.dz;
        if (!IsCellWithinHomeRadius(Vector3<int>(tx, baseY, tz), 1)) continue;

        // Anti-corner cutting aussi à la sélection : si diagonal, exiger un accès orthogonal depuis homeCell
        bool diagOk = true;
        if (tx != homeCell.x && tz != homeCell.z) {
            diagOk = (CanEnterCell(tx, homeCell.z) || CanEnterCell(homeCell.x, tz));
        }

        if (diagOk && CanEnterCell(tx, tz)) {
            targetIsoPos = Vector3<fixed12_32>(fixed12_32(tx) + fixed12_32(0.5f),
                                               fixed12_32(baseY),
                                               fixed12_32(tz) + fixed12_32(0.5f));
            hasTarget = true;

            // Met à jour la direction visuelle d’un coup (évite de “trembler”)
            Vector3<fixed12_32> cur = isoEntity->GetIsoPosition();
            ApplyFacingFromDirection(targetIsoPos - cur);
            return;
        }
    }

    // Aucune case valide? Reste sur place (centre home) si possible, sinon pas de cible.
    if (CanEnterCell(homeCell.x, homeCell.z)) {
        targetIsoPos = Vector3<fixed12_32>(fixed12_32(homeCell.x) + fixed12_32(0.5f),
                                           fixed12_32(baseY),
                                           fixed12_32(homeCell.z) + fixed12_32(0.5f));
        hasTarget = true;
    } else {
        hasTarget = false;
    }
}

void Slime::SmallPause()
{
    std::uniform_real_distribution<float> dist(static_cast<float>(minPause),
                                               static_cast<float>(maxPause));
    pauseTimer = fixed12_32(dist(rng));
}

// Choisit direction_sprite + flipX en fonction du vecteur de déplacement voulu
void Slime::ApplyFacingFromDirection(const Vector3<fixed12_32>& d)
{
    int dx = 0, dz = 0;
    if (d.x >  fixed12_32(0.01f)) dx = +1;
    if (d.x < -fixed12_32(0.01f)) dx = -1;
    if (d.z >  fixed12_32(0.01f)) dz = +1;
    if (d.z < -fixed12_32(0.01f)) dz = -1;

    if (dz > 0) {                 // "monte" (Z+)
        direction_sprite = 1;
        flippedX = true;
    } else if (dz < 0) {          // "descend" (Z-)
        direction_sprite = 0;
        flippedX = false;
    } else if (dx < 0) {          // va à gauche
        direction_sprite = 1;
        flippedX = false;
    } else if (dx > 0) {          // va à droite
        direction_sprite = 0;
        flippedX = true;
    }
}

void Slime::ApplyVisuals(int frame)
{
    currentSpriteIndex = frame + (this->direction_sprite * 4);
    isoEntity->SetSprite(&sprites[currentSpriteIndex], Vector2<int>(sprites[currentSpriteIndex].GetRect().w/2, 4));
    isoEntity->SetFlipX(flippedX);
}

// Descend jusqu’au premier y entier tel que (y vide ET y-1 solide Walkable).
// Si le Slime a spawn encastré, on remonte jusqu’au premier y vide (crossable) avec support Walkable sous les pieds.
void Slime::SnapToGround(Vector3<fixed12_32>& isoPos)
{
    int x = static_cast<int>(isoPos.x.floor());
    int z = static_cast<int>(isoPos.z.floor());
    int y = std::clamp(static_cast<int>(isoPos.y.floor()), 0, static_cast<int>(tilemap->Height()) - 1);

    auto feetIsBlocking = [&](int yy)->bool {
        const int id = TileAt(x, yy, z);
        if (id == 0) return false;
        auto cfg = tilemap->GetTileConfig(id);
        return (cfg && !cfg->IsCrossable()); // crossable = vide
    };
    auto hasWalkableSupportAtY = [&](int yy)->bool {
        if (!InBounds(x, yy-1, z)) return false;
        const int sup = TileAt(x, yy-1, z);
        if (sup == 0) return false;
        auto scfg = tilemap->GetTileConfig(sup);
        return (scfg && !scfg->IsCrossable() && scfg->IsWalkable());
    };

    // Si on est dans un bloc non-crossable, on remonte jusqu'à sortir
    while (InBounds(x, y, z) && feetIsBlocking(y)) {
        y += 1;
        if (y >= static_cast<int>(tilemap->Height())) break;
    }

    // Ensuite on descend jusqu’à trouver un support Walkable sous les pieds avec pieds vides/crossable
    while (y > 0 && (!hasWalkableSupportAtY(y) || feetIsBlocking(y))) {
        y -= 1;
    }

    // Si on est allé trop bas (pas de support trouvé), tente une petite remontée
    if (!hasWalkableSupportAtY(y)) {
        int yUp = y;
        while (yUp+1 < static_cast<int>(tilemap->Height()) && !hasWalkableSupportAtY(yUp)) {
            yUp++;
        }
        y = yUp;
    }

    isoPos.x = fixed12_32(x) + fixed12_32(0.5f);
    isoPos.z = fixed12_32(z) + fixed12_32(0.5f);
    isoPos.y = fixed12_32(std::clamp(y, 0, static_cast<int>(tilemap->Height()) - 1));
}


void Slime::TakeDamage()
{
    Component::Destroy(&gameObject);
}
