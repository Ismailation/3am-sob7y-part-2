#pragma once

#include <filesystem>
#include <string>

/* sound manager bta3 el lo3ba */
class AudioSystem
{
public:
    AudioSystem() = default;
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    bool init(const std::filesystem::path& assetRoot);

    /* shagh'al ay sot b esmo mn el list elly f AudioSystem.cpp */
    void play(const std::string& name, float volume = 0.75f, float pitch = 1.0f);

    /* el matar w d2at el 2alb tol ma el horror mode sha8al */
    void updateHorrorAudio(bool active, float blend, bool nearWindow);

    void toggleMute();
    bool isMuted() const { return m_muted; }

private:
    bool m_muted = false;
};
