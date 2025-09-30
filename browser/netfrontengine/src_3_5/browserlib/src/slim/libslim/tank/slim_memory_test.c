/*
	slim_memory_test.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/tank/mem_rslv.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

/* Uncomment if you use slim_tank_memory_test function. */
/* #define SLIM_TANK_TEST */

/*
 * slim_tank_memory_test is a test function for tank memory.
 * This is supposed to be called just after initialization.
 * This must be run in progressively.
 * in_count is 0, 1, 2, ...
 * returns 0 if there's no more tests.
 * returns 1 if there's more tests available.
 * returns -1 if error and has more tests.
 *
 * Example code:
 * int test_result = 1;
 * int testnum;
 * for (testnum = 0; test_result; testnum++) {
 *     test_result = slim_tank_memory_test(testnum);
 *     if (test_result < 0) {
 *         (report error)
 *         break;
 *     }
 * }
 */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
#ifndef SLIM_TANK_TEST

/*
 * Dummy.
 */

/* not SLIM_API */
slim_int
slim_tank_memory_test(slim_int in_testnum)
{
	/*
	 * SLIM_TANK_TEST is not defined.
	 */
	return 0; /* no more tests. */
}

#else /* defined(SLIM_TANK_TEST) */

/* Prototypes. */
static slim_bool test0(void);
static slim_bool test1(void);
static slim_bool test2(void);
static slim_bool test3(void);
static slim_bool test4(void);
static slim_bool test5(void);
static slim_bool test6(void);
static slim_bool test7(void);
static slim_bool test8(void);
static slim_bool test9(void);
static slim_bool test10(void);
static slim_bool test11(void);
static slim_bool test12(void);
static slim_bool test13(void);
static slim_bool test14(void);
static slim_bool test15(void);
#define MAX_TEST     16

/* not SLIM_API */
slim_int
slim_tank_memory_test(slim_int in_testnum)
{
	slim_int result = 0;
	
	SLIM_DP(("slim_tank_memory_test(%d)", in_testnum));

	/* Run test. */
	#define TEST(num) case num: result = (test ## num()) ? 1 : -1; break
	if (in_testnum < MAX_TEST) {
		switch (in_testnum) {
		TEST(0);
		TEST(1);
		TEST(2);
		TEST(3);
		TEST(4);
		TEST(5);
		TEST(6);
		TEST(7);
		TEST(8);
		TEST(9);
		TEST(10);
		TEST(11);
		TEST(12);
		TEST(13);
		TEST(14);
		TEST(15);
		default:
			SLIM_DP(("slim_tank_memory_test(%d): skip.", in_testnum));
			result = 1; /* continue test */
			break;
		}
	} else {
		result = 0;
	}

	/* Check result. */
	if (result == 0) {
		SLIM_DP(("slim_tank_memory_test(%d): done.", in_testnum));
	} else if (result == 1) {
		/* SLIM_DP(("slim_tank_memory_test(%d): .")); */
	} else {
		SLIM_DP(("slim_tank_memory_test(%d): ERROR.", in_testnum));
	}

	return result;
}

/* Simple slim_handle_alloc. */
static slim_bool
test0(void)
{
	slim_handle h[10];
	int i;

	for (i = 0; i < sizeof(h)/sizeof(slim_handle); i++) {
		h[i] = slim_nil;
	}
	for (i = 0; i < sizeof(h)/sizeof(slim_handle); i++) {
		h[i] = slim_handle_alloc(i * 10000);
	}
	for (i = 0; i < sizeof(h)/sizeof(slim_handle); i++) {
		if (h[i]) {
			slim_handle_free(h[i]);
		}
	}
	slim_memory_compact();
	return slim_true;
}

/* Pseudo random number generator. */
static slim_int
linear_random(slim_int *inout_state, slim_int mod)
{
	slim_int magic = 1812433253; /* for mul */
	slim_int val;

	*inout_state = magic * (*inout_state) + 1;
	val = *inout_state % mod;
	if (val < 0) {
		return -val;
	} else {
		return val;
	}
}

/* Util macro. */
#define RAND(statep, mod) linear_random((statep), (mod))

/* Random {handle, vhandle, memory} {alloc, free}. */
static slim_bool
test1(void)
{
	slim_int state = 141421356; /* root 2 */
	slim_handle h[100];
	slim_vhandle v[100];
	void *m[100];
	slim_int hmax = sizeof(h) / sizeof(slim_handle);
	slim_int vmax = sizeof(v) / sizeof(slim_vhandle);
	slim_int mmax = sizeof(m) / sizeof(void *);
	int i;
	slim_int pos;

	/* Clear */
	slim_memset(h, 0, sizeof(h));
	slim_memset(v, 0, sizeof(v));
	slim_memset(m, 0, sizeof(m));
	for (i = 0; i < 10000; i++) {
		slim_int size = RAND(&state, 100000);
		switch (RAND(&state, 3)) {
		case 0: /* handle */
			pos = RAND(&state, hmax);
			if (h[pos]) {
				slim_handle_free(h[pos]);
				h[pos] = slim_nil;
			} else {
				h[pos] = slim_handle_alloc(size);
			}
			break;
		case 1: /* vhandle */
			pos = RAND(&state, vmax);
			if (v[pos]) {
				slim_vhandle_free(v[pos]);
				v[pos] = slim_nil;
			} else {
				v[pos] = slim_vhandle_alloc(size);
			}
			break;
		case 2: /* memory */
			pos = RAND(&state, mmax);
			if (m[pos]) {
				slim_memory_free(m[pos]);
				m[pos] = slim_nil;
			} else {
				m[pos] = slim_memory_alloc(size);
			}
			break;
		default:
			SLIM_DP(("test1: invalid value"));
		}
	}
	for (i = 0; i < hmax; i++) if (h[i]) slim_handle_free(h[i]);
	for (i = 0; i < vmax; i++) if (v[i]) slim_vhandle_free(v[i]);
	for (i = 0; i < mmax; i++) if (m[i]) slim_memory_free(m[i]);
	slim_memory_compact();
	return slim_true;
}

static slim_bool
test2(void)
{
	slim_int total = 0;
	slim_int longest_blocks = 0;
	slim_int new_total = 0;
	slim_int new_longest_blocks = 0;
	void *p = slim_nil;
	
	slim_memory_compact();
	slim_tank_memory_get_free_size(&total, &longest_blocks);
	if (longest_blocks > 0) {
		slim_int size = longest_blocks * SLIM_MEMORY_BSIZE;
		p = slim_memory_alloc(size);
		/* Even p is slim_nil, it is not error. */
		if (p) {
			slim_tank_memory_get_free_size(&new_total, &new_longest_blocks);
			slim_memory_free(p);
			slim_memory_compact();
			/* Must be same. */
			if (total - size != new_total) {
				SLIM_DP(("test2: error: memory leak in memory manager?"));
				return slim_false;
			}
		}
	}
	slim_memory_compact();
	return slim_true;
}

/* attach, detach */
static slim_bool
test3(void)
{
	slim_bool ok;
	TAttachTank atank;
	slim_int before_total = 0;
	slim_int before_longest_blocks = 0;
	slim_int after_total = 0;
	slim_int after_longest_blocks = 0;
	#define MINITANK_BYTES (SLIM_MEMORY_BSIZE * 10)
	slim_char minitank[MINITANK_BYTES];

	/* attach */
	atank = slim_tank_attach(minitank, MINITANK_BYTES);
	if (!atank) {
		SLIM_DP(("test3: skip: slim_tank_attach returns slim_nil (1)."));
		return slim_true; /* Skip, because slim_tank_attach can fail. */
	}
	/* detach */
	ok = slim_tank_detach(atank);
	if (!ok) {
		SLIM_DP(("test3: error: slim_tank_detach (2)."));
		return slim_false;
	}
	/* get free size */
	slim_tank_memory_get_free_size(&before_total, &before_longest_blocks);
	/* attach again */
	atank = slim_tank_attach(minitank, MINITANK_BYTES);
	if (!atank) {
		SLIM_DP(("test3: error: slim_tank_attach (3)."));
		return slim_false;
	}
	/* get free size again */
	slim_tank_memory_get_free_size(&after_total, &after_longest_blocks);
	/* detach */
	ok = slim_tank_detach(atank);
	if (!ok) {
		SLIM_DP(("test3: error: slim_tank_detach (4)."));
		return slim_false;
	}
	/* compare */
	if (after_total <= before_total) {
		SLIM_DP(("test3: error: slim_tank_attach does not effect (5)."));
		return slim_false;
	}
	slim_memory_compact();
	return slim_true;
}

static slim_bool
test4(void)
{
	TTankInfo tankinfo;
	slim_handle h;
	slim_vhandle v;
	#define TEST4_ELEMS 10
	slim_int *np;
	slim_int i;

	/* get tank info */
	slim_tank_get_tank_info(&tankinfo);

	/* handle_calloc */
	h = slim_handle_calloc(TEST4_ELEMS, sizeof(slim_int));
	if (!h) {
		SLIM_DP(("test4: error: slim_handle_calloc."));
		return slim_false;
	}
	np = slim_handle_lock(h);
	if (!np) {
		SLIM_DP(("test4: error: slim_handle_lock."));
		slim_handle_free(h);
		return slim_false;
	}
	for (i = 0; i < TEST4_ELEMS; i++) {
		if (np[i] != 0) {
			SLIM_DP(("test4: error: slim_handle_calloc zeroclear."));
			return slim_false;
		}
	}
	slim_handle_unlock(h);
	slim_handle_free(h);

	/* vhandle_calloc */
	v = slim_vhandle_calloc(TEST4_ELEMS, sizeof(slim_int));
	if (!v) {
		SLIM_DP(("test4: error: slim_vhandle_calloc."));
		return slim_false;
	}
	np = slim_vhandle_lock(v);
	if (!np) {
		SLIM_DP(("test4: error: slim_vhandle_lock."));
		slim_vhandle_free(v);
		return slim_false;
	}
	for (i = 0; i < TEST4_ELEMS; i++) {
		if (np[i] != 0) {
			SLIM_DP(("test4: error: slim_vhandle_calloc zeroclear."));
			return slim_false;
		}
	}
	slim_vhandle_unlock(v);
	slim_vhandle_free(v);

	slim_memory_compact();
	return slim_true;
}

static slim_bool
test5(void)
{
	slim_vhandle v = slim_nil;
	slim_char *p = slim_nil;
	slim_int i;
	#define TEST5_BYTES 128

	/* zeroalloc */
	v = slim_vhandle_zeroalloc(TEST5_BYTES);
	if (!v) {
		SLIM_DP(("test5: error: slim_vhandle_zeroalloc."));
		goto error_exit;
	}
	p = slim_vhandle_lock(v);
	if (!p) {
		SLIM_DP(("test5: error: slim_vhandle_lock."));
		goto error_exit;
	}
	for (i = 0; i < TEST5_BYTES; i++) {
		if (p[i]) {
			SLIM_DP(("test5: error: slim_vhandle_zeroalloc zeroclear."));
			goto error_exit;
		}
	}
	slim_vhandle_unlock(v);
	slim_vhandle_free(v);
	slim_memory_compact();
	return slim_true;

error_exit:
	if (p) slim_vhandle_unlock(v);
	if (v) slim_vhandle_free(v);
	slim_memory_compact();
	return slim_false;
}

static slim_bool
test6(void)
{
	slim_handle h;
	slim_vhandle v;
	slim_char *p;
	void *spare;
	#define TEST6_BYTES 4096
	#define TEST6_BLOCKS 5

	/* handle */
	h = slim_handle_sparealloc(TEST6_BYTES, TEST6_BLOCKS);
	if (!h) {
		SLIM_DP(("test6: error: slim_handle_sparealloc."));
		return slim_false;
	}
	spare = slim_memory_alloc(TEST6_BLOCKS * SLIM_MEMORY_BSIZE);
	if (!spare) {
		SLIM_DP(("test6: error: slim_memory_alloc after slim_handle_sparealloc."));
		return slim_false;
	}
	slim_memory_free(spare);
	slim_handle_free(h);
	slim_memory_compact();

	/* memory */
	p = slim_memory_sparealloc(TEST6_BYTES, TEST6_BLOCKS);
	if (!p) {
		SLIM_DP(("test6: error: slim_memory_sparealloc."));
		return slim_false;
	}
	spare = slim_memory_alloc(TEST6_BLOCKS * SLIM_MEMORY_BSIZE);
	if (!spare) {
		SLIM_DP(("test6: error: slim_memory_alloc after slim_memory_sparealloc."));
		return slim_false;
	}
	slim_memory_free(spare);
	slim_memory_free(p);
	slim_memory_compact();

	/* vhandle */
	v = slim_vhandle_sparealloc(TEST6_BYTES, TEST6_BLOCKS);
	if (!v) {
		SLIM_DP(("test6: error: slim_vhandle_sparealloc."));
		return slim_false;
	}
	spare = slim_memory_alloc(TEST6_BLOCKS * SLIM_MEMORY_BSIZE);
	if (!spare) {
		SLIM_DP(("test6: error: slim_memory_alloc after slim_vhandle_sparealloc."));
		return slim_false;
	}
	slim_memory_free(spare);
	slim_vhandle_free(v);
	slim_memory_compact();

	return slim_true;
}

static slim_bool
test7(void)
{
	slim_char *p;
	slim_vhandle v;
	slim_int total = 0;
	slim_int longest_blocks = 0;
	slim_int before_bytes[] = {
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
		15, 16, 17, 32, 64, 128, 256, 1024,
		4096, 4097, 100000,
	};
	slim_int after_bytes[] = {
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
		15, 16, 17, 32, 64, 128, 256, 1024,
		4096, 4097, 100000,
	};
	slim_int i, j, k;
	slim_bool ok;
	void *keep = slim_nil;

	/* Try all combination of before_bytes[] with after_bytes[] */
	for (i = 0; i < sizeof(before_bytes) / sizeof(slim_int); i++) {
		for (j = 0; j < sizeof(after_bytes) / sizeof(slim_int); j++) {
			/* memory */
			slim_tank_memory_get_free_size(&total, &longest_blocks);
			keep = slim_memory_alloc(longest_blocks * SLIM_MEMORY_BSIZE - before_bytes[i]);
			p = slim_memory_alloc(before_bytes[i]);
			if (!p) {
				SLIM_DP(("test7: skip: slim_memory_alloc (before)."));
				goto skip_exit;
			}
			slim_memset(p, (slim_int)'X', before_bytes[i]);
			p = slim_memory_realloc(p, after_bytes[j]);
			if (!p) {
				SLIM_DP(("test7: error: slim_memory_realloc (after)."));
				goto error_exit;
			}
			for (k = 0; k < SLIM_MIN(before_bytes[i], after_bytes[j]); k++) {
				if (p[k] != 'X') {
					SLIM_DP(("test7: error: slim_memory_realloc (copy)."));
					slim_memory_free(p);
					goto error_exit;
				}
			}
			slim_memset(p, (slim_int)'Y', after_bytes[j]);
			slim_memory_free(p);
			slim_memory_free(keep);
			keep = slim_nil;
			slim_memory_compact();
			/* vhandle */
			slim_tank_memory_get_free_size(&total, &longest_blocks);
			keep = slim_memory_alloc(longest_blocks * SLIM_MEMORY_BSIZE - before_bytes[i]);
			v = slim_vhandle_alloc(before_bytes[i]);
			if (!v) {
				SLIM_DP(("test7: skip: slim_vhandle_alloc (before)."));
				goto skip_exit;
			}
			p = slim_vhandle_locate(v);
			slim_memset(p, (slim_int)'x', before_bytes[i]);
			slim_vhandle_unlocate(v);
			ok = slim_vhandle_realloc(v, after_bytes[j]);
			if (!ok) {
				SLIM_DP(("test7: error: slim_vhandle_realloc (after)."));
				goto error_exit;
			}
			p = slim_vhandle_locate(v);
			for (k = 0; k < SLIM_MIN(before_bytes[i], after_bytes[j]); k++) {
				if (p[k] != 'x') {
					SLIM_DP(("test7: error: slim_vhandle_realloc (copy)."));
					slim_vhandle_unlocate(v);
					slim_vhandle_free(v);
					goto error_exit;
				}
			}
			slim_memset(p, (slim_int)'y', after_bytes[j]);
			slim_vhandle_unlocate(v);
			slim_vhandle_free(v);
			slim_memory_free(keep);
			keep = slim_nil;
			slim_memory_compact();
		}
	}
	if (keep) {
		slim_memory_free(keep);
	}
	slim_memory_compact();
	return slim_true;

error_exit:
	if (keep) {
		slim_memory_free(keep);
	}
	slim_memory_compact();
	return slim_false;

skip_exit:
	/* not error, just skip. */
	if (keep) {
		slim_memory_free(keep);
	}
	slim_memory_compact();
	return slim_true;
}

static slim_bool
test8(void)
{
	TSpecList list;
	slim_bool listinit = slim_false;
	struct struct_test8 {
		slim_char fChar;
		slim_int fID;
		slim_char fArray[3];
		slim_short fShort;
	};
	struct struct_test8 entry;
	struct struct_test8 *pentry;
	slim_int i;
	slim_int items = 123;
	slim_pix pix;
	slim_bool error = slim_false;

	/* Init */
	listinit = TSpecList_Initialize(&list, sizeof(struct struct_test8));
	if (!listinit) {
		SLIM_DP(("test8: error: TSpecList_Initialize."));
		goto error_exit;
	}

	/* Set */
	for (i = 0; i < items; i++) {
		/* Make entry. */
		entry.fChar = (slim_char)(i % 256);
		entry.fID = i;
		entry.fArray[0] = (slim_char)(i + 0);
		entry.fArray[1] = (slim_char)(i + 1);
		entry.fArray[2] = (slim_char)(i + 2);
		entry.fShort = (slim_short)(i * i);
		/* append */
		TSpecList_Append(&list, &entry);
	}

	/* Length */
	if (TSpecList_Length(&list) != items) {
		SLIM_DP(("test8: error: TSpecList_Length."));
		goto error_exit;
	}

	/* Get */
	for (pix = TSpecList_First(&list), i = 0; i < items; pix = TSpecList_Next(&list, pix), i++) {
		int is_lock;
		/* get */
		TSpecList_GetItem(&list, pix, &entry);
		if (entry.fChar != (slim_char)(i % 256)) {
			SLIM_DP(("test8: error: get: fChar."));
			goto error_exit;
		}
		if (entry.fID != i) {
			SLIM_DP(("test8: error: get: fID."));
			goto error_exit;
		}
		if (entry.fArray[0] != i + 0) {
			SLIM_DP(("test8: error: get: fArray[0]."));
			goto error_exit;
		}
		if (entry.fArray[1] != i + 1) {
			SLIM_DP(("test8: error: get: fArray[1]."));
			goto error_exit;
		}
		if (entry.fArray[2] != i + 2) {
			SLIM_DP(("test8: error: get: fArray[2]."));
			goto error_exit;
		}
		if (entry.fShort != i * i) {
			SLIM_DP(("test8: error: get: fShort."));
			goto error_exit;
		}
		/* lock, locate */
		error = slim_false;
		for (is_lock = 0; is_lock < 2; is_lock++) {
			if (is_lock) {
				pentry = TSpecList_LockItem(&list, pix);
			} else {
				pentry = TSpecList_LocateItem(&list, pix);
			}
			if (pentry->fChar != (slim_char)(i % 256)) {
				SLIM_DP(("test8: error: locate: fChar."));
				error = slim_true;
			}
			if (pentry->fID != i) {
				SLIM_DP(("test8: error: locate: fID."));
				error = slim_true;
			}
			if (pentry->fArray[0] != i + 0) {
				SLIM_DP(("test8: error: locate: fArray[0]."));
				error = slim_true;
			}
			if (pentry->fArray[1] != i + 1) {
				SLIM_DP(("test8: error: locate: fArray[1]."));
				error = slim_true;
			}
			if (pentry->fArray[2] != i + 2) {
				SLIM_DP(("test8: error: locate: fArray[2]."));
				error = slim_true;
			}
			if (pentry->fShort != i * i) {
				SLIM_DP(("test8: error: locate: fShort."));
				error = slim_true;
			}
			if (is_lock) {
				TSpecList_UnlockItem(&list, pix);
			} else {
				TSpecList_UnlocateItem(&list, pix);
			}
		}
		if (error) {
			goto error_exit;
		}
	}
	for (i = 0; i < items; i++) {
		/* remove */
		pix = TSpecList_First(&list);
		TSpecList_Remove(&list, pix);
	}
	/* Length */
	if (TSpecList_Length(&list) != 0) {
		SLIM_DP(("test8: error: TSpecList_Length after remove."));
		goto error_exit;
	}
	TSpecList_Finalize(&list);
	slim_memory_compact();
	return slim_true;
	
error_exit:
	if (listinit) {
		TSpecList_Finalize(&list);
	}
	slim_memory_compact();
	return slim_false;
}

static slim_bool
test9(void)
{
	slim_tank_memory_debug_dump(slim_false);
	slim_tank_memory_debug_dump(slim_true);
	slim_tank_memory_debug_dump_string(slim_false);
	slim_tank_memory_debug_dump_string(slim_true);
	slim_memory_compact();
	return slim_true;
}

static slim_bool
test10(void)
{
	#define TEST10_HANDLES 1000
	slim_handle h[TEST10_HANDLES];
	int i;
	slim_int start_total = 0;
	slim_int start_longest_blocks = 0;
	slim_int total = 0;
	slim_int longest_blocks = 0;
	slim_int new_total = 0;
	slim_int new_longest_blocks = 0;

	slim_memory_disable_compact(slim_false);
	slim_memory_compact();
	slim_tank_memory_get_free_size(&start_total, &start_longest_blocks);
	for (i = 0; i < TEST10_HANDLES; i++) {
		h[i] = slim_handle_alloc(i * 19);
	}
	slim_tank_memory_get_free_size(&total, &longest_blocks);
	slim_memory_disable_compact(slim_true);
	slim_memory_compact();
	slim_tank_memory_get_free_size(&new_total, &new_longest_blocks);
	if (total != new_total) {
		SLIM_DP(("test10: error: 1"));
		goto error_exit;
	}
	if (longest_blocks != new_longest_blocks) {
		SLIM_DP(("test10: error: 2"));
		goto error_exit;
	}
	for (i = 0; i < TEST10_HANDLES; i++) {
		if (h[i]) {
			slim_handle_free(h[i]);
		}
		h[i] = slim_nil;
	}
	slim_memory_disable_compact(slim_false);
	slim_memory_compact();
	slim_tank_memory_get_free_size(&new_total, &new_longest_blocks);
	if (start_total != new_total) {
		SLIM_DP(("test10: error: 3"));
		goto error_exit;
	}
	if (start_longest_blocks != new_longest_blocks) {
		SLIM_DP(("test10: error: 4"));
		goto error_exit;
	}
	return slim_true;

error_exit:
	for (i = 0; i < TEST10_HANDLES; i++) {
		if (h[i]) {
			slim_handle_free(h[i]);
		}
		h[i] = slim_nil;
	}
	slim_memory_disable_compact(slim_false);
	slim_memory_compact();
	return slim_false;
}

static slim_bool
test11(void)
{
	#define TEST11_HANDLES 1000
	slim_handle h;
	int i;
	slim_bool error = slim_false;

	for (i = 0; i < TEST11_HANDLES; i++) {
		slim_int bytes = 13 * i;
		h = slim_handle_alloc(bytes);
		if (!h) {
			SLIM_DP(("test11: error: alloc."));
			error = slim_true;
		} else {
			slim_int size = slim_tank_handle_size(h);
			if (size < bytes) {
				SLIM_DP(("test11: error: size."));
				error = slim_true;
			}
			slim_handle_free(h);
		}
	}
	slim_memory_compact();
	return !error;
}

/* Test TTank_restore_block. */
static slim_bool
test12(void)
{
	slim_bool error = slim_false;
	slim_int total = 0;
	slim_int longest_blocks = 0;
	slim_byte *left = slim_nil;
	slim_byte *middle = slim_nil;
	slim_byte *right = slim_nil;
	slim_byte *filler = slim_nil;
	slim_byte *p = slim_nil;
	TTankInfo tank_info;
	TTankInfo saved_tank_info;
	slim_int i;
	slim_int x, y, z;
	slim_char key = (slim_char)'A';
	slim_int size_pattern[] = {
		SLIM_MEMORY_BSIZE, SLIM_MEMORY_BSIZE + 1, SLIM_MEMORY_BSIZE - 1,
		2 * SLIM_MEMORY_BSIZE, 3 * SLIM_MEMORY_BSIZE, 
		1, 2, 3, 4, 5,
	};

	slim_tank_get_tank_info(&tank_info);
	saved_tank_info = tank_info;
	/* Inhibit autoextend to restrict reallocation. */
	tank_info.fAutoExtend = slim_false;
	slim_tank_set_tank_info(&tank_info);
	for (x = 0; x < sizeof(size_pattern) / sizeof(slim_int); x++) {
		for (y = 0; y < sizeof(size_pattern) / sizeof(slim_int); y++) {
			for (z = 0; z < sizeof(size_pattern) / sizeof(slim_int); z++) {
				slim_memory_compact();
				slim_tank_memory_get_free_size(&total, &longest_blocks);
				left = slim_memory_alloc(size_pattern[x]);
				middle = slim_memory_alloc(size_pattern[y]);
				right = slim_memory_alloc(size_pattern[z]);
				filler = slim_memory_alloc(total / 2);
				if (left && middle && right && filler) {
					slim_memory_free(left);
					left = slim_nil;
					slim_memory_free(right);
					right = slim_nil;
					slim_memset(middle, key, size_pattern[y]);
					p = slim_memory_realloc(middle, total);
					if (p) {
						/* Not good */
						SLIM_DP(("test12: error: realloc(restore) (1)."));
						error = slim_true;
						middle = slim_nil;
					} else {
						/* Good */
						for (i = 0; i < size_pattern[y]; i++) {
							if (middle[i] != key) {
								SLIM_DP(("test12: error: realloc(restore) (2)."));
								error = slim_true;
							}
						}
						slim_memory_free(middle);
						middle = slim_nil;
					}
				}
				if (left) slim_memory_free(left);
				if (middle) slim_memory_free(middle);
				if (right) slim_memory_free(right);
				if (p) slim_memory_free(p);
				if (filler) slim_memory_free(filler);
				p = right = middle = left = slim_nil;
				slim_memory_compact();
				key++;
			}
		}
	}
	slim_tank_set_tank_info(&saved_tank_info);
	return !error;
}

/* Test TPtrVarBag. */
static slim_bool
test13(void)
{
	slim_bool error = slim_false;
#ifdef SLIM_CONFIG_POINTER_MEMNODE
	slim_int header_sz = 1024;
	slim_int itemsize = 100;
	slim_int session;
	slim_byte fillchar = 0;
	slim_int i;
	TPtrVarBag bag;

	TPtrVarBag_InitializeX(&bag, header_sz);
	for (session = 0; session < 4000; session++) {
		slim_pix pix = TPtrVarBag_NewItem(&bag, itemsize);
		slim_byte *item;
		slim_byte *holder;
		if (pix) {
			/* Fill the item. */
			fillchar++;
			item = TPtrVarBag_LockItem(&bag, pix);
			slim_memset(item, fillchar, itemsize);
			TPtrVarBag_UnlockItem(&bag, pix);
			/* Check the fill. */
			holder = TPtrVarBag_Locate(&bag, pix);
			item = holder + bag.fHeaderSize;
			for (i = 0; i < itemsize; i++) {
				if (item[i] != fillchar) {
					SLIM_DP(("test13: error: fillchar check"));
					error = slim_true;
					break;
				}
			}
			TPtrVarBag_Unlocate(&bag, pix);
		}
	}
	TPtrVarBag_Finalize(&bag);
#endif /* defined(SLIM_CONFIG_POINTER_MEMNODE) */
	return !error;
}

/* Test TVarBag. */
static slim_bool
test14(void)
{
	slim_bool error = slim_false;
	slim_int header_sz = 1024;
	slim_int itemsize = 100;
	slim_int session;
	slim_byte fillchar = 0;
	slim_int i;
	TVarBag bag;

	TVarBag_InitializeX(&bag, header_sz);
	for (session = 0; session < 4000; session++) {
		slim_pix pix = TVarBag_NewItem(&bag, itemsize);
		slim_byte *item;
		slim_byte *holder;
		if (!pix) {
			break;
		}
		/* Fill the item. */
		fillchar++;
		item = TVarBag_LockItem(&bag, pix);
		slim_memset(item, fillchar, itemsize);
		TVarBag_UnlockItem(&bag, pix);
		/* Check the fill. */
		holder = TVarBag_Locate(&bag, pix);
		item = holder + bag.fHeaderSize;
		for (i = 0; i < itemsize; i++) {
			if (item[i] != fillchar) {
				SLIM_DP(("test14: error: fillchar check"));
				error = slim_true;
				break;
			}
		}
		TVarBag_Unlocate(&bag, pix);
	}
	TVarBag_Finalize(&bag);
	slim_memory_disable_compact(slim_false);
	slim_memory_compact();
	return !error;
}

/* Dummy Browser_MemoryCrisis. */
static slim_bool
test15_MemoryCrisisForRetry(slim_opaque in_arg, slim_int in_size)
{
	/* in_arg is a pointer to retry_counter. */
	slim_int *retry_counter_ptr = (slim_int *)in_arg;

	SLIM_DP(("test15_MemoryCrisis: report: *retry_counter_ptr = %d", *retry_counter_ptr));
	if (*retry_counter_ptr > 0) {
		SLIM_DP(("test15_MemoryCrisis: retry again."));
		(*retry_counter_ptr)--;
		return slim_true;
	}
	SLIM_DP(("test15_MemoryCrisis: no more retry."));
	return slim_false;
}

/* Test new_handler (retry). */
static slim_bool
test15(void)
{
	#define TEST15_RETRY_COUNT (5)
	slim_int retry_counter = 0;
	slim_bool error = slim_false;
	TTankInfo tank_info;
	TTankInfo saved_tank_info;
	slim_int total = 0;
	slim_int longest_blocks = 0;
	slim_char *p = slim_nil;
	slim_handle h = slim_nil;
	slim_vhandle v = slim_nil;

	/* set new handler */
	slim_memory_set_new_handler(test15_MemoryCrisisForRetry, (slim_opaque)&retry_counter);

	/* set tank info */
	slim_tank_get_tank_info(&tank_info);
	saved_tank_info = tank_info;
	tank_info.fAutoExtend = slim_false;
	slim_tank_set_tank_info(&tank_info);

	/* Allocate */
	slim_tank_memory_get_free_size(&total, &longest_blocks);

	/* memory alloc */
	{
		retry_counter = TEST15_RETRY_COUNT;
		p = slim_memory_alloc(total + 10); /* Always fail */
		if (p) {
			slim_memory_free(p);
			SLIM_DP(("test15: error: slim_memory_alloc: Invalid success."));
			error = slim_true;
		}
		/* assert */
		if (retry_counter != 0) {
			SLIM_DP(("test15: error: slim_memory_alloc: Invalid retry."));
			error = slim_true;
		}
	}

	/* memory realloc */
	{
		retry_counter = TEST15_RETRY_COUNT;
		p = slim_memory_alloc(10); /* Always success */
		if (!p) {
			SLIM_DP(("test15: error: slim_memory_realloc: Invalid nil (1)."));
			error = slim_true;
		} else {
			slim_char *q = slim_memory_realloc(p, total + 10); /* Always success */
			if (q) {
				slim_memory_free(q);
				SLIM_DP(("test15: error: slim_memory_realloc: Invalid success."));
				error = slim_true;
			} else {
				slim_memory_free(p);
			}
			/* assert */
			if (retry_counter != 0) {
				SLIM_DP(("test15: error: slim_memory_realloc: Invalid retry."));
				error = slim_true;
			}
		}
	}

	/* handle alloc */
	{
		retry_counter = TEST15_RETRY_COUNT;
		h = slim_handle_alloc(total + 10); /* Always fail */
		if (h) {
			slim_handle_free(h);
			SLIM_DP(("test15: error: slim_memory_handle: Invalid success."));
			error = slim_true;
		}
		/* assert */
		if (retry_counter != 0) {
			SLIM_DP(("test15: error: slim_memory_handle: Invalid retry."));
			error = slim_true;
		}
	}

	/* vhandle realloc */
	{
		retry_counter = TEST15_RETRY_COUNT;
		v = slim_vhandle_alloc(10); /* Always success */
		if (!v) {
			SLIM_DP(("test15: error: slim_vhandle_realloc: Invalid nil (1)."));
			error = slim_true;
		} else {
			slim_bool ok = slim_vhandle_realloc(v, total + 10); /* Always success */
			if (ok) {
				slim_vhandle_free(v);
				SLIM_DP(("test15: error: slim_vhandle_realloc: Invalid success."));
				error = slim_true;
			} else {
				slim_vhandle_free(v);
			}
			/* assert */
			if (retry_counter != 0) {
				SLIM_DP(("test15: error: slim_vhandle_realloc: Invalid retry."));
				error = slim_true;
			}
		}
	}

	/* reset tank info */
	slim_tank_set_tank_info(&saved_tank_info);

	/* clear new handler */
	slim_memory_clear_new_handler(test15_MemoryCrisisForRetry, (slim_opaque)&retry_counter);

	return !error;
}

#endif /* defined(SLIM_TANK_TEST) */
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */
