#include "AudioSystem.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <unordered_map>

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

namespace fs = std::filesystem;

struct AudioSystem::Impl
{
    static constexpr std::size_t MAX_ACTIVE_ONESHOTS = 12;

    ma_engine engine{};
    bool engineReady = false;

    std::unordered_map<std::string, std::string> clipPaths;

    std::array<ma_sound, MAX_ACTIVE_ONESHOTS> oneshots{};
    std::array<bool, MAX_ACTIVE_ONESHOTS> oneshotInited{};
    std::size_t nextSlot = 0;

    ma_sound rainLoop{};
    bool rainReady = false;

    ma_sound heartbeatLoop{};
    bool heartbeatReady = false;

    ~Impl()
    {
        if (rainReady)
            ma_sound_uninit(&rainLoop);
        if (heartbeatReady)
            ma_sound_uninit(&heartbeatLoop);

        for (std::size_t i = 0; i < MAX_ACTIVE_ONESHOTS; ++i)
        {
            if (oneshotInited[i])
                ma_sound_uninit(&oneshots[i]);
        }

        if (engineReady)
            ma_engine_uninit(&engine);
    }

    void playFile(const std::string& key, float volume, float pitch)
    {
        if (!engineReady)
            return;

        const auto it = clipPaths.find(key);
        if (it == clipPaths.end())
            return;

        const std::size_t slot = nextSlot;
        nextSlot = (nextSlot + 1) % MAX_ACTIVE_ONESHOTS;

        if (oneshotInited[slot])
        {
            ma_sound_uninit(&oneshots[slot]);
            oneshotInited[slot] = false;
        }

        const ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;
        if (ma_sound_init_from_file(&engine, it->second.c_str(), flags, nullptr, nullptr, &oneshots[slot]) == MA_SUCCESS)
        {
            oneshotInited[slot] = true;
            ma_sound_set_volume(&oneshots[slot], volume);
            ma_sound_set_pitch(&oneshots[slot], pitch);
            ma_sound_start(&oneshots[slot]);
        }
    }
};

AudioSystem::AudioSystem() = default;
AudioSystem::~AudioSystem() = default;

bool AudioSystem::init(const fs::path& assetRoot)
{
    m_impl = std::make_unique<Impl>();

    if (ma_engine_init(nullptr, &m_impl->engine) != MA_SUCCESS)
    {
        std::cerr << "[Audio] Failed to initialize miniaudio engine (running silent).\n";
        return false;
    }
    m_impl->engineReady = true;

    const fs::path audioDir = assetRoot / "audio";
    auto registerClip = [&](const std::string& key, const std::string& filename)
    {
        const fs::path full = audioDir / filename;
        if (fs::exists(full))
        {
            m_impl->clipPaths[key] = full.string();
            std::cout << "  [Audio] Loaded " << filename << "\n";
        }
        else
        {
            std::cerr << "  [Audio] Missing optional clip: " << full.string() << "\n";
        }
    };

    registerClip("footstep", "wood_footstep.mp3");
    registerClip("light_switch", "Ligh_switch.mp3");
    registerClip("teleport", "teleport.mp3");
    registerClip("glass_wipe", "glass_whipe.mp3");
    registerClip("rain", "gentle-rain.mp3");
    registerClip("heartbeat", "heartbeat.mp3");

    const ma_uint32 loopFlags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;

    if (auto it = m_impl->clipPaths.find("rain"); it != m_impl->clipPaths.end())
    {
        if (ma_sound_init_from_file(&m_impl->engine, it->second.c_str(), loopFlags, nullptr, nullptr, &m_impl->rainLoop) == MA_SUCCESS)
        {
            m_impl->rainReady = true;
            ma_sound_set_looping(&m_impl->rainLoop, MA_TRUE);
            ma_sound_set_volume(&m_impl->rainLoop, 0.0f);
        }
    }

    if (auto it = m_impl->clipPaths.find("heartbeat"); it != m_impl->clipPaths.end())
    {
        if (ma_sound_init_from_file(&m_impl->engine, it->second.c_str(), loopFlags, nullptr, nullptr, &m_impl->heartbeatLoop) == MA_SUCCESS)
        {
            m_impl->heartbeatReady = true;
            ma_sound_set_looping(&m_impl->heartbeatLoop, MA_TRUE);
            ma_sound_set_volume(&m_impl->heartbeatLoop, 0.0f);
        }
    }

    return true;
}

void AudioSystem::playFootstep(float pitchJitter)
{
    if (m_impl)
        m_impl->playFile("footstep", 0.55f, pitchJitter);
}

void AudioSystem::playLightSwitch(float pitch, float volume)
{
    if (m_impl)
        m_impl->playFile("light_switch", volume, pitch);
}

void AudioSystem::playTeleport(float pitch, float volume)
{
    if (m_impl)
        m_impl->playFile("teleport", volume, pitch);
}

void AudioSystem::playGlassWipe(float pitch, float volume)
{
    if (m_impl)
        m_impl->playFile("glass_wipe", volume, pitch);
}

void AudioSystem::updateHorrorAudio(bool active, float blend, float dread, bool nearWindow)
{
    if (!m_impl || !m_impl->engineReady)
        return;

    if (m_impl->rainReady)
    {
        if (active && blend > 0.01f)
        {
            if (!ma_sound_is_playing(&m_impl->rainLoop))
                ma_sound_start(&m_impl->rainLoop);
            const float targetVol = (nearWindow ? 0.58f : 0.36f) * blend;
            ma_sound_set_volume(&m_impl->rainLoop, targetVol);
        }
        else if (ma_sound_is_playing(&m_impl->rainLoop))
        {
            ma_sound_stop(&m_impl->rainLoop);
            ma_sound_seek_to_pcm_frame(&m_impl->rainLoop, 0);
        }
    }

    if (m_impl->heartbeatReady)
    {
        if (active && blend > 0.01f)
        {
            if (!ma_sound_is_playing(&m_impl->heartbeatLoop))
                ma_sound_start(&m_impl->heartbeatLoop);

            /*nabdat el alb do not change*/
            ma_sound_set_volume(&m_impl->heartbeatLoop, 0.58f * blend);
            ma_sound_set_pitch(&m_impl->heartbeatLoop, 1.0f);
        }
        else if (ma_sound_is_playing(&m_impl->heartbeatLoop))
        {
            ma_sound_stop(&m_impl->heartbeatLoop);
            ma_sound_seek_to_pcm_frame(&m_impl->heartbeatLoop, 0);
        }
    }
}

void AudioSystem::toggleMute()
{
    m_muted = !m_muted;
    if (m_impl && m_impl->engineReady)
        ma_engine_set_volume(&m_impl->engine, m_muted ? 0.0f : 1.0f);
    std::cout << "[Audio] " << (m_muted ? "MUTED" : "UNMUTED") << "\n";
}
