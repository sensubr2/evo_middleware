/*
	slim_clib_numeric.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* function */

static void
slim_update_random_table(void)
{
	slim_int i, j;
	slim_int *a;

	SLIM_ENTER(slim_update_random_table);

	a = &SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_table)[0];

	/* The pseudo code below explains what I intend.
		for (i = 0; i < 55; i++){
			a[i] = (a[(i - 24) mod 55] - a[(i - 55) mod 55]) mod 0x80000000;
		}
	*/
	for (i = 0, j = 31; j < 55; i++, j++)
		a[i] = (a[j] - a[i]) & 0x7FFFFFFF;
	for (j = 0; i < 55; i++, j++)
		a[i] = (a[j] - a[i]) & 0x7FFFFFFF;
	SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_index) = 0;
}

static slim_int
slim_get_next_random(void)
{
	slim_int *a;

	SLIM_ENTER(slim_get_next_random);
	
	if (SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_index) == 55)
		slim_update_random_table();
	a = &SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_table)[0];
	return a[SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_index)++];
}

/* API */

void
slim_set_random_seed(slim_int in_seed)
{
	slim_int *a;
	slim_int prev, next, i;

	SLIM_ENTER(slim_set_random_seed);

	/* see The Art of Computer Programming: Seminumerical Algorithms */

	a = &SLIM_RESOLVE_GLOBAL_VAR(g_slim_clib_random_table)[0];
	in_seed &= 0x7FFFFFFF;
	a[0] = in_seed;
	prev = in_seed; next = 1;
	for (i = 21; i != 0; i = (i + 21) % 55){
		a[i] = next;
		if (in_seed & 1)
			in_seed = (in_seed >> 1) + 0x40000000;
		else
			in_seed = in_seed >> 1;
		next = (((prev - next) & 0x7FFFFFFF) - in_seed) & 0x7FFFFFFF;
		prev = a[i];
	}

	for (i = 0; i < 5; i++)
		slim_update_random_table();
}

slim_int
slim_random(slim_int in_n)
{
	slim_word n;
	slim_int r;

	SLIM_ENTER(slim_random);

	if (in_n == 0)
		in_n = 1;

	n = 0x80000000 - (0x80000000 % in_n);
	do {
		r = slim_get_next_random();
	} while ((slim_word)r >= n);
	return r % in_n;
}

slim_int
slim_log2_u(slim_word in_n)
{
	slim_int log;

	SLIM_ENTER(slim_log2_u);
	
	log = 0;
	while ((in_n >>= 1) != 0)
		log++;
	return log;
}

slim_int
slim_log(slim_int in_n, slim_int in_base)
{
	slim_int log;

	SLIM_ENTER(slim_log);
	
	log = 0;
	while ((in_n /= in_base) != 0)
		log++;
	return log;
}
