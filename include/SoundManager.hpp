#pragma once
#include <SFML/Audio.hpp>
#include <string>
#include <unordered_map>
#include <array>
#include <iostream>

class SoundManager {
public:
    static constexpr std::size_t POOL_SIZE = 16;

    static SoundManager& instance() {
        static SoundManager inst;
        return inst;
    }

    bool loadSound(const std::string& name, const std::string& filepath) {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(filepath)) {
            std::cerr << "Error al cargar sonido '" << name << "' desde: " << filepath << "\n";
            return false;
        }
        buffers_[name] = std::move(buffer);
        return true;
    }

    void play(const std::string& name, float volume = 100.f, float pitch = 1.f) {
        auto it = buffers_.find(name);
        if (it == buffers_.end()) return;

        sf::Sound& sound = getAvailableSound();
        sound.setBuffer(it->second);
        sound.setVolume(volume);
        sound.setPitch(pitch);
        sound.play();
    }

    bool playMusic(const std::string& filepath, bool loop = true, float volume = 50.f) {
        if (!music_.openFromFile(filepath)) {
            std::cerr << "Error al abrir música desde: " << filepath << "\n";
            return false;
        }
        music_.setLoop(loop);
        music_.setVolume(volume);
        music_.play();
        return true;
    }

    void stopMusic() {
        music_.stop();
    }

    void setMusicVolume(float volume) {
        music_.setVolume(volume);
    }

private:
    SoundManager() = default;

    sf::Sound& getAvailableSound() {
        for (auto& s : pool_) {
            if (s.getStatus() == sf::Sound::Stopped) {
                return s;
            }
        }
        // Si todos están ocupados, reutiliza el siguiente en rotación
        sf::Sound& fallback = pool_[nextIndex_];
        nextIndex_ = (nextIndex_ + 1) % POOL_SIZE;
        return fallback;
    }

    std::unordered_map<std::string, sf::SoundBuffer> buffers_;
    std::array<sf::Sound, POOL_SIZE> pool_;
    std::size_t nextIndex_ = 0;
    sf::Music music_;
};