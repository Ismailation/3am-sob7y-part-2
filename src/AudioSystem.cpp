#include "AudioSystem.h"

#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <utility>
#include <vector>

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

namespace fs = std::filesystem;

namespace
{
// =========================================================================
// LIST EL ASWAT (law 3ayez tzawed sot gdeed):
// 1) 7ot el file (.mp3 aw .wav) f folder: assets/audio/
// 2) zawed satr hena: {"esm_el_sot", "esm_el_file.mp3"},
// 3) nadelo f main.cpp b: audio.play("esm_el_sot", 0.8f, 1.0f);
// =========================================================================
const std::vector<std::pair<std::string, std::string>> AUDIO_CLIPS = {
    {"footstep",     "wood_footstep.mp3"},
    {"light_switch", "Ligh_switch.mp3"},
    {"teleport",     "teleport.mp3"},
    {"glass_wipe",   "glass_whipe.mp3"},
    {"rain",         "gentle-rain.mp3"},
    {"heartbeat",    "heartbeat.mp3"},

    // --- misal law 3ayez tzawed sot gdeed (sheel el comment 3shan tshaghalo) ---
    // {"interact",  "interact.mp3"},
    // {"wall_bump", "wall_bump.mp3"},
};

const int MAX_SOUNDS = 12;

ma_engine g_engine{};
bool g_ready = false;

std::unordered_map<std::string, std::string> g_clipPaths;

ma_sound g_oneshots[MAX_SOUNDS]{};
bool g_oneshotUsed[MAX_SOUNDS] = {};
int g_nextSlot = 0;

// el aswat elly bt-loop f el horror mode
ma_sound g_rain{};
bool g_rainReady = false;

ma_sound g_heartbeat{};
bool g_heartbeatReady = false;
} // namespace

AudioSystem::~AudioSystem()
{
    if (g_rainReady)
        ma_sound_uninit(&g_rain);
    if (g_heartbeatReady)
        ma_sound_uninit(&g_heartbeat);

    for (int i = 0; i < MAX_SOUNDS; i++)
    {
        if (g_oneshotUsed[i])
            ma_sound_uninit(&g_oneshots[i]);
    }

    if (g_ready)
        ma_engine_uninit(&g_engine);

    g_rainReady = false;
    g_heartbeatReady = false;
    g_ready = false;
}

bool AudioSystem::init(const fs::path& assetRoot)
{
    if (ma_engine_init(nullptr, &g_engine) != MA_SUCCESS)
    {
        std::cerr << "[Audio] Failed to start audio engine.\n";
        return false;
    }
    g_ready = true;

    // bndawar 3la kol el files elly f AUDIO_CLIPS gowa assets/audio
    fs::path audioDir = assetRoot / "audio";
    for (const auto& entry : AUDIO_CLIPS)
    {
        fs::path full = audioDir / entry.second;
        if (fs::exists(full))
        {
            g_clipPaths[entry.first] = full.string();
            std::cout << "  [Audio] Loaded " << entry.second << "\n";
        }
        else
        {
            std::cerr << "  [Audio] Missing clip: " << full.string() << "\n";
        }
    }

    ma_uint32 loopFlags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;

    // tahdeer sot el matar (loop)
    if (g_clipPaths.count("rain"))
    {
        if (ma_sound_init_from_file(&g_engine, g_clipPaths["rain"].c_str(), loopFlags, nullptr, nullptr, &g_rain) == MA_SUCCESS)
        {
            g_rainReady = true;
            ma_sound_set_looping(&g_rain, MA_TRUE);
            ma_sound_set_volume(&g_rain, 0.0f);
        }
    }

    // tahdeer sot d2at el 2alb (loop)
    if (g_clipPaths.count("heartbeat"))
    {
        if (ma_sound_init_from_file(&g_engine, g_clipPaths["heartbeat"].c_str(), loopFlags, nullptr, nullptr, &g_heartbeat) == MA_SUCCESS)
        {
            g_heartbeatReady = true;
            ma_sound_set_looping(&g_heartbeat, MA_TRUE);
            ma_sound_set_volume(&g_heartbeat, 0.0f);
        }
    }

    return true;
}

void AudioSystem::play(const std::string& name, float volume, float pitch)
{
    if (!g_ready)
        return;

    auto it = g_clipPaths.find(name);
    if (it == g_clipPaths.end())
        return;

    int slot = g_nextSlot;
    g_nextSlot = (g_nextSlot + 1) % MAX_SOUNDS;

    if (g_oneshotUsed[slot])
    {
        ma_sound_uninit(&g_oneshots[slot]);
        g_oneshotUsed[slot] = false;
    }

    ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;
    if (ma_sound_init_from_file(&g_engine, it->second.c_str(), flags, nullptr, nullptr, &g_oneshots[slot]) == MA_SUCCESS)
    {
        g_oneshotUsed[slot] = true;
        ma_sound_set_volume(&g_oneshots[slot], volume);
        ma_sound_set_pitch(&g_oneshots[slot], pitch);
        ma_sound_start(&g_oneshots[slot]);
    }
}

void AudioSystem::updateHorrorAudio(bool active, float blend, bool nearWindow)
{
    if (!g_ready)
        return;

    // sot el matar by3la shwaya lma t2rb mn el shebak
    if (g_rainReady)
    {
        if (active && blend > 0.01f)
        {
            if (!ma_sound_is_playing(&g_rain))
                ma_sound_start(&g_rain);
            float vol = (nearWindow ? 0.58f : 0.36f) * blend;
            ma_sound_set_volume(&g_rain, vol);
        }
        else if (ma_sound_is_playing(&g_rain))
        {
            ma_sound_stop(&g_rain);
            ma_sound_seek_to_pcm_frame(&g_rain, 0);
        }
    }

    // d2at el 2alb sha8ala tool el horror mode
    if (g_heartbeatReady)
    {
        if (active && blend > 0.01f)
        {
            if (!ma_sound_is_playing(&g_heartbeat))
                ma_sound_start(&g_heartbeat);
            ma_sound_set_volume(&g_heartbeat, 0.58f * blend);
            ma_sound_set_pitch(&g_heartbeat, 1.0f);
        }
        else if (ma_sound_is_playing(&g_heartbeat))
        {
            ma_sound_stop(&g_heartbeat);
            ma_sound_seek_to_pcm_frame(&g_heartbeat, 0);
        }
    }
}

void AudioSystem::toggleMute()
{
    m_muted = !m_muted;
    if (g_ready)
        ma_engine_set_volume(&g_engine, m_muted ? 0.0f : 1.0f);
    std::cout << "[Audio] " << (m_muted ? "MUTED" : "UNMUTED") << "\n";
}
