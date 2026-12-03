#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>
#include <vector>
#include <optional>

struct AnimationClip {
    std::vector<sf::IntRect> frames;
    float frameTime = 0.12f;
    bool loop = true;
    std::optional<sf::Vector2f> origin;

    static AnimationClip fromStrip(int startX, int rowY, int frameWidth, int frameHeight,
                                   int numFrames, float frameTime, bool loop = true,
                                   std::optional<sf::Vector2f> origin = std::nullopt) {
        AnimationClip clip;
        clip.frameTime = frameTime;
        clip.loop = loop;
        clip.origin = origin;
        if (numFrames < 1) numFrames = 1;
        clip.frames.reserve(numFrames);
        for (int i = 0; i < numFrames; ++i) {
            clip.frames.emplace_back(startX + (i * frameWidth), rowY, frameWidth, frameHeight);
        }
        return clip;
    }
};

class Animator {
public:
    void addClip(const std::string& name, const AnimationClip& clip) {
        clips_[name] = clip;
    }

    bool hasClip(const std::string& name) const {
        return clips_.find(name) != clips_.end();
    }

    void play(const std::string& name, bool restartIfSame = false) {
        auto it = clips_.find(name);
        if (it == clips_.end()) return;

        if (currentClipName_ != name || restartIfSame) {
            currentClipName_ = name;
            currentFrame_ = 0;
            finished_ = false;
            clock_.restart();
        }
    }

    void update(sf::Sprite& sprite, int facingDirection, float scaleFactor,
                const sf::Vector2f& defaultOrigin, const sf::Vector2f& worldPos) {
        auto it = clips_.find(currentClipName_);
        if (it == clips_.end() || it->second.frames.empty()) return;

        const AnimationClip& clip = it->second;
        const int totalFrames = static_cast<int>(clip.frames.size());

        if (totalFrames > 1 && !finished_ && clock_.getElapsedTime().asSeconds() >= clip.frameTime) {
            clock_.restart();
            if (currentFrame_ + 1 < totalFrames) {
                ++currentFrame_;
            } else if (clip.loop) {
                currentFrame_ = 0;
            } else {
                finished_ = true;
            }
        }

        if (currentFrame_ >= totalFrames) {
            currentFrame_ = totalFrames - 1;
        }

        sprite.setTextureRect(clip.frames[currentFrame_]);
        sprite.setOrigin(clip.origin.value_or(defaultOrigin));
        sprite.setScale(static_cast<float>(facingDirection) * scaleFactor, scaleFactor);
        sprite.setPosition(worldPos);
    }

    bool isFinished() const { return finished_; }
    const std::string& currentClip() const { return currentClipName_; }

private:
    std::unordered_map<std::string, AnimationClip> clips_;
    std::string currentClipName_;
    sf::Clock clock_;
    int currentFrame_ = 0;
    bool finished_ = false;
};