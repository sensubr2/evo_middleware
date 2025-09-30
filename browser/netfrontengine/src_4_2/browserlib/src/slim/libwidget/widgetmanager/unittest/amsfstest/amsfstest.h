/*
 * amsfstest.h
 * Copyright (C) 2006-207 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST

/* uncomment following line to take a profile */
/* #define FS_PROFILE */

#ifdef LINUX_JVLITE
#define AMSFS_DATA_DIR_PATH "/var/opt/alp/data/lib/jvlite/test_data/"
#define AMSFS_WORK_DIR_PATH "/var/opt/alp/data/lib/jvlite/test_work/"
#else /* !LINUX_JVLITE */
#ifdef FS_PROFILE
#define AMSFS_DATA_DIR_PATH "..\\..\\..\\..\\library\\common\\ucm\\unittest\\amsfstest\\data\\"
#define AMSFS_WORK_DIR_PATH "..\\..\\..\\..\\library\\common\\ucm\\unittest\\amsfstest\\work\\"
#else /* FS_PROFILE */
#define AMSFS_DATA_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\amsfstest\\data\\"
#define AMSFS_WORK_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\amsfstest\\work\\"
#endif /* FS_PROFILE */
#endif /* !LINUX_JVLITE */

/*
 * @brief Cleanup work dir and copy data from data dir.
 */
void AMSFSTest_SetupWorkDir(void);

#ifdef FS_DAILYTEST
void amsfs_record_test_result(TJltUnitTest *self);
#endif /* FS_DAILYTEST */

/* TAMSFSPeerFuncTbl Member Default Setting */
void amsfs_peer_functbl_default(void);

#endif /* FS_TEST */
