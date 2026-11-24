#pragma once
#include "Character.hpp"
#include "Player.hpp"

class Enemy : public Character {
public:
    Enemy(float startX, float startY);

    void update(const Tilemap& tilemap, const Player& player);

private:
    sf::Clock attackCooldownClock;
};