#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "Tilemap.hpp"
#include "Animation.hpp"

class Prop;

enum class AttackType {
    None,
    Punch,
    Kick,
    Uppercut,
    HighKick,
    FlyKick
};

class Character {
public:

    bool isThrowingState() const { return isThrowing; }

    Character(float startX, float startY, int initialHealth);
    virtual ~Character() = default;

    virtual void draw(sf::RenderWindow& window);

    float getDepthY() const { return position.y; }
    sf::Vector2f getPosition() const { return position; }
    int getFacingDirection() const { return facingDirection; }

    int getHealth() const { return health; }
    bool isDead() const { return health <= 0; }
    bool hasFallen() const { return fallenToVoid; }
    bool isHurtState() const { return isHurt; }
    bool isStunnedState() const { return stunned; }
    bool isRollingState() const { return isRolling; }

    AttackType getActiveAttack() const { return activeAttack; }
    bool isAttackingState() const { return activeAttack != AttackType::None; }
    bool isLandingState() const { return isLanding; }

    // Estado y acciones para cargar/lanzar objetos (Prop)
    bool isCarrying() const { return carryingProp_ != nullptr; }
    bool tryPickUp(Prop& prop, float maxReach = 38.f);
    bool tryThrowCarried(float throwSpeedX = 11.5f, float throwVz = 4.5f);
    void dropCarried();
    void syncCarriedProp();

    sf::FloatRect getBounds() const;
    sf::FloatRect getActiveAttackBox() const;

    virtual void takeHit(float attackerX, int damage, bool isFinisher,
                         AttackType attackType = AttackType::None);

protected:
    bool loadSpriteSheet(const std::string& path, const sf::IntRect& initialRect,
                         const sf::Vector2f& origin, float scaleFactor);
    void registerDefaultClips(float baseFrameTime = 0.12f);
    virtual std::string resolveAnimationName() const;
    void syncAnimation(float scaleFactor = 2.5f);

    bool isLanding;
    sf::Clock landingClock;
    float landingDurationSec = 0.25f;

    void startAttack(AttackType type);
    void clearAttack();
    void updateTimersAndPhysics(const Tilemap& tilemap, float stunDurationSec);

    int health;

    bool isIdle() const {
        return !stunned && !isHurt && !isRolling && !isFallingIntoVoid &&
               !fallenToVoid && !isAttackingState() && z == 0.f &&
               std::abs(velocity.x) <= 0.5f && std::abs(velocity.y) <= 0.5f;
    }

    bool isThrowing;
    sf::Clock throwClock;
    float throwDurationSec = 0.25f;

    bool isHurt;
    sf::Clock hurtClock;

    bool stunned;
    sf::Clock stunClock;

    bool isRolling;
    sf::Clock rollClock;

    sf::Vector2f position;
    sf::Vector2f velocity;
    float z;
    float vz;

    sf::Vector2f acceleration;
    float walkMaxSpeed;
    float runMaxSpeed;
    float maxSpeed;
    float accRate;
    float friction;

    bool isRunning;
    bool isFallingIntoVoid;
    bool fallenToVoid;

    AttackType activeAttack;
    sf::Clock attackClock;
    int consecutivePunches;
    int consecutiveKicks;

    Prop* carryingProp_;
    bool justPickedUp_;

    sf::Texture texture;
    sf::Sprite sprite;
    sf::Vector2f defaultOrigin;
    Animator animator;
    int facingDirection;
};