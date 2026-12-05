#pragma once
#include "Character.hpp"
#include "Player.hpp"

class Prop;

class Enemy : public Character {
public:
    Enemy(float startX, float startY);

    void update(const Tilemap& tilemap, const Player& player, Prop* prop = nullptr);

private:
    sf::Clock attackCooldownClock;
    sf::Clock throwCooldownClock;
};