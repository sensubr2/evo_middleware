/*
 * amsfs_linux.c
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
#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <jltunittest/jltunittest.h>
#include <jltunittest/amsfstest/amsfstest.h>
#include <jltunittest/amsfstest/linux/amsfs_linux.h>
#include <jvpeer.h>

TAMSFSPeerFuncTbl *
AMSFS_GetPeerFuncTbl()
{
	return &gAMSFSPeerFuncTbl;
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

static int
amsfstest_copyfile(const char *in_srcpath, const char *in_dstpath)
{
	FILE *dstfp, *srcfp;
	char buf[1024];
	size_t n;

	srcfp = fopen(in_srcpath, "r");
	if (srcfp == NULL) {
		return -1;
	}
	dstfp = fopen(in_dstpath, "w");
	if (dstfp == NULL) {
		fclose(srcfp);
		return -1;
	}

	while ((n = fread(buf, 1, sizeof(buf), srcfp)) > 0) {
		(void)fwrite(buf, 1, n, dstfp);
	}

	fclose(dstfp);
	fclose(srcfp);

	return 0;
}

void AMSFSTest_SetupWorkDir(void)
{
	char workpath[PATH_MAX];
	char datapath[PATH_MAX];
	char srcpath[PATH_MAX];
	char dstpath[PATH_MAX];
	DIR *dir;
	struct dirent *ent;
	struct stat stbuf;

	(void)mkdir(AMSFS_WORK_DIR_PATH, 0755);

	/* Cleanup work dir, like as
	   rm $AMSFS_WORK_DIR_PATH/*
	 */
	dir = opendir(AMSFS_WORK_DIR_PATH);
	if (dir) {
		while ((ent = readdir(dir)) != NULL) {
			strcpy(dstpath, AMSFS_WORK_DIR_PATH);
			strcat(dstpath, ent->d_name);
			if (stat(dstpath, &stbuf) == 0 && ! S_ISDIR(stbuf.st_mode)) {
				(void)unlink(dstpath);
			}
		}
		closedir(dir);
	}

	/* Copy data files into work dir, like as
	   cp $AMSFS_DATA_DIR_PATH/* $AMSFS_WORK_DIR_PATH
	 */
	dir = opendir(AMSFS_DATA_DIR_PATH);
	if (dir) {
		while ((ent = readdir(dir)) != NULL) {
			strcpy(srcpath, AMSFS_DATA_DIR_PATH);
			strcat(srcpath, ent->d_name);
			if (stat(srcpath, &stbuf) == 0 && ! S_ISDIR(stbuf.st_mode)) {
				strcpy(dstpath, AMSFS_WORK_DIR_PATH);
				strcat(dstpath, ent->d_name);
				(void)amsfstest_copyfile(srcpath, dstpath);
			}
		}
		closedir(dir);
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
