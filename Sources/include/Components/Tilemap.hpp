#pragma once
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <vector>
#include <cstdint>
#include <algorithm>

#include "IsoEntity.hpp"

using namespace Particule::Core;
using namespace Particule::Engine;

// ------------------------------------------------------------
// Données de type de tuile (communes à tous les emplacements)
// ------------------------------------------------------------
struct TileTypeConf
{
    uint16_t srcX;        // tileX * tileW (pré-calculé)
    uint16_t srcYStart;   // tileY * tileH + startTop (pré-calculé)
    uint8_t  length;      // hauteur rendue quand PARTIAL = true
    uint8_t  full;        // hauteur rendue quand PARTIAL = false (tileH - startTop)
    uint8_t  flags;

    static constexpr uint8_t FLAG_ALPHA_COLOR  = 1 << 0;
    static constexpr uint8_t FLAG_WALKABLE     = 1 << 1;
    static constexpr uint8_t FLAG_STEP_STAIR   = 1 << 2;
    static constexpr uint8_t FLAG_DAMAGE       = 1 << 3;
    static constexpr uint8_t FLAG_INTERACTIVE  = 1 << 4;
    static constexpr uint8_t FLAG_CROSSABLE    = 1 << 5;

    // --- Getters ---
    inline bool HasAlphaColor() const noexcept { return flags & FLAG_ALPHA_COLOR; }
    inline bool IsWalkable()   const noexcept { return flags & FLAG_WALKABLE; }
    inline bool IsStepStair()  const noexcept { return flags & FLAG_STEP_STAIR; }
    inline bool CausesDamage() const noexcept { return flags & FLAG_DAMAGE; }
    inline bool IsInteractive()const noexcept { return flags & FLAG_INTERACTIVE; }
    inline bool IsCrossable()  const noexcept { return flags & FLAG_CROSSABLE; }

    // --- Setters ---
    inline void SetAlphaColor(bool v)  noexcept { v ? flags |= FLAG_ALPHA_COLOR  : flags &= ~FLAG_ALPHA_COLOR; }
    inline void SetWalkable(bool v)    noexcept { v ? flags |= FLAG_WALKABLE     : flags &= ~FLAG_WALKABLE; }
    inline void SetStepStair(bool v)   noexcept { v ? flags |= FLAG_STEP_STAIR   : flags &= ~FLAG_STEP_STAIR; }
    inline void SetDamage(bool v)      noexcept { v ? flags |= FLAG_DAMAGE       : flags &= ~FLAG_DAMAGE; }
    inline void SetInteractive(bool v) noexcept { v ? flags |= FLAG_INTERACTIVE  : flags &= ~FLAG_INTERACTIVE; }
    inline void SetCrossable(bool v)   noexcept { v ? flags |= FLAG_CROSSABLE    : flags &= ~FLAG_CROSSABLE; }

    inline void SetFlags(bool alpha, bool walkable, bool stepStair, bool damage, bool interactive, bool crossable) noexcept
    {
        SetAlphaColor(alpha);
        SetWalkable(walkable);
        SetStepStair(stepStair);
        SetDamage(damage);
        SetInteractive(interactive);
        SetCrossable(crossable);
    }
};

// ------------------------------------------------------------
// Données par case (mémoire minimale)
// ------------------------------------------------------------
struct TileInfo
{
    uint8_t id;    // 0 = vide, sinon 1..N (index tuile + 1)
    uint8_t flags; // bit0: PARTIAL, bit1: HIDDEN
};

class Tilemap : public Component
{
    enum : uint8_t { TI_PARTIAL = 1 << 0, TI_HIDDEN  = 1 << 1, TI_MARKED  = 1 << 2 };

private:
    static inline int rotate = 0; // 0 = 0°, 1 = 90°, 2 = 180°, 3 = 270°
    Asset<Texture> tileset;
    Vector2<int>   tilesize{};  // (tileW, tileH)
    Vector2<int>   steps{};     // (stepX, stepY)

    uint32_t W = 0, D = 0, H = 0; // x, z, y dims
    std::vector<TileInfo> grid;

    std::vector<TileTypeConf> typeCfg;

    int nb_col = 0, nb_row = 0, tileW = 0, tileH = 0;

    inline size_t Index(uint32_t x, uint32_t y, uint32_t z) const noexcept
    { return (static_cast<size_t>(z) * H + y) * W + x; }

    inline TileInfo& At(uint32_t x, uint32_t y, uint32_t z) noexcept
    { return grid[Index(x, y, z)]; }
    inline const TileInfo& At(uint32_t x, uint32_t y, uint32_t z) const noexcept
    { return grid[Index(x, y, z)]; }

    static inline int ceil_div(int n, int d) noexcept
    { return (n >= 0) ? ((n + d - 1) / d) : (n / d); }
    static inline int floor_div(int n, int d) noexcept
    { return (n >= 0) ? (n / d) : ((n - d + 1) / d); }

    void BuildTypeConfigOne(int id)
    {
        if (id == 0) return;
        id -= 1; // index interne
        const int tX = id % nb_col, tY = id / nb_col;
        const int baseX = tX * tileW, baseY = tY * tileH;

        uint8_t startTop = 0;
        {
            bool found = false;
            for (int y = 0; y < tileH && !found; ++y)
                for (int x = 0; x < tileW; ++x)
                    if (tileset->ReadPixel(baseX + x, baseY + y).A() > 128)
                    { startTop = static_cast<uint8_t>(y); found = true; break; }
        }

        bool is_alpha_block = true;
        for (int y = 0; y < tileH; ++y)
        {
            if (tileset->ReadPixel(baseX,              baseY + y).A() > 128 ||
                tileset->ReadPixel(baseX + tileW - 1,  baseY + y).A() > 128)
            { is_alpha_block = false; break; }
        }

        int len = std::max(std::max(((tileH * 3) / 4) - (int)startTop, tileH / 2), 0);
        len = std::min(len, tileH - (int)startTop);

        TileTypeConf c;
        c.srcX       = static_cast<uint16_t>(baseX);
        c.srcYStart  = static_cast<uint16_t>(baseY + startTop);
        c.length     = static_cast<uint8_t>(len);
        c.full       = static_cast<uint8_t>(tileH - startTop);
        c.flags      = 0;
        c.SetAlphaColor(is_alpha_block);
        typeCfg[id]  = c;
    }

    void BuildAllTypeConfigs()
    {
        tileW  = tilesize.x;
        tileH  = tilesize.y;
        nb_col = tileset->Width()  / tileW;
        nb_row = tileset->Height() / tileH;

        const int total = nb_col * nb_row;
        typeCfg.resize(total);
        for (int i = 1; i <= total; ++i) BuildTypeConfigOne(i);
    }

    inline void RecomputeTile(uint32_t x, uint32_t y, uint32_t z) noexcept
    {
        TileInfo &t = At(x, y, z);
        uint8_t flags = 0;
        const uint8_t id = t.id;
        if (id == 0) { t.flags = 0; return; }

        const bool thisAlphaTile = typeCfg[id - 1].HasAlphaColor();

        // --- Rotation-aware remap for neighbors that use +/- on x or z ---
        const int rot = (Tilemap::rotate & 3);

        auto cam2logic = [&](int dxr, int dzr, int& dx, int& dz) {
            switch (rot) {
            default:
            case 0: dx =  dxr;  dz =  dzr;  break; // 0°
            case 1: dx = -dzr;  dz =  dxr;  break; // 90° CW
            case 2: dx = -dxr;  dz = -dzr;  break; // 180°
            case 3: dx =  dzr;  dz = -dxr;  break; // 270° CW
            }
        };

        // "north" = caméra vers le haut (dxr=0, dzr=-1)
        int dxN, dzN; cam2logic(0, -1, dxN, dzN);
        // "east"  = caméra vers la droite (dxr=+1, dzr=0)
        int dxE, dzE; cam2logic(+1, 0, dxE, dzE);

        const int xi = static_cast<int>(x);
        //const int yi = static_cast<int>(y);
        const int zi = static_cast<int>(z);

        bool northOk = false, eastOk = false;

        // Neighbor in "north" (camera) direction
        const int xn = xi + dxN, zn = zi + dzN;
        if (xn >= 0 && xn < static_cast<int>(W) && zn >= 0 && zn < static_cast<int>(D)) {
            const uint8_t north = At(static_cast<uint32_t>(xn), y, static_cast<uint32_t>(zn)).id;
            if (north != 0) northOk = !typeCfg[north - 1].HasAlphaColor();
        }

        // Neighbor in "east" (camera-right) direction
        const int xe = xi + dxE, ze = zi + dzE;
        if (xe >= 0 && xe < static_cast<int>(W) && ze >= 0 && ze < static_cast<int>(D)) {
            const uint8_t east = At(static_cast<uint32_t>(xe), y, static_cast<uint32_t>(ze)).id;
            if (east != 0) eastOk = !typeCfg[east - 1].HasAlphaColor();
        }

        // Same logic as before for partial/hidden
        if (!thisAlphaTile && northOk && eastOk) {
            flags |= TI_PARTIAL;
            if (y + 1 < H) {
                const uint8_t above = At(x, y + 1, z).id;
                if (above != 0 && !typeCfg[above - 1].HasAlphaColor())
                    flags |= TI_HIDDEN;
            }
        }
        t.flags = flags;
    }


    inline void RecomputeNeighborhood(uint32_t x, uint32_t y, uint32_t z) noexcept
    {
        RecomputeTile(x, y, z);
        for (int dz = -1; dz <= 1; ++dz)
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                    if (dx == 0 || dy == 0 || dz == 0) // 6-connexité
                    {
                        const int nx = static_cast<int>(x) + dx;
                        const int ny = static_cast<int>(y) + dy;
                        const int nz = static_cast<int>(z) + dz;
                        if (nx >= 0 && nx < static_cast<int>(W)
                            && ny >= 0 && ny < static_cast<int>(H)
                            && nz >= 0 && nz < static_cast<int>(D))
                        {
                            RecomputeTile(static_cast<uint32_t>(nx), static_cast<uint32_t>(ny), static_cast<uint32_t>(nz));
                        }
                    }
    }

    inline int ToIndex(const Vector3<int>& v)
    {
        const int rot = (Tilemap::rotate & 3);
        const int maxX = static_cast<int>(W) - 1;
        const int maxZ = static_cast<int>(D) - 1;

        // Dimensions dans le repère pivoté (Xr, Zr)
        const int widthR = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);

        // Rotation logique -> pivotée (entiers)
        int xr, zr;
        switch (rot)
        {
        default:
        case 0: xr = v.x;          zr = v.z;          break; // 0°
        case 1: xr = v.z;          zr = maxX - v.x;   break; // 90° CW
        case 2: xr = maxX - v.x;   zr = maxZ - v.z;   break; // 180°
        case 3: xr = maxZ - v.z;   zr = v.x;          break; // 270° CW
        }

        // IMPORTANT : pas d’inversion de Zr ici, pour matcher le tri utilisé par le rendu pivoté.
        // Ordre = Zr major, puis Y, puis Xr  ->  index = zr * (H * widthR) + y * widthR + xr
        return zr * (static_cast<int>(H) * widthR)
            + v.y * widthR
            + xr;
    }

    inline fixed12_32 ToFixedIndex(const Vector3<fixed12_32>& v)
    {
        const int rot = (Tilemap::rotate & 3);
        const int maxX = static_cast<int>(W) - 1;
        const int maxZ = static_cast<int>(D) - 1;

        // Dimensions dans le repère pivoté (Xr, Zr)
        const int widthR = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);

        // Rotation logique -> pivotée (entiers)
        fixed12_32 xr, zr;
        switch (rot)
        {
        default:
        case 0: xr = v.x;          zr = v.z;          break; // 0°
        case 1: xr = v.z;          zr = maxX - v.x;   break; // 90° CW
        case 2: xr = maxX - v.x;   zr = maxZ - v.z;   break; // 180°
        case 3: xr = maxZ - v.z;   zr = v.x;          break; // 270° CW
        }

        // IMPORTANT : pas d’inversion de Zr ici, pour matcher le tri utilisé par le rendu pivoté.
        // Ordre = Zr major, puis Y, puis Xr  ->  index = zr * (H * widthR) + y * widthR + xr
        return zr * (static_cast<int>(H) * widthR)
            + v.y * widthR
            + xr;
    }

    inline Vector3<int> ToCoord(int id)
    {
        const int rot = (Tilemap::rotate & 3);
        const int maxX = static_cast<int>(W) - 1;
        const int maxZ = static_cast<int>(D) - 1;

        const int widthR = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);
        const int slice  = static_cast<int>(H) * widthR;

        // Décode (Zr, Y, Xr) dans le repère pivoté
        const int zr = id / slice;
        const int rest = id % slice;
        const int y  = rest / widthR;
        const int xr = rest % widthR;

        // Inverse la rotation : (Xr, Zr) -> (x, z) LOGIQUES
        int x, z;
        switch (rot)
        {
        default:
        case 0: x = xr;             z = zr;             break; // 0°
        case 1: x = maxX - zr;      z = xr;             break; // 90° CW
        case 2: x = maxX - xr;      z = maxZ - zr;      break; // 180°
        case 3: x = zr;             z = maxZ - xr;      break; // 270° CW
        }

        return { x, y, z };
    }



    static Tilemap* tilemap; // pointeur vers la tilemap courante (pour IsoEntity)
public:
    struct RaycastHit
    {
        enum class Side { Top, Right, Left, InFront, Behind };
        friend std::ostream& operator<<(std::ostream& os, Side side)
        {
            switch (side)
            {
                case Side::Top:   return os << "Top";
                case Side::InFront:  return os << "InFront";
                case Side::Right: return os << "Right";
                case Side::Left: return os << "Left";
                case Side::Behind: return os << "Behind";
            }
            return os << "Unknown"; // au cas où
        }
        bool hit;
        Vector3<int> position;
        uint8_t tileId;
        Side side;

        RaycastHit() : hit(false), position(0, 0, 0), tileId(0), side(Side::Top) {}
    };

    struct RaycastEntityHit {
        bool hit;
        IsoEntity* e;
        uint32_t index; // même calcul que ToIndexRot(...)
        RaycastEntityHit() : hit(false), e(nullptr), index(0) {}
    };

    RaycastEntityHit RaycastEntity(Vector2<int> position);

    static Tilemap* GetCurrent() noexcept { return tilemap; }

    Tilemap(GameObject& go, uint32_t width, uint32_t depth, uint32_t height);

    virtual ~Tilemap();

    void Resize(uint32_t width, uint32_t height, uint32_t depth);

    TileTypeConf* GetTileConfig(uint8_t id) noexcept
    {
        if (id == 0 || typeCfg.empty()) return nullptr;
        return &typeCfg[id - 1];
    }

    static inline int GetRotation() noexcept { return rotate; }

    static inline void SetRotation(int rot) noexcept {
        rotate = rot & 3;
        tilemap->RecomputeAll();
    }

    inline size_t AvailableBlockCount() noexcept {
        return typeCfg.size();
    }

    void SetTilesheet(Asset<Texture> tilesheet, Vector2<int> tileSize, Vector2<int> isoSteps) noexcept
    {
        this->tileset  = tilesheet;
        this->tilesize = tileSize;
        this->steps    = isoSteps;
    }

    void Awake() override
    {
        if (!tileset.IsValid()) return;
        BuildAllTypeConfigs();
        RecomputeAll();
    }

    inline void SetTile(uint8_t id, uint32_t x, uint32_t y, uint32_t z, bool update = true) noexcept
    {
        if (x >= W || y >= H || z >= D) return;
        TileInfo &t = At(x, y, z);
        t.id = id; t.flags = 0;
        if (update) RecomputeNeighborhood(x, y, z);
    }

    void RecomputeAll() noexcept
    {
        for (uint32_t z = 0; z < D; ++z)
            for (uint32_t y = 0; y < H; ++y)
                for (uint32_t x = 0; x < W; ++x)
                    RecomputeTile(x, y, z);
    }

    
    RaycastHit Raycast(Vector2<int> position);
    void OnRenderObject(Camera* camera) override;


    // Helpers
    inline uint32_t Width()  const noexcept { return W; }
    inline uint32_t Depth()  const noexcept { return D; }
    inline uint32_t Height() const noexcept { return H; }

    inline uint8_t  GetTile(uint32_t x, uint32_t y, uint32_t z) const noexcept
    { if (x >= W || y >= H || z >= D) return 0; return At(x, y, z).id; }

    inline Sprite GetTileSprite(uint8_t id) const noexcept
    {
        if (id == 0 || typeCfg.empty()) return Sprite();
        const TileTypeConf& c = typeCfg[id - 1];
        return Sprite(tileset, Rect(c.srcX, c.srcYStart, tileW, c.full));
    }

    inline Vector3<fixed12_32>
    IsoToPlane(const Vector3<int>& isoPos) noexcept
    {
        const int stepX = steps.x, stepY = steps.y;

        const int rot  = (Tilemap::rotate & 3);
        const int maxX = static_cast<int>(W) - 1;
        const int maxZ = static_cast<int>(D) - 1;

        int xr, zr;
        switch (rot) {
        default:
        case 0: xr = isoPos.x;          zr = isoPos.z;          break; // 0°
        case 1: xr = isoPos.z;          zr = maxX - isoPos.x;   break; // 90° CW
        case 2: xr = maxX - isoPos.x;   zr = maxZ - isoPos.z;   break; // 180°
        case 3: xr = maxZ - isoPos.z;   zr = isoPos.x;          break; // 270° CW
        }

        const int X = stepX * (xr + zr);
        const int Y = stepY * (xr - zr) - isoPos.y * stepY;
        return { fixed12_32(X), fixed12_32(Y), fixed12_32(0) };
    }

    // (X,Y) plan "pied"  ->  x,z LOGIQUES au sol (y=0), rotation incluse
    inline Vector3<int>
    PlaneToIso(const Vector3<fixed12_32>& planePos) noexcept
    {
        const int stepX = steps.x, stepY = steps.y;
        const int rot  = (Tilemap::rotate & 3);
        const int maxX = static_cast<int>(W) - 1;
        const int maxZ = static_cast<int>(D) - 1;

        // Décode d'abord (Xr, Zr) à partir du plan (en supposant y=0 pour l’inversion)
        const int X = static_cast<int>(planePos.x.floor());
        const int Y = static_cast<int>(planePos.y.floor());

        const int a  = floor_div(X, stepX);   // a = Xr + Zr
        const int b  = floor_div(Y, stepY);   // b = Xr - Zr  (car y=0 ici)

        const int xr = floor_div(a + b, 2);
        const int zr = floor_div(a - b, 2);

        // Inverse la rotation (Xr,Zr) -> (x,z) LOGIQUES
        int x, z;
        switch (rot) {
        default:
        case 0: x = xr;             z = zr;             break; // 0°
        case 1: x = maxX - zr;      z = xr;             break; // 90° CW
        case 2: x = maxX - xr;      z = maxZ - zr;      break; // 180°
        case 3: x = zr;             z = maxZ - xr;      break; // 270° CW
        }

        return { x, 0, z };
    }

    uint32_t ToIndexRot(int xr, int y, int zr) const noexcept;

    template<bool check = true>
    inline bool GetMarked(uint32_t x, uint32_t y, uint32_t z) const noexcept {
        if constexpr (check) {
            if (x >= W || y >= H || z >= D) return false;
        }
        return (At(x, y, z).flags & TI_MARKED) != 0;
    }

    template<bool check = true>
    inline void SetMarked(uint32_t x, uint32_t y, uint32_t z, bool v) noexcept {
        if constexpr (check) {
            if (x >= W || y >= H || z >= D) return;
        }
        if (v)
            At(x, y, z).flags |= TI_MARKED;
        else
            At(x, y, z).flags &= ~TI_MARKED;
    }


};
