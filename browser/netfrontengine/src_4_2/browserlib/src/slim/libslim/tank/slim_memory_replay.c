/*
	slim_memory_replay.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/tank/mem_rslv.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

#ifdef SLIM_TANK_REPLAY

#ifndef WIN32
#error "TankReplay works only in WIN32."
#endif /* WIN32 */

/*
 * TankReplay feature. 
 * slim_memory_replay.c supports recording and playing 
 * all memory handling operation (TankReplay).
 * TankReplay is disabled if SLIM_TANK_REPLAY is not defined.
 * TankReplay works only under WIN32.
 */

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

/* Globals. */

/* gTankReplay_RecordFp is to record all memory operations to file. */
static FILE *gTankReplay_RecordFp = NULL;

typedef enum {
	IDLE, /* not recording, not playing */
	RECORDING,
	PLAYING
} TankReplayState;

/* gTankReplay_State is the current status of TankReplay feature. */
static TankReplayState gTankReplay_State = IDLE;

/* gSlim_AddrIndexToAddr maps addr_index to addr. */
static void **gSlim_AddrIndexToAddr = NULL;
static slim_int gSlim_AddrIndexToAddrSize = 0;

static void *address_get(slim_int in_addr_index);
static void address_put(slim_int in_addr_index, void *in_addr);
static void address_remove(slim_int in_addr_index);
static void slim_replay_checknull(void *in_addr);

slim_bool
slim_replay_record_open(slim_char *in_recording_filename)
{
	if (gTankReplay_State == RECORDING) {
		SLIM_DP(("slim_replay_record_open: already recording."));
		return slim_false;
	} else if (gTankReplay_State == PLAYING) {
		SLIM_DP(("slim_replay_record_open: playing now."));
		return slim_false;
	}
	SLIM_ASSERT(gTankReplay_State == IDLE);
	SLIM_ASSERT(gTankReplay_RecordFp == NULL);
	{
		/* if recording file does not exist, do not record at all. */
		slim_bool exist = slim_false;
		FILE *fp = fopen((const char *)in_recording_filename, "r");
		if (fp) {
			fclose(fp);
			exist = slim_true;
		} else {
			exist = slim_false;
		}
		if (!exist) {
			SLIM_DP(("slim_replay_record_open: %s does not exist, not start recording.", in_recording_filename));
			return slim_false;
		}
	}
	gTankReplay_RecordFp = fopen((const char *)in_recording_filename, "a");
	if (gTankReplay_RecordFp == NULL) {
		SLIM_DP(("slim_replay_record_open: %s cannot be appended.", in_recording_filename));
		return slim_false;
	}
	gTankReplay_State = RECORDING;
	slim_replay_record_write(SLIM_TANK_REPLAY_CODE_COMMENT, "slim_replay_record_open", 0, 0, 0);
	return slim_true;
}

void
slim_replay_record_close(void)
{
	if (gTankReplay_State != RECORDING) {
		SLIM_DP(("slim_replay_record_close: invalid state."));
		return;
	}
	SLIM_ASSERT(gTankReplay_RecordFp != NULL);
	if (gTankReplay_RecordFp != NULL) {
		slim_replay_record_write(SLIM_TANK_REPLAY_CODE_COMMENT, "slim_replay_record_close", 0, 0, 0);
		fclose(gTankReplay_RecordFp);
		gTankReplay_RecordFp = NULL;
		gTankReplay_State = IDLE;
	}
}

void
slim_replay_record_write(slim_int in_replay_code, void *in_addr, slim_int in_size, slim_int in_optional, void *in_reallocated_addr)
{
	if (gTankReplay_State != RECORDING) {
		return;
	}
	SLIM_ASSERT(gTankReplay_RecordFp);
	if (!gTankReplay_RecordFp) {
		return;
	}
	switch (in_replay_code) {
	case SLIM_TANK_REPLAY_CODE_COMMENT:
		fprintf(gTankReplay_RecordFp, "# %s\n", (slim_char*)in_addr);
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_END:
		fprintf(gTankReplay_RecordFp, "AM %x %d %d\n", in_addr, in_size, in_optional /* zeroalloc */);
		break;
	case SLIM_TANK_REPLAY_CODE_FREE_MEMORY:
		fprintf(gTankReplay_RecordFp, "FM %x\n", in_addr);
		break;
	case SLIM_TANK_REPLAY_CODE_REALLOC_MEMORY_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_REALLOC_MEMORY_END:
		fprintf(gTankReplay_RecordFp, "RM %x %x %d\n", in_addr, in_reallocated_addr, in_size);
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_END:
		fprintf(gTankReplay_RecordFp, "AH %x %d %d\n", in_addr, in_size, in_optional /* zeroalloc */);
		break;
	case SLIM_TANK_REPLAY_CODE_FREE_HANDLE:
		fprintf(gTankReplay_RecordFp, "FH %x\n", in_addr);
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_END:
		fprintf(gTankReplay_RecordFp, "AV %x %d %d\n", in_addr, in_size, in_optional /* zeroalloc */);
		break;
	case SLIM_TANK_REPLAY_CODE_FREE_VHANDLE:
		fprintf(gTankReplay_RecordFp, "FV %x\n", in_addr);
		break;
	case SLIM_TANK_REPLAY_CODE_REALLOC_VHANDLE_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_REALLOC_VHANDLE_END:
		fprintf(gTankReplay_RecordFp, "RV %x %d %d\n", in_addr, in_size, in_optional /* success */);
		break;
	case SLIM_TANK_REPLAY_CODE_LOCK_HANDLE:
		fprintf(gTankReplay_RecordFp, "LH %x %c\n", in_addr, (in_optional > 0 ? '+' : '-'));
		break;
	case SLIM_TANK_REPLAY_CODE_LOCK_VHANDLE:
		fprintf(gTankReplay_RecordFp, "LV %x %c\n", in_addr, (in_optional > 0 ? '+' : '-'));
		break;
	case SLIM_TANK_REPLAY_CODE_COMPACT:
		fprintf(gTankReplay_RecordFp, "C\n");
		break;
	case SLIM_TANK_REPLAY_CODE_DISABLE_COMPACT:
		fprintf(gTankReplay_RecordFp, "D %d\n", in_optional /* disable */);
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_MEMORY_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_MEMORY_END:
		fprintf(gTankReplay_RecordFp, "SM %x %d %d\n", in_addr, in_size, in_optional /* in_spareblocks */);
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_HANDLE_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_HANDLE_END:
		fprintf(gTankReplay_RecordFp, "SH %x %d %d\n", in_addr, in_size, in_optional /* in_spareblocks */);
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_VHANDLE_BEGIN:
		/* nop */
		break;
	case SLIM_TANK_REPLAY_CODE_SPAREALLOC_VHANDLE_END:
		fprintf(gTankReplay_RecordFp, "SV %x %d %d\n", in_addr, in_size, in_optional /* in_spareblocks */);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

/*
 * slim_replay_play_line replays the given replay log line.
 * in_play_line must be NULL at the end of play
 * NB. play line's code are all in lower case.
 * and all addresses must be converted to small integer beforehand.
 */

slim_bool
slim_replay_play_line(slim_char *in_play_line)
{
	slim_int addr_index = 0;
	slim_int reallocated_addr_index = 0;
	slim_int size = 0;
	slim_char incdec_char = 0;
	slim_bool err = slim_false;
	void *p = slim_nil;
	void *newp = slim_nil;
	slim_handle h = slim_nil;
	slim_vhandle v = slim_nil;
	slim_bool clear = slim_false;
	slim_int spareblocks = 0;

	if (gTankReplay_State == IDLE) {
		/* first time */
		SLIM_ASSERT(gTankReplay_RecordFp == NULL);
		SLIM_DP(("slim_replay_play_line: start playing."));
		SLIM_ASSERT(!gSlim_AddrIndexToAddr);
		SLIM_ASSERT(gSlim_AddrIndexToAddrSize == 0);
		gSlim_AddrIndexToAddrSize = 512; /* arbitrary */
		gSlim_AddrIndexToAddr = malloc(gSlim_AddrIndexToAddrSize * sizeof(void *));
		slim_memset(gSlim_AddrIndexToAddr, 0, gSlim_AddrIndexToAddrSize * sizeof(void *));
		if (!gSlim_AddrIndexToAddr) {
			SLIM_DP(("slim_replay_play_line: malloc fail."));
			gSlim_AddrIndexToAddrSize = 0;
			return slim_false;
		}
		gTankReplay_State = PLAYING;
	} else if (gTankReplay_State == PLAYING) {
		/* after first time. */
	} else {
		/* recording now. do not play. */
		return slim_false;
	}

	if (!in_play_line) {
		SLIM_DP(("slim_replay_play_line: end playing."));
		gTankReplay_State = IDLE;
		SLIM_ASSERT(gSlim_AddrIndexToAddr);
		SLIM_ASSERT(gSlim_AddrIndexToAddrSize > 0);
		free(gSlim_AddrIndexToAddr); /* Do not use slim memory here */
		gSlim_AddrIndexToAddr = NULL;
		gSlim_AddrIndexToAddrSize = 0;
		return slim_true;
	}

#define TEST(s) ((in_play_line[0] == (s[0])) && (in_play_line[1] == (s[1])))

	/*
	 * lower case is used after converting addr to index.
	 */

	if (in_play_line[0] == '#') {
		SLIM_DP(("slim_replay_play_line: %s", in_play_line));
	} else if (TEST("am")) {
		/* SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_END */
		err = (sscanf((const char *)in_play_line, (const char *)"am %x %d %d\n", &addr_index, &size, &clear) != 3);
		if (clear) {
			p = slim_tank_memory_zeroalloc(size);
		} else {
			p = slim_tank_memory_alloc(size);
		}
		if (p) {
			address_put(addr_index, p);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else if (TEST("fm")) {
		/* SLIM_TANK_REPLAY_CODE_FREE_MEMORY */
		err = (sscanf((const char *)in_play_line, (const char *)"fm %x\n", &addr_index) != 1);
		p = address_get(addr_index);
		slim_replay_checknull(p);
		if (p) {
			slim_tank_memory_free(p);
			address_remove(addr_index);
		}
	} else if (TEST("rm")) {
		/* SLIM_TANK_REPLAY_CODE_REALLOC_MEMORY_END */
		err = (sscanf((const char *)in_play_line, (const char *)"rm %x %x %d\n", &addr_index, &reallocated_addr_index, &size) != 3);
		p = address_get(addr_index);
		slim_replay_checknull(p);
		if (p) {
			newp = slim_tank_memory_realloc(p, size);
			address_remove(addr_index);
			slim_replay_checknull(newp);
			if (newp) {
				address_put(reallocated_addr_index, newp);
			}
		}
	} else if (TEST("ah")) {
		/* SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_END */
		err = (sscanf((const char *)in_play_line, (const char *)"ah %x %d %d\n", &addr_index, &size, &clear) != 3);
		if (clear) {
			h = slim_tank_handle_zeroalloc(size);
		} else {
			h = slim_tank_handle_alloc(size);
		}
		if (h) {
			address_put(addr_index, h);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else if (TEST("fh")) {
		/* SLIM_TANK_REPLAY_CODE_FREE_HANDLE */
		err = (sscanf((const char *)in_play_line, (const char *)"fh %x\n", &addr_index) != 1);
		h = address_get(addr_index);
		slim_replay_checknull(h);
		if (h) {
			slim_tank_handle_free(h);
			address_remove(addr_index);
		}
	} else if (TEST("av")) {
		/* SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_END */
		err = (sscanf((const char *)in_play_line, (const char *)"av %x %d %d\n", &addr_index, &size, &clear) != 3);
		if (clear) {
			v = slim_tank_vhandle_zeroalloc(size);
		} else {
			v = slim_tank_vhandle_alloc(size);
		}
		if (v) {
			address_put(addr_index, v);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else if (TEST("fv")) {
		/* SLIM_TANK_REPLAY_CODE_FREE_VHANDLE */
		err = (sscanf((const char *)in_play_line, (const char *)"fv %x\n", &addr_index) != 1);
		v = address_get(addr_index);
		slim_replay_checknull(v);
		if (v) {
			slim_tank_vhandle_free(v);
			address_remove(addr_index);
		}
	} else if (TEST("rv")) {
		/* SLIM_TANK_REPLAY_CODE_REALLOC_VHANDLE_END */
		slim_bool ok;
		slim_bool b;
		err = (sscanf((const char *)in_play_line, (const char *)"rv %x %d %d\n", &addr_index, &size, &b) != 3);
		v = address_get(addr_index);
		if (v) {
			ok = slim_tank_vhandle_realloc(v, size);
			if (b && ok) {
				/* ok */
			} else if (!b && !ok) {
				/* ok */
			} else {
				/* not ok */
				SLIM_DP(("slim_replay_play_line: %s", in_play_line));
				err = slim_true;
			}
		}
	} else if (TEST("lh")) {
		/* SLIM_TANK_REPLAY_CODE_LOCK_HANDLE */
		err = (sscanf((const char *)in_play_line, (const char *)"lh %x %c\n", &addr_index, &incdec_char) != 2);
		h = address_get(addr_index);
		if (h) {
			if (incdec_char == '+') {
				slim_tank_handle_lock(h);
			} else if (incdec_char == '-') {
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
				slim_tank_handle_unlock_x(h);
#else
				slim_tank_handle_unlock(h);
#endif
			} else {
				SLIM_DP(("slim_replay_play_line: invalid char in %s", in_play_line));
			}
		}
	} else if (TEST("lv")) {
		/* SLIM_TANK_REPLAY_CODE_LOCK_VHANDLE */
		err = (sscanf((const char *)in_play_line, (const char *)"lv %x %c\n", &addr_index, &incdec_char) != 2);
		v = address_get(addr_index);
		slim_replay_checknull(v);
		if (v) {
			if (incdec_char == '+') {
				slim_tank_vhandle_lock(v);
			} else if (incdec_char == '-') {
				slim_tank_vhandle_unlock(v);
			} else {
				SLIM_DP(("slim_replay_play_line: invalid char in %s", in_play_line));
			}
		}
	} else if (in_play_line[0] == 'c') {
		/* SLIM_TANK_REPLAY_CODE_COMPACT */
		slim_tank_memory_compact();
	} else if (in_play_line[0] == 'd') {
		/* SLIM_TANK_REPLAY_CODE_DISABLE_COMPACT */
		slim_bool disable;
		err = (sscanf((const char *)in_play_line, (const char *)"d %d\n", &disable) != 1);
		slim_tank_memory_disable_compact(disable);
	} else if (TEST("sm")) {
		/* SLIM_TANK_REPLAY_CODE_SPAREALLOC_MEMORY_END */
		err = (sscanf((const char *)in_play_line, (const char *)"sm %x %d %d\n", &addr_index, &size, &spareblocks) != 3);
		p = slim_tank_memory_sparealloc(size, spareblocks);
		if (p) {
			address_put(addr_index, p);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else if (TEST("sh")) {
		/* SLIM_TANK_REPLAY_CODE_SPAREALLOC_HANDLE_END */
		err = (sscanf((const char *)in_play_line, (const char *)"sh %x %d %d\n", &addr_index, &size, &spareblocks) != 3);
		h = slim_tank_handle_sparealloc(size, spareblocks);
		if (h) {
			address_put(addr_index, h);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else if (TEST("sv")) {
		/* SLIM_TANK_REPLAY_CODE_SPAREALLOC_VHANDLE_END */
		err = (sscanf((const char *)in_play_line, (const char *)"sv %x %d %d\n", &addr_index, &size, &spareblocks) != 3);
		v = slim_tank_vhandle_sparealloc(size, spareblocks);
		if (v) {
			address_put(addr_index, v);
		} else if (addr_index != 0) {
			SLIM_DP(("slim_replay_play_line: %s", in_play_line));
			err = slim_true;
		} else {
			/* nop */
		}
	} else {
		SLIM_ASSERT(slim_false);
	}

	SLIM_ASSERT(!err);
	if (err) {
		return slim_false;
	}
	return slim_true;
}

static void *
address_get(slim_int in_addr_index)
{
	SLIM_ASSERT(gSlim_AddrIndexToAddr);
	SLIM_ASSERT(0 <= in_addr_index);
	SLIM_ASSERT(in_addr_index < gSlim_AddrIndexToAddrSize);
	if (0 <= in_addr_index && in_addr_index < gSlim_AddrIndexToAddrSize) {
		return gSlim_AddrIndexToAddr[in_addr_index];
	} else {
		SLIM_DP(("address_get: out of range."));
		return slim_nil;
	}
}

static void
address_put(slim_int in_addr_index, void *in_addr)
{
	SLIM_ASSERT(gSlim_AddrIndexToAddr);
	SLIM_ASSERT(in_addr);
	SLIM_ASSERT(0 <= in_addr_index);
	if (in_addr_index < 0) {
		SLIM_DP(("address_put: in_addr_index = %d (negative)", in_addr_index));
		return;
	}

	if (!in_addr) {
		SLIM_DP(("address_put: in_addr is nil."));
		return;
	}

	/* enhance */
	while (!(0 <= in_addr_index && in_addr_index < gSlim_AddrIndexToAddrSize)) {
		slim_int newsize = gSlim_AddrIndexToAddrSize * 2;
		void **p = realloc(gSlim_AddrIndexToAddr, newsize * sizeof(void *));
		if (p) {
			/* clear tail. */
			gSlim_AddrIndexToAddr = p;
			slim_memset(gSlim_AddrIndexToAddr + gSlim_AddrIndexToAddrSize, 0, gSlim_AddrIndexToAddrSize * sizeof(void *));
			gSlim_AddrIndexToAddrSize = newsize;
		} else {
			SLIM_DP(("address_put: out of memory."));
			return;
		}
	}
	
	SLIM_ASSERT(0 <= in_addr_index);
	SLIM_ASSERT(in_addr_index < gSlim_AddrIndexToAddrSize);
	gSlim_AddrIndexToAddr[in_addr_index] = in_addr;
}

static void
address_remove(slim_int in_addr_index)
{
	SLIM_ASSERT(gSlim_AddrIndexToAddr);
	SLIM_ASSERT(0 <= in_addr_index);
	SLIM_ASSERT(in_addr_index < gSlim_AddrIndexToAddrSize);
	if (0 <= in_addr_index && in_addr_index < gSlim_AddrIndexToAddrSize) {
		gSlim_AddrIndexToAddr[in_addr_index] = slim_nil;
	}
}

static void
slim_replay_checknull(void *in_addr)
{
	SLIM_ASSERT(in_addr);
	if (!in_addr) {
		SLIM_DP(("slim_replay_checknull: in_addr is slim_nil."));
	}
}

/*
 * Wrapper APIs.
 */

SLIM_API slim_bool
slim_replay_memory_initialize(void *in_start, slim_int in_len)
{
	SLIM_REPLAY_OPEN((slim_char *)"replay/record.txt");
	return slim_tank_memory_initialize(in_start, in_len);
}

SLIM_API void
slim_replay_memory_finalize(void)
{
	slim_tank_memory_finalize();
	SLIM_REPLAY_CLOSE();
}

SLIM_API void
slim_replay_memory_compact(void)
{
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_COMPACT, 0, 0, 0, 0);
	slim_tank_memory_compact();
}

SLIM_API void
slim_replay_memory_disable_compact(slim_bool in_disable)
{
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_DISABLE_COMPACT, 0, 0, in_disable, 0);
	slim_tank_memory_disable_compact(in_disable);
}

SLIM_API void *
slim_replay_memory_alloc(slim_int in_size)
{
	void *p;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_BEGIN, slim_nil, in_size, slim_false, 0);
	p = slim_tank_memory_alloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_END,          p, in_size, slim_false, 0);
	return p;
}

void *
slim_replay_memory_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	void *p;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_MEMORY_BEGIN, slim_nil, in_size, in_spare_blocks, 0);
	p = slim_tank_memory_sparealloc(in_size, in_spare_blocks);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_MEMORY_END,          p, in_size, in_spare_blocks, 0);
	return p;
}

SLIM_API void *
slim_replay_memory_zeroalloc(slim_int in_size)
{
	void *p;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_BEGIN, slim_nil, in_size, slim_true, 0);
	p = slim_tank_memory_zeroalloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_MEMORY_END,          p, in_size, slim_true, 0);
	return p;
}

SLIM_API void
slim_replay_memory_free(void *in_memory)
{
	slim_tank_memory_free(in_memory);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_FREE_MEMORY, in_memory, 0, 0, 0);
}

SLIM_API void *
slim_replay_memory_realloc(void *in_memory, slim_int in_size)
{
	void *p;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_REALLOC_MEMORY_BEGIN, in_memory, in_size, 0, slim_nil);
	p = slim_tank_memory_realloc(in_memory, in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_REALLOC_MEMORY_END,   in_memory, in_size, 0, p);
	return p;
}

SLIM_API slim_handle
slim_replay_handle_alloc(slim_int in_size)
{
	slim_handle h;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_BEGIN, slim_nil, in_size, slim_false, 0);
	h = slim_tank_handle_alloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_END,          h, in_size, slim_false, 0);
	return h;
}

SLIM_API slim_handle
slim_replay_handle_zeroalloc(slim_int in_size)
{
	slim_handle h;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_BEGIN, slim_nil, in_size, slim_true, 0);
	h = slim_tank_handle_zeroalloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_END,          h, in_size, slim_true, 0);
	return h;
}

SLIM_API slim_handle
slim_replay_handle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_handle h;
	slim_int size = in_elements * in_element_size;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_BEGIN, slim_nil, size, slim_true, 0);
	h = slim_tank_handle_calloc(in_elements, in_element_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_HANDLE_END,          h, size, slim_true, 0);
	return h;
}

slim_handle
slim_replay_handle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_handle h;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_HANDLE_BEGIN, slim_nil, in_size, in_spare_blocks, 0);
	h = slim_tank_handle_sparealloc(in_size, in_spare_blocks);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_HANDLE_END,          h, in_size, in_spare_blocks, 0);
	return h;
}

SLIM_API void
slim_replay_handle_free(slim_handle in_handle)
{
	slim_tank_handle_free(in_handle);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_FREE_HANDLE, in_handle, 0, 0, 0);
}

SLIM_API slim_int
slim_replay_handle_size(slim_handle in_handle)
{
	return slim_tank_handle_size(in_handle);
}

SLIM_API void *
slim_replay_handle_lock(slim_handle in_handle)
{
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_LOCK_HANDLE, in_handle, 0, +1, 0);
	return slim_tank_handle_lock(in_handle);
}

SLIM_API void
slim_replay_handle_unlock(slim_handle in_handle)
{
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_LOCK_HANDLE, in_handle, 0, -1, 0);
}

SLIM_API slim_vhandle
slim_replay_vhandle_alloc(slim_int in_size)
{
	slim_vhandle v;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_BEGIN, slim_nil, in_size, slim_false, 0);
	v = slim_tank_vhandle_alloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_END,          v, in_size, slim_false, 0);
	return v;
}

SLIM_API slim_vhandle
slim_replay_vhandle_zeroalloc(slim_int in_size)
{
	slim_vhandle v;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_BEGIN, slim_nil, in_size, slim_true, 0);
	v = slim_tank_vhandle_zeroalloc(in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_END,          v, in_size, slim_true, 0);
	return v;
}

SLIM_API slim_vhandle
slim_replay_vhandle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_int size = in_elements * in_element_size;
	slim_vhandle v;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_BEGIN, slim_nil, size, slim_true, 0);
	v = slim_tank_vhandle_calloc(in_elements, in_element_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_ALLOC_VHANDLE_END,          v, size, slim_true, 0);
	return v;
}

slim_vhandle
slim_replay_vhandle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_vhandle v;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_VHANDLE_BEGIN, slim_nil, in_size, in_spare_blocks, 0);
	v = slim_tank_vhandle_sparealloc(in_size, in_spare_blocks);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_SPAREALLOC_VHANDLE_END,          v, in_size, in_spare_blocks, 0);
	return v;
}

SLIM_API void
slim_replay_vhandle_free(slim_vhandle in_vhandle)
{
	slim_tank_vhandle_free(in_vhandle);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_FREE_VHANDLE, in_vhandle, 0, 0, 0);
}

SLIM_API void *
slim_replay_vhandle_lock(slim_vhandle in_vhandle)
{
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_LOCK_VHANDLE, in_vhandle, 0, +1, 0);
	return slim_tank_vhandle_lock(in_vhandle);
}

SLIM_API void
slim_replay_vhandle_unlock(slim_vhandle in_vhandle)
{
	slim_tank_vhandle_unlock(in_vhandle);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_LOCK_VHANDLE, in_vhandle, 0, -1, 0);
}

SLIM_API slim_bool
slim_replay_vhandle_realloc(slim_vhandle in_vhandle, slim_int in_size)
{
	slim_bool b;
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_REALLOC_VHANDLE_BEGIN, in_vhandle, in_size, 0, 0);
	b = slim_tank_vhandle_realloc(in_vhandle, in_size);
	SLIM_REPLAY_LOG(SLIM_TANK_REPLAY_CODE_REALLOC_VHANDLE_END,   in_vhandle, in_size, b, 0);
	return b;
}

SLIM_API slim_int
slim_replay_vhandle_size(slim_vhandle in_vhandle)
{
	return slim_tank_vhandle_size(in_vhandle);
}

SLIM_API slim_bool
slim_replay_memory_set_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	return slim_tank_memory_set_new_handler(in_callback, in_arg);
}

SLIM_API slim_bool
slim_replay_memory_clear_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	return slim_tank_memory_clear_new_handler(in_callback, in_arg);
}

#endif /* defined(SLIM_TANK_REPLAY) */

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */
