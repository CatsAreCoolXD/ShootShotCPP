#pragma once

class Player;
class Highscore;

inline const std::string rarityNames[6] = {
    "Common",
    "Rare",
    "Epic",
    "Legendary",
    "Mythical",
    "Heavenly",
};

enum Rarity {
    Common,
    Rare,
    Epic,
    Legendary,
    Mythical,
    Heavenly
};

enum StoreId {
    CharacterStoreId,
    GunStoreId,
    ModifierStoreId
};

struct CosmeticInfo {
    int id;
    std::string name;
    std::string description;
    std::string texPath;
    int price;
    Rarity rarity;

    float gunPower = 1.f;
    double gunReloadTime = 0.25; // Seconds
    float gunSpread = 0.f;
    float scale = 0.05f; // Scale for the guns
    float rotationOffset = 0.f;

    cg::Texture* tex = nullptr;
    bool owned = false;
    StoreId storeId;
};

enum TexScalingMethod {
    TSCLinear,
    TSCNearest
};

struct StoreCatalogue {
    int nItems = 0;
    StoreId storeId;
    std::vector<CosmeticInfo> cosmeticsInfo;
    TexScalingMethod scalingMethod;

    std::vector<cg::Texture*> textures;
};

// https://www.color-hex.com/color-palette/38466
inline const cg::Color rarityColors[6] = {
    cg::Color(255,255,255),
    cg::Color(0,112,221),
    cg::Color(163,53,238),
    cg::Color(255,128,0),
    cg::Color(245,66,230),
    cg::Color(255,234,20)
};

enum CharacterId {
    CIDCoolDude,
    CIDColdFace,
    CIDCryingFace,
    CIDFlabbergasted,
    CIDSkull,
    CIDVerity,
    CIDAngryFace,
    CIDPsychopath,
    CIDDinosaur,
    CIDLaughing,
    CIDAga,
    CIDDevil,
    CIDMuga,
    CIDCat,
    CIDDog,
    CIDLastItem
};

enum GunId {
    GIDPistol,
    GIDRustyBarrel,
    GIDAK47,
    GIDSawedOffShotgun,
    GIDRevolver,
    GIDFlamethrower,
    GIDGrenadeLauncher,
    GIDSniperRifle,
    GIDSniperRifleGreen,
    GIDBazooka,
    GIDSubmachineGun,
    GIDLaserGun,
    GIDGasterBlaster,
    GIDMinigun,
    GIDSuppressedPistol,
    GIDBetsy,
    GIDTeleporter,
    GIDMaxwell,
    GIDEmeraldGun,
    GIDLastItem
};

/*
        {
            name, 
            desc, 
            path, 
            price, 
            rarity,
            power,
            reloadTime,
            spread,
            scale,
            rotationOffset
        },
*/
inline StoreCatalogue characterStore {
    CIDLastItem,
    CharacterStoreId,

    {
        {
            CIDCoolDude,
            "Cool Dude",
            "A cool dude. He likes his sunglasses.\n\nNo perks.",
            "tex/characters/cooldude.png",
            0,
            Common
        },
        {
            CIDColdFace,
            "Cold Face",
            "Someone turn the AC off!\n\n- Freezing: Time moves slower.",
            "tex/characters/coldface.png",
            449,
            Common
        },
        {
            CIDCryingFace,
            "Crying Face",
            "Become #1 on the leaderboard to shush them.\n\n- Propelling Tears:\nLaunches tears that decrease your gravity.",
            "tex/characters/cryingface.png",
            499,
            Common
        },
        {
            CIDFlabbergasted,
            "Flabbergasted",
            "What are they shocked at?!\n\n- Shocked: Coins are worth +2.",
            "tex/characters/flabbergasted.png",
            1999,
            Rare
        },
        {
            CIDSkull,
            "Skull",
            ":skull:\n\n- Undead: Immune to death but coins are nerfed.", // To be changed
            "tex/characters/skull.png",
            2499,
            Rare
        },
        {
            CIDVerity,
            "Verity",
            "Ask him anything! He knows everything.\n\n- Verity: Predicts what's coming next.",
            "tex/characters/verity.png",
            9999,
            Legendary
        },
        {
            CIDAngryFace,
            "Angry Face",
            "Why'd you make them mad??\n\n- Rage: Speeds up time.",
            "tex/characters/angryface.png",
            2299,
            Rare
        },
        {
            CIDPsychopath,
            "Psychopath",
            "Who knows what they're up to...\n\n- Crazy: On RMB, teleport to the nearest coin.",
            "tex/characters/psychopath.png",
            11999,
            Legendary
        },
        {
            CIDDinosaur,
            "Dinosaur",
            "They look stupid.\n\n- Apex Predator: Coins run away from you,\nbut they're worth more.",
            "tex/characters/dinosaur.png",
            4999,
            Epic
        },
        {
            CIDLaughing,
            "Laughing Face",
            "They're just here to have fun :)\n\n- Curious: You attract coins, but they're worth less.",
            "tex/characters/laughing.png",
            12499,
            Legendary
        },
        {
            CIDAga,
            "Aga",
            "Aga.\n\n- Aga: Aga. Aga. Aga.",
            "tex/characters/aga.png",
            29999,
            Mythical
        },
        {
            CIDDevil,
            "Devil",
            "Don't make him angry.\n\n- Tartarus: Coins are worth double,\nbut all screen edges kill you.",
            "tex/characters/devil.png",
            12999,
            Legendary
        },
        {
            CIDMuga,
            "MUGA",
            "MUGA\n\n- MUGA: MUGA MUGA MUGA",
            "tex/characters/MUGA.png",
            29999,
            Mythical
        },
        {
            CIDCat,
            "Cat",
            "Meow.\n\n- Furminization: Fireballs become balls of wool.\n- Cutiepie: Coins give you extra cutie-points.",
            "tex/characters/cat.png",
            4999,
            Epic
        },
        {
            CIDDog,
            "Dog",
            "Woof.\n\n- Walkies: Reload time is reduced by 40%.",
            "tex/characters/dog.png",
            4999,
            Epic
        }
    },

    TSCLinear
};

#define GUN_VAR_INFINITY FLT_MAX

inline StoreCatalogue gunStore {
    GIDLastItem,
    GunStoreId,

    {
        {
            GIDPistol,
            "Pistol",
            "Slow reload time and power. It just sucks.",
            "tex/guns/1.png",
            0,
            Common,
            1.f,
            0.35f,
            0.1f
        },
        {
            GIDRustyBarrel,
            "Rusty Barrel",
            "An old, rusty and boring shotgun.",
            "tex/guns/shotgun.png",
            699,
            Common,
            1.75f,
            0.6f,
            0.5f
        },
        {
            GIDAK47,
            "AK-47",
            "Powerful assault rifle. Shoots very fast.",
            "tex/guns/AK47.png",
            2199,
            Rare,
            0.75f,
            0.05f,
            0.2f
        },
        {
            GIDSawedOffShotgun,
            "Sawed-Off\nShotgun",
            "A shotgun with it's edge sawed off.",
            "tex/guns/SawedOffShotgun.png",
            1499,
            Rare,
            2.25f,
            0.5f,
            0.8f
        },
        {
            GIDRevolver,
            "Revolver",
            "A revolver recovered from the 19th century. It's old.\n\n- Old Age: 1 in 10 chance for the gun not to work.",
            "tex/guns/Revolver.png",
            399,
            Common,
            1.5f,
            0.3f,
            0.1f
        },
        {
            GIDFlamethrower,
            "Flamethrower",
            "Propels you with fire. Might be a bit unstable.\n\n- Extreme Heat: Coins melt into pure gold because of\nthe flamethrower's flames, making them worth more.",
            "tex/guns/38.png",
            27999,
            Mythical,
            2.f,
            0.05f,
            0.5f,
            0.1f
        },
        {
            GIDGrenadeLauncher,
            "Grenade\nLauncher",
            "Shoots grenades that launches you when exploding.\n\n- Grenades: Looks cooler, meaning more style points.",
            "tex/guns/44.png",
            9999,
            Legendary,
            3.f,
            1.f,
            0.4f,
            0.1f
        },
        {
            GIDSniperRifle,
            "Sniper\nRifle",
            "Insane power but insane reloading time.\n\n- 360 No Scope: Spin the rifle for more style points.",
            "tex/guns/49.png",
            5999,
            Epic,
            4.f,
            1.f,
            0.2f,
            0.15f
        },
        {
            GIDSniperRifleGreen,
            "Camo Sniper\nRifle",
            "Better sniper rifle.\n\n- 180 No Scope: Spin the rifle for more style points.",
            "tex/guns/50.png",
            6999,
            Epic,
            5.f,
            1.f,
            0.1f,
            0.15f
        },
        {
            GIDBazooka,
            "Bazooka",
            "Shoots missiles.\n\n- Big Boy: Launches you twice when shooting.\nLong reload time.",
            "tex/guns/45.png",
            10999,
            Legendary,
            4.f,
            1.f,
            0.5f,
            0.2f
        },
        {
            GIDSubmachineGun,
            "Submachine Gun",
            "Shoots really fast but has low power.",
            "tex/guns/15.png",
            1799,
            Rare,
            0.3f,
            0.08f,
            0.1f
        },
        {
            GIDLaserGun,
            "Laser Gun",
            "Gravity is a thing of the past.",
            "tex/guns/Icon29_19.png",
            49999,
            Heavenly,
            GUN_VAR_INFINITY,
            0.f,
            0.f,
            0.05f,
            45.f
        },
        {
            GIDGasterBlaster,
            "Gaster Blaster",
            "Very, very interesting.\n\n- Opposite Blast: Launches you at your cursor.\n- Photons Reading Negative:\nDark energy gives more style points.",
            "tex/guns/gasterblaster.png",
            66666,
            Heavenly,
            2.f,
            0.f,
            0.f,
            0.05f,
            180.f
        },
        {
            GIDMinigun,
            "Minigun",
            "Pew pew pew!",
            "tex/guns/11.png",
            1999,
            Rare,
            0.5f,
            0.05f,
            1.f,
            0.1f
        },
        {
            GIDSuppressedPistol,
            "Suppressed Pistol",
            "For all your quiet needs.",
            "tex/guns/5.png",
            599,
            Common,
            1.2f,
            0.3f,
            0.05f
        },
        {
            GIDBetsy,
            "Betsy",
            "Straight from the 18th century.",
            "tex/guns/Betsy.png",
            899,
            Common,
            1.75f,
            0.5f,
            0.4f
        },
        {
            GIDTeleporter,
            "Teleporter",
            "Magic machine.\n\n- Teleportation: Teleports you to your cursor on click.",
            "tex/guns/Icon29_40.png",
            19999,
            Mythical,
            GUN_VAR_INFINITY,
            0.75f,
            0.f,
            0.05f,
            45.f
        },
        {
            GIDMaxwell,
            "Maxwell",
            "Meow.\n\n- Furpower: Turns you into a furry.",
            "tex/guns/maxwell.png",
            9999,
            Legendary,
            2.f,
            0.5f,
            0.1f,
            0.05f,
            0.f
        },
        {
            GIDEmeraldGun,
            "Emerald Gun",
            "Oh you're rich...\n\n- Money Shower: Coins are worth double.",
            "tex/guns/Icon29_08.png",
            7499,
            Epic,
            1.5f,
            0.5f,
            0.f,
            0.05f,
            45.f
        }
    },

    // Textures are pixel art so scale them appropriatly.
    TSCNearest
};

inline float maxGunPower = 0.f;
inline double maxGunReloadTime = 0.f;
inline float maxGunSpread = 0.f;

enum ModifierID {
    MIDCoinValue,
    MIDCoinAmount,
    MIDMaxSpeed,
    MIDLastItem
};

inline StoreCatalogue modifierStore {
    MIDLastItem,
    ModifierStoreId,
    {
        {
            MIDCoinValue,
            "Coin Value",
            "${} -> ${}",
            "tex/coins/coin1.png",
            8, // Instead of price this will be used as the current value of the modifier
            Epic,
            3, // This will be used as level
            2 // This will be used as increment when buying
        },
        {
            MIDCoinAmount,
            "Amount of Coins",
            "{} -> {}",
            "tex/coins/coin1.png",
            1, // Instead of price this will be used as the current value of the modifier
            Legendary,
            6, // This will be used as level
            1 // This will be used as increment when buying
            
        },
        {
            MIDMaxSpeed,
            "Max Speed",
            "{} -> {}",
            "tex/characters/cooldude.png",
            500, // Instead of price this will be used as the current value of the modifier
            Rare,
            2, // This will be used as level
            250 // This will be used as increment when buying
        }
    },

    TSCLinear
};

inline int& coinValue = modifierStore.cosmeticsInfo[0].price;
inline int& amountOfCoins = modifierStore.cosmeticsInfo[1].price;
inline int& maxSpeed = modifierStore.cosmeticsInfo[2].price;

#include "game.h"

void IncreaseModifierLevel(CosmeticInfo* modifier);

inline std::vector<StoreCatalogue*> storeCatalogues = {&characterStore, &gunStore, &modifierStore};

void LoadStoreCatalogues(Player& player);
void FreeStoreCatalogues();

struct LootboxEntry {
    CosmeticInfo* cosmetic = nullptr;
    int weight = 0;
};

struct LootboxEntryData {
    LootboxEntry* entry = nullptr;
    cg::Vec2f pos;
    float startX, targetX;
};

class Lootbox {
    public:
        Lootbox() = default;
        Lootbox(const std::vector<LootboxEntry>& entrys) : entrys(entrys) {}

        int Roll(int raritySacrificed = 0);
        bool IsRolling() const { return rolling; }
        CosmeticInfo* GetRolledCosmetic() { return entrys[rolledEntryIndex].cosmetic; }
        bool HasRolledCosmetic() { return chosenWinner; }

        bool Update();
        void AddEntry(LootboxEntry entry) { entrys.push_back(entry); }
        const std::vector<LootboxEntryData>& GetRollDrawData() const { return rollData; }

        // I got lazy
        bool spinningLootbox = false;
    private:
        std::vector<LootboxEntry> entrys;
        std::vector<LootboxEntryData> rollData;
        bool rolling = false;
        bool chosenWinner = false;

        int rolledEntryIndex = -1;
};

inline CosmeticInfo* FindGun(GunId target){
    for (auto& cosmetic : gunStore.cosmeticsInfo){
        if (cosmetic.id == target) return &cosmetic;
    }
    return nullptr;
}

inline CosmeticInfo* FindCharacter(CharacterId target){
    for (auto& cosmetic : characterStore.cosmeticsInfo){
        if (cosmetic.id == target) return &cosmetic;
    }
    return nullptr;
}

inline Lootbox everythingLootbox;
inline Lootbox gunLootbox;
inline Lootbox characterLootbox;

void FillLootboxes();