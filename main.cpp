#include <iostream>

#include "game.h"
#include "audio.h"
#include "gui.h"

int main(int argc, char** argv){
    std::cout << "Arguments: " << argc << std::endl;
    for (int i = 0; i < argc; i++){
        std::cout << i << ": \"" << argv[i] << "\"" << std::endl;
    }

    for (int i = 1; i < argc; i++) {
        std::string cmd(argv[i]);
        if (cmd == "-na") {
            enableAddictingElements = false;
            std::cout <<  "Disabled addicting elements.\n";
        } else if (cmd == "-t") { // testing
            testingMode = true;
            std::cout << "Enabled testing mode.\n";
        }
    }

    cg::WindowSettings settings;
    settings.resizable = false;
    settings.antiAliasing = true;
    settings.windowMode = WINDOW_MODE_WINDOWED_BORDERLESS;
    cg::Initialize("ShootShot", cg::Vec2i(1920, 1080), settings);
    cg::SetFPSLimit(1000);
    cg::SetConfig(CGGL_CONFIG_VSYNC, true);
    cg::SetConfig(CGGL_CONFIG_QUIT_ON_KEY_ESCAPE, false);

    cg::SetBackgroundColor(cg::Color(255,255,255));

    cg::PushPrimaryColor(cg::Color(255, 243, 176));
    cg::PushSecondaryColor(cg::Color(51, 92, 103));

    cg::Font font("Fonts/Roboto.ttf", 45);
    cg::Font smallFont("Fonts/Roboto.ttf", 16);
    cg::Font bigFont("Fonts/Roboto.ttf", 100);
    cg::Font scoreFont("Fonts/ArchivoBlack-Regular.ttf", 200);
    cg::Font styleFont("Fonts/ArchivoBlack-Regular.ttf", 75);
    cg::PushFont(font);

    Player player(cg::GetWindowSize() / 2.f, 100);
    LoadStoreCatalogues(player);

    cg::Texture background("tex/background.png");
    background.SetOrigin(cg::Vec2f(0,0));
    background.SetSize(cg::Vec2f(cg::GetWindowSize()));

    srand(time(NULL));
    GenerateCoin();
    GenerateCoin();

    NewBackgroundColor();

    Highscore playerHighscore{"You", 0, true};

    std::string menuText = "ShootShot!";

    int musicIndex = 0;
    cg::Sound* music[2] = {
        music2Sfx,
        musicSfx
    };

    cg::Play(music2Sfx);

    cg::ToggleMute();

    UpdateSceneChange(SceneMainMenu, false);

    LoadHighscoreProfiles();

    StoreCatalogue* targetStoreCatalogue = nullptr;

    bool spinningLootbox = false;
    FillLootboxes();

    LoadFireballTexture();

    // std::vector<int> rolledRarities(6, 0);

    // int sacrificedRarity = Common;
    // const int rolls = 100000;
    // for (int i = 0; i < rolls; i++){
    //     int rarityRolled = everythingLootbox.Roll(sacrificedRarity);
    //     rolledRarities[rarityRolled]++;
    // }

    // std::cout << std::format("Rolled {} times while sacrificing {}.\nCommon: {}x\nRare: {}x\nEpic: {}x\nLegendary: {}x\nMythical: {}x\nHeavenly: {}x",
    //     rolls, rarityNames[sacrificedRarity], rolledRarities[0], rolledRarities[1], rolledRarities[2], rolledRarities[3], rolledRarities[4], rolledRarities[5]) << std::endl;

    while (cg::WindowIsOpen()){
        cg::NewFrame();

        // Funny bunny
        if (scene == SceneDogCheck){
            cg::PushPrimaryColor(cg::Color(0,0,0));
            cg::Rectangle(cg::Vec2f(0,0), cg::Vec2f(cg::GetWindowSize()), FLAG_NO_BORDER);
            cg::Vec2f size = cg::Vec2f(cg::GetWindowHeight(), cg::GetWindowHeight()) / 4.f;
            cg::Draw(*characterStore.textures[CIDAga], cg::Vec2f(cg::GetWindowSize()) / 2.f - size / 2.f, size);
            cg::Draw();
            cg::PopStyle();
            continue;
        }

        if (!cg::IsPlaying(music[musicIndex])){
            std::cout << "Music number " << musicIndex << " is finished. Playing next song.\n";
            musicIndex = (++musicIndex) % 2;
            cg::Play(music[musicIndex]);
        }

        background.SetTint(backgroundTint);
        cg::Draw(background);

        backgroundInverseColor = cg::Color(255 - backgroundTint.r, 255 - backgroundTint.g, 255 - backgroundTint.b);
        if (scene == SceneMainMenu || scene == SceneStore){
            cg::PushPrimaryColor(backgroundInverseColor);
            cg::Text("Money: $" + std::to_string(money), cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() * 0.95f), FLAG_CENTERED);
            cg::PopStyle();
        }

        if (scene != SceneGame && cg::GetMouseButtonDown(MOUSE_BUTTON_LEFT)){
            cg::Play(clickSfx, 10.f);
        }

        if (scene == SceneGame){
            cg::PushFont(scoreFont);
            std::string scoreText = std::to_string(score);
            cg::PushPrimaryColor(cg::Color(128,128,128,128));
            cg::Text(scoreText, cg::Vec2f(cg::GetWindowSize() / 2.f) - cg::MeasureText(scoreText) / 2.f);
            cg::PopStyle();
            cg::PopFont();

            player.Update();
            UpdateCoins(player);

            cg::PushFont(bigFont);
            UpdateFireballs(player);
            cg::PopFont();
        } else {
            player.pos = cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() * 0.825f);
            if (scene != SceneStore) player.SetScale(1.f);
        }

        DrawCoins(player.GetCurrentCharacter()->id == CIDVerity);
        DrawStylePointTexts(&styleFont);
        player.Draw();

        if (scene == SceneStore){
            player.SetScale(2.f);
            DrawStore(targetStoreCatalogue, player, &smallFont, !spinningLootbox);
        }

        if (scene == SceneMainMenu){
            cg::PushFont(bigFont);
            cg::PushSecondaryColor(backgroundInverseColor);
            cg::Text(menuText, 
                cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() * 0.65) - cg::MeasureText(menuText) / 2.f,
                FLAG_USE_SECONDARY_COLOR
            );
            cg::PopStyle();
            cg::PopFont();
            
            cg::Vec2f size(cg::GetWindowWidth() / 5.f, cg::GetWindowHeight() / 10.f);
            cg::Vec2f buttonPos = cg::Vec2f(cg::GetWindowSize() / 1.9f) - size / 2.f;
            const float spacing = cg::GetWindowHeight() * 0.05f;
            if (cg::GUIButton("Start", buttonPos, size) && !spinningLootbox) {
                UpdateSceneChange(SceneGame, false);
                blockGunFire = true;
            }

            buttonPos.y -= size.y + spacing;
            if (cg::GUIButton("Character Store", buttonPos, size) && !spinningLootbox) {
                targetStoreCatalogue = &characterStore;
                UpdateSceneChange(SceneStore, false);
            }

            buttonPos.y -= size.y + spacing;
            if (cg::GUIButton("Gun Store", buttonPos, size) && !spinningLootbox) {
                targetStoreCatalogue = &gunStore;
                UpdateSceneChange(SceneStore, false);
            }

            buttonPos.y -= size.y + spacing;
            if (cg::GUIButton("Modifiers", buttonPos, size) && !spinningLootbox) {
                targetStoreCatalogue = &modifierStore;
                UpdateSceneChange(SceneStore, false);
            }

            if (enableAddictingElements) {
                DrawLeaderboard(playerHighscore, player.GetCurrentCharacter()->tex);

                cg::Vec2f buyLootboxButtonPos = cg::Vec2f(cg::GetWindowWidth() / 4.f, cg::GetWindowHeight() / 3.f);
                cg::Vec2f buyLootboxTextPos = buyLootboxButtonPos + cg::Vec2f(0, cg::GetWindowHeight() * 0.1f);
                int price = 1000;
                cg::PushPrimaryColor(backgroundInverseColor);
                cg::Text(std::format("Lootbox (${})", price), buyLootboxTextPos, FLAG_CENTERED);
                cg::PopStyle();
                if (cg::GUIButton("Buy Lootbox", buyLootboxButtonPos, cg::Vec2f(cg::GetWindowWidth() / 6.f, cg::GetWindowHeight() / 10.f), FLAG_CENTERED) && !spinningLootbox){
                    if (money >= price) {
                        money -= price;
                        everythingLootbox.Roll();
                    }
                }
            }
        }

        if (blockGunFire && cg::IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
            blockGunFire = false;
        }

        if (testingMode && cg::GetKeyDown(KEY_T)){
            money += 50000;
        }

        if (testingMode && cg::GetKeyDown(KEY_R)){
            everythingLootbox.Roll();
        }

        // Todo: Make a death screen with stuff like revive, unlock a new character etc
        if (scene == SceneDeathScreen){
            DrawDeathScreen(playerHighscore);
            if (enableAddictingElements) DrawLeaderboard(playerHighscore, player.GetCurrentCharacter()->tex);
        }

        spinningLootbox = DrawLootbox(everythingLootbox) || DrawLootbox(gunLootbox) || DrawLootbox(characterLootbox);

        std::string fpsText = (std::string)"FPS: " + std::to_string(int(cg::GetAverageFPS()));
        cg::Text(fpsText, cg::Vec2f(10, cg::GetWindowHeight() - cg::MeasureText(fpsText).y - 10));

        cg::Draw();
        UpdateSceneChange(SceneDogCheck, true);
    }
    // Break line
    std::cout << std::endl;

    // Cleanup

    font.Free();
    smallFont.Free();
    bigFont.Free();
    scoreFont.Free();

    FreeStoreCatalogues();
    FreeFireballTexture();

    DeleteHighscoreProfiles();

    // Exit
    cg::Terminate();

    std::cout << "Done, returning exit code 0." << std::endl;

    return 0;
}