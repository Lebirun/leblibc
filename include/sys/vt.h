#ifndef _SYS_VT_H
#define _SYS_VT_H

#include <bits/vt.h>
#include <stdint.h>

#define VT_GETSTATE2 0x56F0
#define VT_STATE_CONSOLE16 0x0001u

struct vt_stat2 {
	uint64_t v_active;
	uint64_t v_count;
	uint64_t v_state_words;
	uint64_t v_state_ptr;
};

#endif
