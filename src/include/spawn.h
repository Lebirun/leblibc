#ifndef SPAWN_H
#define SPAWN_H

#include "../../include/spawn.h"

hidden int __spawn_shell(pid_t *, const posix_spawn_file_actions_t *,
                         const posix_spawnattr_t *, const char *);

#endif
