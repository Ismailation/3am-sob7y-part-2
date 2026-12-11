#pragma once

#include <filesystem>
#include <memory>
#include <string>

class AudioSystem
{
public:
    AudioSystem();
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    bool init(const std::filesystem::path& assetRoot);

    void playFootstep(float pitchJitter = 1.0f);
    void playLightSwitch(float pitch = 1.0f, float volume = 0.70f);
    void playTeleport(float pitch = 1.0f, float volume = 0.85f);
    void playGlassWipe(float pitch = 1.0f, float volume = 0.75f);

    void updateHorrorAudio(bool active, float blend, float dread, bool nearWindow);
    void toggleMute();
    bool isMuted() const { return m_muted; }

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    bool m_muted = false;
};
