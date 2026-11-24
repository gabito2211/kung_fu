#include "Player.hpp"
#include "Constants.hpp"
#include <cmath>

Player::Player()
    : Character(150.f, 480.f, 10000),
      lastDirection(0),
      wasKeyReleased(true),
      prevLeftPressed(false),
      prevRightPressed(false),
      prevZPressed(false),
      prevXPressed(false) {
    walkMaxSpeed = 4.0f;
    runMaxSpeed = 8.0f;
    maxSpeed = walkMaxSpeed;
    accRate = 0.4f;
    friction = 0.82f;

    loadSpriteSheet("assets/sprites/ryan.png",
                    sf::IntRect(0, 0, 18, 32),
                    sf::Vector2f(12.f, 32.f),
                    2.5f);
}

void Player::handleInput() {
   
    if (isHurt || isFallingIntoVoid) return;

    acceleration = sf::Vector2f(0.f, 0.f);

    bool currentLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
    bool currentRight = sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right);

    bool currentZ = sf::Keyboard::isKeyPressed(sf::Keyboard::Z);
    if (currentZ && !prevZPressed && activeAttack == AttackType::None && z == 0.f) {
        consecutivePunches++;
        consecutiveKicks = 0;
        if (consecutivePunches >= 3) {
            startAttack(AttackType::Uppercut);
            consecutivePunches = 0;
        } else {
            startAttack(AttackType::Punch);
        }
    }
    prevZPressed = currentZ;

    bool currentX = sf::Keyboard::isKeyPressed(sf::Keyboard::X);
    if (currentX && !prevXPressed && activeAttack == AttackType::None) {
        if (z > 0.f) {
            startAttack(AttackType::FlyKick);
        } else {
            consecutiveKicks++;
            consecutivePunches = 0;
            if (consecutiveKicks >= 3) {
                startAttack(AttackType::HighKick);
                consecutiveKicks = 0;
            } else {
                startAttack(AttackType::Kick);
            }
        }
    }
    prevXPressed = currentX;

    if (activeAttack == AttackType::Punch || activeAttack == AttackType::Kick) {
        acceleration.x = 0.f;
    } else {
        if (currentLeft && !prevLeftPressed) {
            if (lastDirection == -1 && wasKeyReleased && doubleTapClock.getElapsedTime().asMilliseconds() < 300) {
                isRunning = true;
            } else {
                lastDirection = -1;
                isRunning = false;
            }
            doubleTapClock.restart();
            wasKeyReleased = false;
        }
        if (!currentLeft && prevLeftPressed) wasKeyReleased = true;

        if (currentRight && !prevRightPressed) {
            if (lastDirection == 1 && wasKeyReleased && doubleTapClock.getElapsedTime().asMilliseconds() < 300) {
                isRunning = true;
            } else {
                lastDirection = 1;
                isRunning = false;
            }
            doubleTapClock.restart();
            wasKeyReleased = false;
        }
        if (!currentRight && prevRightPressed) wasKeyReleased = true;

        prevLeftPressed = currentLeft;
        prevRightPressed = currentRight;

        maxSpeed = isRunning ? runMaxSpeed : walkMaxSpeed;

        if (currentLeft) {
            acceleration.x = -accRate;
            facingDirection = -1;
        }
        if (currentRight) {
            acceleration.x = accRate;
            facingDirection = 1;
        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) {
            acceleration.y = -accRate;
            isRunning = false;
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) {
            acceleration.y = accRate;
            isRunning = false;
        }
    }

    if (!currentLeft && !currentRight && std::abs(velocity.x) < 0.5f) {
        isRunning = false;
    }

    if ((sf::Keyboard::isKeyPressed(sf::Keyboard::Space) || sf::Keyboard::isKeyPressed(sf::Keyboard::K)) &&
        z == 0.f && activeAttack == AttackType::None) {
        vz = 12.5f;
    }
}

void Player::update(const Tilemap& tilemap) {
    updateTimersAndPhysics(tilemap, 3.f);
    if (fallenToVoid) return;

    int frameWidth = 28;
    int frameHeight = 36;
    int startX = 0;
    int rowY = 0;
    int numFrames = 1;

    if (stunned) {
        rowY = (z > 0.f) ? 216 : 252;
        startX = 0;
        startX = 0;
         if(z == 0.f)
         {
            frameWidth = 55;
         }
        numFrames = 1;
    } else if (isHurt) {
        rowY = 216; startX = 0; numFrames = 1;
    } else if (activeAttack == AttackType::FlyKick) {
        rowY = 108; startX = 0; numFrames = 1;
    } else if (activeAttack == AttackType::Uppercut) {
        rowY = 72; startX = 111; numFrames = 2;
    } else if (activeAttack == AttackType::HighKick) {
        rowY = 31; startX = 196; numFrames = 1;
    } else if (activeAttack == AttackType::Kick) {
        rowY = 36; startX = 84; numFrames = 4;
    } else if (activeAttack == AttackType::Punch) {
        rowY = 36; startX = 0; numFrames = 3;
    } else if (z > 0.f) {
        rowY = 0; startX = 112; numFrames = 1;
    } else if (isRunning && (std::abs(velocity.x) > 0.5f || std::abs(velocity.y) > 0.5f)) {
        rowY = 0; startX = 140; numFrames = 2;
    } else if (std::abs(velocity.x) > 0.5f || std::abs(velocity.y) > 0.5f) {
        rowY = 0; startX = 0; numFrames = 4;
    }

    applySpriteAnimation(startX, rowY, frameWidth, frameHeight, numFrames, 2.5f);
}