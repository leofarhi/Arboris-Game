#include <Sys/Level.hpp>

std::string level_file = "";

// --- Auxiliaires internes ---
static inline void ClearLayerMarks(uint32_t y, uint32_t W, uint32_t D)
{
    auto* tm = Game::instance->tilemap;
    for (uint32_t zz = 0; zz < D; ++zz)
        for (uint32_t xx = 0; xx < W; ++xx)
            tm->SetMarked<false>(xx, y, zz, false);
}

// Parcourt une couche y et renvoie soit le nombre de paquets (WRITE=false),
// soit le nombre de paquets écrits (WRITE=true). Aucun stockage.
template<bool WRITE>
static uint32_t ProcessLayer(uint32_t y, uint32_t W, uint32_t H, uint32_t D, File* file)
{
    auto* tm = Game::instance->tilemap;

    uint32_t packets = 0;

    // s’assurer que la couche est non marquée au départ
    ClearLayerMarks(y, W, D);

    for (uint32_t z = 0; z < D; ++z)
    {
        for (uint32_t x = 0; x < W; ++x)
        {
            if (tm->GetMarked<false>(x, y, z)) continue;

            const uint8_t id = tm->GetTile(x, y, z);

            // Étendre en X (largeur)
            uint32_t w = 1;
            while (x + w < W &&
                   !tm->GetMarked<false>(x + w, y, z) &&
                   tm->GetTile(x + w, y, z) == id)
            { ++w; }

            // Étendre en Z (profondeur) si toutes les cases de la rangée suivante matchent
            uint32_t d = 1;
            for (;;)
            {
                if (z + d >= D) break;
                bool okRow = true;
                for (uint32_t xi = 0; xi < w; ++xi)
                {
                    if (tm->GetMarked<false>(x + xi, y, z + d) ||
                        tm->GetTile(x + xi, y, z + d) != id)
                    { okRow = false; break; }
                }
                if (!okRow) break;
                ++d;
            }

            // Marquer le rectangle trouvé
            for (uint32_t zz = 0; zz < d; ++zz)
                for (uint32_t xx = 0; xx < w; ++xx)
                    tm->SetMarked<false>(x + xx, y, z + zz, true);

            // On ignore les id == 0 (zéro non sérialisé)
            if (id == 0) continue;

            if constexpr (WRITE)
            {
                Packet p;
                p.id = id;
                p.sx = static_cast<int8_t>(x);
                p.sy = static_cast<int8_t>(y);
                p.sz = static_cast<int8_t>(z);
                p.wx = static_cast<int8_t>(w);
                p.wy = 1; // une seule couche en Y pour ce paquet
                p.wz = static_cast<int8_t>(d);
                p.Save(file);
            }

            ++packets;
        }
    }

    // Optionnel: nettoyer la couche (propreté)
    ClearLayerMarks(y, W, D);
    return packets;
}

void SaveLevel(const std::string& file_name)
{
    if (file_name == "") return;
    if (Game::instance == nullptr) return;

    File* file = File::Open(levels_path+"/"+file_name, FileMode::Write, Endian::BigEndian);
    if (!file) return;

    // --- Dimensions ---
    const uint8_t W = static_cast<uint8_t>(Game::instance->tilemap->Width());
    const uint8_t H = static_cast<uint8_t>(Game::instance->tilemap->Height());
    const uint8_t D = static_cast<uint8_t>(Game::instance->tilemap->Depth());
    file->Write<uint8_t>(W);
    file->Write<uint8_t>(H);
    file->Write<uint8_t>(D);

    // -------------------------
    // PASS 1 : compter paquets
    // -------------------------
    uint32_t totalPackets = 0;
    for (uint32_t y = 0; y < H; ++y)
        totalPackets += ProcessLayer<false>(y, W, H, D, /*file*/nullptr);

    // Écrire le nombre total de paquets
    file->Write<uint32_t>(totalPackets);

    // -------------------------
    // PASS 2 : écrire paquets
    // -------------------------
    for (uint32_t y = 0; y < H; ++y)
        ProcessLayer<true>(y, W, H, D, file);

    // --- Player start ---
    file->Write<float>(static_cast<float>(Game::instance->playerStartPosition.x));
    file->Write<float>(static_cast<float>(Game::instance->playerStartPosition.y));
    file->Write<float>(static_cast<float>(Game::instance->playerStartPosition.z));

    // --- Entities ---
    int entityCount = 0;
    for (IsoEntity* entity : IsoEntity::All())
    {
        if (entity->GetId() > 0) // Ignore player and unknown entities
            entityCount++;
    }
    file->Write<uint32_t>(entityCount);
    for (IsoEntity* entity : IsoEntity::All())
    {
        if (entity->GetId() > 0)
        {
            uint8_t id = static_cast<uint8_t>(entity->GetId());
            file->Write<uint8_t>(id);
            Vector3<fixed12_32> pos = entity->GetIsoPosition();
            file->Write<float>(static_cast<float>(pos.x));
            file->Write<float>(static_cast<float>(pos.y));
            file->Write<float>(static_cast<float>(pos.z));
        }
    }

    File::Close(file);
}




void LoadLevel(const std::string& file_name)
{
    if (file_name == "") return;
    level_file = file_name;
    File* file = File::Open(levels_path+"/"+file_name, FileMode::Read, Endian::BigEndian);
    if (file != nullptr)
    {
        uint8_t width, height, depth;
        file->Read(width);
        file->Read(height);
        file->Read(depth);
        Game::instance->tilemap->Resize(width, height, depth);

        // Tout à zéro par défaut
        for (uint8_t y = 0; y < height; ++y)
            for (uint8_t z = 0; z < depth; ++z)
                for (uint8_t x = 0; x < width; ++x)
                    Game::instance->tilemap->SetTile(0, x, y, z, false);

        // Lecture des paquets
        uint32_t packetCount = 0;
        file->Read<uint32_t>(packetCount);
        for (uint32_t i = 0; i < packetCount; ++i)
        {
            Packet p;
            p.Load(file);

            const uint8_t x0 = std::max<uint8_t>(0, p.sx);
            const uint8_t y0 = std::max<uint8_t>(0, p.sy);
            const uint8_t z0 = std::max<uint8_t>(0, p.sz);
            const uint8_t x1 = std::min<uint8_t>(static_cast<uint8_t>(width),  p.sx + p.wx);
            const uint8_t y1 = std::min<uint8_t>(static_cast<uint8_t>(height), p.sy + p.wy);
            const uint8_t z1 = std::min<uint8_t>(static_cast<uint8_t>(depth),  p.sz + p.wz);

            for (int32_t yy = y0; yy < y1; ++yy)
                for (int32_t zz = z0; zz < z1; ++zz)
                    for (int32_t xx = x0; xx < x1; ++xx)
                        Game::instance->tilemap->SetTile(p.id, static_cast<uint32_t>(xx), static_cast<uint32_t>(yy), static_cast<uint32_t>(zz), false);
        }

        // Player start
        Vector3<float> playerStart;
        file->Read<float>(playerStart.x);
        file->Read<float>(playerStart.y);
        file->Read<float>(playerStart.z);
        Game::instance->playerStartPosition = static_cast<Vector3<fixed12_32>>(playerStart);

        // Entities
        uint32_t entityCount = 0;
        file->Read<uint32_t>(entityCount);
        for (uint32_t i = 0; i < entityCount; ++i)
        {
            uint8_t id = 0;
            file->Read<uint8_t>(id);
            Vector3<float> position;
            file->Read<float>(position.x);
            file->Read<float>(position.y);
            file->Read<float>(position.z);
            Game::instance->SpawnEntity(static_cast<uint32_t>(id), static_cast<Vector3<fixed12_32>>(position), file);
        }
        File::Close(file);
    }
}



void CreateLevel(const std::string& file_name)
{
    if (file_name == "") return;
    level_file = file_name;
    File* file = File::Open(levels_path+"/"+file_name, FileMode::Write, Endian::BigEndian);
    if (file != nullptr)
    {
        const uint8_t depth  = 30;
        const uint8_t width  = 30;
        const uint8_t height = 100;

        // Dimensions
        file->Write<uint8_t>(width);
        file->Write<uint8_t>(height);
        file->Write<uint8_t>(depth);

        // Nombre de paquets (un seul, "Water")
        file->Write<uint32_t>(2);

        // Water
        Packet p;
        p.id = 2;
        p.sx = 0;                    p.sy = 0;                    p.sz = 0;
        p.wx = static_cast<uint8_t>(width);
        p.wy = 1;
        p.wz = static_cast<uint8_t>(depth);
        p.Save(file);
        //Dirt
        p.id = 1;
        p.sx = (static_cast<uint8_t>(width) / 2) - 2;
        p.sy = 0;
        p.sz = (static_cast<uint8_t>(depth) / 2) - 2;
        p.wx = 5;
        p.wy = 1;
        p.wz = 5;
        p.Save(file);

        // Player start
        Vector3<fixed12_32> playerStart(depth/2.0f + 0.5f, 1.0f, width/2.0f + 0.5f);
        file->Write<float>(static_cast<float>(playerStart.x));
        file->Write<float>(static_cast<float>(playerStart.y));
        file->Write<float>(static_cast<float>(playerStart.z));

        // No entity
        file->Write<uint32_t>(0);
        File::Close(file);
    }
}
