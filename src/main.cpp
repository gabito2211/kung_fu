#include <SFML/Graphics.hpp>
#include "Player.hpp"
#include "Enemy.hpp"
#include "Animation.hpp"
#include "SoundManager.hpp"
#include "Tilemap.hpp"
#include <iostream>
#include <cstdlib>
#include <ctime>

namespace {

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

        // MODIFICADO: Pasar `active` como cuarto argumento
        target.takeHit(attacker.getPosition().x, damage, isFinisher, active);
    }
}

} // namespace

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    sf::RenderWindow window(sf::VideoMode(800, 600), "Kung Fu - Combat System");
    window.setFramerateLimit(60);

    Player player;
    Enemy enemy(600.f, 480.f);
    Tilemap tilemap;  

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
            player.handleInput();
            player.update(tilemap);
        }

        if (!enemy.isDead()) {
            enemy.update(tilemap, player);
        }

        // 2. Sistema de combate y colisiones
        resolveHit(player, enemy, true);
        resolveHit(enemy, player, false);

        // 3. Renderizado ordenado por profundidad en Y
        window.clear(sf::Color(10, 10, 10));
        tilemap.draw(window);

        if (!player.isDead() && !enemy.isDead()) {
            if (player.getDepthY() <= enemy.getDepthY()) {
                player.draw(window);
                enemy.draw(window);
            } else {
                enemy.draw(window);
                player.draw(window);
            }
        } else {
            if (!enemy.isDead()) enemy.draw(window);
            if (!player.isDead()) player.draw(window);
        }

        window.display();
    }

    return 0;
}

