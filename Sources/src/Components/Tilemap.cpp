#include <Components/Tilemap.hpp>

Tilemap* Tilemap::tilemap = nullptr;

Tilemap::Tilemap(GameObject& go, uint32_t width, uint32_t depth, uint32_t height)
    : Component(go), W(width), D(depth), H(height)
{
    tilemap = this;
    grid.resize(static_cast<size_t>(W) * D * H);
    for (auto &t : grid) { t.id = 0; t.flags = 0; }
}

Tilemap::~Tilemap()
{
    if (tilemap == this) tilemap = nullptr;
}

void Tilemap::Resize(uint32_t width, uint32_t height, uint32_t depth)
{
    W = width;
    H = height;
    D = depth;
    grid.resize(static_cast<size_t>(W) * D * H);
}

template <class V>
static int Side(const V& p1, const V& p2, const V& p) {
    using LD = long double;

    // Cas vertical : x1 == x2
    if (p1.x == p2.x) {
        LD midY = (static_cast<LD>(p1.y) + static_cast<LD>(p2.y)) / 2.0L;
        return (static_cast<LD>(p.y) > midY) ? 1 : -1;
    }

    // Ligne non verticale : compare y_point à y_ligne(x_point)
    LD dx = static_cast<LD>(p2.x) - static_cast<LD>(p1.x);
    LD dy = static_cast<LD>(p2.y) - static_cast<LD>(p1.y);
    LD m  = dy / dx;  // pente
    LD y_on_line = static_cast<LD>(p1.y) + m * (static_cast<LD>(p.x) - static_cast<LD>(p1.x));

    return (static_cast<LD>(p.y) > y_on_line) ? -1 : 1;
}

Tilemap::RaycastHit Tilemap::Raycast(Vector2<int> position)
{
    if (!tileset.IsValid()) return RaycastHit();

    Window* window = Window::GetCurrentWindow();
    Camera* camera = Camera::main;
    if (!window || !camera) return RaycastHit();

    // Caméra / map alignées pixel (entiers) — IDENTIQUES au rendu
    const int camXi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.x).floor());
    const int camYi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.y).floor());
    const int mapPosX = static_cast<int>(fixed12_32(this->gameObject.transform.position.x).floor());
    const int mapPosY = static_cast<int>(fixed12_32(this->gameObject.transform.position.y).floor());

    // Const locales
    const int stepX = this->steps.x;
    const int stepY = this->steps.y;
    const int tW    = tilesize.x;
    const int tH    = tilesize.y;

    const int winW  = window->Width();
    const int winH  = window->Height();

    const int maxX = static_cast<int>(W) - 1;
    const int maxY = static_cast<int>(H) - 1;
    const int maxZ = static_cast<int>(D) - 1;

    const int L = 0, T = 0, R = winW, B = winH;

    // ---- Rotation helpers (mêmes que le rendu pivoté) --------------------
    const int rot = (Tilemap::rotate & 3);

    const int widthR  = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);
    const int depthR  = (rot & 1) ? static_cast<int>(W) : static_cast<int>(D);
    const int maxXR   = widthR - 1;
    const int maxZR   = depthR - 1;

    auto inv_map = [&](int xr, int zr, int& x, int& z)
    {
        switch (rot) {
        default:
        case 0: x = xr;               z = zr;               break;
        case 1: x = maxX - zr;        z = xr;               break;
        case 2: x = maxX - xr;        z = maxZ - zr;        break;
        case 3: x = zr;               z = maxZ - xr;        break;
        }
    };

    // Offsets communs — IDENTIQUES au rendu
    const int baseX_common = mapPosX - camXi;
    const int baseY0       = -mapPosY + camYi;
    const int baseY_last   = baseY0 - (maxY * stepY);

    // Bornage (repère pivoté Xr/Zr) — COPIÉ du rendu pivoté
    int aMin = ceil_div( L - baseX_common - tW + 1, stepX );
    int aMax = floor_div( R - 1 - baseX_common,      stepX );
    int bMin = ceil_div( T - baseY0     - tH + 1,    stepY );
    int bMax = floor_div( B - 1 - baseY_last,        stepY );

    // Ajustement pour garantir la parité
    //if ( ((aMin ^ bMin) & 1) ) ++aMin;
    //if ( ((aMax ^ bMax) & 1) ) --aMax;

    int xrmin = ceil_div(aMin + bMin, 2);
    int xrmax = floor_div(aMax + bMax, 2);
    int zrmin = ceil_div(aMin - bMax, 2);
    int zrmax = floor_div(aMax - bMin, 2);

    if (xrmin < 0) xrmin = 0;
    if (xrmax > maxXR) xrmax = maxXR;
    if (zrmin < 0) zrmin = 0;
    if (zrmax > maxZR) zrmax = maxZR;
    if (xrmin > xrmax || zrmin > zrmax) return RaycastHit();

    // Tables/accès
    TileInfo* __restrict gridPtr = grid.data();
    const TileTypeConf* __restrict cfgTbl = typeCfg.data();
    const size_t Ws = static_cast<size_t>(W);
    const size_t Hs = static_cast<size_t>(H);

    RaycastHit hit = RaycastHit();

    // Parcours EXACT de l’ordre de rendu pivoté : zr ↓, xr ↑, y ↑
    for (int zr = zrmax; zr >= zrmin; --zr)
    {
        const bool hasNorth = (zr > 0);           // identique au rendu pivoté

        for (int xr = xrmin; xr <= xrmax; ++xr)
        {
            // Coordonnées LOGIQUES du pilier courant
            int lx, lz; inv_map(xr, zr, lx, lz);

            // Écran: Xr/Zr (identique rendu)
            const int screenX0 = baseX_common + stepX * (xr + zr);
            const int S        = baseY0       + stepY * (xr - zr); // screenY(y) = S - y*stepY

            if (screenX0 + tW <= L || screenX0 >= R) continue;

            int y0 = ceil_div( S - (B - 1),       stepY );
            int y1 = floor_div( S - (T - tH + 1), stepY );
            if (y0 < 0)    y0 = 0;
            if (y1 > maxY) y1 = maxY;
            if (y0 > y1)   continue;

            // Pointeur dans la grille logique (comme le rendu pivoté)
            const size_t zLayerOffset = static_cast<size_t>(lz) * Hs * Ws;
            TileInfo* __restrict p = gridPtr + zLayerOffset + static_cast<size_t>(y0) * Ws + static_cast<size_t>(lx);

            for (int y = y0; y <= y1; ++y)
            {
                const uint8_t id = p->id;
                const int screenY = S - y * stepY;

                if (id != 0 && ((p->flags & TI_HIDDEN) == 0))
                {
                    const TileTypeConf& cfg = cfgTbl[id - 1];
                    const int srcH = (hasNorth && (p->flags & TI_PARTIAL)) ? cfg.length : cfg.full;

                    // Hit-test: d’abord la box
                    if (position.x >= screenX0 && position.x < screenX0 + tW &&
                        position.y >= screenY  && position.y < screenY  + srcH)
                    {
                        const int u = position.x - screenX0;
                        int v       = position.y - screenY;

                        // puis alpha dans le tileset, calé sur la même sous-image
                        if (tileset->ReadPixel(cfg.srcX + u, cfg.srcYStart + v).A() > 127)
                        {
                            // On garde la DERNIÈRE tuile valide (comme l’ordre de rendu)
                            hit.hit      = true;
                            hit.position = Vector3<int>(lx, y, lz);
                            hit.tileId   = id;

                            // Détermination de la "side" (logique identique au code d’origine)
                            v += cfg.srcYStart % tH;
                            hit.side = RaycastHit::Side::Top; // défaut

                            const bool isLL = (u < tilesize.x / 2 &&
                                Side(Vector2<int>(0, tilesize.y / 2),
                                    Vector2<int>(tilesize.x / 2, (tilesize.y * 3) / 4),
                                    Vector2<int>(u, v)) == -1);

                            const bool isLR = (u >= tilesize.x / 2 &&
                                Side(Vector2<int>(tilesize.x / 2, (tilesize.y * 3) / 4),
                                    Vector2<int>(tilesize.x, tilesize.y / 2),
                                    Vector2<int>(u, v)) == -1);

                            if (isLL) {
                                switch (Tilemap::rotate & 3) {
                                    case 0: hit.side = RaycastHit::Side::InFront; break; // -Z
                                    case 1: hit.side = RaycastHit::Side::Right;   break; // +X
                                    case 2: hit.side = RaycastHit::Side::Behind;  break; // +Z
                                    case 3: hit.side = RaycastHit::Side::Left;    break; // -X
                                }
                            } else if (isLR) {
                                switch (Tilemap::rotate & 3) {
                                    case 0: hit.side = RaycastHit::Side::Right;   break; // +X
                                    case 1: hit.side = RaycastHit::Side::Behind;  break; // +Z
                                    case 2: hit.side = RaycastHit::Side::Left;    break; // -X
                                    case 3: hit.side = RaycastHit::Side::InFront; break; // -Z
                                }
                            }

                        }
                    }
                }

                p += Ws;
            }
        }
    }
    return hit;
}

Tilemap::RaycastEntityHit Tilemap::RaycastEntity(Vector2<int> position)
{
    RaycastEntityHit best; // par défaut : hit=false, e=nullptr, index=0

    if (!tileset.IsValid()) return best;

    Window* window = Window::GetCurrentWindow();
    Camera* camera = Camera::main;
    if (!window || !camera) return best;

    // --- Constantes et bornage identiques à OnRenderObject -----------------
    const int camXi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.x).floor());
    const int camYi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.y).floor());
    const int mapPosX = static_cast<int>(fixed12_32(this->gameObject.transform.position.x).floor());
    const int mapPosY = static_cast<int>(fixed12_32(this->gameObject.transform.position.y).floor());

    const int stepX = this->steps.x;
    const int stepY = this->steps.y;
    const int tW    = tilesize.x;
    const int tH    = tilesize.y;

    const int winW  = window->Width();
    const int winH  = window->Height();

    const int maxX = static_cast<int>(W) - 1;
    const int maxY = static_cast<int>(H) - 1;
    const int maxZ = static_cast<int>(D) - 1;

    const int L = 0, T = 0, R = winW, B = winH;

    const int rot    = (Tilemap::rotate & 3);
    const int widthR = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);
    const int depthR = (rot & 1) ? static_cast<int>(W) : static_cast<int>(D);
    const int maxXR  = widthR - 1;
    const int maxZR  = depthR - 1;

    auto rot_map = [&](int x, int z, int& xr, int& zr)
    {
        switch (rot) {
        default:
        case 0: xr = x;            zr = z;            break;
        case 1: xr = z;            zr = maxX - x;     break;
        case 2: xr = maxX - x;     zr = maxZ - z;     break;
        case 3: xr = maxZ - z;     zr = x;            break;
        }
    };
    auto inv_map = [&](int xr, int zr, int& x, int& z)
    {
        switch (rot) {
        default:
        case 0: x = xr;               z = zr;               break;
        case 1: x = maxX - zr;        z = xr;               break;
        case 2: x = maxX - xr;        z = maxZ - zr;        break;
        case 3: x = zr;               z = maxZ - xr;        break;
        }
    };

    const int baseX_common = mapPosX - camXi;
    const int baseY0       = -mapPosY + camYi;
    const int baseY_last   = baseY0 - (maxY * stepY);

    int aMin = ceil_div( L - baseX_common - tW + 1, stepX );
    int aMax = floor_div( R - 1 - baseX_common,      stepX );
    int bMin = ceil_div( T - baseY0     - tH + 1,    stepY );
    int bMax = floor_div( B - 1 - baseY_last,        stepY );

    int xrmin = ceil_div(aMin + bMin, 2);
    int xrmax = floor_div(aMax + bMax, 2);
    int zrmin = ceil_div(aMin - bMax, 2);
    int zrmax = floor_div(aMax - bMin, 2);

    if (xrmin < 0) xrmin = 0;
    if (xrmax > maxXR) xrmax = maxXR;
    if (zrmin < 0) zrmin = 0;
    if (zrmax > maxZR) zrmax = maxZR;
    if (xrmin > xrmax || zrmin > zrmax) return best;

    // *** même indexation que le rendu (z-inversé car on parcourt zr décroissant) ***
    auto ToIndexRot = [&](int xr, int y, int zr) -> uint32_t {
        const int zInv = (maxZR - zr);
        return static_cast<uint32_t>(zInv) * static_cast<uint32_t>(H) * static_cast<uint32_t>(widthR)
             + static_cast<uint32_t>(xr)  * static_cast<uint32_t>(H)
             + static_cast<uint32_t>(y);
    };

    // On réutilise l’ordre des entités du rendu
    const auto& allEnts = IsoEntity::All();
    std::vector<IsoEntity*> sortedEnts;
    sortedEnts.reserve(allEnts.size());
    for (IsoEntity* e : allEnts) {
        if (!e) continue;
        if (!e->gameObject.activeInHierarchy()) continue;
        sortedEnts.push_back(e);
    }

    std::sort(sortedEnts.begin(), sortedEnts.end(),
        [this](IsoEntity* a, IsoEntity* b)
        {
            const auto& pa = a->GetIsoPosition();
            const auto& pb = b->GetIsoPosition();
            const fixed12_32 va = this->ToFixedIndex(pa);
            const fixed12_32 vb = this->ToFixedIndex(pb);
            return va > vb; // même tri que OnRenderObject
        });

    // Helper identique au rendu pour savoir si un "toit" de tuiles passe au-dessus
    auto hasTileAbove = [&](int pxr, int pzr, int baseCellY) -> bool
    {
        const int Sp        = baseY0 + stepY * pxr - stepY * pzr;
        // on coupe jusqu’à la bordure inférieure du sprite (fullDstY)
        int y_to = floor_div(Sp + stepY - 1 - T, stepY);
        if (y_to > maxY) y_to = maxY;
        if (y_to < baseCellY) return false;

        int lx, lz; inv_map(pxr, pzr, lx, lz);
        for (int yy = baseCellY; yy <= y_to; ++yy)
        {
            if (GetTile(lx, yy, lz) != 0)
                return true;
        }
        return false;
    };

    // Teste une slice et met à jour "best" si elle est sous le curseur et plus "au-dessus"
    auto test_slice = [&](IsoEntity* e,
                          int srx, int sry, int /*srw*/, int fullH,
                          int fullDstX, int fullDstY,
                          int drawXr, int idxYr, int idxXr, int idxZr,
                          int baseX_forZr) -> void
    {
        const int pillarX = baseX_forZr + stepX * drawXr;

        const int segL = std::max(fullDstX, pillarX);
        const int segR = std::min(fullDstX + e->GetSize().x, pillarX + tW);
        const int segW = segR - segL;
        if (segW <= 0) return;

        // AABB de la slice
        const int dstX = segL;
        const int dstY = fullDstY;
        const int dstW = segW;
        const int dstH = fullH;

        // Culling rapide
        if (dstX >= R || dstX + dstW <= L || dstY >= B || dstY + dstH <= T) return;

        // Hit AABB
        if (position.x < dstX || position.x >= dstX + dstW ||
            position.y < dstY || position.y >= dstY + dstH)
            return;


        {
            // Coordonnées LOCALES dans le sprite complet de l'entité
            const int localX = position.x - fullDstX;
            const int localY = position.y - fullDstY;

            // Lecture couleur avec prise en charge du flip à l’intérieur
            const Color c = e->GetColorSprite(localX, localY);
            if (c.A() <= 127) return; // pixel transparent -> pas de hit sur cette slice
        }

        const uint32_t idx = ToIndexRot(idxXr, idxYr, idxZr);
        if (!best.hit || idx > best.index) {
            best.hit   = true;
            best.e     = e;
            best.index = idx;
        }
    };

    // ----------------------------------------------------------------------
    // Génération "logique" des slices pour chaque entité, et hit-test live
    // ----------------------------------------------------------------------
    for (IsoEntity* e : sortedEnts)
    {
        if (!e) continue;
        if (!e->GetSprite().IsValid()) continue;

        const auto& pos = e->GetIsoPosition();
        if (pos.x < 0 || pos.y < 0 || pos.z < 0) continue;
        if ((int)pos.x >= (int)W || (int)pos.y >= (int)H || (int)pos.z >= (int)D) continue;

        const Vector3<int> bc = e->BaseCell();
        int xr0, zr0; rot_map(bc.x, bc.z, xr0, zr0);
        if (xr0 < xrmin || xr0 > xrmax || zr0 < zrmin || zr0 > zrmax) continue;

        int footX, footY;
        e->ScreenFootXY(camera, mapPosX, mapPosY, this->steps, footX, footY);
        if (!e->IsOnScreen(L, T, R, B, footX, footY)) continue;

        int srx, sry, srw, srh; e->GetSourceRect(srx, sry, srw, srh);
        const Vector2<int> esz = e->GetSize();
        const int fullW = esz.x;
        const int fullH = esz.y;

        int fullDstX, fullDstY; e->DestFromFoot(footX, footY, fullDstX, fullDstY);
        if (fullDstY + fullH <= T || fullDstY >= B) continue;

        // fenêtrage horizontal des colonnes touchées pour la ligne Zr = zr0
        const int rhs1 = fullDstX;
        const int rhs2 = fullDstX + fullW - 1;
        const int baseX_forZr = baseX_common + stepX * zr0;

        const int x_from = std::max(xrmin, ceil_div((rhs1 - tW + 1) - baseX_forZr, stepX));
        const int x_to   = std::min(xrmax, floor_div( rhs2            - baseX_forZr, stepX));
        if (x_from > x_to) continue;

        const bool in_pillar = hasTileAbove(xr0, zr0, bc.y);

        // 1) pilier central
        if (xr0 >= x_from && xr0 <= x_to)
            test_slice(e, srx, sry, srw, fullH, fullDstX, fullDstY, xr0, bc.y, xr0, zr0, baseX_forZr);

        // 2) débordements à DROITE
        {
            int pxr = xr0, pzr = zr0;
            for (int xprime = std::max(xr0 + 1, x_from); xprime <= x_to; ++xprime)
            {
                if (in_pillar) {
                    if (hasTileAbove(pxr + 1, pzr, bc.y)) { pzr += 1; }
                } else {
                    if (!hasTileAbove(pxr, pzr + 1, bc.y)) { pzr += 1; }
                    else if (!hasTileAbove(pxr + 1, pzr, bc.y)) { pxr += 1; }
                }
                test_slice(e, srx, sry, srw, fullH, fullDstX, fullDstY, xprime, bc.y, pxr, pzr, baseX_forZr);
            }
        }

        // 3) débordements à GAUCHE
        {
            int pxr = xr0, pzr = zr0;
            for (int xprime = std::min(xr0 - 1, x_to); xprime >= x_from; --xprime)
            {
                if (!in_pillar) {
                    if (!hasTileAbove(pxr, pzr - 1, bc.y)) { pzr -= 1; }
                    else if (!hasTileAbove(pxr - 1, pzr, bc.y)) { pxr -= 1; }
                }
                test_slice(e, srx, sry, srw, fullH, fullDstX, fullDstY, xprime, bc.y, pxr, pzr, baseX_forZr);
            }
        }
    }

    return best;
}




// ------------------------------------------------------
// Rendu par "PILIERS" : z -> x -> y  +  SLICING entités
// ------------------------------------------------------
void Tilemap::OnRenderObject(Camera* camera)
{
    if (!tileset.IsValid()) return;

    Window* window = Window::GetCurrentWindow();

    // Caméra / map alignées pixel (entiers)
    const int camXi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.x).floor());
    const int camYi   = static_cast<int>(fixed12_32(camera->gameObject.transform.position.y).floor());
    const int mapPosX = static_cast<int>(fixed12_32(this->gameObject.transform.position.x).floor());
    const int mapPosY = static_cast<int>(fixed12_32(this->gameObject.transform.position.y).floor());

    // Const locales
    const int stepX = this->steps.x;
    const int stepY = this->steps.y;
    const int tW    = tilesize.x;
    const int tH    = tilesize.y;

    const int winW  = window->Width();
    const int winH  = window->Height();

    const int maxX = static_cast<int>(W) - 1; // logique X range
    const int maxY = static_cast<int>(H) - 1; // Y
    const int maxZ = static_cast<int>(D) - 1; // logique Z range

    const int L = 0, T = 0, R = winW, B = winH;

    // ---- Rotation helpers ------------------------------------------------
    const int rot = (Tilemap::rotate & 3);

    const int widthR  = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);
    const int depthR  = (rot & 1) ? static_cast<int>(W) : static_cast<int>(D);
    const int maxXR   = widthR - 1;
    const int maxZR   = depthR - 1;

    auto rot_map = [&](int x, int z, int& xr, int& zr)
    {
        switch (rot) {
        default:
        case 0: xr = x;            zr = z;            break; // 0°
        case 1: xr = z;            zr = maxX - x;     break; // 90° CW
        case 2: xr = maxX - x;     zr = maxZ - z;     break; // 180°
        case 3: xr = maxZ - z;     zr = x;            break; // 270° CW
        }
    };
    auto inv_map = [&](int xr, int zr, int& x, int& z)
    {
        switch (rot) {
        default:
        case 0: x = xr;               z = zr;               break;
        case 1: x = maxX - zr;        z = xr;               break;
        case 2: x = maxX - xr;        z = maxZ - zr;        break;
        case 3: x = zr;               z = maxZ - xr;        break;
        }
    };

    // Offsets communs
    const int baseX_common = mapPosX - camXi;
    const int baseY0       = -mapPosY + camYi;
    const int baseY_last   = baseY0 - (maxY * stepY);

    // Bornage (repère pivoté Xr/Zr)
    int aMin = ceil_div( L - baseX_common - tW + 1, stepX );
    int aMax = floor_div( R - 1 - baseX_common,      stepX );
    int bMin = ceil_div( T - baseY0     - tH + 1,    stepY );
    int bMax = floor_div( B - 1 - baseY_last,        stepY );

    // Ajustement pour alignement
    //if ( ((aMin ^ bMin) & 1) ) ++aMin;
    //if ( ((aMax ^ bMax) & 1) ) --aMax;

    int xrmin = ceil_div(aMin + bMin, 2);
    int xrmax = floor_div(aMax + bMax, 2);
    int zrmin = ceil_div(aMin - bMax, 2);
    int zrmax = floor_div(aMax - bMin, 2);

    if (xrmin < 0) xrmin = 0;
    if (xrmax > maxXR) xrmax = maxXR;
    if (zrmin < 0) zrmin = 0;
    if (zrmax > maxZR) zrmax = maxZR;
    if (xrmin > xrmax || zrmin > zrmax) return;

    // *** FIX D'ORDRE ***
    auto ToIndexRot = [&](int xr, int y, int zr) -> uint32_t {
        const int zInv = (maxZR - zr); // inversion car on parcourt zr décroissant
        return static_cast<uint32_t>(zInv) * static_cast<uint32_t>(H) * static_cast<uint32_t>(widthR)
             + static_cast<uint32_t>(xr)  * static_cast<uint32_t>(H)
             + static_cast<uint32_t>(y);
    };

    // -------------------------------------------------
    // Buckets de SLICES d'entités par (Zr, Xr)
    // -------------------------------------------------
    struct EntSlice {
        IsoEntity* e;
        int dstX, dstY;
        int srcX, srcY, srcW, srcH;
        uint32_t index; // index dans l’espace pivoté (Zr inv -> Xr -> Y)
        uint32_t base_index;
    };
    const auto& allEnts = IsoEntity::All();
    std::vector<IsoEntity*> sortedEnts;
    sortedEnts.reserve(allEnts.size());
    for (IsoEntity* e : allEnts)
    {
        if (!e) continue;
        if (!e->gameObject.activeInHierarchy()) continue;
        sortedEnts.push_back(e);
    }

    std::sort(sortedEnts.begin(), sortedEnts.end(),
        [this, ToIndexRot](IsoEntity* a, IsoEntity* b)
        {
            const auto& pa = a->GetIsoPosition(); // Vector3<fixed12_32>
            const auto& pb = b->GetIsoPosition(); // Vector3<fixed12_32>
            const uint32_t va = ToIndexRot(pa.x, pa.y, pa.z);
            const uint32_t vb = ToIndexRot(pb.x, pb.y, pb.z);
            return va > vb;
        });

    std::vector<EntSlice> buckets;
    buckets.reserve(allEnts.size() * 3);

    for (IsoEntity* e : sortedEnts)
    {
        if (!e) continue;
        if (!e->GetSprite().IsValid()) continue;

        const auto& pos = e->GetIsoPosition(); // coordonnées logiques
        if (pos.x < 0 || pos.y < 0 || pos.z < 0) continue;
        if ((int)pos.x >= (int)W || (int)pos.y >= (int)H || (int)pos.z >= (int)D) continue;

        // Base cell logique -> pivoté (repère discret des piliers)
        const Vector3<int> bc = e->BaseCell();
        int xr0, zr0; rot_map(bc.x, bc.z, xr0, zr0);
        if (xr0 < xrmin || xr0 > xrmax) continue;

        // Pied écran précis (rotation continue gérée par l’entité)
        int footX, footY;
        e->ScreenFootXY(camera, mapPosX, mapPosY, this->steps, footX, footY);
        if (!e->IsOnScreen(L, T, R, B, footX, footY)) continue;

        // Sprite / taille logique
        int srx, sry, srw, srh; e->GetSourceRect(srx, sry, srw, srh);
        const Vector2<int> esz = e->GetSize();
        const int fullW = esz.x;
        const int fullH = esz.y;

        // Dest top-left (ancrage appliqué)
        int fullDstX, fullDstY; e->DestFromFoot(footX, footY, fullDstX, fullDstY);

        // Culling vertical basique
        if (fullDstY + fullH <= T || fullDstY >= B) continue;

        // Fenêtre horizontale du sprite (colonnes touchées sur la ligne Zr = zr0)
        const int rhs1 = fullDstX;
        const int rhs2 = fullDstX + fullW - 1;
        const int baseX_forZr = baseX_common + stepX * zr0;

        const int x_from = std::max(xrmin, ceil_div((rhs1 - tW + 1) - baseX_forZr, stepX));
        const int x_to   = std::min(xrmax, floor_div( rhs2            - baseX_forZr, stepX));
        if (x_from > x_to) continue;

        // Accès tuiles "au-dessus" : repère pivoté -> inverse pour lire la grille logique
        auto hasTileAbove = [&](int pxr, int pzr) -> bool
        {
            const int Sp        = baseY0 + stepY * pxr - stepY * pzr;
            const int rectTop   = fullDstY;

            int y_to = floor_div(Sp + stepY - 1 - rectTop, stepY);
            if (y_to > maxY) y_to = maxY;
            if (y_to < bc.y) return false;

            int lx, lz; inv_map(pxr, pzr, lx, lz);
            for (int yy = bc.y; yy <= y_to; ++yy)
            {
                if (GetTile(lx, yy, lz) != 0)
                    return true;
            }
            return false;
        };


        auto push_slice_for_pillar = [&](int drawXr, int idxYr, int idxXr, int idxZr, uint32_t base_index) -> void
        {
            // Couper la colonne sur la "ligne Zr du pilier central"
            const int pillarX = baseX_forZr + stepX * drawXr; // <-- voir rename en dessous

            const int segL = std::max(fullDstX, pillarX);
            const int segR = std::min(fullDstX + fullW, pillarX + tW);
            const int segW = segR - segL;
            if (segW <= 0) return;

            EntSlice s;
            s.e     = e;
            s.dstX  = segL;
            s.dstY  = fullDstY;
            s.srcX  = srx + (segL - fullDstX);
            s.srcY  = sry;
            s.srcW  = segW;
            s.srcH  = fullH;

            // L'ordre/occlusion suit le pilier choisi (idxXr, idxZr), PAS le drawXr
            s.index = ToIndexRot(idxXr, idxYr, idxZr);
            s.base_index = base_index;
            buckets.push_back(s);
        };


        // 1) pilier central
        uint32_t base_index = ToIndexRot(xr0, bc.y, zr0);
        if (xr0 >= x_from && xr0 <= x_to)
            push_slice_for_pillar(xr0, bc.y, xr0, zr0, base_index);


        bool in_pillar = hasTileAbove(xr0, zr0);

        // 2) débordements à DROITE (x′ = xr0+1 .. x_to)
        {
            int pxr = xr0, pzr = zr0;
            for (int xprime = std::max(xr0 + 1, x_from); xprime <= x_to; ++xprime)
            {
                if (in_pillar)
                {
                    if (hasTileAbove(pxr + 1, pzr)) { pzr += 1; }
                }
                else
                {
                    if (!hasTileAbove(pxr, pzr + 1)) { pzr += 1; }
                    else if (!hasTileAbove(pxr + 1, pzr)) { pxr += 1; }
                }
                push_slice_for_pillar(xprime, bc.y, pxr, pzr, base_index);
            }
        }


        // 3) débordements à GAUCHE (x′ = xr0-1 .. x_from)
        {
            int pxr = xr0, pzr = zr0;
            for (int xprime = std::min(xr0 - 1, x_to); xprime >= x_from; --xprime)
            {
                if (!in_pillar)
                {
                    if (!hasTileAbove(pxr, pzr - 1)) { pzr -= 1; }
                    else if (!hasTileAbove(pxr - 1, pzr)) { pxr -= 1; }
                }
                push_slice_for_pillar(xprime, bc.y, pxr, pzr, base_index);
            }
        }


    }

    std::sort(buckets.begin(), buckets.end(), [](const EntSlice& a, const EntSlice& b) {
        if (a.index != b.index) return a.index < b.index;
        return a.base_index < b.base_index;
    });

    // -------------------------------------------------
    // Rendu piliers Zr -> Xr -> Y  (repère pivoté)
    // -------------------------------------------------
    TileInfo* __restrict gridPtr = grid.data();
    const TileTypeConf* __restrict cfgTbl = typeCfg.data();
    const size_t Ws = static_cast<size_t>(W);
    const size_t Hs = static_cast<size_t>(H);

    size_t entityIndex = 0;
    for (int zr = zrmax; zr >= zrmin; --zr)
    {
        const bool hasNorth = (zr > 0);

        for (int xr = xrmin; xr <= xrmax; ++xr)
        {
            // Coordonnées LOGIQUES du pilier courant
            int lx, lz; inv_map(xr, zr, lx, lz);

            // Écran: Xr/Zr
            const int screenX0 = baseX_common + stepX * (xr + zr);
            const int S        = baseY0       + stepY * (xr - zr);

            if (screenX0 + tW <= L || screenX0 >= R) continue;

            int y0 = ceil_div( S - (B - 1),       stepY );
            int y1 = floor_div( S - (T - tH + 1), stepY );
            if (y0 < 0)    y0 = 0;
            if (y1 > maxY) y1 = maxY;
            if (y0 > y1)   continue;

            // Pointeur dans la grille logique
            const size_t zLayerOffset = static_cast<size_t>(lz) * Hs * Ws;
            TileInfo* __restrict p = gridPtr + zLayerOffset + static_cast<size_t>(y0) * Ws + static_cast<size_t>(lx);

            for (int y = y0; y <= y1; ++y)
            {
                const uint8_t id = p->id;
                const int screenY = S - y * stepY; // top de la tuile à ce y

                // Entités (indexation repère pivoté)
                uint32_t idTileR = ToIndexRot(xr, y, zr); // *** même ordre que buckets ***
                while (entityIndex < buckets.size() && idTileR >= buckets[entityIndex].index)
                {
                    const auto& s = buckets[entityIndex];
                    if (s.dstY + s.srcH > T && s.dstY < B)
                        s.e->DrawSubSprite(s.srcX, s.srcY, s.srcW, s.srcH, s.dstX, s.dstY);
                    ++entityIndex;
                }

                // Tuile de cette couche
                if (id != 0 && ((p->flags & TI_HIDDEN) == 0))
                {
                    const TileTypeConf& cfg = cfgTbl[id - 1];
                    const int srcH = (hasNorth && (p->flags & TI_PARTIAL)) ? cfg.length : cfg.full;
                    if (screenY + srcH > T && screenY < B)
                        tileset->DrawSub(screenX0, screenY, Rect(cfg.srcX, cfg.srcYStart, tW, srcH));
                }
                p += Ws;
            }
        }
    }
}


uint32_t Tilemap::ToIndexRot(int xr, int y, int zr) const noexcept
{
    const int rot    = (Tilemap::rotate & 3);
    const int widthR = (rot & 1) ? static_cast<int>(D) : static_cast<int>(W);
    const int depthR = (rot & 1) ? static_cast<int>(W) : static_cast<int>(D);
    const int maxZR  = depthR - 1;

    const uint32_t zInv = static_cast<uint32_t>(maxZR - zr);
    return zInv * static_cast<uint32_t>(H) * static_cast<uint32_t>(widthR)
         + static_cast<uint32_t>(xr) * static_cast<uint32_t>(H)
         + static_cast<uint32_t>(y);
}
