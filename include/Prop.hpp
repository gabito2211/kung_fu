#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Tilemap.hpp"

class Character;

class Prop {
public:
    Prop(float startX, float startY, float width = 32.f, float height = 24.f,
         float startZ = 0.f, float mass = 1.f);

    bool loadTexture(const std::string& filepath,
                     const sf::IntRect& rect = sf::IntRect(),
                     const sf::Vector2f& origin = sf::Vector2f(0.f, 0.f),
                     float scaleFactor = 1.f);

    void setFallbackColor(const sf::Color& fillColor,
                          const sf::Color& outlineColor = sf::Color::Black,
                          float outlineThickness = 2.f);

    void applyPush(const sf::Vector2f& impulse);
    void pushFrom(float pusherX, float pusherY, float force);

    bool canBePickedUpBy(const sf::Vector2f& carrierPos, float carrierZ, float maxReach = 38.f) const;
    void pickUp(const Character* carrier);
    void drop();
    void updateCarriedPosition(const sf::Vector2f& carrierPos, float carrierZ, float overheadHeight = 56.f);
    void throwProp(int facingDirection, float throwSpeedX = 11.5f, float throwVz = 4.5f);

    void update(const Tilemap& tilemap);
    void draw(sf::RenderWindow& window);

    float getDepthY() const { return position.y; }
    sf::Vector2f getPosition() const { return position; }
    float getZ() const { return z; }
    bool hasFallen() const { return fallenToVoid; }
    bool isFallingVoid() const { return isFallingIntoVoid; }
    bool isCarried() const { return carried_; }
    bool isThrownActive() const { return thrownActive_; }
    const Character* getThrower() const { return thrower_; }
    void consumeThrownHit() { thrownActive_ = false; thrower_ = nullptr; }

    sf::FloatRect getBounds() const;

private:
    sf::Vector2f position;
    sf::Vector2f velocity;
    float z;
    float vz;

    float width;
    float height;
    float mass;
    float friction;

    bool isFallingIntoVoid;
    bool fallenToVoid;

    bool carried_;
    bool thrownActive_;
    const Character* thrower_;

    bool hasTexture;
    sf::Texture texture;
    sf::Sprite sprite;
    float spriteScale;
    sf::RectangleShape fallbackShape;
};