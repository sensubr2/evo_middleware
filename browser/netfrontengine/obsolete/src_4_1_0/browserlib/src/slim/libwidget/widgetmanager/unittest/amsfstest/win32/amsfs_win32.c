/*
 * amsfs_win32.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST

#include <stdio.h>
#include <windows.h>
#include <unittest/jltunittest.h>
#include <unittest/amsfstest/amsfstest.h>
#include <unittest/amsfstest/win32/amsfs_win32.h>
#include <sys/stat.h>
#include "winnls.h"

TAMSFSPeerFuncTbl *
AMSFS_GetPeerFuncTbl()
{
	return &gAMSFSPeerFuncTbl;
}

static slim_char*
alloc_file_name(slim_char *in_fname)
{
	slim_char *fname, *s;
	fname = malloc(strlen(in_fname) + 1);
	if (fname == slim_nil)
		return slim_nil;
#ifdef WIN32
	if (in_fname[0] == '/')
		in_fname++;
#endif
	for (s = fname; *in_fname ; in_fname++, s++){
#ifdef WIN32
		if (*in_fname == '|')
			*s = ':';
		else if (*in_fname == '/')
			*s = '\\';
		else
			*s = *in_fname;
#else
		*s = *in_fname;
#endif
	}
	*s = '\0';
	return fname;
}

slim_int
slimFileExtGetSizePeer(slim_char *in_fname)
{
	int err;
	struct _stat st;
	char *path;
	
	path = (char *)alloc_file_name(in_fname);

	err = _stat(path, &st);
	free(path);
	if(err == -1)
		return -1;

	return st.st_size;
}

void
AMSFS_InitializePeerFuncTbl(void)
{
	AMSFS_GetPeerFuncTbl()->fFileOpenPeer       = slimFileOpenPeer;
	AMSFS_GetPeerFuncTbl()->fFileClosePeer      = slimFileClosePeer;
	AMSFS_GetPeerFuncTbl()->fFileDeletePeer     = slimFileDeletePeer;
	AMSFS_GetPeerFuncTbl()->fFileReadPeer       = slimFileReadPeer;
	AMSFS_GetPeerFuncTbl()->fFileSeekPeer       = slimFileSeekPeer;
	AMSFS_GetPeerFuncTbl()->fFileWritePeer      = slimFileWritePeer;
	AMSFS_GetPeerFuncTbl()->fFileExtGetSizePeer = slimFileExtGetSizePeer;
}

void AMSFSTest_SetupWorkDir(void)
{
	char workpath[_MAX_PATH];
	char datapath[_MAX_PATH];
	char srcpath[_MAX_PATH];
	char dstpath[_MAX_PATH];
	HANDLE hdl;
	WIN32_FIND_DATA find;

	/* Cleanup work dir, like as
	   rm $AMSFS_WORK_DIR_PATH/*
	 */
	strcpy(workpath, AMSFS_WORK_DIR_PATH);
	strcat(workpath, "*");
	hdl = FindFirstFile(workpath, &find);
	if (hdl != INVALID_HANDLE_VALUE) {
		workpath[strlen(workpath) - 1] = '\0';  /* remove trailing '*' */
		do {
			if ((find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY) {
				strcpy(dstpath, workpath);
				strcat(dstpath, find.cFileName);
				(void)DeleteFile(dstpath);
			}
		} while (FindNextFile(hdl, &find));
		FindClose(hdl);
	}

	/* Copy data files into work dir, like as
	   cp $AMSFS_DATA_DIR_PATH/* $AMSFS_WORK_DIR_PATH
	 */
	strcpy(datapath, AMSFS_DATA_DIR_PATH);
	strcat(datapath, "*");
	strcpy(workpath, AMSFS_WORK_DIR_PATH);
	hdl = FindFirstFile(datapath, &find);
	if (hdl != INVALID_HANDLE_VALUE) {
		datapath[strlen(datapath) - 1] = '\0';  /* remove trailing '*' */
		do {
			if ((find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY) {
				strcpy(srcpath, datapath);
				strcat(srcpath, find.cFileName);
				strcpy(dstpath, workpath);
				strcat(dstpath, find.cFileName);
				(void)CopyFile(srcpath, dstpath, FALSE);
			}
		} while (FindNextFile(hdl, &find));
		FindClose(hdl);
	}
}

#ifdef FS_DAILYTEST
void
amsfs_record_test_result(TJltUnitTest *self)
{
	FILE *fp;
	fp = fopen("dailytestlog.txt", "a");
	fprintf(fp, "<amsfstest result> \n");
	fprintf(fp, "Total Tests : %d\n", self->fContext->fTotalCount);
	fprintf(fp, "     Passed : %d\n", self->fContext->fTotalCount-self->fContext->fFailCount);
	fprintf(fp, "     Failed : %d\n", self->fContext->fFailCount);
	fclose(fp);
}
#endif /* FS_DAILYTEST */

#endif /* FS_TEST */
