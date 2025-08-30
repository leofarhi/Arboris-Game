#include <Particule/Core/System/References/Input.hpp>
#include <Sys/Window.hpp>
#include <Components/Editor.hpp>
#include <Components/Tilemap.hpp>

void Editor::Update()
{
    bool pause = game->IsPaused();
    #if defined(FXCG50)
    if (!pause)
    {
        if (keypressed(KEY_F1))
            currentEditMode = EditMode::Tiles;
        else if (keypressed(KEY_F2))
            currentEditMode = EditMode::Entities;
    }
    #else
    for (Button* btn : buttons)
    {
        btn->visible = !pause;
        btn->interactive = !pause;
    }
    #endif
    if (pause)
        return;
    FreeCam();
    
    if (currentEditMode == EditMode::Tiles)
        EditTilesUpdate();
    else
        EditEntitiesUpdate();
}

static bool ValidClick(const std::vector<Button*>& buttons)
{
    const Inputs::Input<Inputs::Pointer>* mouseInput = GetInput(Inputs::Pointer, "MOUSE");
    if (mouseInput)
    {
        for (Button* btn : buttons)
        {
            if (btn->IsHovered())
                return false;
        }
        Window* window = Window::GetCurrentWindow();
        const int size_box = 36;
        //if mouse in the box
        Inputs::Pointer mousePointer = static_cast<GameWindow*>(Window::GetCurrentWindow())->GetMousePointer();
        
        if (mousePointer.pos.x > window->Width() - size_box - 5 && mousePointer.pos.x < window->Width() - 5 &&
            mousePointer.pos.y > window->Height() / 2 - size_box / 2 && mousePointer.pos.y < window->Height() / 2 + size_box / 2)
        return false;
    }
    return true;
}

void Editor::ApplySide(Tilemap::RaycastHit& hit)
{
    switch (hit.side)
    {
        case Tilemap::RaycastHit::Side::Top:
            hit.position.y += 1;
            break;
        case Tilemap::RaycastHit::Side::InFront:
            hit.position.z -= 1;
            break;
        case Tilemap::RaycastHit::Side::Right:
            hit.position.x += 1;
            break;
        case Tilemap::RaycastHit::Side::Left:
            hit.position.x -= 1;
            break;
        case Tilemap::RaycastHit::Side::Behind:
            hit.position.z += 1;
            break;
    }
}

void Editor::FreeCam()
{
    if (GetInput(Inputs::Button, "VIEW_CHANGE")->IsDown())
    {
        Window* window = Window::GetCurrentWindow();
        Vector2<int> middleScreen(window->Width()/2, window->Height()/2);
        Tilemap::RaycastHit hit = game->tilemap->Raycast(middleScreen);
        Tilemap::SetRotation(Tilemap::GetRotation() + 1);
        if (hit.hit)
        {
            Vector3<fixed12_32> projectedPos = game->tilemap->IsoToPlane(hit.position);
            Camera::main->gameObject.transform.position = Vector3<fixed12_32>(
                (-window->Width() / 2) + fixed12_32(projectedPos.x) + 16,
                (window->Height() / 2) + fixed12_32(-projectedPos.y) - 16,
                0
            );
        }
    }
    
    fixed12_32 dt    = fixed12_32(static_cast<int>(App::instance->time.DeltaTime())) / 1000000;
    fixed12_32 speed = fixed12_32(100) * dt;
    if (GetInput(Inputs::Button, "UP")->IsPressed())
    {
        Camera::main->gameObject.transform.position.y += speed;
        if (fixed12_32(Camera::main->gameObject.transform.position.y) > cameraLimits.top)
            Camera::main->gameObject.transform.position.y = cameraLimits.top;
    }

    if (GetInput(Inputs::Button, "DOWN")->IsPressed())
    {
        Camera::main->gameObject.transform.position.y -= speed;
        if (fixed12_32(Camera::main->gameObject.transform.position.y) < cameraLimits.bottom)
            Camera::main->gameObject.transform.position.y = cameraLimits.bottom;
    }

    if (GetInput(Inputs::Button, "LEFT")->IsPressed())
    {
        Camera::main->gameObject.transform.position.x -= speed;
        if (fixed12_32(Camera::main->gameObject.transform.position.x) < cameraLimits.left)
            Camera::main->gameObject.transform.position.x = cameraLimits.left;
    }

    if (GetInput(Inputs::Button, "RIGHT")->IsPressed())
    {
        Camera::main->gameObject.transform.position.x += speed;
        if (fixed12_32(Camera::main->gameObject.transform.position.x) > cameraLimits.right)
            Camera::main->gameObject.transform.position.x = cameraLimits.right;
    }
}

void Editor::EditEntitiesUpdate()
{
    Inputs::Pointer mousePointer = static_cast<GameWindow*>(Window::GetCurrentWindow())->GetMousePointer();
    Tilemap* tilemap = game->tilemap;

    if (mousePointer.scroll.y > 0)
        entityId_slc++;
    else if (mousePointer.scroll.y < 0)
        entityId_slc--;

    if (entityId_slc < 0) entityId_slc = maxEntitySprites - 1;
    if (entityId_slc >= maxEntitySprites) entityId_slc = 0;

    if (!(mousePointer.buttons[(int)Inputs::PointerButton::Left].down || mousePointer.buttons[(int)Inputs::PointerButton::Right].down))
        return;

    if (!ValidClick(buttons))
        return;

    Tilemap::RaycastHit hit = tilemap->Raycast(mousePointer.pos);
    uint32_t idTileR = tilemap->ToIndexRot(hit.position.x, hit.position.y, hit.position.z);
    Tilemap::RaycastEntityHit entityHit = tilemap->RaycastEntity(mousePointer.pos);
    if (entityHit.hit && hit.hit)
    {
        if (entityHit.index < idTileR)
            entityHit.hit = false; // l’entité est cachée derrière la tuile
        else
            hit.hit = false; // l’entité est devant la tuile
    }
    if (hit.hit)
    {
        ApplySide(hit);
        auto allEntities = IsoEntity::All();
        for (auto& entity : allEntities)
        {
            if (!entity->gameObject.activeInHierarchy()) continue;

            //floor position
            Vector3<fixed12_32> isoPosF = entity->GetIsoPosition();
            Vector3<int> isoPos = Vector3<int>(
                static_cast<int>(isoPosF.x.floor()),
                static_cast<int>(isoPosF.y.floor()),
                static_cast<int>(isoPosF.z.floor())
            );
            // Check if the entity is at the hit position
            if (isoPos == hit.position)
            {
                hit.hit = false; // on ne place pas d’entité sur une autre
                entityHit.hit = true;
                entityHit.e = entity;
                entityHit.index = tilemap->ToIndexRot(hit.position.x, hit.position.y, hit.position.z);
            }
        }
        if (tilemap->GetTile(hit.position.x, hit.position.y, hit.position.z) != 0 || (hit.position.y == 0 || hit.position.x == 0 || hit.position.z == 0 || hit.position.x == game->tilemap->Width() - 1 || hit.position.z == game->tilemap->Depth() - 1))
        {
            hit.hit = false; // on ne place pas d’entité dans une tuile
            entityHit.hit = false;
        }
    }
    //if (entityHit.hit)
    //    std::cout << "Hit entity id: " << entityHit.e->GetId() << " at index: " << entityHit.index << std::endl;
    if (mousePointer.buttons[(int)Inputs::PointerButton::Left].down)
    {
        if (hit.hit)
        {
            Vector3<fixed12_32> isoPos = Vector3<fixed12_32>(hit.position.x + 0.5f, hit.position.y, hit.position.z + 0.5f);
            if (entityId_slc == 0)
            {
                game->playerStartPosition = isoPos;
                startEntity->SetIsoPosition(isoPos);
            }
            else if (entityId_slc == 1)
                game->SpawnWateringCan(isoPos);
            else if (entityId_slc == 2)
                game->SpawnSeed(isoPos);
            else if (entityId_slc == 3)
                game->SpawnSlime(isoPos);
        }
    }
    else if (mousePointer.buttons[(int)Inputs::PointerButton::Right].down)
    {
        if (entityHit.hit)
        {
            if (entityHit.e->GetId() > 0)
                Component::Destroy(&entityHit.e->gameObject);
        }
    }
    
}

void Editor::EditTilesUpdate()
{
    Tilemap* tilemap = game->tilemap;
    Inputs::Pointer mousePointer = static_cast<GameWindow*>(Window::GetCurrentWindow())->GetMousePointer();
    if (mousePointer.scroll.y > 0)
        this->blockId_slc++;
    else if (mousePointer.scroll.y < 0)
        this->blockId_slc--;

    if (this->blockId_slc < 1) this->blockId_slc = tilemap->AvailableBlockCount();
    if (this->blockId_slc > tilemap->AvailableBlockCount()) this->blockId_slc = 1;

    if (!ValidClick(buttons))
        return;    

    if (mousePointer.buttons[(int)Inputs::PointerButton::Left].down)
    {
        Tilemap::RaycastHit hit = tilemap->Raycast(mousePointer.pos);
        ApplySide(hit);
        if (hit.hit && !(hit.position.x == 0 || hit.position.z == 0 || hit.position.x == game->tilemap->Width() - 1 || hit.position.z == game->tilemap->Depth() - 1))
        {
            //Place Block
            if (tilemap->GetTile(hit.position.x, hit.position.y, hit.position.z) == 0)
                tilemap->SetTile(this->blockId_slc, hit.position.x, hit.position.y, hit.position.z, true);
        }
    }

    if (mousePointer.buttons[(int)Inputs::PointerButton::Right].down)
    {
        Tilemap::RaycastHit hit = tilemap->Raycast(mousePointer.pos);
        if (hit.hit && hit.position.y != 0)
        {
            // Remove Block
            tilemap->SetTile(0, hit.position.x, hit.position.y, hit.position.z, true);
        }
    }

    if (mousePointer.buttons[(int)Inputs::PointerButton::Middle].down)
    {
        Tilemap::RaycastHit hit = tilemap->Raycast(mousePointer.pos);
        if (hit.hit 
            && !(hit.position.y == 0 && (hit.position.x == 0 || hit.position.z == 0 || hit.position.x == game->tilemap->Width() - 1 || hit.position.z == game->tilemap->Depth() - 1))
        )
        {
            // Replace Block
            tilemap->SetTile(this->blockId_slc, hit.position.x, hit.position.y, hit.position.z, true);
        }
    }
}