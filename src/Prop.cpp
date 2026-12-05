#include "Prop.hpp"
#include "Character.hpp"
#include "Constants.hpp"
#include "SoundManager.hpp"
#include <cmath>
#include <iostream>

Prop::Prop(float startX, float startY, float width, float height,
           float startZ, float mass)
    : position(startX, startY),
      velocity(0.f, 0.f),
      z(startZ),
      vz(0.f),
      width(width),
      height(height),
      mass(mass > 0.1f ? mass : 1.f),
      friction(0.85f),
      isFallingIntoVoid(false),
      fallenToVoid(false),
      carried_(false),
      thrownActive_(false),
      thrower_(nullptr),
      hasTexture(false),
      spriteScale(1.f) {
    fallbackShape.setSize(sf::Vector2f(width, height));
    fallbackShape.setOrigin(width * 0.5f, height * 0.5f);
    fallbackShape.setFillColor(sf::Color(160, 90, 40));
    fallbackShape.setOutlineColor(sf::Color(60, 30, 10));
    fallbackShape.setOutlineThickness(2.f);
}

bool Prop::loadTexture(const std::string& filepath,
                       const sf::IntRect& rect,
                       const sf::Vector2f& origin,
                       float scaleFactor) {
    if (!texture.loadFromFile(filepath)) {
        std::cerr << "Error al cargar textura de prop desde: " << filepath << "\n";
        hasTexture = false;
        return false;
    }

    spriteScale = scaleFactor;
    sprite.setTexture(texture);
    if (rect.width > 0 && rect.height > 0) {
        sprite.setTextureRect(rect);
    }

    if (origin.x != 0.f || origin.y != 0.f) {
        sprite.setOrigin(origin);
    } else {
        sf::IntRect currentRect = sprite.getTextureRect();
        sprite.setOrigin(currentRect.width * 0.5f, static_cast<float>(currentRect.height));
    }

    sprite.setScale(spriteScale, spriteScale);
    hasTexture = true;
    return true;
}

void Prop::setFallbackColor(const sf::Color& fillColor,
                            const sf::Color& outlineColor,
                            float outlineThickness) {
    fallbackShape.setFillColor(fillColor);
    fallbackShape.setOutlineColor(outlineColor);
    fallbackShape.setOutlineThickness(outlineThickness);
}

void Prop::applyPush(const sf::Vector2f& impulse) {
    if (carried_ || isFallingIntoVoid || fallenToVoid) return;
    velocity += impulse / mass;
}

void Prop::pushFrom(float pusherX, float pusherY, float force) {
    if (carried_ || isFallingIntoVoid || fallenToVoid) return;

    float dx = position.x - pusherX;
    float dy = position.y - pusherY;
    float len = std::sqrt(dx * dx + dy * dy);

    if (len > 0.001f) {
        applyPush(sf::Vector2f((dx / len) * force, (dy / len) * force));
    } else {
        applyPush(sf::Vector2f(force, 0.f));
    }
}

bool Prop::canBePickedUpBy(const sf::Vector2f& carrierPos, float carrierZ, float maxReach) const {
    if (carried_ || thrownActive_ || isFallingIntoVoid || fallenToVoid) return false;
    if (std::abs(z - carrierZ) > 25.f) return false;

    float dx = position.x - carrierPos.x;
    float dy = position.y - carrierPos.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    return dist <= maxReach;
}

void Prop::pickUp(const Character* carrier) {
    carried_ = true;
    thrownActive_ = false;
    thrower_ = carrier;
    velocity = sf::Vector2f(0.f, 0.f);
    vz = 0.f;
}

void Prop::drop() {
    if (!carried_) return;
    carried_ = false;
    thrownActive_ = false;
    thrower_ = nullptr;
    velocity = sf::Vector2f(0.f, 0.f);
    vz = 0.f;
}

void Prop::updateCarriedPosition(const sf::Vector2f& carrierPos, float carrierZ, float overheadHeight) {
    if (!carried_ || fallenToVoid) return;
    position.x = carrierPos.x;
    position.y = carrierPos.y + 1.f;
    z = carrierZ + overheadHeight;
    vz = 0.f;
}

void Prop::throwProp(int facingDirection, float throwSpeedX, float throwVz) {
    if (!carried_) return;
    carried_ = false;
    thrownActive_ = true;

    float dir = (facingDirection >= 0) ? 1.f : -1.f;
    velocity.x = dir * throwSpeedX;
    velocity.y = 0.f;
    vz = throwVz;

    SoundManager::instance().play("whoosh_heavy", 90.f, 1.05f);
}

void Prop::update(const Tilemap& tilemap) {
    if (fallenToVoid || carried_) return;

    if (isFallingIntoVoid) {
        thrownActive_ = false;
        vz -= GRAVITY;
        z += vz;
        velocity *= 0.95f;
        position += velocity;

        if (z < -100.f) {
            fallenToVoid = true;
        }
        return;
    }

    float prevX = position.x;
    float prevY = position.y;

    position.x += velocity.x;
    TileType tileX = tilemap.getTileAtPixel(position.x, position.y);
    TileType prevTileX = tilemap.getTileAtPixel(prevX, position.y);

    if (tileX == TILE_BOX || (prevTileX == TILE_FLOOR && tileX == TILE_HIGH_FLOOR && z < LEDGE_MIN_Z)) {
        position.x = prevX;
        velocity.x = 0.f;
        thrownActive_ = false;
    }

    position.y += velocity.y;
    TileType tileY = tilemap.getTileAtPixel(position.x, position.y);
    TileType prevTileY = tilemap.getTileAtPixel(position.x, prevY);

    if (tileY == TILE_BOX || (prevTileY == TILE_FLOOR && tileY == TILE_HIGH_FLOOR && z < LEDGE_MIN_Z)) {
        position.y = prevY;
        velocity.y = 0.f;
        thrownActive_ = false;
    }

    velocity *= friction;
    if (std::abs(velocity.x) < 0.05f) velocity.x = 0.f;
    if (std::abs(velocity.y) < 0.05f) velocity.y = 0.f;

    bool wasInAir = (z > 0.f || vz != 0.f);
    if (wasInAir) {
        vz -= GRAVITY;
        z += vz;

        if (z <= 0.f) {
            z = 0.f;
            if (vz < -4.5f) {
                vz = -vz * 0.35f;
                velocity *= 0.75f;
            } else {
                vz = 0.f;
            }
            thrownActive_ = false;
            SoundManager::instance().play("land", 65.f, 1.05f);
        }
    }

    if (z == 0.f && tilemap.getTileAtPixel(position.x, position.y) == TILE_VOID) {
        isFallingIntoVoid = true;
        vz = -1.5f;
    }
}

void Prop::draw(sf::RenderWindow& window) {
    if (fallenToVoid) return;

    sf::Vector2f renderPos(position.x, position.y - z);
    if (hasTexture) {
        sprite.setPosition(renderPos);
        window.draw(sprite);
    } else {
        fallbackShape.setPosition(renderPos);
        window.draw(fallbackShape);
    }
}

sf::FloatRect Prop::getBounds() const {
    return sf::FloatRect(position.x - width * 0.5f,
                         position.y - z - height * 0.5f,
                         width,
                         height);
}