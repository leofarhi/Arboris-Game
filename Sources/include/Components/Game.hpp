#pragma once

#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Core/System/References/Resource.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include "Tilemap.hpp"
#include "IsoEntity.hpp"
#include "Entities/Player.hpp"
#include "Entities/Monsters/Slime.hpp"
#include <Sys/Style.hpp>
#include <Sys/Button.hpp>
#include <Sys/Settings.hpp>
#include <Sys/Avatar.hpp>

#include <iostream>
#include <vector>
#include <string>

using namespace Particule::Core;
using namespace Particule::Engine;

inline void _text(int x, int y, Color color, const char* text)
{
    (void)x; (void)y; (void)color; (void)text;
    #if defined(FXCG50)
        #if defined(AZUR_BEGIN_DECLS)
        azrp_text(x, y, color.Raw(), text);
        #else
        dtext(x, y, color.Raw(), text);
        #endif
    #endif
}

static void SetupTilemap(Tilemap* tilemap)
{
    //inline void SetFlags(             alpha,   walkable, stepStair, damage, interactive, crossable)
    tilemap->GetTileConfig(1)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(2)->SetFlags(false,   false,    false,     true,   false,       false);
    tilemap->GetTileConfig(3)->SetFlags(false,   true,     true,      false,  true,        false);
    tilemap->GetTileConfig(4)->SetFlags(false,   true,     true,      false,  true,        false);
    tilemap->GetTileConfig(5)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(6)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(7)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(8)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(9)->SetFlags(false,   true,     true,      false,  false,       false);
    tilemap->GetTileConfig(10)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(11)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(12)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(13)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(14)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(15)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(16)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(17)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(18)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(19)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(20)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(21)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(22)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(23)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(24)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(25)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(26)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(27)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(28)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(29)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(30)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(31)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(32)->SetFlags(true,   true,     true,      false,  false,       true);
    tilemap->GetTileConfig(33)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(34)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(35)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(36)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(37)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(38)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(39)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(40)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(41)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(42)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(43)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(44)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(45)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(46)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(47)->SetFlags(true,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(48)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(49)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(50)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(51)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(52)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(53)->SetFlags(true,   false,    false,     false,  false,       false);
    tilemap->GetTileConfig(54)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(55)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(56)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(57)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(58)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(59)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(60)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(61)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(62)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(63)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(64)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(65)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(66)->SetFlags(false,  false,    false,     false,  false,       false);
    tilemap->GetTileConfig(67)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(68)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(69)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(70)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(71)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(72)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(73)->SetFlags(false,  true,     true,      false,  false,       false);
    tilemap->GetTileConfig(74)->SetFlags(false,  true,     true,      false,  false,       false);

    //inline void SetFlags(             alpha,   walkable, stepStair, damage, interactive, crossable)
    tilemap->GetTileConfig(75)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(76)->SetFlags(false,  false,    false,     true,   false,       false);
    tilemap->GetTileConfig(77)->SetFlags(false,  true,     true,      false,  true,        false);
    tilemap->GetTileConfig(78)->SetFlags(false,  true,     true,      false,  false,        false);
    tilemap->GetTileConfig(79)->SetFlags(true,   false,    false,     false,  true,        true);
    tilemap->GetTileConfig(80)->SetFlags(false,  true,     true,      false,  true,        false);

}


class Game : public Component
{
private:
    bool pause;
    bool is_editing;
    std::vector<Button*> pause_buttons;
public:
    static inline Game* instance = nullptr;
    const static int TILE_SEED = 3;
    const static int TILE_WATERING_CAN = 4;
    const static int TILE_TREE = 5;
    const static int TILE_SWITCH_OFF = 77;
    const static int TILE_SWITCH_ON = 78;
    const static int TILE_DOOR_OPEN = 79;
    const static int TILE_DOOR_CLOSED = 80;

    Asset<Sprite> icon_watering_can;
    Asset<Sprite> icon_seed;
    Asset<Font>  font;

    int watering_can;
    int seed;

    bool can_use;

    Tilemap* tilemap;
    std::vector<Vector3<int>> interactive_tiles;
    int endtile_count;
    std::vector<IsoEntity*> wateringCanEntities;
    std::vector<IsoEntity*> seedEntities;
    Vector3<fixed12_32> playerStartPosition;
    Player* player;

    Game(GameObject& gameObject,Tilemap* tilemap , uint32_t icon_watering_can_id, uint32_t icon_seed_id, uint32_t font_id) : Component(gameObject),
    icon_watering_can(icon_watering_can_id), icon_seed(icon_seed_id), font(font_id),
    pause(false),is_editing(false), pause_buttons(4),
    watering_can(0), seed(0), can_use(false),
    tilemap(tilemap),
    interactive_tiles(0), endtile_count(0), wateringCanEntities(0), seedEntities(0), playerStartPosition(0, 1, 0), player(nullptr)
    {
        instance = this;
    }

    ~Game()
    {
        Button::ClearAllButtons();
        instance = nullptr;
    }

    void Awake() override
    {
        Button::ClearAllButtons();
    }

    void Start() override
    {
        SetupTilemap(tilemap);
        Window* window = Window::GetCurrentWindow();
        Tilemap::SetRotation(0);
        SpawnPlayer(playerStartPosition);

        //parcourrir toute la map et detecter TILE_SEED et TILE_WATERING_CAN
        for (int x = 0; x < tilemap->Width(); x++)
        {
            for (int z = 0; z < tilemap->Depth(); z++)
            {
                for (int y = 0; y < tilemap->Height(); y++)
                {
                    uint8_t id = tilemap->GetTile(x, y, z);
                    if (id != 0 && tilemap->GetTileConfig(id)->IsInteractive())
                        interactive_tiles.push_back(Vector3<int>(x, y, z));
                    if (id == TILE_SEED || id == TILE_WATERING_CAN)
                        endtile_count++;
                }
            }
        }
        std::string pause_text[] = {"Reprendre", "Recommencer", "Editer", "Quitter"};
        for (size_t i = 0; i < pause_buttons.size(); i++)
        {
            Vector2<int> size = font->GetTextSize(pause_text[i], 8);
            pause_buttons[i] = new Button(pause_text[i],  // Texte du bouton
                (window->Width() - size.x) / 2,
                (window->Height() - (size.y + 12) * pause_buttons.size()) / 2 + i * (size.y + 12),
                size.x, size.y);
            pause_buttons[i]->visible = false;
            pause_buttons[i]->interactive = false;
            pause_buttons[i]->SetDrawCallback([this, i](Button& btn) {
                ButtonTextWithOutline(font.Get(), btn.text, btn.rect.x, btn.rect.y, Color::Green, Color::Black, 8, 1, btn.IsHovered());
            });
            pause_buttons[i]->SetClickCallback([this, i](Button& btn){
                if (i == 0) //Reprendre
                {
                    SetPaused(false);
                }
                else if (i == 1) //Recommencer
                    SceneManager::sceneManager->ChangeScene("GameScene");
                else if (i == 2) //Editer
                    SceneManager::sceneManager->ChangeScene("GameEditor");
                else if (i == 3) //Quitter
                    SceneManager::sceneManager->ChangeScene("MainMenu");
            });
        }
    }

    void Update() override
    {
        if (GetInput(Inputs::Button, "PAUSE")->IsDown())
            SetPaused(!pause);
        if (pause || is_editing)
            return;

        if (endtile_count <= 0)
        {
            SceneManager::sceneManager->ChangeScene("GameClear");
            return;
        }
        //calcule de distance entre le joueur et les objectifs
        IsoEntity* isoEntity = player->isoEntity;
        for (size_t i = 0; i < wateringCanEntities.size(); i++)
        {
            IsoEntity* wateringCan = wateringCanEntities[i];
            Vector3<fixed12_32> temp = (isoEntity->GetIsoPosition() - wateringCan->GetIsoPosition());
            fixed12_32 distance = fixed12_32::sqrt(temp.x * temp.x + temp.y * temp.y + temp.z * temp.z);
            if (distance < fixed12_32(0.5))
            {
                watering_can++;
                Component::Destroy(&wateringCan->gameObject);
                //retirer de wateringCanEntities
                wateringCanEntities.erase(wateringCanEntities.begin() + i);
                i--;
            }
        }
        for (size_t i = 0; i < seedEntities.size(); i++)
        {
            IsoEntity* seedE = seedEntities[i];
            Vector3<fixed12_32> temp = (isoEntity->GetIsoPosition() - seedE->GetIsoPosition());
            fixed12_32 distance = fixed12_32::sqrt(temp.x * temp.x + temp.y * temp.y + temp.z * temp.z);
            if (distance < fixed12_32(0.5))
            {
                seed++;
                Component::Destroy(&seedE->gameObject);
                //retirer de seedEntities
                seedEntities.erase(seedEntities.begin() + i);
                i--;
            }
        }
        //calcule de distance entre le joueur et les interactive_tiles
        can_use = false;
        for (size_t i = 0; i < interactive_tiles.size(); i++)
        {
            uint8_t id = tilemap->GetTile(interactive_tiles[i].x, interactive_tiles[i].y, interactive_tiles[i].z);
            Vector3<fixed12_32> temp = (isoEntity->GetIsoPosition() - (static_cast<Vector3<fixed12_32>>(interactive_tiles[i]) + Vector3<fixed12_32>(0.5f, 0.5f, 0.5f)));
            fixed12_32 distance = fixed12_32::sqrt(temp.x * temp.x + temp.y * temp.y + temp.z * temp.z);
            if (distance < fixed12_32(1))
            {
                if (id == TILE_WATERING_CAN && watering_can > 0)
                {
                    const Inputs::Input<Inputs::Button>* useItemButton = GetInput(Inputs::Button, "USE_ITEM");
                    if (useItemButton->IsDown())
                    {
                        watering_can--;
                        tilemap->SetTile(TILE_TREE, interactive_tiles[i].x, interactive_tiles[i].y, interactive_tiles[i].z);
                        SpawnTree(static_cast<Vector3<fixed12_32>>(interactive_tiles[i]) + Vector3<fixed12_32>(0.5f, 1.5f, 0.5f));
                        interactive_tiles.erase(interactive_tiles.begin() + i);
                        i--;
                        endtile_count--;
                    }
                    else
                        can_use = true;
                }
                else if (id == TILE_SEED && seed > 0)
                {
                    const Inputs::Input<Inputs::Button>* useItemButton = GetInput(Inputs::Button, "USE_ITEM");
                    if (useItemButton->IsDown())
                    {
                        seed--;
                        tilemap->SetTile(TILE_WATERING_CAN, interactive_tiles[i].x, interactive_tiles[i].y, interactive_tiles[i].z);
                    }
                    else
                        can_use = true;
                }
                else if (id == TILE_SWITCH_OFF)
                {
                    const Inputs::Input<Inputs::Button>* useItemButton = GetInput(Inputs::Button, "USE_ITEM");
                    if (useItemButton->IsDown())
                    {
                        tilemap->SetTile(TILE_SWITCH_ON, interactive_tiles[i].x, interactive_tiles[i].y, interactive_tiles[i].z);
                        //inverse toutes les portes
                        for (int x = 0; x < tilemap->Width(); x++)
                        {
                            for (int z = 0; z < tilemap->Depth(); z++)
                            {
                                for (int y = 0; y < tilemap->Height(); y++)
                                {
                                    uint8_t id = tilemap->GetTile(x, y, z);
                                    if (id == TILE_DOOR_CLOSED)
                                        tilemap->SetTile(TILE_DOOR_OPEN, x, y, z);
                                    else if (id == TILE_DOOR_OPEN)
                                        tilemap->SetTile(TILE_DOOR_CLOSED, x, y, z);
                                }
                            }
                        }
                        interactive_tiles.erase(interactive_tiles.begin() + i);
                        i--;
                    }
                    else
                        can_use = true;
                }
            }
        }
    }

    void OnRenderImage(Camera* camera) override
    {
        (void)camera;
        if (pause)
            RenderPauseMenu();
        else if (!is_editing)
            RenderGameGUI();
        #if defined(FXCG50)
            std::string str = std::to_string(App::instance->FPS());
            _text(DWIDTH-32,0, Color::White, str.c_str());
        #endif
    }

    void RenderGameGUI()
    {
        // Affichage des objectifs
        icon_watering_can->DrawScaled(4, 4, fixed12_32(0.5), fixed12_32(0.5));
        DrawTextWithOutline(font.Get(), "x" + std::to_string(watering_can), 4 + 16, 4, Color::White, Color::Black, 8, 1);
        icon_seed->DrawScaled(4, 4 + 16, fixed12_32(0.5), fixed12_32(0.5));
        DrawTextWithOutline(font.Get(), "x" + std::to_string(seed), 4 + 16, 4 + 16, Color::White, Color::Black, 8, 1);

        if (can_use)
        {
            const Inputs::Input<Inputs::Button>* useItemButton = GetInput(Inputs::Button, "USE_ITEM");
            const std::string text = "- Pressez ["+useItemButton->GetKeyName()+"] -";
            Vector2<int> size = font->GetTextSize(text, 8);
            Window* window = Window::GetCurrentWindow();
            DrawTextWithOutline(font.Get(), text, (window->Width() - size.x) / 2, window->Height() - size.y - 4, Color::White, Color::Black, 8, 1);
        }
    }

    void RenderPauseMenu()
    {
        Window* window = Window::GetCurrentWindow();
        ButtonBox(window->Width() / 2 - 75, window->Height() / 2 - 56, 150, 100);
        for (size_t i = 0; i < pause_buttons.size(); i++)
        {
            Button* button = pause_buttons[i];
            button->Draw();
        }
    }

    inline bool IsPaused() const { return pause; }
    inline void SetPaused(bool p) {
        pause = p;
        for (size_t i = 0; i < pause_buttons.size(); i++)
        {
            pause_buttons[i]->visible = p;
            pause_buttons[i]->interactive = p;
        }
        player->gameObject.SetActive(!p && !is_editing);
    }

    inline bool IsEditing() const { return is_editing; }
    inline void SetEditing(bool e) {
        is_editing = e;
        player->gameObject.SetActive(!e && !pause);
    }







    Player* SpawnPlayer(const Vector3<fixed12_32>& position)
    {
        GameObject* gm_player = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("Player");
        Player* player = gm_player->AddComponent<Player>();
        Asset<Sprite> sp = AVATAR_SPRITE[Settings::Instance().avatar_id];
        sp.Load();
        player->SetSpriteSheet(sp);
        IsoEntity* isoEntity = gm_player->AddComponent<IsoEntity>();
        isoEntity->SetIsoPosition(position);
        isoEntity->SetId(0);
        this->player = player;
        return player;
    }

    IsoEntity* SpawnWateringCan(const Vector3<fixed12_32>& position)
    {
        GameObject* gm_watering_can = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("WateringCan");
        IsoEntity* isoEntity = gm_watering_can->AddComponent<IsoEntity>();
        isoEntity->SetSprite(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:watering_can")), Vector2<int>(16-4, 4));
        isoEntity->SetIsoPosition(position);
        isoEntity->SetId(1);
        wateringCanEntities.push_back(isoEntity);
        return isoEntity;
    }

    IsoEntity* SpawnSeed(const Vector3<fixed12_32>& position)
    {
        GameObject* gm_seed = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("Seed");
        IsoEntity* isoEntity = gm_seed->AddComponent<IsoEntity>();
        isoEntity->SetSprite(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:seed")), Vector2<int>(16, 4));
        isoEntity->SetIsoPosition(position);
        isoEntity->SetId(2);
        seedEntities.push_back(isoEntity);
        return isoEntity;
    }

    IsoEntity* SpawnTree(const Vector3<fixed12_32>& position)
    {
        GameObject* gm_tree = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("Tree");
        IsoEntity* isoEntity = gm_tree->AddComponent<IsoEntity>();
        isoEntity->SetSprite(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:tree")), Vector2<int>(16, 4));
        isoEntity->SetIsoPosition(position);
        isoEntity->SetId(-1);//-1 pour les entiés qu'on s'occupent pas
        return isoEntity;
    }

    Slime* SpawnSlime(const Vector3<fixed12_32>& position)
    {
        GameObject* gm_slime = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("Slime");
        IsoEntity* isoEntity = gm_slime->AddComponent<IsoEntity>();
        Slime* slime = gm_slime->AddComponent<Slime>(isoEntity);
        slime->SetSpriteSheet(Asset<Sprite>(GetResourceID("assets/entities/monsters.png:slime")));
        isoEntity->SetIsoPosition(position);
        isoEntity->SetId(3);
        return slime;
    }

    void SpawnEntity(uint32_t id, const Vector3<fixed12_32>& position, File* file)
    {
        (void)file;
        if (id == 1)
            SpawnWateringCan(position);
        else if (id == 2)
            SpawnSeed(position);
        else if (id == 3)
            SpawnSlime(position);
    }
};