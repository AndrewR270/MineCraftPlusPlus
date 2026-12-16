#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "world/Block.h"
#include <array>
#include <vector>
#include <cctype>

enum class GameState {
    START_MENU,
    PLAYING,
    INVENTORY
};

enum class GameMode {
    SURVIVAL,
    CREATIVE
};

struct ItemStack {
    BlockID id = BlockID::AIR;
    int count = 0;

    bool IsEmpty() const { return id == BlockID::AIR || count <= 0; }
    void Clear() { id = BlockID::AIR; count = 0; }
};

// 36 slots total: 0..8 = Hotbar, 9..35 = Main Inventory
struct PlayerInventory {
    static constexpr int HOTBAR_SIZE = 9;
    static constexpr int TOTAL_SLOTS = 36;

    std::array<ItemStack, TOTAL_SLOTS> slots;
    int selectedHotbarIndex = 0;
    int health = 20;
    int maxHealth = 20;
    float lastDamageTime = -10.0f;

    PlayerInventory() {
        ClearAll();
    }

    void ClearAll() {
        for (auto& s : slots) s.Clear();
        selectedHotbarIndex = 0;
        health = maxHealth;
        lastDamageTime = -10.0f;
    }

    // Populates default starting blocks for Creative mode
    void InitCreativeDefaults() {
        ClearAll();
        health = maxHealth;
    }

    // Adds mined blocks in Survival (stacks up to 64, prioritizes existing stacks)
    bool AddBlock(BlockID id, int amount = 1) {
        if (id == BlockID::AIR || amount <= 0) return false;

        // 1. Try stacking onto existing slots first
        for (int i = 0; i < TOTAL_SLOTS; i++) {
            if (slots[i].id == id && slots[i].count < 64) {
                int space = 64 - slots[i].count;
                int toAdd = (amount < space) ? amount : space;
                slots[i].count += toAdd;
                amount -= toAdd;
                if (amount <= 0) return true;
            }
        }

        // 2. Place remaining into first empty slot
        for (int i = 0; i < TOTAL_SLOTS; i++) {
            if (slots[i].IsEmpty()) {
                int toAdd = (amount < 64) ? amount : 64;
                slots[i].id = id;
                slots[i].count = toAdd;
                amount -= toAdd;
                if (amount <= 0) return true;
            }
        }
        return false;
    }

    // Consumes 1 block from the active hotbar slot when placing in Survival
    bool ConsumeActiveBlock() {
        ItemStack& active = slots[selectedHotbarIndex];
        if (active.IsEmpty()) return false;
        active.count--;
        if (active.count <= 0) {
            active.Clear();
        }
        return true;
    }

    BlockID GetActiveBlockID() const {
        return slots[selectedHotbarIndex].id;
    }

    const ItemStack& GetActiveStack() const {
        return slots[selectedHotbarIndex];
    }

    void TakeDamage(int amount, float currentTime) {
        if (amount <= 0 || health <= 0) return;
        health = (health - amount > 0) ? (health - amount) : 0;
        lastDamageTime = currentTime;
    }
    
    void Heal(int amount) {
        if (amount <= 0 || health <= 0) return;
        health = (health + amount < maxHealth) ? (health + amount) : maxHealth;
    }
};

#endif