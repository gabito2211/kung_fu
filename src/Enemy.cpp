#include "Enemy.hpp"
#include "Prop.hpp"
#include "Constants.hpp"
#include <cmath>
#include <cstdlib>

Enemy::Enemy(float startX, float startY)
    : Character(startX, startY, 10000) {
    walkMaxSpeed = 3.0f;
    runMaxSpeed = 6.5f;
    maxSpeed = walkMaxSpeed;
    accRate = 0.35f;
    friction = 0.82f;

    loadSpriteSheet("assets/sprites/alex.png",
                    sf::IntRect(0, 0, 24, 32),
                    sf::Vector2f(12.f, 32.f),
                    2.5f);
    registerDefaultClips(0.12f);
}

void Enemy::update(const Tilemap& tilemap, const Player& player, Prop* prop) {
    acceleration = sf::Vector2f(0.f, 0.f);

    if (!stunned && !isRolling && !isHurt && !isFallingIntoVoid) {
        sf::Vector2f playerPos = player.getPosition();
        float distX = playerPos.x - position.x;
        float distY = playerPos.y - position.y;
        float distance = std::sqrt(distX * distX + distY * distY);

        if (isCarrying()) {
            // Con objeto encima: solo camina hacia el jugador y lo lanza cuando tiene tiro limpio
            isRunning = false;
            maxSpeed = walkMaxSpeed;

            if (distX < -5.f) {
                acceleration.x = -accRate;
                facingDirection = -1;
            } else if (distX > 5.f) {
                acceleration.x = accRate;
                facingDirection = 1;
            }

            if (distY < -5.f) {
                acceleration.y = -accRate;
            } else if (distY > 5.f) {
                acceleration.y = accRate;
            }

            float absDistX = std::abs(distX);
            float absDistY = std::abs(distY);
            bool facingPlayer = (distX > 0.f && facingDirection == 1) ||
                                (distX < 0.f && facingDirection == -1);

            if (facingPlayer && absDistY < 20.f && absDistX >= 35.f && absDistX <= 240.f &&
                throwCooldownClock.getElapsedTime().asSeconds() > 1.4f) {
                if (tryThrowCarried(10.5f, 4.0f)) {
                    throwCooldownClock.restart();
                }
            }
        } else {
            bool canSeekProp = (prop != nullptr && !prop->isCarried() &&
                                !prop->isThrownActive() && !prop->hasFallen() &&
                                !prop->isFallingVoid() && prop->getZ() <= 5.f);

            if (canSeekProp && prop->canBePickedUpBy(position, z, 38.f) &&
                activeAttack == AttackType::None && z == 0.f) {
                tryPickUp(*prop, 38.f);
            }

            // Decidir si ir por el objeto o perseguir directamente al jugador
            bool goForProp = false;
            if (canSeekProp && distance > 90.f) {
                float propDx = prop->getPosition().x - position.x;
                float propDy = prop->getPosition().y - position.y;
                float propDist = std::sqrt(propDx * propDx + propDy * propDy);
                if (propDist < distance * 0.85f) {
                    goForProp = true;
                    isRunning = (propDist > 160.f);
                    maxSpeed = isRunning ? runMaxSpeed : walkMaxSpeed;

                    if (activeAttack == AttackType::None) {
                        if (propDx < -5.f) {
                            acceleration.x = -accRate;
                            facingDirection = -1;
                        } else if (propDx > 5.f) {
                            acceleration.x = accRate;
                            facingDirection = 1;
                        }

                        if (propDy < -5.f) {
                            acceleration.y = -accRate;
                        } else if (propDy > 5.f) {
                            acceleration.y = accRate;
                        }
                    }
                }
            }

            if (!goForProp) {
                isRunning = (distance > 200.f);
                maxSpeed = isRunning ? runMaxSpeed : walkMaxSpeed;

                if (distance < 45.f && activeAttack == AttackType::None &&
                    attackCooldownClock.getElapsedTime().asSeconds() > 1.2f) {
                    if (z > 0.f) {
                        startAttack(AttackType::FlyKick);
                    } else {
                        int choice = std::rand() % 2;
                        if (choice == 0) {
                            consecutivePunches++;
                            consecutiveKicks = 0;
                            if (consecutivePunches >= 3) {
                                startAttack(AttackType::Uppercut);
                                consecutivePunches = 0;
                            } else {
                                startAttack(AttackType::Punch);
                            }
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
                    attackCooldownClock.restart();
                }

                if (activeAttack == AttackType::None) {
                    if (distX < -5.f) {
                        acceleration.x = -accRate;
                        facingDirection = -1;
                    } else if (distX > 5.f) {
                        acceleration.x = accRate;
                        facingDirection = 1;
                    }

                    if (distY < -5.f) {
                        acceleration.y = -accRate;
                    } else if (distY > 5.f) {
                        acceleration.y = accRate;
                    }
                }
            }
        }

        if (!isCarrying() && z == 0.f) {
            float lookAheadX = position.x + (velocity.x > 0 ? 30.f : -30.f);
            if (tilemap.getTileAtPixel(lookAheadX, position.y) == TILE_VOID) {
                vz = 12.5f;
            }
        }
    }

    updateTimersAndPhysics(tilemap, 3.f);
    if (fallenToVoid) return;

    syncAnimation(2.5f);
}