/*
 * libwidgetstorage_win32.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef WM_TEST

#include <stdio.h>
#include "jltunittest.h"
#include "libwidgetstorage_win32.h"
#include <sys/stat.h>

extern slim_int slimFileExtGetSizePeer(slim_char *in_fname);

TWMPeerFuncTbl *
WM_GetPeerFuncTbl()
{
	return &gWMPeerFuncTbl;
}

void
WM_InitializePeerFuncTbl(void)
{
	WM_GetPeerFuncTbl()->fFileOpenPeer       = slimFileOpenPeer;
	WM_GetPeerFuncTbl()->fFileClosePeer      = slimFileClosePeer;
	WM_GetPeerFuncTbl()->fFileDeletePeer     = slimFileDeletePeer;
	WM_GetPeerFuncTbl()->fFileReadPeer       = slimFileReadPeer;
	WM_GetPeerFuncTbl()->fFileSeekPeer       = slimFileSeekPeer;
	WM_GetPeerFuncTbl()->fFileWritePeer      = slimFileWritePeer;
	WM_GetPeerFuncTbl()->fFileExtGetSizePeer = slimFileExtGetSizePeer;
}

#ifdef FS_DAILYTEST
void
libwm_record_test_result(TJltUnitTest *self)
{
	FILE *fp;
	fp = fopen("dailytestlog.txt", "a");
	fprintf(fp, "<libjamtest result> \n");
	fprintf(fp, "Total Tests : %d\n", self->fContext->fTotalCount);
	fprintf(fp, "     Passed : %d\n", self->fContext->fTotalCount-self->fContext->fFailCount);
	fprintf(fp, "     Failed : %d\n", self->fContext->fFailCount);
	fclose(fp);
}
#endif /* FS_DAILYTEST */

#endif /* WM_TEST */
