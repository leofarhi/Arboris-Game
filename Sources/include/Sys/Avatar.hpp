#pragma once

#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Core/System/References/Resource.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

static inline const int AVATAR_COUNT = 2; // Nombre total d'avatars disponibles

static inline const Asset<Sprite> AVATAR_SPRITE[AVATAR_COUNT] = {
    Asset<Sprite>(GetResourceID("assets/entities/players.png:1")),
    Asset<Sprite>(GetResourceID("assets/entities/players.png:2"))

};