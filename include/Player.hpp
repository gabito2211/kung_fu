#pragma once
#include "Character.hpp"

class Player : public Character {
public:
    Player();

    void handleInput();
    void update(const Tilemap& tilemap);

private:
    sf::Clock doubleTapClock;
    int lastDirection;
    bool wasKeyReleased;
    bool prevLeftPressed;
    bool prevRightPressed;

    bool prevZPressed;
    bool prevXPressed;
};