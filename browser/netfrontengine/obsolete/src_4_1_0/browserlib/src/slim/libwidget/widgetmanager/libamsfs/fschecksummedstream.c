/*
 * fschecksummedstream.c
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
*/

#include <slim/private/widget/widgetmanager/libamsfs/fschecksummedstream_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static const slim_half cCrc16Table[] = {
	0x0000,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
	0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef,
	0x1231,0x0210,0x3273,0x2252,0x52b5,0x4294,0x72f7,0x62d6,
	0x9339,0x8318,0xb37b,0xa35a,0xd3bd,0xc39c,0xf3ff,0xe3de,
	0x2462,0x3443,0x0420,0x1401,0x64e6,0x74c7,0x44a4,0x5485,
	0xa56a,0xb54b,0x8528,0x9509,0xe5ee,0xf5cf,0xc5ac,0xd58d,
	0x3653,0x2672,0x1611,0x0630,0x76d7,0x66f6,0x5695,0x46b4,
	0xb75b,0xa77a,0x9719,0x8738,0xf7df,0xe7fe,0xd79d,0xc7bc,
	0x48c4,0x58e5,0x6886,0x78a7,0x0840,0x1861,0x2802,0x3823,
	0xc9cc,0xd9ed,0xe98e,0xf9af,0x8948,0x9969,0xa90a,0xb92b,
	0x5af5,0x4ad4,0x7ab7,0x6a96,0x1a71,0x0a50,0x3a33,0x2a12,
	0xdbfd,0xcbdc,0xfbbf,0xeb9e,0x9b79,0x8b58,0xbb3b,0xab1a,
	0x6ca6,0x7c87,0x4ce4,0x5cc5,0x2c22,0x3c03,0x0c60,0x1c41,
	0xedae,0xfd8f,0xcdec,0xddcd,0xad2a,0xbd0b,0x8d68,0x9d49,
	0x7e97,0x6eb6,0x5ed5,0x4ef4,0x3e13,0x2e32,0x1e51,0x0e70,
	0xff9f,0xefbe,0xdfdd,0xcffc,0xbf1b,0xaf3a,0x9f59,0x8f78,
	0x9188,0x81a9,0xb1ca,0xa1eb,0xd10c,0xc12d,0xf14e,0xe16f,
	0x1080,0x00a1,0x30c2,0x20e3,0x5004,0x4025,0x7046,0x6067,
	0x83b9,0x9398,0xa3fb,0xb3da,0xc33d,0xd31c,0xe37f,0xf35e,
	0x02b1,0x1290,0x22f3,0x32d2,0x4235,0x5214,0x6277,0x7256,
	0xb5ea,0xa5cb,0x95a8,0x8589,0xf56e,0xe54f,0xd52c,0xc50d,
	0x34e2,0x24c3,0x14a0,0x0481,0x7466,0x6447,0x5424,0x4405,
	0xa7db,0xb7fa,0x8799,0x97b8,0xe75f,0xf77e,0xc71d,0xd73c,
	0x26d3,0x36f2,0x0691,0x16b0,0x6657,0x7676,0x4615,0x5634,
	0xd94c,0xc96d,0xf90e,0xe92f,0x99c8,0x89e9,0xb98a,0xa9ab,
	0x5844,0x4865,0x7806,0x6827,0x18c0,0x08e1,0x3882,0x28a3,
	0xcb7d,0xdb5c,0xeb3f,0xfb1e,0x8bf9,0x9bd8,0xabbb,0xbb9a,
	0x4a75,0x5a54,0x6a37,0x7a16,0x0af1,0x1ad0,0x2ab3,0x3a92,
	0xfd2e,0xed0f,0xdd6c,0xcd4d,0xbdaa,0xad8b,0x9de8,0x8dc9,
	0x7c26,0x6c07,0x5c64,0x4c45,0x3ca2,0x2c83,0x1ce0,0x0cc1,
	0xef1f,0xff3e,0xcf5d,0xdf7c,0xaf9b,0xbfba,0x8fd9,0x9ff8,
	0x6e17,0x7e36,0x4e55,0x5e74,0x2e93,0x3eb2,0x0ed1,0x1ef0
};

AMSFS_OVERRIDING static slim_int TFSChecksummedStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSChecksummedStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin);
AMSFS_OVERRIDING static slim_int TFSChecksummedStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSChecksummedStream_Close(TFSStream  self);
AMSFS_OVERRIDING static void TFSChecksummedStream_Finalize(TFSStream self);
static slim_int TFSChecksummedStream_Initialize(TFSChecksummedStream self, TFSStream in_stream, slim_int in_block_size);
static slim_half FSChecksummedStream_ChecksumCalc(slim_byte *in_checksum_buf, slim_int in_data_size);
static slim_int TFSChecksummedStream_BlockRead(TFSStream self);

/**
 * @brief Creates  Instance of TFSChecksummedStream
 *
 * @param[in] in_stream TFSStream instance of object that calculates checksum.
 *
 * @param[in] in_block_size Unit that puts checksum. (byte)
 *
 * @return  Address of Instance (TFSChecksummedStream)
 */
AMSFS_API TFSChecksummedStream
FSChecksummedStream_New(TFSStream in_stream, slim_int in_block_size)
{
	TFSChecksummedStream self;
	slim_int ret;
	
	self = (TFSChecksummedStream)fs_handle_alloc(sizeof(iTFSChecksummedStream));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	ret = TFSChecksummedStream_Initialize(self, in_stream, in_block_size);
	if (ret != SLIM_E_OK) {
		fs_handle_free((slim_handle)self);
		return slim_nil;
	}

	return self;
}

static slim_int
TFSChecksummedStream_Initialize(TFSChecksummedStream self, TFSStream in_stream, slim_int in_block_size)
{
	iTFSChecksummedStream *iself;
	iTFSStream *itrans;
	
	SLIM_ASSERT(self);
	if (in_stream == slim_nil || in_block_size < 1) {
		return SLIM_E_INVAL;
	}

	iself = TFSChecksummedStream_Lock(self);
	iself->fBase.fVTable.fFinalize = TFSChecksummedStream_Finalize;
	iself->fBase.fVTable.fRead = TFSChecksummedStream_Read;
	iself->fBase.fVTable.fSeek = TFSChecksummedStream_Seek;
	iself->fBase.fVTable.fWrite = TFSChecksummedStream_Write;
	iself->fBase.fVTable.fClose = TFSChecksummedStream_Close;
	iself->fBase.fClsID = AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM;
	iself->fTransfer = in_stream;
	itrans = TFSStream_Locate(iself->fTransfer);
	iself->fBase.fMode = itrans->fMode;
	TFSStream_Unlocate(iself->fTransfer);
	
	iself->fChecksumBuf = fs_handle_alloc(in_block_size + AMSFS_CRC16_CHECKSUM_SIZE);
	if (iself->fChecksumBuf == slim_nil) {
		TFSChecksummedStream_Unlock(self);
		return SLIM_E_NOMEM;
	}
	iself->fBlockSize = in_block_size;
	iself->fCurrentPos = 0;
	iself->fReadBlockNum = -1;
	iself->fChecksumDataLen = 0;
	iself->fRealBlockNum = 0;
	iself->fFileSize = -1;
	TFSChecksummedStream_Unlock(self);
	
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static void
TFSChecksummedStream_Finalize(TFSStream self)
{
	iTFSChecksummedStream *iself;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
	
	iself = TFSChecksummedStream_Lock(self);
	TFSStream_Delete(iself->fTransfer);
	fs_handle_free(iself->fChecksumBuf);
	TFSChecksummedStream_Unlock(self);
	
	return;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	iTFSChecksummedStream *iself;
	slim_int ret = 0;
	slim_int check_block_size;
	slim_byte *checksum_data;

	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
	
	if ((out_buf == slim_nil) || (in_len < 0)) {
		return SLIM_E_INVAL;
	}
	iself = TFSChecksummedStream_Lock(self);
	
	if (iself->fReadBlockNum != iself->fRealBlockNum) {
		ret = TFSChecksummedStream_BlockRead(self);
		if (ret == SLIM_E_EOF) {
			ret = 0;
			goto exit_0;
		}
		if (ret < 0) {
			goto exit_0;
		}
	}
	if (ret == 0) {
		check_block_size = iself->fChecksumDataLen - AMSFS_CRC16_CHECKSUM_SIZE;
	} else {
		check_block_size = iself->fBlockSize;
	}
	checksum_data = (slim_byte *)fs_handle_lock(iself->fChecksumBuf);
	if ((iself->fCurrentPos + in_len) >= check_block_size) {
		ret = check_block_size - iself->fCurrentPos;
		slim_memcpy(out_buf, &checksum_data[iself->fCurrentPos], ret);
		iself->fRealBlockNum++;
		iself->fCurrentPos = 0;
		iself->fChecksumDataLen = 0;
	} else {
		ret = in_len;
		slim_memcpy(out_buf, &checksum_data[iself->fCurrentPos], ret);
		iself->fCurrentPos += in_len;
	}
	fs_handle_unlock(iself->fChecksumBuf);
	
exit_0:
	TFSChecksummedStream_Unlock(self);
	return ret;
}

static slim_int
TFSChecksummedStream_BlockRead(TFSStream self)
{
	iTFSChecksummedStream *iself;
	slim_int ret;
	slim_byte *checksum_data;
	slim_half checksum_val;
	slim_half read_cs_val;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
	
	iself = TFSChecksummedStream_Lock(self);
	checksum_data = (slim_byte *)fs_handle_lock(iself->fChecksumBuf);
	ret = TFSStream_Read(iself->fTransfer, &checksum_data[iself->fChecksumDataLen],
	      (iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE) - iself->fChecksumDataLen);
	if (ret < 0) {
		goto exit_0;
	}
	iself->fChecksumDataLen += ret;
	if ((ret != 0) && (iself->fChecksumDataLen > 0) &&
	    (iself->fChecksumDataLen < (iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE))) {
		ret = SLIM_E_WOULDBLOCK;
		goto exit_0;
	}
	if (iself->fChecksumDataLen == 0) {
		ret = SLIM_E_EOF;
		goto exit_0;
	} else if (iself->fChecksumDataLen <= AMSFS_CRC16_CHECKSUM_SIZE) {
		ret = SLIM_FS_E_READ;
		goto exit_0;
	}
	iself->fReadBlockNum = iself->fRealBlockNum;
	read_cs_val = (slim_half)FSChecksummedStream_Byte2Half(&checksum_data[iself->fChecksumDataLen - AMSFS_CRC16_CHECKSUM_SIZE]);
	checksum_val = FSChecksummedStream_ChecksumCalc(checksum_data, iself->fChecksumDataLen - AMSFS_CRC16_CHECKSUM_SIZE);
	if (read_cs_val != checksum_val) {
		ret = SLIM_FS_E_READ;
		goto exit_0;
	}
	
exit_0:
	fs_handle_unlock(iself->fChecksumBuf);
	TFSChecksummedStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	iTFSChecksummedStream *iself;
	slim_int ret;
	slim_int after_pos;
	slim_int block_num = 0;
	slim_int real_move;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
	
	iself = TFSChecksummedStream_Lock(self);
	if (iself->fBase.fMode == FS_OPENMODE_WRITE) {
		ret = SLIM_E_NOTSUPPORTED;
		goto exit_0;
	}
	if ((in_origin != SLIM_SEEK_SET) &&
	    (in_origin != SLIM_SEEK_CUR) &&
	    (in_origin != SLIM_SEEK_END)) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	if (iself->fFileSize == -1) {
		ret = TFSStream_Seek(iself->fTransfer, 0, SLIM_SEEK_END);
		if (ret < 0) {
			goto exit_0;
		}
		
		SLIM_ASSERT(iself->fBlockSize);
		iself->fFileSize = ((ret / (iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE)) * iself->fBlockSize) +
		                   ((ret % (iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE)) - AMSFS_CRC16_CHECKSUM_SIZE);
		real_move = ((iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE) * iself->fRealBlockNum);
		ret = TFSStream_Seek(iself->fTransfer, real_move, SLIM_SEEK_SET);
		if (ret < 0) {
			goto exit_0;
		}
	}
	
	after_pos = -1;
	if (in_origin == SLIM_SEEK_SET) {
		after_pos = in_offset;
	} else if (in_origin == SLIM_SEEK_CUR) {
		after_pos = (iself->fRealBlockNum * iself->fBlockSize) + iself->fCurrentPos + in_offset;
	} else if (in_origin == SLIM_SEEK_END) {
		after_pos = iself->fFileSize + in_offset;
	}
	if ((after_pos < 0) || (after_pos > iself->fFileSize)) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	block_num = after_pos / iself->fBlockSize;
	real_move = block_num * (iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE);
	
	ret = TFSStream_Seek(iself->fTransfer, real_move, SLIM_SEEK_SET);
	if (ret < 0) {
		goto exit_0;
	}
	ret = after_pos;
	iself->fRealBlockNum = ret / iself->fBlockSize;
	iself->fCurrentPos = ret % iself->fBlockSize;
	
exit_0:
	TFSChecksummedStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	iTFSChecksummedStream *iself;
	slim_int ret;
	slim_int write_size;
	slim_int written_size = 0;
	slim_int checksum_offset;
	slim_byte *checksum_data;
	slim_half checksum_val;
	slim_byte checksum_byte[AMSFS_CRC16_CHECKSUM_SIZE];
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
	
	if (in_len < 0) {
		return SLIM_E_INVAL;
	}
	iself = TFSChecksummedStream_Lock(self);
	
	write_size = SLIM_MIN((iself->fBlockSize - iself->fCurrentPos), in_len);
	
	checksum_data = (slim_byte *)fs_handle_lock(iself->fChecksumBuf);
	if (write_size > 0) {
		ret = TFSStream_Write(iself->fTransfer, in_buf, write_size);
		if (ret < 0) {
			goto exit_0;
		}
		slim_memcpy(&checksum_data[iself->fCurrentPos], in_buf,ret);
		iself->fCurrentPos += ret;
		written_size = ret;
	}
	if (iself->fCurrentPos >= iself->fBlockSize) {
		/* Case for fCurrentPos to exceed fBlockSize              */
		/*   When checksum cannot write AMSFS_CRC16_CHECKSUM_SIZE */
		SLIM_ASSERT(iself->fCurrentPos < iself->fBlockSize + AMSFS_CRC16_CHECKSUM_SIZE);
		checksum_offset = iself->fCurrentPos - iself->fBlockSize;
		checksum_val = FSChecksummedStream_ChecksumCalc(checksum_data, iself->fBlockSize);
		FSChecksummedStream_Half2Byte(checksum_byte, checksum_val);
		ret = TFSStream_Write(iself->fTransfer,
		          checksum_byte + checksum_offset,
		          AMSFS_CRC16_CHECKSUM_SIZE - checksum_offset);
		if (ret < 0) {
			goto exit_0;
		}
		iself->fCurrentPos += ret;
		if (ret != AMSFS_CRC16_CHECKSUM_SIZE) {
			SLIM_ASSERT((ret >= 0) && (ret < AMSFS_CRC16_CHECKSUM_SIZE));
			ret = written_size;
			goto exit_0;
		}
		iself->fCurrentPos = 0;
	}
	ret = written_size;
	
exit_0:
	fs_handle_unlock(iself->fChecksumBuf);
	TFSChecksummedStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedStream_Close(TFSStream self)
{
	iTFSChecksummedStream *iself;
	slim_int ret;
	slim_int data_len;
	slim_int checksum_offset;
	slim_byte *checksum_data;
	slim_half checksum_val;
	slim_byte checksum_byte[AMSFS_CRC16_CHECKSUM_SIZE];
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);

	iself = TFSChecksummedStream_Lock(self);
	if (iself->fBase.fMode == FS_OPENMODE_WRITE) {
		if (iself->fCurrentPos != 0) {
			SLIM_ASSERT(iself->fCurrentPos > 0);
			
			if (iself->fCurrentPos > iself->fBlockSize) {
				data_len = iself->fBlockSize;
				checksum_offset = iself->fCurrentPos - iself->fBlockSize;
			} else {
				data_len = iself->fCurrentPos;
				checksum_offset = 0;
			}
			SLIM_ASSERT(checksum_offset >= 0 || checksum_offset < AMSFS_CRC16_CHECKSUM_SIZE);
			
			checksum_data = (slim_byte *)fs_handle_lock(iself->fChecksumBuf);
			checksum_val = FSChecksummedStream_ChecksumCalc(checksum_data, data_len);
			fs_handle_unlock(iself->fChecksumBuf);
			FSChecksummedStream_Half2Byte(checksum_byte, checksum_val);
			for ( ; checksum_offset < AMSFS_CRC16_CHECKSUM_SIZE; ) {
				ret = TFSStream_Write(iself->fTransfer, checksum_byte + checksum_offset,
				                      AMSFS_CRC16_CHECKSUM_SIZE - checksum_offset);
				if (ret < 0) {
					SLIM_ASSERT(ret != SLIM_E_WOULDBLOCK);
					goto exit_0;
				}
				if (ret > 0) {
					checksum_offset += ret;
				}
			}
		}
	}
	ret = TFSStream_Close(iself->fTransfer);
	
exit_0:
	TFSChecksummedStream_Unlock(self);
	
	return ret;
}

static slim_half
FSChecksummedStream_ChecksumCalc(slim_byte *in_checksum_buf, slim_int in_data_size)
{
	slim_half ret = 0xFFFF;
	slim_int i=0;
	slim_int data_len = in_data_size;
	
	SLIM_ASSERT(in_checksum_buf != slim_nil);
	SLIM_ASSERT(in_data_size >= 0);
	
	while (data_len > 0) {
		ret = (slim_half)((ret << 8) ^ cCrc16Table[((ret >> 8) ^ in_checksum_buf[i]) & 0xFF]);
		data_len--;
		i++;
	}
	return (slim_half)(~ ret & 0xFFFF);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

/* About a calculation method of check sum, I referred to the following documents. */
/* References : An algorithm encyclopedia by JAVA(ISBN4-7741-1729-3)               */
/*     author : H.Okumura, etc...                                                  */
#ifdef FS_TEST
#include "unittest/amsfstest/fschecksummedstream_test.c"
#endif /* FS_TEST */
