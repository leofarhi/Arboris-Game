#include <Sys/Window.hpp>
#include <Particule/Core/System/References/Resource.hpp>
#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

#include <Components/Tilemap.hpp>
#include <Components/Entities/Player.hpp>
#include <Components/IsoEntity.hpp>
#include <Components/MainMenu.hpp>
#include <Components/Game.hpp>
#include <Components/Editor.hpp>
#include <Components/LevelClear.hpp>
#include <Components/GameOver.hpp>

#include <Sys/Settings.hpp>
#include <Sys/Level.hpp>

static void MainMenuScene(Scene& scene)
{
    scene.skybox = Skybox(Color::Alpha, Color::Alpha);
    GameObject* gm_cam = scene.EmplaceGameObject<GameObject>("MainCamera");
    gm_cam->AddComponent<Camera>();
    GameObject* gm_map = scene.EmplaceGameObject<GameObject>("Map");
    gm_map->transform.localPosition = Vector3<fixed12_32>(0, 0, 0);
    Tilemap* tilemap = gm_map->AddComponent<Tilemap>(30, 30, 1);
    tilemap->SetTilesheet(
        Asset<Texture>(GetResourceID("assets/map/tilesheet.png")),
        Vector2<int>(32, 32), // tilesize
        Vector2<int>(16, 8)    // steps
    );
    Window* window = App::GetMainWindow();
    gm_cam->transform.position = tilemap->IsoToPlane(Vector3<int>(tilemap->Width() / 2, 0, tilemap->Depth() / 2));
    gm_cam->transform.position += Vector3<fixed12_32>(-window->Width() / 2, window->Height() / 2, 0);

    GameObject* gm_menu = scene.EmplaceGameObject<GameObject>("MainMenu");
    gm_menu->AddComponent<MainMenu>(tilemap, GetResourceID("assets/fonts/Frozito.ttf"), GetResourceID("assets/fonts/Fantaisieartistique.ttf"), GetResourceID("assets/fonts/Nineteen.ttf"));
}

static void GameScene(Scene& scene)
{
    if (Settings::Instance().skyType == SkyType::ColorGradient)
        scene.skybox = Skybox(Color::Cyan, Color(220, 160, 255, 255));
    else
        scene.skybox = Skybox(Color::Cyan, Color::Cyan);
    GameObject* gm_cam = scene.EmplaceGameObject<GameObject>("MainCamera");
    gm_cam->AddComponent<Camera>();

    GameObject* gm_map = scene.EmplaceGameObject<GameObject>("Map");
    gm_map->transform.localPosition = Vector3<fixed12_32>(0, 0, 0);
    Tilemap* tilemap = gm_map->AddComponent<Tilemap>(1, 1, 1);
    tilemap->SetTilesheet(
        Asset<Texture>(GetResourceID("assets/map/tilesheet.png")),
        Vector2<int>(32, 32), // tilesize
        Vector2<int>(16, 8)    // steps
    );

    GameObject* gm_game = scene.EmplaceGameObject<GameObject>("GameManager");
    Game* game = gm_game->AddComponent<Game>(
        tilemap,
        GetResourceID("assets/entities/objectifs.png:icon_watering_can"),
        GetResourceID("assets/entities/objectifs.png:icon_seed"),
        GetResourceID("assets/fonts/Nineteen.ttf")
    );
    LoadLevel(level_file);
}

static void GameEditor(Scene& scene)
{
    GameScene(scene);
    GameObject* gm_editor = scene.EmplaceGameObject<GameObject>("Editor");
    gm_editor->AddComponent<Editor>(Game::instance);
}

static void GameClear(Scene& scene)
{
    scene.skybox = Skybox(Color::Alpha, Color::Alpha);
    GameObject* gm_cam = scene.EmplaceGameObject<GameObject>("MainCamera");
    gm_cam->AddComponent<Camera>();
    GameObject* gm_clear = scene.EmplaceGameObject<GameObject>("LevelClear");
    gm_clear->AddComponent<LevelClear>();
}

static void GameOverScene(Scene& scene)
{
    scene.skybox = Skybox(Color::Alpha, Color::Alpha);
    GameObject* gm_cam = scene.EmplaceGameObject<GameObject>("MainCamera");
    gm_cam->AddComponent<Camera>();
    GameObject* gm_over = scene.EmplaceGameObject<GameObject>("GameOver");
    gm_over->AddComponent<GameOver>();
}

inline void InitializeScenes(SceneManager* sceneManager)
{
    sceneManager->AddScene("MainMenu",MainMenuScene);
    sceneManager->AddScene("GameScene",GameScene);
    sceneManager->AddScene("GameEditor",GameEditor);
    sceneManager->AddScene("GameClear",GameClear);
    sceneManager->AddScene("GameOver",GameOverScene);
}

int MainApp(App* app, int argc, char* argv[])
{
    Settings::LoadSettings();
    (void)argc; (void)argv;
    GameWindow* game = new GameWindow(396*2, 224*2, "Game");
    InitializeScenes(&game->sceneManager);
    game->SetResizable(true);
    app->AddWindow(game);
    return EXIT_SUCCESS;
}