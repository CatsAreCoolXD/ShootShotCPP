#include "gui.h"
#include "audio.h"
#include "cosmetics.h"

bool sacrificing = false;

bool DrawStoreItem(CosmeticInfo& cosmetic, float offset, int index, Player& player, cg::Font *descriptionFont, bool canClickButtons)
{
    const float spacing = cg::GetWindowWidth() * 0.025f;
    const float padding = spacing / 4.f;
    const cg::Vec2f descriptionSize = cg::MeasureText(cosmetic.description, descriptionFont);
    const float nameHeight = cg::MeasureText(cosmetic.name).y;
    const float containerWidth = cg::GetWindowWidth() / 5.f;
    const float texSize = containerWidth - spacing; // On both sides there will be spacing / 2.f distance to the edge
    const cg::Vec2f buttonSize(texSize, spacing * 2);
    cg::Vec2f containerSize = cg::Vec2f(cg::GetWindowWidth() / 5.f, 
        spacing + texSize
        + nameHeight + padding 
        + descriptionSize.y + padding 
        + buttonSize.y + spacing / 2.f
    );

    cg::Vec2f center = cg::Vec2f(spacing + containerSize.x / 2.f, cg::GetWindowHeight() * 0.35f) - cg::Vec2f(offset, 0.f);
    center.x += (containerSize.x + spacing / 2.f) * index;

    cg::RoundedRectangle(center, containerSize, 15, FLAG_CENTERED);

    const float containerTop = center.y + containerSize.y / 2.f;
    const float texCenterY = containerTop - spacing / 2.f - texSize / 2.f;

    cg::PushPrimaryColor(rarityColors[cosmetic.rarity]);
    cg::RoundedRectangle(
        cg::Vec2f(center.x, texCenterY),
        cg::Vec2f(texSize, texSize),
        10, FLAG_CENTERED
    );
    cg::PopStyle();

    cg::Texture* tex = cosmetic.tex;
    cg::Vec2f ogSize = tex->GetSize();
    ScaleTex(tex, cg::Vec2f(texSize,texSize));
    cg::Draw(*tex, cg::Vec2f(center.x, texCenterY) - tex->GetSize() / 2.f, tex->GetSize());
    tex->SetSize(ogSize);

    cg::Vec2f titleTextPos = cg::Vec2f(center.x, texCenterY - texSize / 2.f - spacing / 2.f - nameHeight / 2.f);
    cg::Vec2f descriptionTextPos = titleTextPos - cg::Vec2f(0, nameHeight / 2.f + padding + descriptionSize.y / 2.f);

    cg::PushSecondaryColor(rarityColors[cosmetic.rarity] * 0.65f);
    cg::Text(cosmetic.name, titleTextPos, FLAG_CENTERED | FLAG_USE_SECONDARY_COLOR);

    cg::PushFont(*descriptionFont);
    int nextValue = cosmetic.price + int(cosmetic.gunReloadTime); // Will be garbage if the cosmetic isn't a modifier
    cg::Text(
        std::vformat(
            cosmetic.description, 
            std::make_format_args(
                cosmetic.price, 
                nextValue)
            ), 
        descriptionTextPos, 
        FLAG_CENTERED | FLAG_USE_SECONDARY_COLOR
    );
    cg::PopFont();
    cg::PopStyle();

    CosmeticInfo*& target = (cosmetic.storeId == CharacterStoreId) ? player.GetCurrentCharacter() : player.GetCurrentGun();
    bool isDefaultCosmetic = cosmetic.price == 0;
    const int price = (cosmetic.storeId != ModifierStoreId) ? cosmetic.price : (exp(cosmetic.gunPower)); // Exponential growth

    cg::Vec2f buyButtonPos = descriptionTextPos - cg::Vec2f(0, descriptionSize.y / 2.f + padding + buttonSize.y / 2.f);
    std::string buttonText = (cosmetic.owned && cosmetic.storeId != ModifierStoreId) ? (target->id == cosmetic.id ? "Equipped" : "Equip") : ("Buy for $" + std::to_string(price));
    if (cosmetic.owned && sacrificing && !isDefaultCosmetic) buttonText = "Sacrifice";
    cg::PushPrimaryColor(rarityColors[cosmetic.rarity]);
    if (cg::GUIButton(buttonText, buyButtonPos, buttonSize, FLAG_CENTERED) && canClickButtons){
        if (cosmetic.owned && sacrificing && !isDefaultCosmetic){ // Make sure that this isnt a default cosmetic, since you can't sacrifice that
            cosmetic.owned = false;
            if (cosmetic.storeId == CharacterStoreId) characterLootbox.Roll(cosmetic.rarity);
            else gunLootbox.Roll(cosmetic.rarity);
            sacrificing = false;

            // Reset cosmetic to default
            if (cosmetic.storeId == GunStoreId)
                target = &gunStore.cosmeticsInfo[0];
            else if (cosmetic.storeId == CharacterStoreId)
                target = &characterStore.cosmeticsInfo[0];
        } else if (!cosmetic.owned && money >= price){
            std::cout << "Bought " << cosmetic.name << ".\n";
            money -= price;

            if (cosmetic.storeId != ModifierStoreId) 
                cosmetic.owned = true;
            else // Cosmetic is a modifier
                IncreaseModifierLevel(&cosmetic);

            cg::Sound* purchaseSound = (rand() % 2) == 0 ? purchase1 : purchase2;
            cg::Play(purchaseSound, 2.f);

            if (cosmetic.storeId != ModifierStoreId) target = &cosmetic;
        } else if (cosmetic.owned)
            target = &cosmetic;
    }
    cg::PopStyle();

    cg::Vec2f mousePos = cg::GetMousePos();
    cg::Vec2f delta = mousePos - center - containerSize / 2.f;
    delta = delta * -1.f;
    if (delta.x >= 0 && delta.x < containerSize.x && delta.y >= 0 && delta.y < containerSize.y)
        return true;

    return false;
}

void LoadStoreCatalogues(Player& player)
{
    for (StoreCatalogue* store : storeCatalogues) {
        if (store->storeId != ModifierStoreId){
            // Sort items by rarity, then by price
            std::sort(store->cosmeticsInfo.begin(), store->cosmeticsInfo.end(), [](const CosmeticInfo& a, const CosmeticInfo& b){
                if (a.rarity == b.rarity) return a.price < b.price;
                return a.rarity < b.rarity;
            });
        }

        for (int i = 0; i < store->nItems; i++){
            CosmeticInfo& cosmetic = store->cosmeticsInfo[i];
            cg::Texture* tex = new cg::Texture(cosmetic.texPath.c_str(), WRAPPING_REPEAT, 
                (store->scalingMethod == TSCLinear) ? MIN_LINEAR : MIN_NEAREST, 
                (store->scalingMethod == TSCLinear) ? MAG_LINEAR : MAG_NEAREST
            );

            tex->FlipVertically();
            store->textures.push_back(tex);

            cosmetic.storeId = store->storeId;
            cosmetic.tex = tex;

            std::cout << "Loaded texture for store: \"" << cosmetic.texPath << "\"\n";

            // Set max gun power and reload time
            if (store->storeId == GunStoreId){
                if (cosmetic.gunPower != GUN_VAR_INFINITY) maxGunPower = std::max(maxGunPower, cosmetic.gunPower);
                maxGunReloadTime = std::max(maxGunReloadTime, cosmetic.gunReloadTime);
                maxGunSpread = std::max(maxGunSpread, cosmetic.gunSpread);
            }

            if (i > 0 || store->storeId == ModifierStoreId) continue;

            // Equip default item
            cosmetic.owned = true;
            if (store->storeId == CharacterStoreId) player.GetCurrentCharacter() = &cosmetic;
            else if (store->storeId == GunStoreId) player.GetCurrentGun() = &cosmetic;
        }
        
        // Break line
        std::cout << std::endl;
    }

    std::cout << "Max gun power: " << maxGunPower << std::endl;
    std::cout << "Max gun reload time: " << maxGunReloadTime << std::endl;
    std::cout << std::endl;
}

void FreeStoreCatalogues(){
    for (StoreCatalogue* store : storeCatalogues) {
        for (int i = 0; i < store->nItems; i++){
            delete store->textures[i];
            std::cout << "Deleted store texture: \"" << store->cosmeticsInfo[i].texPath << "\"\n";
        }

        // Break line
        std::cout << std::endl;
    }
}

void DrawStore(StoreCatalogue* store, Player& player, cg::Font* descriptionFont, bool canClickButtons)
{
    static float offset = 0;
    offset += cg::GetMouseScroll().y * -50;

    offset = std::clamp(offset, 0.f, (store->nItems - 2) * cg::GetWindowWidth() / 5.f);

    CosmeticInfo* hoveringCosmetic = nullptr;
    for (int i = 0; i < store->nItems; i++) {
        if (DrawStoreItem(store->cosmeticsInfo[i], offset, i, player, descriptionFont, canClickButtons))
            hoveringCosmetic = &store->cosmeticsInfo[i];
    }

    const cg::Vec2f backButtonSize = cg::Vec2f(cg::GetWindowWidth() * 0.05f, cg::GetWindowWidth() * 0.05f);
    const cg::Vec2f backButtonPos = cg::Vec2f(cg::GetWindowWidth() * 0.05f, cg::GetWindowHeight() - cg::GetWindowWidth() * 0.05f) - backButtonSize / 2.f;
    if ((cg::GUIButton("X", backButtonPos, backButtonSize) || cg::GetKeyDown(KEY_ESCAPE)) && canClickButtons) {
        UpdateSceneChange(SceneMainMenu, false);
        sacrificing = false;
    }

    const cg::Vec2f sacButtonSize = cg::Vec2f(backButtonSize.x * 3.f, backButtonSize.y);
    const cg::Vec2f sacButtonPos = cg::Vec2f(backButtonPos.x, backButtonPos.y - sacButtonSize.y * 1.1f);
    if (enableAddictingElements && store->storeId != ModifierStoreId && cg::GUIButton("Sacrifice", sacButtonPos, sacButtonSize) && canClickButtons)
        sacrificing = !sacrificing;

    if (store->storeId == CharacterStoreId){
        cg::Text("Coin value multiplies per rarity:\n- Common: 1x\n- Rare: 1.5x\n- Epic: 2x\n- Legendary: 2.5x\n- Mythic: 3x\n- Heavenly: 3.5x",
            cg::Vec2f(cg::GetWindowSize()) * 0.85f - cg::Vec2f(cg::GetWindowWidth() * 0.05f, 0), FLAG_CENTERED | FLAG_USE_SECONDARY_COLOR);
    }

    if (store->storeId != GunStoreId) return;

    /* GUN COMPARISON BARS GUI */

    const cg::Vec2f statsSize = cg::Vec2f(cg::GetWindowSize()) * 0.2f;
    const cg::Vec2f statsPos = cg::Vec2f(cg::GetWindowSize()) * 0.85f;
    cg::RoundedRectangle(statsPos, statsSize, 15, FLAG_CENTERED);

    const float spacing = cg::GetWindowWidth() * 0.02f;
    const float barMaxWidth = statsSize.x - spacing * 2.f;
    const float pos1Y = statsPos.y - statsSize.y / 2.f + statsSize.y * 0.75f;
    const float pos2Y = statsPos.y - statsSize.y / 2.f + statsSize.y * 0.5f;
    const float pos3Y = statsPos.y - statsSize.y / 2.f + statsSize.y * 0.25f;
    const float sizeY = statsSize.y * 0.125f;

    const float startPosX = statsPos.x - statsSize.x / 2.f + spacing;
    
    CosmeticInfo* gun = player.GetCurrentGun();
    const float currentGunPowerWidth = gun->gunPower == GUN_VAR_INFINITY ? barMaxWidth : gun->gunPower / maxGunPower * barMaxWidth;
    const float currentGunReloadTimeWidth = gun->gunReloadTime / maxGunReloadTime * barMaxWidth;
    const float currentGunSpreadWidth = gun->gunSpread / maxGunSpread * barMaxWidth;

    float dPower = hoveringCosmetic ? hoveringCosmetic->gunPower - gun->gunPower : 0.f;
    double dReloadTime = hoveringCosmetic ? hoveringCosmetic->gunReloadTime - gun->gunReloadTime : 0.f;
    float dSpread = hoveringCosmetic ? hoveringCosmetic->gunSpread - gun->gunSpread : 0.f;

    std::string gunPowerText = std::format("Power: {:.2f} {}", 
        gun->gunPower + dPower, 
        (dPower == 0.f) ? "" : std::format(
        "({}{:.2f})", (hoveringCosmetic->gunPower > gun->gunPower) ? "+" : "-", std::abs(dPower)
    ));

    if (gun->gunPower == GUN_VAR_INFINITY && dPower == 0.f) gunPowerText = "Power: Infinity";
    else if (hoveringCosmetic && hoveringCosmetic->gunPower == GUN_VAR_INFINITY && gun->gunPower != GUN_VAR_INFINITY) gunPowerText = "Power: Infinity (+Infinity)";
    else if (hoveringCosmetic && gun != hoveringCosmetic && gun->gunPower == GUN_VAR_INFINITY) 
        gunPowerText = std::format("Power: {:.2f} (-Infinity)", hoveringCosmetic->gunPower);

    std::string gunReloadTimeText = std::format("Reload Time: {:.2f} seconds {}", 
        gun->gunReloadTime + dReloadTime, 
        (dReloadTime == 0.f) ? "" : std::format(
        "({}{:.2f})", (hoveringCosmetic->gunReloadTime > gun->gunReloadTime) ? "+" : "-", std::abs(dReloadTime)
    ));

    std::string gunSpreadText = std::format("Spread: {:.2f} {}", 
        gun->gunSpread + dSpread, 
        (dSpread == 0.f) ? "" : std::format(
        "({}{:.2f})", (hoveringCosmetic->gunSpread > gun->gunSpread) ? "+" : "-", std::abs(dSpread)
    ));

    cg::PushFont(*descriptionFont);
    cg::Text(gunPowerText, cg::Vec2f(startPosX, pos1Y + sizeY * 0.75f), FLAG_USE_SECONDARY_COLOR);
    cg::Text(gunReloadTimeText, cg::Vec2f(startPosX, pos2Y + sizeY * 0.75f), FLAG_USE_SECONDARY_COLOR);
    cg::Text(gunSpreadText, cg::Vec2f(startPosX, pos3Y + sizeY * 0.75f), FLAG_USE_SECONDARY_COLOR);
    cg::PopFont();

    cg::Rectangle(cg::Vec2f(startPosX, pos1Y - sizeY / 2.f), cg::Vec2f(currentGunPowerWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);
    cg::Rectangle(cg::Vec2f(startPosX, pos2Y - sizeY / 2.f), cg::Vec2f(currentGunReloadTimeWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);
    cg::Rectangle(cg::Vec2f(startPosX, pos3Y - sizeY / 2.f), cg::Vec2f(currentGunSpreadWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);

    cg::UnfilledRectangle(cg::Vec2f(startPosX, pos1Y - sizeY / 2.f), cg::Vec2f(barMaxWidth, sizeY), 1, FLAG_USE_SECONDARY_COLOR);
    cg::UnfilledRectangle(cg::Vec2f(startPosX, pos2Y - sizeY / 2.f), cg::Vec2f(barMaxWidth, sizeY), 1, FLAG_USE_SECONDARY_COLOR);
    cg::UnfilledRectangle(cg::Vec2f(startPosX, pos3Y - sizeY / 2.f), cg::Vec2f(barMaxWidth, sizeY), 1, FLAG_USE_SECONDARY_COLOR);

    if (!hoveringCosmetic) return;

    const float hoveringGunPowerWidth = hoveringCosmetic->gunPower == GUN_VAR_INFINITY ? barMaxWidth : hoveringCosmetic->gunPower / maxGunPower * barMaxWidth;
    const float hoveringGunReloadTimeWidth = hoveringCosmetic->gunReloadTime / maxGunReloadTime * barMaxWidth;
    const float hoveringGunSpreadWidth = hoveringCosmetic->gunSpread / maxGunSpread * barMaxWidth;

    if (hoveringGunPowerWidth != currentGunPowerWidth){
        if (hoveringGunPowerWidth > currentGunPowerWidth) cg::PushSecondaryColor(cg::Color(50,255,50));
        else cg::PushSecondaryColor(cg::Color(255,50,50));
        cg::Rectangle(cg::Vec2f(startPosX + currentGunPowerWidth, pos1Y - sizeY / 2.f), cg::Vec2f(hoveringGunPowerWidth - currentGunPowerWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);
        cg::PopStyle();
    }

    if (hoveringGunReloadTimeWidth != currentGunReloadTimeWidth){
        if (hoveringGunReloadTimeWidth > currentGunReloadTimeWidth) cg::PushSecondaryColor(cg::Color(50,255,50));
        else cg::PushSecondaryColor(cg::Color(255,50,50));
        cg::Rectangle(cg::Vec2f(startPosX + currentGunReloadTimeWidth, pos2Y - sizeY / 2.f), cg::Vec2f(hoveringGunReloadTimeWidth - currentGunReloadTimeWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);
        cg::PopStyle();
    }

    if (hoveringGunSpreadWidth != currentGunSpreadWidth){
        if (hoveringGunSpreadWidth > currentGunSpreadWidth) cg::PushSecondaryColor(cg::Color(50,255,50));
        else cg::PushSecondaryColor(cg::Color(255,50,50));
        cg::Rectangle(cg::Vec2f(startPosX + currentGunSpreadWidth, pos3Y - sizeY / 2.f), cg::Vec2f(hoveringGunSpreadWidth - currentGunSpreadWidth, sizeY), FLAG_USE_SECONDARY_COLOR | FLAG_NO_BORDER);
        cg::PopStyle();
    }
}

void DrawLeaderboard(Highscore playerHighscore, cg::Texture* playerTex)
{
    cg::Vec2f center(cg::GetWindowWidth() * 0.8f, cg::GetWindowHeight() * 0.5f);
    cg::Vec2f size(cg::GetWindowWidth() * 0.2f, cg::GetWindowHeight() * 0.4f);
    cg::Rectangle(center, size, FLAG_CENTERED);

    int playerPosition = 10;
    
    std::vector<Highscore> tempHighscores = highscores;
    tempHighscores.push_back(playerHighscore);

    // Make sure there are at least 10 entry's
    for (int i = 0; i < 11; i++){
        tempHighscores.emplace_back("", 0).isEmpty = true;
    }

    std::sort(tempHighscores.begin(), tempHighscores.end(), [](Highscore& a, Highscore& b){
        return a.score > b.score;
    });

    for (int i = 0; i < tempHighscores.size(); i++){
        if (tempHighscores[i].isPlayer) {
            playerPosition = i;
            break;
        }
    }

    // Amount of entrys into the leaderboard.
    // If the player is not in the top 10 show the top 10 anyways and the player under it.
    // If the player is in the top 10 just show the top 10.
    bool playerIsOutsideTopTen = playerPosition >= 10;
    const int entrys = playerIsOutsideTopTen ? 10 : 9;

    const float entryHeight = size.y / entrys;
    const float spacing = cg::GetWindowWidth() * 0.01f;

    static cg::Font leaderBoardFont("Fonts/Oswald.ttf", 26);
    cg::PushFont(leaderBoardFont);

    const float pfpSize = entryHeight - spacing / 2.f;

    for (int i = 0; i < entrys + 1; i++){
        std::string user = tempHighscores.size() > i ? tempHighscores[i].user : "";
        std::string score = tempHighscores.size() > i ? std::to_string(tempHighscores[i].score) : "";

        bool isEmptyEntry = tempHighscores.size() > i && tempHighscores[i].isEmpty;

        bool isPlayer = tempHighscores.size() > i && tempHighscores[i].isPlayer || (i >= entrys && playerIsOutsideTopTen);
        if (isPlayer) {
            user = "You";
            score = std::to_string(playerHighscore.score);
        }

        user = isEmptyEntry ? "" : std::to_string(i + 1) + ". " + user;
        if (isEmptyEntry) score = "";

        cg::Vec2f pos(center.x - size.x / 2.f, center.y + size.y / 2.f - i * entryHeight);
        cg::Rectangle(pos, cg::Vec2f(size.x, entryHeight)); // Line

        if (tempHighscores.size() > i) {
            cg::Texture* pfp = isPlayer ? playerTex : tempHighscores[i].pfp;
            if (pfp){
                cg::Vec2f ogSize = pfp->GetSize();
                pfp->SetSize(cg::Vec2f(pfpSize, pfpSize));
                pfp->SetOrigin(pos + cg::Vec2f(entryHeight, entryHeight) / 2.f - cg::Vec2f(pfpSize, pfpSize) / 2.f);
                cg::UseTexture(*pfp);
                cg::RoundedRectangle(pfp->GetOrigin(), pfp->GetSize(), 5);
                cg::StopUsingTexture();
                pfp->SetSize(ogSize);
            }
        }

        cg::Text(user, cg::Vec2f(pos.x + pfpSize + spacing / 2.f, pos.y + cg::MeasureText(user).y / 2.f), FLAG_USE_SECONDARY_COLOR);
        cg::Text(score, cg::Vec2f(pos.x + size.x - cg::MeasureText(score).x - spacing / 2.f, pos.y + cg::MeasureText(score).y / 2.f), FLAG_USE_SECONDARY_COLOR);
    }
    cg::PopFont();
}

void DrawDeathScreen(Highscore& playerHighscore){
    const cg::Vec2f center = cg::Vec2f(cg::GetWindowSize() / 2.f);
    const cg::Vec2f size = cg::Vec2f(cg::GetWindowHeight() * 1.25f, cg::GetWindowWidth()) / 4.f;

    cg::RoundedRectangle(center, size, 15, FLAG_CENTERED);

    cg::Text("You Died!", center + cg::Vec2f(0, size.y * 0.35f), FLAG_CENTERED | FLAG_USE_SECONDARY_COLOR);

    const double duration = 3;
    timeSinceDeath = std::min(timeSinceDeath + cg::GetDeltaTime(), duration);
    double t = std::max(0.0, timeSinceDeath / duration);

    score = moneyQueue * (1.f - (std::cbrt(t)));
    money = ogMoney + moneyQueue - moneyQueue * (1.f - (std::cbrt(t)));

    playerHighscore.score = std::max(playerHighscore.score, moneyQueue - score);

    cg::Text(std::format("Score: {}\n${} (+${})", moneyQueue, money, moneyQueue - money + ogMoney), center + cg::Vec2f(0.f, size.y * 0.15f), FLAG_CENTERED | FLAG_USE_SECONDARY_COLOR);

    if (cg::GUIButton("Retry", cg::Vec2f(center.x, center.y - size.y * 0.15f), cg::Vec2f(size.x * 0.75f, size.y * 0.15f), FLAG_CENTERED)){
        playerHighscore.score = std::max(playerHighscore.score, moneyQueue);
        money += score;
        score = 0;
        blockGunFire = true;
        UpdateSceneChange(SceneGame, false);
    }

    if (cg::GUIButton("Menu", cg::Vec2f(center.x, center.y - size.y * 0.35f), cg::Vec2f(size.x * 0.75f, size.y * 0.15f), FLAG_CENTERED)){
        playerHighscore.score = std::max(playerHighscore.score, moneyQueue);
        money += score;
        score = 0;
        UpdateSceneChange(SceneMainMenu, false);
    }
}

std::string ReplaceNewlines(std::string src){
    for (char& c : src){
        if (c == '\n') c = ' ';
    }
    return src;
}

bool DrawLootbox(Lootbox &lootbox)
{
    if (!lootbox.spinningLootbox && lootbox.IsRolling()) lootbox.spinningLootbox = true;
    else if (!lootbox.spinningLootbox && !lootbox.IsRolling()) return false;

    // Blur background
    cg::PushPrimaryColor(cg::Color(0,0,0,150));
    cg::Rectangle(cg::Vec2f(0,0), cg::Vec2f(cg::GetWindowSize()));
    cg::PopStyle();

    lootbox.Update();

    auto& data = lootbox.GetRollDrawData();
    cg::Rectangle(cg::GetWindowSize() / 2.f, cg::Vec2f(cg::GetWindowWidth(), itemHeight * 1.2f), FLAG_CENTERED);
    for (auto& entry : data){
        cg::Vec2f itemSize = cg::Vec2f(itemWidth, itemHeight);
        cg::PushPrimaryColor(rarityColors[entry.entry->cosmetic->rarity]);
        cg::Rectangle(entry.pos, itemSize);
        cg::PopStyle();

        cg::Texture* tex = entry.entry->cosmetic->tex;
        cg::Vec2f ogSize = tex->GetSize();
        ScaleTex(tex, cg::Vec2f(itemWidth, itemHeight));
        cg::Draw(*tex, cg::Vec2f(entry.pos.x + itemWidth / 2.f - tex->GetSize().x / 2.f, entry.pos.y + itemHeight / 2.f - tex->GetSize().y / 2.f), tex->GetSize());
        tex->SetSize(ogSize);
    }
    cg::Line(cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() / 2.f + itemHeight / 1.5f), cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() / 2.f + itemHeight / 4.f), 5, FLAG_USE_SECONDARY_COLOR);

    if (!lootbox.IsRolling()){
        std::string name = ReplaceNewlines(lootbox.GetRolledCosmetic()->name);
        cg::Text(std::format("You got {}!", name), cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() * 0.375f), FLAG_CENTERED);
        if (cg::GUIButton("Exit", cg::Vec2f(cg::GetWindowWidth() / 2.f, cg::GetWindowHeight() * 0.3f), cg::Vec2f(cg::GetWindowSize() * 0.1f), FLAG_CENTERED)){
            lootbox.spinningLootbox = false;
            CosmeticInfo* cosmetic = lootbox.GetRolledCosmetic();
            if (cosmetic->owned) money += cosmetic->price;
            else if (cosmetic->storeId != ModifierStoreId) cosmetic->owned = true;
            else IncreaseModifierLevel(cosmetic);
        }
    }
    return lootbox.spinningLootbox;
}

// constexpr float Easing(float t){
//     constexpr double PI_D = 3.141592653589;
//     if (t < 1.0 / 6.0) return sin(5 * PI_D * t - 0.5 * PI_D) * 0.5 + 0.5;
//     else return cos(PI_D * t) * 0.5 + 0.5;
// }

constexpr float Easing(float t){
    t = std::clamp(t, 0.0f, 1.0f);
    return 1.0f - std::pow(1.0f - t, 3.0f);
}

bool Lootbox::Update(){
    static float landingJitter, winnerCenterOffset, targetX;
    static double elapsed = 0.0, spinDuration;
    if (rolling){
        if (!chosenWinner){
            rollData.clear();

            int winIndex = itemsBeforeWin;
            int totalItems = itemsBeforeWin + 1 + itemsAfterWin;

            for (int i = 0; i < totalItems; i++)
            {
                LootboxEntry& item = (i == winIndex) ? entrys[rolledEntryIndex] : entrys[rand() % (entrys.size() - 1)];
                LootboxEntryData& data = rollData.emplace_back(&item, cg::Vec2f(0,0));

                data.pos = cg::Vec2f(i * (itemWidth + itemSpacing), cg::GetWindowHeight() / 2.f - itemHeight / 2.f);
            }

            landingJitter = rand() % int(itemWidth * 0.6f) - itemWidth * 0.3f;
            winnerCenterOffset = winIndex * (itemWidth + itemSpacing) + itemWidth / 2.f;
            targetX = cg::GetWindowWidth() / 2.f - winnerCenterOffset + landingJitter;

            for (LootboxEntryData& data : rollData){
                data.startX = data.pos.x;
                data.targetX = data.startX + targetX;
            }

            spinDuration = 10.0 + (rand() % 1000) / 500;

            chosenWinner = true;
        }

        elapsed += cg::GetDeltaTime();
        float t = Easing(elapsed / spinDuration);
        for (auto& data : rollData){
            data.pos.x = std::lerp(data.startX, data.targetX, t);
        }

        bool doneSpinning = elapsed >= spinDuration;

        if (doneSpinning){
            chosenWinner = false;
            rolling = false;
            elapsed = 0;
        }

        return doneSpinning;
    }

    return false;
}