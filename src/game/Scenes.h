#pragma once
#include "game/Game.h"

std::unique_ptr<Scene> makeTitleScene(Game& g);
std::unique_ptr<Scene> makeCreatorScene(Game& g);
std::unique_ptr<Scene> makeClassScene(Game& g, Subject s);
std::unique_ptr<Scene> makeHallwayScene(Game& g, int run);
std::unique_ptr<Scene> makeRecessScene(Game& g);
std::unique_ptr<Scene> makeDodgeballScene(Game& g);
std::unique_ptr<Scene> makeTagScene(Game& g);
std::unique_ptr<Scene> makeHideSeekScene(Game& g);
std::unique_ptr<Scene> makeLunchScene(Game& g);
std::unique_ptr<Scene> makeReportCardScene(Game& g);
