#include <SFML/Graphics.hpp>
#include "Player.hpp"
#include "Enemy.hpp"
#include "Prop.hpp"
#include "Animation.hpp"
#include "SoundManager.hpp"
#include "Tilemap.hpp"
#include <vector>
#include <algorithm>
#include <functional>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <ctime>

namespace {

struct DrawableEntity {
    float depthY;
    std::function<void(sf::RenderWindow&)> drawFn;

    void draw(sf::RenderWindow& window) const {
        drawFn(window);
    }
};

int getAttackStats(AttackType type, bool& isFinisher) {
    isFinisher = false;
    switch (type) {
        case AttackType::Punch:    return 5;
        case AttackType::Kick:     return 10;
        case AttackType::Uppercut: isFinisher = true; return 25;
        case AttackType::HighKick: isFinisher = true; return 30;
        case AttackType::FlyKick:  return 15;
        case AttackType::None:
        default:                   return 0;
    }
}

void resolveHit(Character& attacker, Character& target, bool isPlayerAttacker) {
    if (attacker.isDead() || target.isDead() || target.isHurtState()) return;

    AttackType active = attacker.getActiveAttack();
    if (active == AttackType::None) return;

    bool isFinisher = false;
    int damage = getAttackStats(active, isFinisher);
    sf::FloatRect hitbox = attacker.getActiveAttackBox();

    if (hitbox.intersects(target.getBounds())) {
        if (isPlayerAttacker) {
            std::cout << "¡IMPACTO al enemigo! Daño: " << damage
                      << (isFinisher ? " [REMATE ESPECIAL]\n" : "\n");
        } else {
            std::cout << "¡Ouch, daño recibido! Daño: " << damage
                      << (isFinisher ? " [REMATE RECIBIDO]\n" : "\n");
        }

        SoundManager::instance().play(isFinisher ? "hit_heavy" : "hit_light",
                                      isFinisher ? 100.f : 85.f,
                                      isFinisher ? 0.9f : 1.0f);
        SoundManager::instance().play("land", 70.f);

        target.takeHit(attacker.getPosition().x, damage, isFinisher, active);
    }
}

void resolveCharacterPropPush(Character& character, Prop& prop) {
    if (character.isDead() || prop.isCarried() || prop.isThrownActive() ||
        prop.hasFallen() || prop.isFallingVoid()) return;
    if (std::abs(character.getPosition().y - prop.getPosition().y) > 18.f) return;

    if (character.getBounds().intersects(prop.getBounds())) {
        float pushForce = character.isAttackingState() ? 6.5f : 1.2f;
        prop.pushFrom(character.getPosition().x, character.getPosition().y, pushForce);
    }
}

void resolveThrownPropHit(Prop& prop, Character& target) {
    if (!prop.isThrownActive() || prop.hasFallen() || target.isDead() || target.isHurtState()) return;
    if (&target == prop.getThrower()) return;

    if (std::abs(prop.getPosition().y - target.getPosition().y) > 22.f) return;

    if (prop.getBounds().intersects(target.getBounds())) {
        std::cout << "¡IMPACTO con caja lanzada! Daño: 15\n";
        SoundManager::instance().play("hit_heavy", 100.f, 0.95f);
        target.takeHit(prop.getPosition().x, 15, false, AttackType::None);
        prop.consumeThrownHit();
    }
}

} // namespace

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    sf::RenderWindow window(sf::VideoMode(800, 600), "Kung Fu - Combat System");
    window.setFramerateLimit(60);

    Player player;
    Enemy enemy(320.f, 480.f);
    Tilemap tilemap;

    Prop tire(250.f, 480.f, 32.f, 24.f, 80.f, 1.2f);
    tire.setFallbackColor(sf::Color(55, 55, 65), sf::Color(20, 20, 25), 2.f);
    // tire.loadTexture("assets/sprites/tire.png");

    SoundManager::instance().loadSound("whiff_punch",  "assets/audio/River City Ransom SFX (19).wav");
    SoundManager::instance().loadSound("whiff_kick",   "assets/audio/River City Ransom SFX (20).wav");
    SoundManager::instance().loadSound("whoosh_heavy", "assets/audio/heavy_swing.wav");
    SoundManager::instance().loadSound("hit_light",    "assets/audio/River City Ransom SFX (20).wav");
    SoundManager::instance().loadSound("hit_heavy",    "assets/audio/River City Ransom SFX (20).wav");
    SoundManager::instance().loadSound("land",         "assets/audio/River City Ransom SFX ().wav");

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                int gridX = event.mouseButton.x / TILE_SIZE;
                int gridY = event.mouseButton.y / TILE_SIZE;
                TileType current = tilemap.getTileAtPixel(event.mouseButton.x, event.mouseButton.y);
                TileType next = static_cast<TileType>((static_cast<int>(current) + 1) % 4);
                tilemap.setTile(gridX, gridY, next);
            }
        }

        // 1. Actualización
        if (!player.isDead()) {
            player.handleInput(&tire);
            player.update(tilemap);
        }

        if (!enemy.isDead()) {
            enemy.update(tilemap, player, &tire);
        }

        tire.update(tilemap);

        // 2. Sistema de combate y colisiones
        resolveHit(player, enemy, true);
        resolveHit(enemy, player, false);

        resolveThrownPropHit(tire, enemy);
        resolveThrownPropHit(tire, player);

        resolveCharacterPropPush(player, tire);
        resolveCharacterPropPush(enemy, tire);

        // 3. Renderizado ordenado por profundidad en Y
        window.clear(sf::Color(10, 10, 10));
        tilemap.draw(window);

        std::vector<DrawableEntity> drawList;
        if (!player.isDead()) {
            drawList.push_back(DrawableEntity{
                player.getDepthY(),
                [&player](sf::RenderWindow& win) { player.draw(win); }
            });
        }
        if (!enemy.isDead()) {
            drawList.push_back(DrawableEntity{
                enemy.getDepthY(),
                [&enemy](sf::RenderWindow& win) { enemy.draw(win); }
            });
        }
        if (!tire.hasFallen()) {
            drawList.push_back(DrawableEntity{
                tire.getDepthY(),
                [&tire](sf::RenderWindow& win) { tire.draw(win); }
            });
        }

        std::sort(drawList.begin(), drawList.end(),
                  [](const DrawableEntity& a, const DrawableEntity& b) {
                      return a.depthY < b.depthY;
                  });

        for (const auto& item : drawList) {
            item.draw(window);
        }

        window.display();
    }

    return 0;
}