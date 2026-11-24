#pragma once
#include <SFML/Graphics.hpp>
#include "Tilemap.hpp"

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

    AttackType getActiveAttack() const { return activeAttack; }
    bool isAttackingState() const { return activeAttack != AttackType::None; }

    sf::FloatRect getBounds() const;
    sf::FloatRect getActiveAttackBox() const;

    virtual void takeHit(float attackerX, int damage, bool isFinisher);

protected:
    bool loadSpriteSheet(const std::string& path, const sf::IntRect& initialRect,
                         const sf::Vector2f& origin, float scaleFactor);

    void startAttack(AttackType type);
    void clearAttack();
    void updateTimersAndPhysics(const Tilemap& tilemap, float stunDurationSec);
    void applySpriteAnimation(int startX, int rowY, int frameWidth, int frameHeight,
                              int numFrames, float scaleFactor);

    int health;

    bool isHurt;
    sf::Clock hurtClock;

    bool stunned;
    sf::Clock stunClock;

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

    sf::Texture texture;
    sf::Sprite sprite;
    sf::Clock animationClock;
    int currentFrame;
    float frameTime;
    int facingDirection;
};