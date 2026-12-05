#include "Player.hpp"
#include "Prop.hpp"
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
    registerDefaultClips(0.12f);
    animator.addClip("blink", AnimationClip::fromStrip(0, 288, 28, 36, 1, 0.12f, true));
}

void Player::handleInput(Prop* nearbyProp) {
    if (isHurt || isRolling || isFallingIntoVoid) return;

    acceleration = sf::Vector2f(0.f, 0.f);

    bool currentLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
    bool currentRight = sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right);

    bool currentZ = sf::Keyboard::isKeyPressed(sf::Keyboard::Z);
    bool zPressedThisFrame = currentZ && !prevZPressed;

    if (zPressedThisFrame) {
        if (isCarrying()) {
            // Si lleva la caja encima, Z la lanza
            tryThrowCarried(11.5f, 4.5f);
        } else if (nearbyProp != nullptr && tryPickUp(*nearbyProp, 38.f)) {
            // Si está cerca de la caja, Z la recoge en vez de golpear
        } else if (activeAttack == AttackType::None && z == 0.f) {
            consecutivePunches++;
            consecutiveKicks = 0;
            if (consecutivePunches >= 3) {
                startAttack(AttackType::Uppercut);
                consecutivePunches = 0;
            } else {
                startAttack(AttackType::Punch);
            }
        }
    }
    prevZPressed = currentZ;

    bool currentX = sf::Keyboard::isKeyPressed(sf::Keyboard::X);
    if (!isCarrying() && currentX && !prevXPressed && activeAttack == AttackType::None) {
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
        if (isCarrying()) {
            // Con la caja encima solo puede caminar (no correr)
            isRunning = false;
            maxSpeed = walkMaxSpeed;
            prevLeftPressed = currentLeft;
            prevRightPressed = currentRight;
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
        }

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

    // Con la caja encima no puede saltar
    if (!isCarrying() &&
        (sf::Keyboard::isKeyPressed(sf::Keyboard::Space) || sf::Keyboard::isKeyPressed(sf::Keyboard::K)) &&
        z == 0.f && activeAttack == AttackType::None) {
        vz = 12.5f;
    }
}

std::string Player::resolveAnimationName() const {
    std::string base = Character::resolveAnimationName();
    if (base == "idle") {
        float elapsed = blinkClock.getElapsedTime().asSeconds();
        if (elapsed >= 3.0f) {
            if (elapsed <= 3.12f) {
                return "blink";
            }
            blinkClock.restart();
        }
    } else {
        blinkClock.restart();
    }
    return base;
}

void Player::update(const Tilemap& tilemap) {
    updateTimersAndPhysics(tilemap, 3.f);
    if (fallenToVoid) return;
    syncAnimation(2.5f);
}