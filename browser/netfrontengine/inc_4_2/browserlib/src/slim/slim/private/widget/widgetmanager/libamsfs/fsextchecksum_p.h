/*
 * fsextchecksum_p.h
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUM_P_H
#define FSEXTCHECKSUM_P_H

#include <slim/widget/widgetmanager/libamsfs/fsfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksum.h>

#define TFSExtChecksum_Lock(h) ((iTFSExtChecksum *)fs_handle_lock((slim_handle)(h)))
#define TFSExtChecksum_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSExtChecksum_Locate(h) ((iTFSExtChecksum *)fs_handle_locate((slim_handle)(h)))
#define TFSExtChecksum_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

#define FSEXTCHECKSUM_HASHSIZE 256
#define FSEXTCHECKSUM_NAME_BUFF_SIZE 4
#define AMSFS_CRC32_CHECKSUM_SIZE 4 /* Size of checksum(CRC32) */

#define FSExtChecksum_Word2Byte(b, w) \
{	(b)[0] = (slim_byte)((w) >> 24); \
	(b)[1] = (slim_byte)(((w) & 0x00ff0000) >> 16); \
	(b)[2] = (slim_byte)(((w) & 0x0000ff00) >> 8); \
	(b)[3] = (slim_byte)((w) & 0x000000ff); \
}
#define FSExtChecksum_Byte2Word(b) ((((b)[0] << 24) & 0xff000000) | \
                                    (((b)[1] << 16) & 0x00ff0000) | \
                                    (((b)[2] << 8) & 0x0000ff00) | \
                                     ((b)[3] & 0x000000ff))
enum {
	FSEXTCHECKSUM_FILE_LOAD_OPEN,
	FSEXTCHECKSUM_FILE_SAVE_OPEN,
	FSEXTCHECKSUM_FILE_NOT_OPEN
};

typedef struct TFSExtChecksumHash_ {
	THash fHashIns;
	TVarBag fBag;
	slim_opaque fTable[FSEXTCHECKSUM_HASHSIZE];
} TFSExtChecksumHash;

/* TFSExtChecksum Class Instance */
typedef struct iTFSExtChecksum_ {
	TFSFile fTransfer;
	TFSExtChecksumHash fHash;
	TSpecList fKeyList;
	slim_int fState;
	slim_int fFileSize;
	TFSStream fStream;
	slim_byte *fChecksumBuff;
	slim_int fBuffOffset;
} iTFSExtChecksum;

/* Hash Entry Table */
typedef struct TFSExtChecksumHashEntry_ {
	slim_opaque fNext;
	TString fFileName;
	slim_word fChecksumVal;
	slim_int fChecksumState;
	slim_pix fListPix;
} TFSExtChecksumHashEntry;

#endif /* !FSEXTCHECKSUM_P_H */
