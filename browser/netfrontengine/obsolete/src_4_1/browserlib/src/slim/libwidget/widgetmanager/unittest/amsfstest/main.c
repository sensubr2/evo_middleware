/*
 * main.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

extern void amsfstest_main();
extern void libwidgetstoragetest_main();

#ifdef FS_TEST

int
main()
{
	amsfstest_main();
#ifdef WM_TEST
	libwidgetstoragetest_main();
#endif	
	return 0;
}

#endif /* FS_TEST */
