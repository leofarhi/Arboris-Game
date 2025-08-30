#pragma once

#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Particule/Core/System/References/Resource.hpp>

#include "Game.hpp"
#include <Sys/Style.hpp>
#include <Sys/Level.hpp>

#include <iostream>
#include <vector>

using namespace Particule::Core;
using namespace Particule::Engine;

struct CameraLimits
{
    fixed12_32 left;
    fixed12_32 right;
    fixed12_32 top;
    fixed12_32 bottom;

    CameraLimits() : left(0), right(0), top(0), bottom(0) {}
    CameraLimits(fixed12_32 left, fixed12_32 right, fixed12_32 top, fixed12_32 bottom)
        : left(left), right(right), top(top), bottom(bottom) {}
};


class Editor : public Component
{
private:
    enum class EditMode
    {
        Tiles,
        Entities
    };
    Game* game;
    EditMode currentEditMode;
    Asset<Sprite> flag_start;
    IsoEntity* startEntity = nullptr;
    CameraLimits cameraLimits;
    std::vector<Button*> buttons;

    static const int maxEntitySprites = 4;
    Sprite entity_sprites[maxEntitySprites];

    void EditTilesUpdate();
    void EditEntitiesUpdate();
    void ApplySide(Tilemap::RaycastHit& hit);
    void FreeCam();
public:
    
    int blockId_slc;
    int entityId_slc;

    Editor(GameObject& gameObject, Game* game) : Component(gameObject),
    game(game), currentEditMode(EditMode::Tiles), blockId_slc(1), entityId_slc(0), buttons(0)
    {
        flag_start = Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:flag_start"));
        entity_sprites[0] = *(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:flag_start")).Get());
        entity_sprites[1] = *(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:watering_can")).Get());
        entity_sprites[2] = *(Asset<Sprite>(GetResourceID("assets/entities/objectifs.png:seed")).Get());
        auto temp = Asset<Sprite>(GetResourceID("assets/entities/monsters.png:slime"));
        entity_sprites[3] = Sprite(temp.Get()->GetAssetTexture(), Rect(0, 0, 32, 32));
    }

    void Start() override
    {
        GameObject* gm_start = this->gameObject.GetScene()->EmplaceGameObject<GameObject>("StartFlag");
        startEntity = gm_start->AddComponent<IsoEntity>();
        startEntity->SetSprite(flag_start, Vector2<int>(8, 0));
        startEntity->SetIsoPosition(game->playerStartPosition);
        startEntity->SetId(-1);
        game->SetEditing(true);
        Window* window = Window::GetCurrentWindow();
        cameraLimits.left = game->tilemap->IsoToPlane(Vector3<int>(0, 0, 0)).x - (window->Width()/2);
        cameraLimits.right = game->tilemap->IsoToPlane(Vector3<int>(game->tilemap->Width() - 1, 0, game->tilemap->Depth() - 1)).x - (window->Width()/2);
        cameraLimits.top = -game->tilemap->IsoToPlane(Vector3<int>(0, game->tilemap->Height() - 1, game->tilemap->Depth() - 1)).y + (window->Height()/2);
        cameraLimits.bottom = -game->tilemap->IsoToPlane(Vector3<int>(game->tilemap->Width() - 1, 0, 0)).y + (window->Height()/2);
        Vector3<fixed12_32> projectedPos = startEntity->GetProjectedPosition(Vector2<int>(16, 8));
        Camera::main->gameObject.transform.position = Vector3<fixed12_32>(
            (-window->Width() / 2) + fixed12_32(projectedPos.x) + 16,
            (window->Height() / 2) + fixed12_32(-projectedPos.y) - 16,
            0
        );


        const std::string tile_text = "Block";
        const Vector2<int> back_size = game->font->GetTextSize(tile_text, 8);
        const std::string entity_text = "Entité";
        const Vector2<int> create_size = game->font->GetTextSize(entity_text, 8);
        const int space_btn = 32;

        Button* tile_btn = new Button(tile_text,
            (window->Width() - (back_size.x + create_size.x + space_btn)) / 2,
            10,
            back_size.x, back_size.y);
        tile_btn->SetDrawCallback([this](Button& btn) {
            Color color = (this->currentEditMode == EditMode::Tiles) ? Color::White : Color::Green;
            ButtonTextWithOutline(game->font.Get(), btn.text, btn.rect.x, btn.rect.y,
                                    color, Color::Black, 8, 1, btn.IsHovered());
        });
        tile_btn->SetClickCallback([this](Button& btn) {
            this->currentEditMode = EditMode::Tiles;
        });
        buttons.push_back(tile_btn);

        
        Button* entity_btn = new Button(entity_text,
            (window->Width() - (back_size.x + create_size.x + space_btn)) / 2 + back_size.x + space_btn,
            10,
            create_size.x, create_size.y);
        entity_btn->SetDrawCallback([this](Button& btn) {
            Color color = (this->currentEditMode == EditMode::Entities) ? Color::White : Color::Green;
            ButtonTextWithOutline(game->font.Get(), btn.text, btn.rect.x, btn.rect.y,
                                    color, Color::Black, 8, 1, btn.IsHovered());
        });
        entity_btn->SetClickCallback([this](Button& btn) {
            this->currentEditMode = EditMode::Entities;
        });
        buttons.push_back(entity_btn);

        #if defined(FXCG50)
            tile_btn->interactive = false;
            entity_btn->interactive = false;
        #endif
    }

    void Update() override;

    void OnDestroy() override
    {
        SaveLevel(level_file);
    }

    void OnRenderImage(Camera* camera) override
    {
        if (game->IsPaused())
            return;

        Window* window = Window::GetCurrentWindow();
        const int size_box = 36;
        ButtonBox(window->Width() - size_box - 5, window->Height() / 2 - size_box / 2, size_box, size_box);
        if (currentEditMode == EditMode::Tiles)
        {
            //draw tile
            Sprite tileSprite = game->tilemap->GetTileSprite(blockId_slc);
            tileSprite.Draw(window->Width() - size_box - 5 + 2, window->Height() / 2 - tileSprite.GetRect().h / 2);
            //print id :
            const std::string text = std::to_string(blockId_slc);
            const Vector2<int> size_box_text = game->font->GetTextSize(text, 8);
            DrawTextWithOutline(game->font.Get(), text, window->Width() - size_box/2 - 5 - size_box_text.x/2, window->Height() / 2 + size_box/2 + 2,
                                    Color::White, Color::Black, 8, 1);
        }
        else if (currentEditMode == EditMode::Entities)
        {
            //draw entity
            if (entityId_slc >= 0 && entityId_slc < maxEntitySprites)
            {
                Sprite entitySprite = entity_sprites[entityId_slc];
                entitySprite.Draw(window->Width() - size_box - 5 + 2, window->Height() / 2 - entitySprite.GetRect().h / 2);
                //print id :
                const std::string text = std::to_string(entityId_slc);
                const Vector2<int> size_box_text = game->font->GetTextSize(text, 8);
                DrawTextWithOutline(game->font.Get(), text, window->Width() - size_box/2 - 5 - size_box_text.x/2, window->Height() / 2 + size_box/2 + 2,
                                    Color::White, Color::Black, 8, 1);
            }
        }

        for (Button* btn : buttons)
            btn->Draw();

        #if defined(FXCG50)
        Inputs::Pointer mousePointer = static_cast<GameWindow*>(Window::GetCurrentWindow())->GetMousePointer();
        Vector2<int> mousePos = mousePointer.pos;
        //DrawLine(mousePos.x, mousePos.y-1, mousePos.x, mousePos.y +1, Color::White);
        //DrawLine(mousePos.x-1, mousePos.y, mousePos.x + 1, mousePos.y, Color::White);
        DrawRectFilled(mousePos.x - 2, mousePos.y - 4, 4, 8, Color::White);
        DrawRectFilled(mousePos.x - 4, mousePos.y - 2, 8, 4, Color::White);
        #endif
    }
};