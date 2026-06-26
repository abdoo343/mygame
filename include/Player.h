#pragma once
#include "Character.h"
#include "InventorySystem.h"
#include "EquipmentSystem.h"
#include "Enemy.h"

// Which attribute a level-up boosts. The choice is now DATA, not a blocking
// `cin` prompt — so the real-time (raylib) layer can drive it from a UI later.
enum class LevelUpChoice { VITALITY, STRENGTH };

class Player : public Character {
protected:
    int level;
    int experience;
    int experienceToNextLevel;
    int luckBonus;
    int pendingLevelUps;   // level-ups earned but not yet spent on a stat choice

public:
    // الحقيبة والتجهيز مدمجين داخل اللاعب لأنه الوحيد اللي يحتاجهم بهذا المشروع.
    InventorySystem myBag;
    EquipmentSystem myGear;

    Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity, int luck, int startPotions);

    void Update() override;

    // --- inventory / equipment (return success instead of printing) ---
    void pickUpItem(Item* newItem);
    bool equipItemFromBag(int index);
    bool useItemFromBag(int index);

    // --- combat (pure damage roll, no console I/O) ---
    int  rollAttackDamage(bool& outCrit);   // base + weapon bonus, x2 on a crit
    void attackTarget(Enemy& target);

    // --- progression (pure: XP math queues level-ups; choice applied separately) ---
    void gainExperience(int xp);
    bool hasPendingLevelUp() const { return pendingLevelUps > 0; }
    void applyLevelUpChoice(LevelUpChoice choice);

    // --- read-only stat queries (for the entity/HUD layer) ---
    int  getLevel()                 const { return level; }
    int  getExperience()            const { return experience; }
    int  getExperienceToNextLevel() const { return experienceToNextLevel; }
    int  getTotalLuck();            // luckBonus + gear bonus

    // --- save/load support: read raw progression and overwrite it wholesale ---
    int  getLuckBonus()      const { return luckBonus; }
    int  getAttackPowerRaw() const { return attackPower; }
    void loadProgress(int lvl, int xp, int xpNext, int curHP, int maxHP,
                      int atk, int arm, int luck);

    void printPlayerStats();        // console debug helper (presentation only)
};
