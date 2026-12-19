/*
 * Copyright 2018 Damián Silvani
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "player.h"
#include <cstring>
#include <string>

using namespace std;

#define NSFP_RETURN_ERR(expr)                                                  \
  do {                                                                         \
    gme_err_t err_ = (expr);                                                   \
    if (err_)                                                                  \
      return err_;                                                             \
  } while (0)

// Number of audio buffers per second. Adjust if you encounter audio skipping.
const int fill_rate = 45;

// Simple sound driver using SDL
typedef void (*sound_callback_t)(void *data, short *out, int count);
static const char *sound_init(long sample_rate, int buf_size, sound_callback_t,
                              void *data);
static void sound_start();
static void sound_pause();
static void sound_stop();
static void sound_cleanup();
static void sound_lock();
static void sound_unlock();

Player::Player() {
  emu_ = 0;
  paused_ = false;
  track_info_ = nullptr;
}

gme_err_t Player::init(long rate) {
  sample_rate = rate;

  int min_size = sample_rate * 2 / fill_rate;
  int buf_size = 512;
  while (buf_size < min_size)
    buf_size *= 2;

  return sound_init(sample_rate, buf_size, fill_buffer, this);
}

void Player::stop() {
  sound_stop();
  gme_delete(emu_);
  emu_ = nullptr;
}

Player::~Player() {
  stop();
  sound_cleanup();
  gme_free_info(track_info_);
}

gme_err_t Player::load_file(const string &path) {
  filename_ = path;

  stop();

  NSFP_RETURN_ERR(gme_open_file(path.c_str(), &emu_, sample_rate));

  // Load an optional playlist next to the file, replacing its extension
  // (if any) with .m3u
  string m3u_path = path;
  size_t sep = m3u_path.find_last_of("/\\");
  size_t dot = m3u_path.rfind('.');
  if (dot != string::npos && (sep == string::npos || dot > sep))
    m3u_path.erase(dot);
  m3u_path += ".m3u";
  if (gme_load_m3u(emu_, m3u_path.c_str())) {
  } // ignore error

  return 0;
}

int Player::track_count() const { return emu_ ? gme_track_count(emu_) : false; }

gme_err_t Player::start_track(int track, bool dry_run) {
  if (emu_) {
    // Sound must not be running when operating on emulator
    sound_stop();

    gme_free_info(track_info_);
    track_info_ = nullptr;
    NSFP_RETURN_ERR(gme_track_info(emu_, &track_info_, track));
    NSFP_RETURN_ERR(gme_start_track(emu_, track));

    // Calculate track length
    if (track_info_->length <= 0)
      track_info_->length =
          track_info_->intro_length + track_info_->loop_length * 2;

    if (track_info_->length <= 0)
      track_info_->length = (long)(2.5 * 60 * 1000);
    gme_set_fade(emu_, track_info_->length);

    paused_ = false;

    if (!dry_run) {
      sound_start();
    }
  }
  return 0;
}

void Player::pause(bool b) {
  paused_ = b;
  if (b)
    sound_pause();
  else
    sound_start();
}

void Player::suspend() {
  if (!paused_)
    sound_pause();
}

void Player::resume() {
  if (!paused_)
    sound_start();
}

bool Player::track_ended() const {
  if (!emu_)
    return false;

  // The audio thread may be playing the emulator at the same time
  sound_lock();
  bool ended = gme_track_ended(emu_);
  sound_unlock();
  return ended;
}

void Player::set_stereo_depth(double tempo) {
  suspend();
  gme_set_stereo_depth(emu_, tempo);
  resume();
}

void Player::enable_accuracy(bool b) {
  suspend();
  gme_enable_accuracy(emu_, b);
  resume();
}

void Player::set_tempo(double tempo) {
  suspend();
  gme_set_tempo(emu_, tempo);
  resume();
}

void Player::mute_voices(int mask) {
  suspend();
  gme_mute_voices(emu_, mask);
  gme_ignore_silence(emu_, mask != 0);
  resume();
}

void Player::fill_buffer(void *data, sample_t *out, int count) {
  Player *self = (Player *)data;
  if (self->emu_) {
    if (gme_play(self->emu_, count, out)) {
    } // ignore error
  }
}

// Sound output driver using SDL3

#include <SDL3/SDL.h>
#include <vector>

static sound_callback_t sound_callback;
static void *sound_callback_data;
static SDL_AudioStream *audio_stream;
static std::vector<short> audio_buf;

static void SDLCALL sdl_callback(void *, SDL_AudioStream *stream,
                                 int additional_amount, int) {
  if (!sound_callback || additional_amount <= 0)
    return;

  // Number of 16-bit samples requested, rounded up to whole stereo frames
  int count = (additional_amount / (int)sizeof(short) + 1) & ~1;
  if ((int)audio_buf.size() < count)
    audio_buf.resize(count);

  sound_callback(sound_callback_data, audio_buf.data(), count);
  SDL_PutAudioStreamData(stream, audio_buf.data(), count * sizeof(short));
}

static const char *sound_init(long sample_rate, int buf_size,
                              sound_callback_t cb, void *data) {
  sound_callback = cb;
  sound_callback_data = data;

  // Requested device buffer size, in sample frames
  char frames[16];
  SDL_snprintf(frames, sizeof(frames), "%d", buf_size);
  SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, frames);

  SDL_AudioSpec spec;
  spec.format = SDL_AUDIO_S16;
  spec.channels = 2;
  spec.freq = (int)sample_rate;

  // Device starts paused
  audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, sdl_callback, nullptr);
  if (!audio_stream) {
    const char *err = SDL_GetError();
    if (!err || !*err)
      err = "Couldn't open SDL audio";
    return err;
  }

  return 0;
}

static void sound_start() {
  if (audio_stream)
    SDL_ResumeAudioStreamDevice(audio_stream);
}

// Pause output, keeping any queued audio so that resuming loses nothing
static void sound_pause() {
  if (!audio_stream)
    return;

  SDL_PauseAudioStreamDevice(audio_stream);

  // Be sure audio callback is not active
  SDL_LockAudioStream(audio_stream);
  SDL_UnlockAudioStream(audio_stream);
}

// Pause output and drop any queued audio, e.g. before switching tracks
static void sound_stop() {
  sound_pause();
  if (audio_stream)
    SDL_ClearAudioStream(audio_stream);
}

// Block the audio callback while the emulator is accessed from another thread
static void sound_lock() {
  if (audio_stream)
    SDL_LockAudioStream(audio_stream);
}

static void sound_unlock() {
  if (audio_stream)
    SDL_UnlockAudioStream(audio_stream);
}

static void sound_cleanup() {
  sound_stop();
  SDL_DestroyAudioStream(audio_stream);
  audio_stream = nullptr;
}
