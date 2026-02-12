#include <NDL.h>
#include <SDL.h>
#include <assert.h>

#define keyname(k) #k,

static const char *keyname[] = {
  "NONE",
  _KEYS(keyname)
};


static uint8_t keyname_to_sdlkey(const char *name) {
  for (int i = 0; i < (int)(sizeof(keyname) / sizeof(keyname[0])); i++) {
    if (strcmp(keyname[i], name) == 0)
      return (uint8_t)i;
  }
  return (uint8_t)SDLK_NONE;
}

int SDL_PushEvent(SDL_Event *ev) {
  return 0;
}

int SDL_PollEvent(SDL_Event *ev) {
  if (ev == NULL)
    return 0;

  char buf[64];
  if (!NDL_PollEvent(buf, sizeof(buf))) {
    return 0;
  }

  if (buf[0] == 'k' && (buf[1] == 'd' || buf[1] == 'u') && buf[2] == ' ') {
    int is_down = (buf[1] == 'd');

    char name[32];
    int n = 0;
    for (int i = 3; buf[i] && buf[i] != '\n' && n < (int)sizeof(name) - 1;
         i++) {
      name[n++] = buf[i];
    }
    name[n] = '\0';

    ev->key.type = is_down ? SDL_KEYDOWN : SDL_KEYUP;
    ev->key.keysym.sym = keyname_to_sdlkey(name);
    return 1;
  }

  return 0;
}

int SDL_WaitEvent(SDL_Event *event) {
  assert(event);

  char buf[64];
  while (1) {
    if (!NDL_PollEvent(buf, sizeof(buf))) {
      continue;
    }

    if (buf[0] == 'k' && (buf[1] == 'd' || buf[1] == 'u') && buf[2] == ' ') {
      int is_down = (buf[1] == 'd');

      char name[32];
      int n = 0;
      for (int i = 3; buf[i] && buf[i] != '\n' && n < (int)sizeof(name) - 1;
           i++) {
        name[n++] = buf[i];
      }
      name[n] = '\0';

      event->key.type = is_down ? SDL_KEYDOWN : SDL_KEYUP;
      event->key.keysym.sym = keyname_to_sdlkey(name);
      return 1;
    }
  }
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  assert(0);
  return 0;
}

uint8_t* SDL_GetKeyState(int *numkeys) {
  // assert(0);
  return NULL;
}
