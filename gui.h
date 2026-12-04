#ifndef GUI_H
#define GUI_H

#include "CGGL/cggl.h"

#include "cosmetics.h"

void DrawStore(StoreCatalogue* store, Player& player, cg::Font* descriptionFont);

void DrawLeaderboard(Highscore playerHighscore, cg::Texture* playerTex);

void DrawDeathScreen(Highscore& playerHighscore);

bool DrawLootbox(Lootbox& lootbox);

const int itemsBeforeWin = 60;
const int itemsAfterWin = 6;
const float itemWidth = 150.f;
const float itemHeight = 150.f;
const float itemSpacing = 3.f;

#endif