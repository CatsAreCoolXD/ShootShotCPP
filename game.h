#pragma once

#include "CGGL/cggl.h"
#include <vector>

#include "gui.h"

#define COIN_SIZE cg::Vec2f(50,50)

enum GameScene {
    SceneDogCheck,
    SceneMainMenu,
    SceneGame,
    SceneDeathScreen,
    SceneStore
};

inline GameScene scene = GameScene::SceneMainMenu;

CosmeticInfo* FindCosmetic(int id, StoreCatalogue& store);

class Player {
    public:
        Player(cg::Vec2f pos, float size);
        void Update();
        void Draw();

        // Set the scale of the player. Used in store menu's.
        void SetScale(float scale) { this->scale = scale; }

        void EquipCharacter(CharacterId id);
        void EquipGun(GunId id);

        CosmeticInfo*& GetCurrentCharacter() { return character; }
        CosmeticInfo*& GetCurrentGun() { return gun; }
        cg::Vec2f& GetVelocity() { return velocity; }

        float GetDegreesTurned() const { return degreesTurned; }
        void ResetGunRotation() { gunRotationProgress = 0.f; }

        cg::Vec2f pos, velocity = cg::Vec2f(0,0), accel = cg::Vec2f(0,0);
        float size;
    private:
        CosmeticInfo* character = nullptr;
        CosmeticInfo* gun = nullptr;
        float scale;

        float lastGunRotation = 0.f;
        float gunRotationProgress = 0.f;
        float degreesTurned = 0.f;
};

class Coin {
    public:
        Coin(cg::Vec2f pos) : pos(pos) {}
        cg::Vec2f pos;
};

#define SPIKE_SIZE cg::Vec2f(200, 200)

inline cg::Texture fireballTex, woolBallTex;

void LoadFireballTexture();
void FreeFireballTexture();

class Fireball {
    public:
        Fireball() = default;
        Fireball(float y);

        void Update(Player& player);
        void Draw(cg::Texture& tex);
        cg::Vec2f pos;
    private:
        double spawnTimer = 2.0;
};

inline std::vector<Fireball> fireballs;
void UpdateFireballs(Player& player);

inline int ogMoney = 0;
inline int money = 0;
inline double timeSinceDeath = 0;
inline double timeSinceGunFire = 100000;
inline int moneyQueue = 0;

inline int score = 0;
inline std::vector<Coin> coins;
inline std::vector<cg::Vec2f> nextCoinPositions;

inline bool blockGunFire = false;

void GameOver(Player& player);

void ScaleTex(cg::Texture* tex, cg::Vec2f targetSize);

inline cg::Color backgroundInverseColor;
inline cg::Color backgroundTint;
inline const std::vector<cg::Color> backgroundColors = {
    cg::Color(255, 0, 0),
    cg::Color(0, 0, 255),
    cg::Color(255, 255, 0),
    cg::Color(255, 0, 255),
    cg::Color(0, 255, 255),
    cg::Color(255, 125, 0),
    cg::Color(125, 255, 0),
    cg::Color(0, 255, 125),
    cg::Color(0, 125, 255),
    cg::Color(125, 0, 255),
    cg::Color(255, 0, 125)
};

inline void NewBackgroundColor(){
    // Garantee a change of color
    cg::Color ogColor = backgroundTint;
    while (true){
        backgroundTint = backgroundColors[rand() % backgroundColors.size()];
        if (backgroundTint != ogColor) break;
    }
}

void GenerateCoin(cg::Vec2f lastCoinPos = cg::Vec2f(FLT_MIN, FLT_MIN));

void UpdateCoins(Player& player);
void DrawCoins(bool drawUpcomingCoins);

void DrawStylePointTexts(cg::Font* font);

inline void UpdateSceneChange(GameScene targetScene, bool change){
    static GameScene queue;
    if (!change) queue = targetScene;
    else scene = queue;
}

struct Highscore {
    std::string user;
    int score;
    bool isPlayer = false;
    bool isEmpty = false;
    std::string pfpPath = "";
    cg::Texture* pfp = nullptr;
};

inline std::vector<Highscore> highscores = {
    // Highscore{"Gabe Newell", 1231},
    // Highscore{"Markiplier", 1229},
    // Highscore{"Lord Verity", 1142},
    // Highscore{"Jensen Huang", 1102},
    // Highscore{"Sam Altman", 999},
    // Highscore{"Jack Black", 866},
    // Highscore{"Donald Duck", 666},
    // Highscore{"MrBeast", 232},
    // Highscore{"Horror Skunx", 120},
    // Highscore{"Captain Sparklez", 50},
    // Highscore{"Judelow", 5},
    // Highscore{"Elon Musk", 3},
};

void LoadHighscoreProfiles();
void DeleteHighscoreProfiles();

inline bool enableAddictingElements = true;
inline bool testingMode = false;