#include <Components/IsoEntity.hpp>
#include <Components/Tilemap.hpp>

std::vector<IsoEntity*>& IsoEntity::All() {
    static auto* g = new std::vector<IsoEntity*>();
    return *g;
}

void IsoEntity::rot_map_fixed(const fixed12_32& x, const fixed12_32& z,
                        fixed12_32& xr, fixed12_32& zr) const
{
    const int rot = (Tilemap::GetRotation() & 3);
    const fixed12_32 maxX = fixed12_32(static_cast<int>(Tilemap::GetCurrent()->Width()) - 1);
    const fixed12_32 maxZ = fixed12_32(static_cast<int>(Tilemap::GetCurrent()->Depth()) - 1);

    switch (rot) {
        default:
        case 0: xr = x;        zr = z;        break; // 0°
        case 1: xr = z;        zr = maxX - x; break; // 90° CW
        case 2: xr = maxX - x; zr = maxZ - z; break; // 180°
        case 3: xr = maxZ - z; zr = x;        break; // 270° CW
    }
}

void IsoEntity::ScreenFootXY(const Camera* cam,
                        int mapPosX, int mapPosY,
                        const Vector2<int>& steps,
                        int& outX, int& outY) const noexcept
{
    const int camXi = static_cast<int>(fixed12_32(cam->gameObject.transform.position.x).floor());
    const int camYi = static_cast<int>(fixed12_32(cam->gameObject.transform.position.y).floor());
    const int baseX = mapPosX - camXi;
    const int baseY = -mapPosY + camYi;

    // Rotation continue
    fixed12_32 xr, zr;
    rot_map_fixed(isoPos_.x, isoPos_.z, xr, zr);

    const fixed12_32 fStepX(steps.x);
    const fixed12_32 fStepY(steps.y);

    const fixed12_32 scrX = fStepX * (xr + zr);
    const fixed12_32 scrY = fStepY * (xr - zr - isoPos_.y);

    outX = baseX + static_cast<int>(scrX.floor());
    outY = baseY + static_cast<int>(scrY.floor());
    const int rot = (Tilemap::GetRotation() & 3);
    switch (rot) {
        default:
        case 0: outY += steps.x; break;
        case 1: outX += steps.x; outY += steps.x/2; break;
        case 2: outY += steps.x; outX += steps.x*2; break;
        case 3: outY += steps.x+steps.y; outX += steps.x; break;
    }
}

Vector3<fixed12_32> IsoEntity::GetProjectedFootPosition(const Vector2<int>& steps) const noexcept
{
    // Rotation continue sur (x,z)
    fixed12_32 xr, zr;
    rot_map_fixed(isoPos_.x, isoPos_.z, xr, zr);

    const fixed12_32 fStepX(steps.x);
    const fixed12_32 fStepY(steps.y);

    // X = stepX * (Xr + Zr)
    // Y = stepY * (Xr - Zr - y)
    const fixed12_32 X = fStepX * (xr + zr);
    const fixed12_32 Y = fStepY * (xr - zr - isoPos_.y);

    switch (Tilemap::GetRotation() & 3) {
        default:
        case 0: return { X, Y + fStepX, fixed12_32(0) }; // 0°
        case 1: return { X + fStepX, Y + fStepX / 2, fixed12_32(0) }; // 90° CW
        case 2: return { X + fStepX * 2, Y + fStepX, fixed12_32(0) }; // 180°
        case 3: return { X + fStepX, Y + fStepX + fStepY, fixed12_32(0) }; // 270° CW
    }

    return { X, Y, fixed12_32(0) };
}

Color IsoEntity::GetColorSprite(int localX, int localY) const noexcept
{
    // Sprite invalide -> transparent
    if (!sprite_.IsValid()) return Color(0,0,0,0);

    // Rectangle source (coords GLOBAL TEXTURE)
    const Rect rect = sprite_->GetRect();

    // Hors bornes locales -> transparent
    if (localX < 0 || localY < 0 || localX >= rect.w || localY >= rect.h)
        return Color(0,0,0,0);

    // Convertit coordonnées LOCALES (0..w-1 / 0..h-1) -> coords texture
    int texX = rect.x + (flippedX_ ? (rect.w - 1 - localX) : localX);
    int texY = rect.y + localY;

    return sprite_->GetTexture()->GetPixel(texX, texY);
}
