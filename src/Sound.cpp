#include "Game.hpp"
#include <math.h>

// One short PCM clip per effect. SDL mixes the streams on the same output device.
void Game::initAudio()
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    SDL_AudioSpec spec = {SDL_AUDIO_F32, 1, 48000};
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!device_) return;

    // Starting pitch, ending pitch, duration, noise, level. Same order as Cue.
    struct Effect {
        float start, end, seconds, noise, level;
    };
    const Effect effects[] = {
        {740, 1090, .046f, .04f, .11f}, // navigation
        {490, 1050, .14f, .03f, .14f},  // confirm
        {470, 190, .11f, .05f, .14f},   // cancel
        {1120, 92, .19f, .27f, .23f},   // shot
        {340, 65, .09f, .63f, .29f},    // impact
        {240, 38, .18f, .75f, .34f},    // monster death
        {168, 45, .22f, .37f, .35f},    // armor
        {126, 26, .65f, .65f, .44f}     // boss death
    };
    Uint32 seed = 531;
    for (int i = 0; i < CUE_COUNT; i++) {
        Clip &clip = sounds_[i];
        const Effect &fx = effects[i];
        clip.length = int(spec.freq * fx.seconds);
        clip.samples = new float[clip.length];
        float phase = 0, rumble = 0;
        for (int j = 0; j < clip.length; j++) {
            float t = float(j) / clip.length;
            float fade = (1 - t) * (1 - t);
            float pitch = fx.end + (fx.start - fx.end) * fade * fade;
            phase += 6.283185f * pitch / spec.freq;
            seed = 1664525u * seed + 1013904223u;
            float noise = float(seed >> 16) / 32768.f - 1;
            rumble += .18f * (noise - rumble);
            float grit = i >= BREAK ? rumble * 2.5f : noise;
            float tone = sinf(phase) + .21f * sinf(phase * 2.02f);
            float attack = SDL_min(1.f, j / 48.f);
            clip.samples[j] = fx.level * fade * attack * ((1 - fx.noise) * tone + fx.noise * grit);
        }
        clip.stream = SDL_CreateAudioStream(&spec, &spec);
        if (!clip.stream || !SDL_BindAudioStream(device_, clip.stream)) {
            closeAudio();
            return;
        }
    }
    SDL_ResumeAudioDevice(device_);
}

void Game::play(Cue cue)
{
    if (!device_ || !volume_) return;
    Clip &clip = sounds_[cue];
    // A group of monsters hit in one frame should make one impact sound.
    if (clock_ - clip.last < .042f) return;
    clip.last = clock_;
    SDL_ClearAudioStream(clip.stream);
    SDL_SetAudioStreamGain(clip.stream, volume_ * .1f);
    SDL_PutAudioStreamData(clip.stream, clip.samples, clip.length * sizeof(float));
    SDL_FlushAudioStream(clip.stream);
}

void Game::closeAudio()
{
    for (Clip &clip : sounds_) {
        if (clip.stream) SDL_DestroyAudioStream(clip.stream);
        delete[] clip.samples;
        clip = Clip{};
    }
    if (device_) SDL_CloseAudioDevice(device_);
    device_ = 0;
}
