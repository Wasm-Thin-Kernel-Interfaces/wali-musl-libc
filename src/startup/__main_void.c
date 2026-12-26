#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "init_env.h"
#include "atomic.h"

extern void __wasm_init_tp(void);

// __wali_init must be run before any main or other exported functions
//
// This is called by default in `crt`, but can be exported for users to 
// explicitly call if using -nostartfiles
int __wali_startup(void) {
  static volatile int started = 0;
  if (a_cas(&started, 0, 1)) {
    __builtin_trap();
  }
  int r = __wali_init();
  if (r) {
    return r;
  }
  __wasm_init_tp();
  // Initialize WALI environment variables
  r = init_env();
  if (r) {
    return r;
  }
  return 0;
}

// __wali_cleanup must be run before exiting to cleanup any dangling state
//
// This is called by default in `crt`, but can be exported for users to
// explicitly call if using -nostartfiles
int __wali_cleanup(void) {
  return __wali_deinit();
}


/* A main that also takes the environment, which clang doesn't rename */
__attribute__((__weak__))
extern int __main_argc_argv_envp(int argc, char *argv[], char *envp[]) __asm__("main");

/* User Main Function with args that clang generates */
__attribute__((__weak__))
int __main_argc_argv(int argc, char *argv[]) {
  return __main_argc_argv_envp(argc, argv, __environ);
}

/* Main void if not defined by clang (i.e, if the argument main is used) */
__attribute__((__weak__, nodebug))
int __main_void(void) {
  int argc = __cl_get_argc();
  char **argv = (char**) malloc((argc+1) * sizeof(char*));
  if (argv == NULL) {
    return 1;
  }
  for (int i = 0; i < argc; i++) {
    int argv_len = __cl_get_argv_len(i);
    argv[i] = (char *) malloc(argv_len+1);
    if (argv[i] == NULL) {
      return 1;
    }
    __cl_copy_argv(argv[i], i);
  }
  argv[argc] = NULL;
  return __main_argc_argv(argc, argv);
}
