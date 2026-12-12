#include "game.h"
#include "cosmetics.h"

#include "audio.h"
#include <format>
#include <random>
#include <fstream>
#include <sstream>

Player::Player(cg::Vec2f pos, float size) : pos(pos), size(size) {}

void Player::Draw(){
    cg::Texture* sprite = character->tex;
    cg::Texture* gunTex = gun->tex;
    sprite->SetOrigin(pos, FLAG_CENTERED);

    // Draw 3 sprites for seamless teleportations from one side of the screen to another
    cg::Vec2f ogSize = sprite->GetSize();
    ScaleTex(sprite, cg::Vec2f(size,size) * scale);
    sprite->SetOrigin(pos - sprite->GetSize() / 2.f);
    cg::Draw(*sprite, FLAG_NO_BORDER);
    cg::Draw(*sprite, sprite->GetOrigin() + cg::Vec2f(cg::GetWindowWidth(), 0.f), sprite->GetSize(), FLAG_NO_BORDER);
    cg::Draw(*sprite, sprite->GetOrigin() - cg::Vec2f(cg::GetWindowWidth(), 0.f), sprite->GetSize(), FLAG_NO_BORDER);
    sprite->SetSize(ogSize);

    // Draw shotgun rotated towards the mouse. Todo: integrate this into the CGGL library
    ogSize = gunTex->GetSize();
    gunTex->Scale(cg::GetWindowWidth() * gun->scale * scale / std::max(ogSize.x, ogSize.y));
    cg::Vec2f gunSize = gunTex->GetSize();
    cg::Vec2f origin = pos + cg::Vec2f(size,-size) * scale / 3.f;

    // Scale gun based on its reloading status
    if (gun->gunReloadTime > 0.f) gunSize.x *= std::min(timeSinceGunFire / gun->gunReloadTime, 1.0);
    
    cg::Vec2f mousePos = cg::GetMousePos();
    cg::Vec2f delta = mousePos - origin;

    cg::Vec2f dir = delta.Normalized();
    float angle = gun->rotationOffset * (PI / 180.0f);

    // Rotate gun
    float cosA = std::cos(angle);
    float sinA = std::sin(angle);
    dir = cg::Vec2f(
        dir.x * cosA - dir.y * sinA,
        dir.x * sinA + dir.y * cosA
    );

    float alpha = std::atan2(delta.y, delta.x);

    float step = std::remainder(alpha - lastGunRotation, 2.f * PI);
    if (step < 0 && gunRotationProgress > 0) gunRotationProgress = 0;
    if (step > 0 && gunRotationProgress < 0) gunRotationProgress = 0;
    gunRotationProgress += step;
    lastGunRotation = alpha;

    degreesTurned = std::abs(gunRotationProgress);

    cg::Vec2f halfLength = dir * (gunSize.x / 2.f);
    cg::Vec2f right = dir.Right() * gunSize.y / 2.f;

    cg::Color color(255,255,255);
    cg::Vec2f a = origin - halfLength, b = origin + halfLength;
    cg::Vertex tri1[3] = {
        cg::Vertex(a + right, color, cg::Vec2f(0,0)),
        cg::Vertex(a - right, color, cg::Vec2f(0,1)),
        cg::Vertex(b + right, color, cg::Vec2f(1,0))
    };

    cg::Vertex tri2[3] = {
        cg::Vertex(b + right, color, cg::Vec2f(1,0)),
        cg::Vertex(b - right, color, cg::Vec2f(1,1)),
        cg::Vertex(a - right, color, cg::Vec2f(0,1))
    };

    cg::UseTexture(*gunTex);
    cg::Triangle(tri1, false);
    cg::Triangle(tri2, false);
    cg::StopUsingTexture();
    gunTex->SetSize(ogSize);
}

void Player::EquipCharacter(CharacterId id)
{
    CosmeticInfo* info = FindCosmetic(id, characterStore);
    character = info;
}

void Player::EquipGun(GunId id)
{
    CosmeticInfo* info = FindCosmetic(id, gunStore);
    gun = info;
}

float Lerp(float a, float b, float t){
    return a + (b - a) * t;
}

cg::Vec2f CalculateSpread(float gunSpread){
    cg::Vec2f spread = cg::Vec2f(rand() % 200, rand() % 200) / 1000;
    spread = spread.Normalized();
    cg::Vec2f effectiveSpread = cg::Vec2f(Lerp(1.f, spread.x, gunSpread / maxGunSpread), Lerp(1.f, spread.y, gunSpread / maxGunSpread));
    return effectiveSpread;
}

void Player::Update(){
    const float mass = 1.f;
    float gravity = 1500.f;
    if (gun->id == GIDLaserGun) gravity = 0;
    if (character->id == CIDCryingFace) gravity *= 0.5f;
    const cg::Vec2f force = cg::Vec2f(0.f, -gravity);
    accel = force / mass; // F = m * a

    double deltaTime = cg::GetDeltaTime();
    double timewarp = 1.0;
    if (character->id == CIDColdFace) timewarp = 0.75;
    else if (character->id == CIDAngryFace) timewarp = 1.25;
    deltaTime *= timewarp;

    pos = pos + velocity * deltaTime + accel * 0.5f * deltaTime * deltaTime;
    velocity = velocity + accel * deltaTime;

    if (!blockGunFire && scene == SceneGame && cg::IsMouseButtonDown(MOUSE_BUTTON_LEFT) && timeSinceGunFire > gun->gunReloadTime && pos.y < cg::GetWindowHeight()){
        if (gun->id == GIDTeleporter){
            pos = cg::GetMousePos();
            velocity = cg::Vec2f(0,0);
            timeSinceGunFire = 0.0;
        } else if (gun->id == GIDRevolver && rand() % 10 == 0){
            timeSinceGunFire = 0.0;
        } else {
            cg::Vec2f delta = pos - cg::Vec2f(cg::GetMousePos());
            if (gun->id == GIDGasterBlaster || gun->id == GIDLaserGun) {
                if (gun->id == GIDLaserGun) delta = delta * -1.f;
                pos = pos - delta.Normalized() * 10.f;
                velocity = cg::Vec2f(0.f, 0.f);
            } else {
                float intensity = 200.f * gun->gunPower;//std::min(delta.Length(), maxBoost) * gun->gunPower;
                timeSinceGunFire = 0.0;

                cg::Vec2f newVelocity = delta.Normalized() * intensity * 2.5f * CalculateSpread(gun->gunSpread);
                
                // If the player shoots in the opposite direction then its current velocity, reset the velocity.
                if (std::signbit(newVelocity.x) != std::signbit(velocity.x)){
                    velocity.x = newVelocity.x;
                } else
                    velocity.x += newVelocity.x;

                velocity.y = newVelocity.y;

                cg::Play(explosionSfx);
            }
        }
    }

    timeSinceGunFire += deltaTime * (character->id == CIDDog ? 2.5 : 1.0);

    // Clamp speed
    float speedLimit = maxSpeed;
    velocity.x = std::clamp(velocity.x, -speedLimit, speedLimit);

    if (pos.x < 0) {
        if (character->id == CIDDevil) GameOver(*this);
        pos.x += cg::GetWindowWidth();
    }

    if (pos.x > cg::GetWindowWidth()) {
        if (character->id == CIDDevil) GameOver(*this);
        pos.x -= cg::GetWindowWidth();
    }

    if (pos.y > cg::GetWindowHeight() && (gun->id == GIDGasterBlaster || gun->id == GIDLaserGun || std::abs(velocity.y) > 500.f)) {
        if (character->id == CIDDevil) GameOver(*this);
        pos.y = 10;
    }

    if (pos.y < 0) {
        GameOver(*this);
        cg::Play(failSfx);
    }

    if (scene != SceneDeathScreen) scene = SceneGame;
}

bool loadedCoinTextures = false;

cg::Texture coin1, coin2, coin3, coin4, coin5, coin6;
std::vector<cg::Texture*> coinTextures;

int Randint(int min, int max){
    return min + rand() % (max - min);
}

CosmeticInfo* FindCosmetic(int id, StoreCatalogue& store)
{
    for (int i = 0; i < store.cosmeticsInfo.size(); i++){
        CosmeticInfo* info = &store.cosmeticsInfo[i];
        if (info->id == id) return info;
    }
    return nullptr;
}

void GameOver(Player &player)
{
    std::cout << "Game Over!\n";
    cg::Play(failSfx);

    UpdateSceneChange(SceneDeathScreen, false);
    player.GetVelocity() = cg::Vec2f(0,0);
    
    timeSinceDeath = -0.25; // Wait x amount of seconds before unloading score into money
    timeSinceGunFire = GUN_VAR_INFINITY; // Reset reloading

    moneyQueue = score;
    ogMoney = money;

    fireballs.clear();
}

void ScaleTex(cg::Texture *tex, cg::Vec2f targetSize)
{
    cg::Vec2f texSize = tex->GetSize();
    float scale = std::min(targetSize.x, targetSize.y) / std::max(texSize.x, texSize.y);
    tex->Scale(scale);
}

cg::Vec2f RandomPos(){
    const static cg::Vec2f margin(cg::GetWindowWidth() * 0.1f, cg::GetWindowHeight() * 0.1f);
    return cg::Vec2f(Randint(margin.x, cg::GetWindowWidth() - margin.x), Randint(margin.y, cg::GetWindowHeight() - margin.y));
}

void GenerateCoin(cg::Vec2f lastCoinPos)
{
    if (nextCoinPositions.empty()){
        nextCoinPositions.push_back(RandomPos());
        nextCoinPositions.push_back(RandomPos());
    }

    std::vector<cg::Vec2f> allCoinPositions;
    allCoinPositions.push_back(lastCoinPos);
    for (Coin& c : coins) allCoinPositions.push_back(c.pos);
    for (cg::Vec2f& p : nextCoinPositions) allCoinPositions.push_back(p);

    cg::Vec2f newCoinPos;

    // Try to find a new coin position far away
    while (true){
        newCoinPos = RandomPos();

        // Make sure position is allowed
        for (cg::Vec2f& p : allCoinPositions) {
            if ((newCoinPos - p).Length() < 250) continue;
        }
        break;
    }

    nextCoinPositions.push_back(newCoinPos);
    if (coins.size() < amountOfCoins) {
        coins.emplace_back(nextCoinPositions.front());
        nextCoinPositions.erase(nextCoinPositions.begin());
    }
}

struct StyleTextEntry {
    int points;
    double timePassed;
    cg::Vec2f pos;
};

std::vector<StyleTextEntry> stylePointEntrys;

cg::Vec2f GetRandomPosition(){
    return cg::Vec2f(200 + rand() % ((int)cg::GetWindowWidth() - 400), 150 + rand() % ((int)cg::GetWindowHeight() - 300));
}

void UpdateCoins(Player& player)
{
    const int charId = player.GetCurrentCharacter()->id;
    const int gunId = player.GetCurrentGun()->id;
    if (charId == CIDPsychopath){
        if (cg::GetMouseButtonDown(MOUSE_BUTTON_RIGHT)){
            int nearestCoinIndex = 0;
            float nearestCoinDst = FLT_MAX;
            for (int i = 0; i < coins.size(); i++){
                float dst = (player.pos - coins[i].pos).LengthSquared();
                if (dst < nearestCoinDst) {
                    nearestCoinDst = dst;
                    nearestCoinIndex = i;
                }
            }
            player.pos = coins[nearestCoinIndex].pos;
        }
    }

    static bool did180 = false;
    static bool did360 = false;
    if (gunId == GIDSniperRifle && player.GetDegreesTurned() >= 2.f * PI) did360 = true;
    if (gunId == GIDSniperRifleGreen && player.GetDegreesTurned() >= PI) did180 = true;

    std::vector<int> collectedCoins;
    for (int i = 0; i < coins.size(); i++){
        Coin& coin = coins[i];
        float dst = abs((coin.pos - player.pos).Length());

        if (dst < player.size + COIN_SIZE.x){
            collectedCoins.push_back(i);
        }

        if (charId == CIDDinosaur || charId == CIDLaughing){
            cg::Vec2f dir = (coin.pos - player.pos).Normalized();
            coin.pos = coin.pos + dir * 150.f * cg::GetDeltaTime() * ((charId == CIDLaughing) ? -1.f : 1.f);

            coin.pos.x = std::clamp(coin.pos.x, COIN_SIZE.x, (float)cg::GetWindowWidth() - COIN_SIZE.x);
            coin.pos.y = std::clamp(coin.pos.y, COIN_SIZE.y, (float)cg::GetWindowHeight() - COIN_SIZE.y);
        }
    }

    if (collectedCoins.empty()) return;

    cg::Play(coinSfx);

    std::sort(collectedCoins.begin(), collectedCoins.end(), [](int a, int b){
        return a > b;
    });

    for (int i : collectedCoins){
        std::cout << "Collected coin at index " << i << std::endl;
        coins.erase(coins.begin() + i);

        float stylePoints = std::abs(player.velocity.x / 300.f);
        if (did180) {
            did180 = false;
            stylePoints += 10.f;
            player.ResetGunRotation();
        }
        if (did360){
            did360 = false;
            stylePoints += 10.f;
            player.ResetGunRotation();
        }

        if (gunId == GIDGrenadeLauncher) stylePoints * 2.f;
        if (std::floor(stylePoints) > 0) stylePointEntrys.push_back(StyleTextEntry{stylePoints, 0.0, GetRandomPosition()});

        int realCoinValue = coinValue;
        if (charId == CIDFlabbergasted) realCoinValue += 2;
        if (charId == CIDDinosaur || charId == CIDCat) realCoinValue += 3;
        if (gunId == GIDFlamethrower) realCoinValue += 5;
        if (gunId == GIDEmeraldGun || charId == CIDDevil) realCoinValue *= 2;
        if (charId == CIDAga || charId == CIDMuga) realCoinValue *= 3;

        if (charId == CIDSkull) realCoinValue -= 2;
        if (charId == CIDLaughing) realCoinValue -= 3;

        realCoinValue += 0.5f * realCoinValue * player.GetCurrentCharacter()->rarity;
        score += realCoinValue + stylePoints;

        std::cout << "Coin Value: " << realCoinValue << std::endl;

        NewBackgroundColor();
    }

    while (coins.size() < amountOfCoins){
        GenerateCoin();
    }
}

void DrawCoins(bool drawUpcomingCoins){
    if (!loadedCoinTextures){
        coin2.LoadImage("tex/coins/coin2.png");
        coin1.LoadImage("tex/coins/coin1.png");
        coin3.LoadImage("tex/coins/coin3.png");
        coin4.LoadImage("tex/coins/coin4.png");
        coin5.LoadImage("tex/coins/coin5.png");
        coin6.LoadImage("tex/coins/coin6.png");

        coinTextures = { &coin1, &coin2, &coin3, &coin4, &coin5, &coin6 };
        loadedCoinTextures = true;
    }

    static cg::Clock clock;
    if (!clock.IsTicking()) clock.Start();

    double elapsed = clock.TimeElapsed<cg::Seconds>();

    // A full coin rotation takes a second with this setup
    int phase = int(elapsed * 6) % 6;
    cg::Texture* coinTex = coinTextures[phase];
    coinTex->SetTint(cg::Color(255,255,255,255));
    for (Coin& coin : coins){
        coinTex->SetOrigin(coin.pos);
        coinTex->SetSize(COIN_SIZE);
        cg::Draw(*coinTex);
    }

    if (!drawUpcomingCoins) return;
    coinTex->SetTint(cg::Color(255,255,255,100));
    for (cg::Vec2f& pos : nextCoinPositions){
        coinTex->SetOrigin(pos);
        coinTex->SetSize(COIN_SIZE);
        cg::Draw(*coinTex);
    }
}

const double STYLE_TEXT_DURATION = 1.0;

void DrawStylePointTexts(cg::Font* font)
{
    std::vector<int> toRemoveTexts;
    for (int i = 0; i < stylePointEntrys.size(); i++){
        auto& text = stylePointEntrys[i];
        if (text.timePassed > STYLE_TEXT_DURATION){
            toRemoveTexts.push_back(i);
        }
        text.timePassed += cg::GetDeltaTime();

        cg::PushFont(*font);
        cg::PushPrimaryColor(cg::Color(255 - backgroundTint.r, 255 - backgroundTint.g, 255 - backgroundTint.b, 255 - (text.timePassed / STYLE_TEXT_DURATION) * 255));
        cg::Text("STYLE!\n+" + std::to_string(text.points), text.pos, FLAG_CENTERED);
        cg::PopStyle();
        cg::PopFont();
    }

    for (int i = toRemoveTexts.size() - 1; i >= 0; i--){
        stylePointEntrys.erase(stylePointEntrys.begin() + toRemoveTexts[i]);
    }
}

void LoadHighscoreProfiles()
{
    std::ifstream file("highscores.txt");
    if (!file.is_open()){
        std::cout << "Couldn't open highscores file!" << std::endl;
    }

    while (!file.eof()){
        std::string line;
        std::getline(file, line);
        std::stringstream lineSS(line);
        
        std::string user, score;
        std::getline(lineSS, user, ' ');
        std::getline(lineSS, score, '\n');

        if (user.empty() || score.empty()) continue;
        highscores.emplace_back(user, std::stoi(score));
    }

    file.close();

    for (Highscore& score : highscores){
        try
        {
            score.pfp = new cg::Texture(std::string("tex/pfp/" + score.user + ".png").c_str());
            score.pfp->FlipVertically();
            std::cout << "Loaded profile picture for " << score.user << ".\n";
        }
        catch(const std::exception& e)
        {
            std::cout << "Failed to load profile picture for " << score.user << ": " << e.what() << std::endl;
            delete score.pfp;
        }
    }

    // Break line
    std::cout << std::endl;
}

void DeleteHighscoreProfiles(){
    for (Highscore& score : highscores){
        if (score.pfp) {
            score.pfp->Free();
            delete score.pfp;
            std::cout << "Deleting pfp of user " << score.user << "." << std::endl;
        }
    }
    // Break line
    std::cout << std::endl;
}

float GetRarityMultiplier(Rarity r, float luck)
{
    return 1.0f + luck * int(r);
}

int Lootbox::Roll(int raritySacrificed){
    rolling = true;
    
    std::vector<double> effective;
    effective.reserve(entrys.size());
    double total = 0.0;

    for (const LootboxEntry& e : entrys) {
        double w = 0.0;
        if (e.cosmetic && e.weight > 0) {
            w = e.weight * std::pow(1.0 + raritySacrificed, e.cosmetic->rarity);
        }
        effective.push_back(w);
        total += w;
    }

    if (total <= 0.0)
        return 0;

    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_real_distribution<double> dist(0.0, total);
    double roll = dist(rng);

    for (int i = 0; i < entrys.size(); ++i) {
        if (roll < effective[i]) {
            rolledEntryIndex = i;
            return entrys[i].cosmetic->rarity;
        }
        roll -= effective[i];
    }

    // Fallback
    for (int i = entrys.size(); i-- > 0;) {
        if (effective[i] > 0.0) {
            rolledEntryIndex = i;
            return entrys[i].cosmetic->rarity;
        }
    }
    return 0;
}

void FillLootboxes()
{
    const int rarityWeights[7] = {
        200,
        100,
        25,
        10,
        4,
        1
    };

    for (auto& cosmetic : characterStore.cosmeticsInfo){
        if (cosmetic.owned) continue;

        everythingLootbox.AddEntry({
            &cosmetic, rarityWeights[cosmetic.rarity]
        });

        characterLootbox.AddEntry({
            &cosmetic, rarityWeights[cosmetic.rarity]
        });
    }

    for (auto& cosmetic : gunStore.cosmeticsInfo){
        if (cosmetic.owned) continue;
        
        everythingLootbox.AddEntry({
            &cosmetic, rarityWeights[cosmetic.rarity]
        });

        gunLootbox.AddEntry({
            &cosmetic, rarityWeights[cosmetic.rarity]
        });
    }

    for (auto& cosmetic : modifierStore.cosmeticsInfo){
        everythingLootbox.AddEntry({
            &cosmetic, rarityWeights[cosmetic.rarity]
        });
    }
}

void IncreaseModifierLevel(CosmeticInfo* modifier){
    modifier->price += modifier->gunReloadTime; // Increase effect of modifier
    modifier->gunPower++; // Increase modifier level
}

void LoadFireballTexture()
{
    fireballTex.LoadImage("tex/fireball.png");
    woolBallTex.LoadImage("tex/wool.png");
    woolBallTex.FlipVertically();
}

void FreeFireballTexture(){
    fireballTex.Free();
    woolBallTex.Free();
}

Fireball::Fireball(float y)
{
    pos = cg::Vec2f(cg::GetWindowWidth() * 1.1f, y);
}

void Fireball::Update(Player &player)
{
    constexpr float speed = 1500.f;

    spawnTimer -= cg::GetDeltaTime();

    if (spawnTimer >= 0) return;

    pos.x -= speed * cg::GetDeltaTime();

    if (player.GetCurrentCharacter()->id == CIDCat) return; // Can't die to a ball of wool

    float dst = (player.pos - pos).Length();
    if (dst < 100) GameOver(player);
}

void Fireball::Draw(cg::Texture& tex){
    if (spawnTimer >= 0) {
        cg::PushPrimaryColor(backgroundInverseColor);
        cg::Text("!", cg::Vec2f(cg::GetWindowWidth() * 0.9f, pos.y), FLAG_CENTERED);
        cg::PopStyle();
    }

    cg::Draw(tex, pos - SPIKE_SIZE / 2.f, SPIKE_SIZE);
}

constexpr int MAX_FIREBALLS = 3;

void UpdateFireballs(Player& player){
    std::vector<int> toRemoveFireballs;
    cg::Texture& tex = (player.GetCurrentCharacter()->id == CIDCat) ? woolBallTex : fireballTex;
    for (int i = 0; i < fireballs.size(); i++){
        Fireball& fireball = fireballs[i];

        fireball.Draw(tex);
        fireball.Update(player);

        if (fireball.pos.x < -100) toRemoveFireballs.insert(toRemoveFireballs.begin(), i);
    }

    for (int& i : toRemoveFireballs){
        fireballs.erase(fireballs.begin() + i);
    }

    static double spawnTimer = 0.0;
    static double nextSpawn = 1.0;
    spawnTimer += cg::GetDeltaTime();
    
    if (fireballs.size() < MAX_FIREBALLS && spawnTimer > nextSpawn){
        nextSpawn = 1.0 + double(rand() % 10000) / 3000;
        spawnTimer = 0.0;
        fireballs.push_back(Fireball(float(rand() % 10000) / 10000 * cg::GetWindowHeight() * 0.8 + cg::GetWindowHeight() * 0.1));
    }
}
