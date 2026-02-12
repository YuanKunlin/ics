#include <nterm.h>
#include <stdarg.h>
#include <unistd.h>
#include <SDL.h>

char handle_key(SDL_Event *ev);

static void sh_printf(const char *format, ...) {
  static char buf[256] = {};
  va_list ap;
  va_start(ap, format);
  int len = vsnprintf(buf, 256, format, ap);
  va_end(ap);
  term->write(buf, len);
}

static void sh_banner() {
  sh_printf("Built-in Shell in NTerm (NJU Terminal)\n\n");
}

static void sh_prompt() {
  sh_printf("sh> ");
}

static void sh_handle_cmd(const char *cmd) {
  if (cmd == NULL)
    return;
  while (*cmd == ' ' || *cmd == '\t')
    cmd++;
  if (*cmd == '\0')
    return;

  char name[64];
  int n = 0;
  while (cmd[n] && cmd[n] != ' ' && cmd[n] != '\t' && cmd[n] != '\n' &&
         cmd[n] != '\r' && n < (int)sizeof(name) - 1) {
    name[n] = cmd[n];
    n++;
  }
  name[n] = '\0';

  if (name[0] == '\0')
    return;

  //help
  if (strcmp(name, "help") == 0) {
    sh_printf("Commands:\n");
    sh_printf("  <prog>    run /bin/<prog> (args ignored)\n");
    sh_printf("  help      show this help\n");
    sh_printf("  clear     clear screen\n");
    return;
  }
  //clear
  if (strcmp(name, "clear") == 0) {
    term->clear();
    return;
  }

  if (execvp(name, NULL) < 0) {
  sh_printf("Command not found: %s\n", name);
  }
}


void builtin_sh_run() {
  setenv("PATH", "/bin", 0);
  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        const char *res = term->keypress(handle_key(&ev));
        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
