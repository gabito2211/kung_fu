#include "Character.hpp"
#include "Prop.hpp"
#include "Constants.hpp"
#include "SoundManager.hpp"
#include <cmath>
#include <iostream>

Character::Character(float startX, float startY, int initialHealth)
    : isLanding(false),
      health(initialHealth),
      isThrowing(false),
      isHurt(false),
      stunned(false),
      isRolling(false),
      position(startX, startY),
      velocity(0.f, 0.f),
      z(0.f),
      vz(0.f),
      acceleration(0.f, 0.f),
      walkMaxSpeed(3.5f),
      runMaxSpeed(7.0f),
      maxSpeed(3.5f),
      accRate(0.35f),
      friction(0.82f),
      isRunning(false),
      isFallingIntoVoid(false),
      fallenToVoid(false),
      activeAttack(AttackType::None),
      consecutivePunches(0),
      consecutiveKicks(0),
      carryingProp_(nullptr),
      justPickedUp_(false),
      defaultOrigin(12.f, 32.f),
      facingDirection(1) {}

bool Character::loadSpriteSheet(const std::string& path, const sf::IntRect& initialRect,
                               const sf::Vector2f& origin, float scaleFactor) {
    if (!texture.loadFromFile(path)) {
        std::cerr << "Error al cargar textura desde: " << path << "\n";
        return false;
    }
    defaultOrigin = origin;
    sprite.setTexture(texture);
    sprite.setTextureRect(initialRect);
    sprite.setOrigin(defaultOrigin);
    sprite.setScale(static_cast<float>(facingDirection) * scaleFactor, scaleFactor);
    return true;
}

void Character::registerDefaultClips(float baseFrameTime) {
    animator.addClip("idle",       AnimationClip::fromStrip(0, 0, 28, 36, 1, baseFrameTime, true));
    animator.addClip("walk",       AnimationClip::fromStrip(0, 0, 28, 36, 4, baseFrameTime, true));
    animator.addClip("run",        AnimationClip::fromStrip(140, 0, 28, 36, 2, baseFrameTime, true));
    animator.addClip("jump",       AnimationClip::fromStrip(112, 0, 28, 36, 1, baseFrameTime, false));
    animator.addClip("punch",      AnimationClip::fromStrip(28, 72, 28, 36, 3, baseFrameTime, false));
    animator.addClip("kick",       AnimationClip::fromStrip(84, 36, 28, 36, 4, baseFrameTime, false));
    animator.addClip("highkick",   AnimationClip::fromStrip(196, 31, 28, 36, 1, baseFrameTime, false));
    animator.addClip("uppercut",   AnimationClip::fromStrip(111, 72, 28, 36, 2, baseFrameTime, false));
    animator.addClip("flykick",    AnimationClip::fromStrip(0, 108, 28, 36, 1, baseFrameTime, false));
    animator.addClip("roll",       AnimationClip::fromStrip(84, 108, 28, 36, 5, baseFrameTime, true));
    animator.addClip("hurt",       AnimationClip::fromStrip(0, 216, 28, 36, 1, baseFrameTime, false));
    animator.addClip("stun_air",   AnimationClip::fromStrip(84, 108, 28, 36, 1, baseFrameTime, true));
    animator.addClip("stun_ko",    AnimationClip::fromStrip(0, 252, 55, 36, 1, baseFrameTime, true));
    animator.addClip("crouch",     AnimationClip::fromStrip(56, 108, 28, 36, 1, baseFrameTime, false));
    animator.addClip("carry_idle", AnimationClip::fromStrip(0, 180, 28, 36, 1, baseFrameTime, true));
    animator.addClip("carry_walk", AnimationClip::fromStrip(0, 180, 28, 36, 4, baseFrameTime, true));
    animator.addClip("throw",      AnimationClip::fromStrip(168, 180, 28, 36, 2, baseFrameTime, false));
    animator.play("idle");
}

std::string Character::resolveAnimationName() const {
    if (isRolling) return "roll";
    if (stunned) return (z > 0.f) ? "stun_air" : "stun_ko";
    if (isHurt) return "hurt";
    if (isThrowing && animator.hasClip("throw")) return "throw";
    if (activeAttack == AttackType::FlyKick) return "flykick";
    if (activeAttack == AttackType::Uppercut) return "uppercut";
    if (activeAttack == AttackType::HighKick) return "highkick";
    if (activeAttack == AttackType::Kick) return "kick";
    if (activeAttack == AttackType::Punch) return "punch";
    if (z > 0.f) return "jump";
    if (isLanding) return "crouch";

    if (isCarrying()) {
        bool moving = (std::abs(velocity.x) > 0.5f || std::abs(velocity.y) > 0.5f);
        if (moving && animator.hasClip("carry_walk")) return "carry_walk";
        if (!moving && animator.hasClip("carry_idle")) return "carry_idle";
        return moving ? "walk" : "idle";
    }

    if (isRunning && (std::abs(velocity.x) > 0.5f || std::abs(velocity.y) > 0.5f)) return "run";
    if (std::abs(velocity.x) > 0.5f || std::abs(velocity.y) > 0.5f) return "walk";
    return "idle";
}

void Character::syncAnimation(float scaleFactor) {
    animator.play(resolveAnimationName());
    animator.update(sprite, facingDirection, scaleFactor, defaultOrigin,
                    sf::Vector2f(position.x, position.y - z));
}

bool Character::tryPickUp(Prop& prop, float maxReach) {
    if (carryingProp_ != nullptr || isDead() || isHurt || stunned || isRolling || isFallingIntoVoid) {
        return false;
    }
    if (activeAttack != AttackType::None || z != 0.f) {
        return false;
    }
    if (!prop.canBePickedUpBy(position, z, maxReach)) {
        return false;
    }

    prop.pickUp(this);
    carryingProp_ = &prop;
    justPickedUp_ = true;
    isRunning = false;
    maxSpeed = walkMaxSpeed;
    velocity.x *= 0.4f;
    velocity.y *= 0.4f;
    syncCarriedProp();
    return true;
}

bool Character::tryThrowCarried(float throwSpeedX, float throwVz) {
    if (carryingProp_ == nullptr) {
        return false;
    }
    carryingProp_->throwProp(facingDirection, throwSpeedX, throwVz);
    carryingProp_ = nullptr;
    isThrowing = true;
    throwClock.restart();
    if (animator.hasClip("throw")) {
        animator.play("throw", true);
    }
    return true;
}

void Character::dropCarried() {
    if (carryingProp_ != nullptr) {
        carryingProp_->drop();
        carryingProp_ = nullptr;
    }
}

void Character::syncCarriedProp() {
    if (carryingProp_ != nullptr) {
        if (carryingProp_->hasFallen() || isDead()) {
            dropCarried();
            return;
        }
        carryingProp_->updateCarriedPosition(position, z, 56.f);
    }
}

void Character::startAttack(AttackType type) {
    if (isCarrying()) return;
    activeAttack = type;
    attackClock.restart();
    animator.play(resolveAnimationName(), true);

    switch (type) {
        case AttackType::Punch:    SoundManager::instance().play("whiff_punch", 80.f, 1.05f); break;
        case AttackType::Kick:     SoundManager::instance().play("whiff_kick", 85.f, 0.98f);  break;
        case AttackType::Uppercut: SoundManager::instance().play("whoosh_heavy", 95.f, 0.92f); break;
        case AttackType::HighKick: SoundManager::instance().play("whoosh_heavy", 95.f, 1.0f);  break;
        case AttackType::FlyKick:  SoundManager::instance().play("whoosh_heavy", 95.f, 1.08f); break;
        default: break;
    }
}

void Character::clearAttack() {
    activeAttack = AttackType::None;
}

sf::FloatRect Character::getBounds() const {
    return sf::FloatRect(position.x - 15.f, position.y - z - 10.f, 30.f, 20.f);
}

sf::FloatRect Character::getActiveAttackBox() const {
    float width = 0.f;
    float height = 0.f;
    float offsetY = -25.f;
    bool subtractZ = false;

    switch (activeAttack) {
        case AttackType::Punch:
            width = 25.f; height = 20.f; offsetY = -25.f;
            break;
        case AttackType::Kick:
            width = 30.f; height = 20.f; offsetY = -25.f;
            break;
        case AttackType::Uppercut:
            width = 30.f; height = 35.f; offsetY = -45.f;
            break;
        case AttackType::HighKick:
            width = 35.f; height = 25.f; offsetY = -35.f;
            break;
        case AttackType::FlyKick:
            width = 35.f; height = 60.f; offsetY = -25.f; subtractZ = true;
            break;
        case AttackType::None:
        default:
            return sf::FloatRect();
    }

    float boxX = (facingDirection == 1) ? position.x + 5.f : position.x - 5.f - width;
    float boxY = position.y + offsetY - (subtractZ ? z : 0.f);
    return sf::FloatRect(boxX, boxY, width, height);
}

void Character::takeHit(float attackerX, int damage, bool isFinisher, AttackType attackType) {
    if (stunned || isRolling || isHurt || health <= 0) return;

    dropCarried();

    health -= damage;
    if (health < 0) health = 0;

    isHurt = true;
    hurtClock.restart();
    clearAttack();

    if (attackType == AttackType::FlyKick) {
        isRolling = true;
        rollClock.restart();

        float rollSpeed = 9.0f;
        velocity.x = (position.x < attackerX) ? -rollSpeed : rollSpeed;
        velocity.y = 0.f;
        return;
    }

    float knockback = isFinisher ? 18.0f : 6.0f;
    velocity.x = (position.x < attackerX) ? -knockback : knockback;
    velocity.y = 0.f;

    if (isFinisher) {
        stunned = true;
        stunClock.restart();
        vz = 14.0f;
    }
}

void Character::updateTimersAndPhysics(const Tilemap& tilemap, float stunDurationSec) {
    if (isCarrying()) {
        isRunning = false;
        maxSpeed = walkMaxSpeed;
        if (z == 0.f && vz > 0.f) {
            vz = 0.f;
        }
    }

    if (isThrowing && throwClock.getElapsedTime().asSeconds() >= throwDurationSec) {
        isThrowing = false;
    }

    if (stunned) {
        if (stunClock.getElapsedTime().asSeconds() >= stunDurationSec) {
            stunned = false;
        } else if (z > 0.f) {
            acceleration = sf::Vector2f(-10.f * facingDirection, 0.f);
            velocity = sf::Vector2f(-10.f * facingDirection, 0.f);
        } else {
            acceleration = sf::Vector2f(0.f, 0.f);
            velocity = sf::Vector2f(0.f, 0.f);
        }
    }

    if (isLanding && landingClock.getElapsedTime().asSeconds() >= landingDurationSec) {
        isLanding = false;
    }

    bool wasInAir = (z > 0.f);

    if (isRolling) {
        if (rollClock.getElapsedTime().asSeconds() >= 0.55f) {
            isRolling = false;
            velocity.x = 0.f;
        } else {
            acceleration = sf::Vector2f(0.f, 0.f);
            velocity.y = 0.f;
        }
    }

    if (isHurt && hurtClock.getElapsedTime().asMilliseconds() > 250) {
        isHurt = false;
    }

    if (activeAttack != AttackType::None) {
        bool expired = attackClock.getElapsedTime().asMilliseconds() > 350;
        bool landedFlyKick = (activeAttack == AttackType::FlyKick && z == 0.f && attackClock.getElapsedTime().asMilliseconds() > 50);
        if (expired || landedFlyKick) {
            clearAttack();
        }
    }

    if (isFallingIntoVoid) {
        dropCarried();
        vz -= GRAVITY;
        z += vz;
        if (z < -100.f) {
            fallenToVoid = true;
            health = 0;
        }
        sprite.setPosition(position.x, position.y - z);
        return;
    }

    if (!stunned && !isRolling) {
        velocity += acceleration;
    }

    if (acceleration.x == 0.f && !isRolling) {
        velocity.x *= friction;
        if (std::abs(velocity.x) < 0.05f) {
            velocity.x = 0.f;
            isRunning = false;
        }
    }
    if (acceleration.y == 0.f) {
        velocity.y *= friction;
        if (std::abs(velocity.y) < 0.05f) {
            velocity.y = 0.f;
        }
    }

    if (!isRolling) {
        float speedSq = velocity.x * velocity.x + velocity.y * velocity.y;
        if (speedSq > maxSpeed * maxSpeed) {
            float speed = std::sqrt(speedSq);
            velocity.x = (velocity.x / speed) * maxSpeed;
            velocity.y = (velocity.y / speed) * maxSpeed;
        }
    }

    float oldX = position.x;
    float oldY = position.y;

    position.x += velocity.x;
    TileType tileX = tilemap.getTileAtPixel(position.x, position.y);
    TileType prevTileX = tilemap.getTileAtPixel(oldX, position.y);
    if (tileX == TILE_BOX || (prevTileX == TILE_FLOOR && tileX == TILE_HIGH_FLOOR && z < LEDGE_MIN_Z)) {
        position.x = oldX;
        velocity.x = 0.f;
        isRunning = false;
    }

    position.y += velocity.y;
    TileType tileY = tilemap.getTileAtPixel(position.x, position.y);
    TileType prevTileY = tilemap.getTileAtPixel(position.x, oldY);
    if (tileY == TILE_BOX || (prevTileY == TILE_FLOOR && tileY == TILE_HIGH_FLOOR && z < LEDGE_MIN_Z)) {
        position.y = oldY;
        velocity.y = 0.f;
    }

    if (z > 0.f || vz != 0.f) {
        vz -= GRAVITY;
        z += vz;
        if (z <= 0.f) {
            z = 0.f;
            vz = 0.f;

            if (wasInAir && !isFallingIntoVoid && !fallenToVoid && !stunned && !isRolling) {
                isLanding = true;
                landingClock.restart();
            }
        }
    }

    if (z == 0.f && tilemap.getTileAtPixel(position.x, position.y) == TILE_VOID) {
        isFallingIntoVoid = true;
        vz = -1.0f;
    }

    syncCarriedProp();
}

void Character::draw(sf::RenderWindow& window) {
    window.draw(sprite);
}