#ifndef GUI_H
#define GUI_H

#include "CGGL/cggl.h"

#include "cosmetics.h"

void DrawStore(StoreCatalogue* store, Player& player, cg::Font* descriptionFont);

void DrawLeaderboard(Highscore playerHighscore, cg::Texture* playerTex);

void DrawDeathScreen(Highscore& playerHighscore);

#endif