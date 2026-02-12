#include <SDL_mixer.h>


// General

int Mix_OpenAudio(int frequency, uint16_t format, int channels, int chunksize) {
  assert(0);
  return 0;
}

void Mix_CloseAudio() {
  assert(0);
}

char *Mix_GetError() {
  assert(0);
  return "";
}

int Mix_QuerySpec(int *frequency, uint16_t *format, int *channels) {
  assert(0);
  return 0;
}

// Samples

Mix_Chunk *Mix_LoadWAV_RW(SDL_RWops *src, int freesrc) {
  assert(0);
  return NULL;
}

void Mix_FreeChunk(Mix_Chunk *chunk) {
  assert(0);
}


// Channels

int Mix_AllocateChannels(int numchans) {
  assert(0);
  return 0;
}

int Mix_Volume(int channel, int volume) {
  assert(0);
  return 0;
}

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops) {
  assert(0);
  return 0;
}

void Mix_Pause(int channel) {
  assert(0);
}

void Mix_ChannelFinished(void (*channel_finished)(int channel)) {
  assert(0);
}

// Music

Mix_Music *Mix_LoadMUS(const char *file) {
  assert(0);
  return NULL;
}

Mix_Music *Mix_LoadMUS_RW(SDL_RWops *src) {
  assert(0);
  return NULL;
}

void Mix_FreeMusic(Mix_Music *music) {
  assert(0);
}

int Mix_PlayMusic(Mix_Music *music, int loops) {
  assert(0);
  return 0;
}

int Mix_SetMusicPosition(double position) {
  assert(0);
  return 0;
}

int Mix_VolumeMusic(int volume) {
  assert(0);
  return 0;
}

int Mix_SetMusicCMD(const char *command) {
  assert(0);
  return 0;
}

int Mix_HaltMusic() {
  assert(0);
  return 0;
}

void Mix_HookMusicFinished(void (*music_finished)()) {
  assert(0);
}

int Mix_PlayingMusic() {
  assert(0);
  return 0;
}
