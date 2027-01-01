#pragma once
#include <stdint.h>
#include "interaction.h"
namespace play {
struct Game;
enum class WizardPhase : uint8_t { Unseen, Active, Beaten };
constexpr unsigned WizardHealth = 2000, SparkLimit = 6;
struct Spark {
    int32_t x = 0, y = 0; // world-space, 256 units per tile
    int8_t vx = 0, vy = 0;
    uint16_t life = 0;
};
struct Wizard {
    WizardPhase phase{};
    int16_t x = 0, y = 0;
    uint16_t hp = 0;
    uint8_t delay = 0, burst = 0, tier = 0, hurt = 0;
    int8_t kx = 0, ky = 0;
    Spark sparks[SparkLimit]{};
    bool beatenBefore = false;
    bool defeated() const { return beatenBefore || phase == WizardPhase::Beaten; }
};
bool validWizard(const Wizard &);
void enterSky(Game &);
bool wizardAt(const Game &, int x, int y);
void bossHurt(rules::Combat &, int &delay, int burst, int damage, int dx, int dy);
bool strikeWizard(Game &);
void damageWizard(Game &, int amount, int dx, int dy);
void tickWizard(Game &);
} // namespace play
