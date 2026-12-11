#pragma once

#include <filesystem>
#include <string>

// el sound manager bta3 el lo3ba (byestakhdem miniaudio)
class AudioSystem
{
public:
    AudioSystem() = default;
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    // by7amel kol el aswat mn folder assets/audio
    bool init(const std::filesystem::path& assetRoot);

    // shagh'al ay sot b esmo mn el list elly f AudioSystem.cpp
    // misal: audio.play("teleport", 0.9f, 1.0f);
    void play(const std::string& name, float volume = 0.75f, float pitch = 1.0f);

    // byshaghal el matar w d2at el 2alb tol ma el horror mode sha8al
    void updateHorrorAudio(bool active, float blend, bool nearWindow);

    // 3shan t3ml mute / unmute bel M
    void toggleMute();
    bool isMuted() const { return m_muted; }

private:
    bool m_muted = false;
};
