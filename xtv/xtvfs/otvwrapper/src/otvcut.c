/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: otvcut.c $    $Revision: 8 $
  VSS last change:    $Author: Obeneliy $    $Date: 21/04/04 14:26 $    $Modtime: 21/04/04 13:54 $

\*****************************************************************************/
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "xtvdisk.h"
#include "opentvx.h"
/*#include "compatibilityx.h"*/
#include "xtvporting.h"
#include "fsmap.h"
#include "ofw_common.h"
#include "mdmofwfacade.h"


#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("otvcut.c",XFS)

/*#include "rtos.h"*/
/* of*/
/****************************************************************/
/*                      MACROS/DEFINES                          */
/****************************************************************/
extern const int g_XTVFS_PacketSize ;
extern const int g_StreamAllocationUnit;

static int StreamFileNameBuild(ot_fnode address, char* fileName) {
	MMAC_NODE * node;
	int			index;
	int			err = FnodeToName(address, fileName);

	index = OfwMyNode(address) ;
	node = OfwNodeGet(index);
	strcat(fileName,"\\");
	strncat(fileName,node->fileName, OTV_MAX_FILE_NAME_LENGTH);
	strcat(fileName,".STR");
	return err;
}

static xtvfsFile LoopFileOpen(ot_fnode address) {
	char		fileName[2 * OTV_MAX_FILE_NAME_LENGTH + 3];
	xtvfsFile 	handle;
	int err = StreamFileNameBuild(address, fileName);
	if(err)
		return err;
	err = XTVFS_Open(fileName,  XFS_MODE_RDWR+XFS_MODE_VFS + XFS_MODE_LOOPING, 0,&handle);
	return err ? -1 : handle;
}
/*
extern META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR	directoryHandle,
			META_TIME		timeOffset,
			int			fromFileStart,
			META_PACKET_NUM	*packetOffset);
extern META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR	directoryHandle,
			META_PACKET_NUM	packetOffset,
			META_TIME		*timeOffset);
*/
static int  CalculateOffsetFromMdm(
	int				offset,
	int				seek,		/* reference: beginning or end ? */
	char *			fileName,
	XULONG*			psize,
	unsigned long*	mofHandle
) {
	XI64		timeOffset;
	XI64		packetOffset, byteOffset;
	int			fromFileStart = seek == OTV_SEEK_END? 0 : 1;
	XULONG		low;
	int			err = 0;
	long		high;
	unsigned long	start_time2;
	XDEBUG_DEFINE_FUNC(CalculateOffsetFromMdm);
	start_time2 = XtvCurrentTime();

	if(offset >= 0)
		XI64SetLong(&timeOffset, 0, offset);
	else {
		XI64 zero;
		XI64SetLong(&zero, 0, 0);
		low = (XULONG)(-(long)offset);
		XI64SetLong(&timeOffset, 0, low);
		XI64Sub(&timeOffset, &zero, &timeOffset);
	}
	err = MofOffsetTranslate(fileName, timeOffset, fromFileStart, &packetOffset, mofHandle);
	XERR_GO(0 == err);
	start_time2 = XtvCurrentTime() - start_time2;
	XDEBUG_LOW_REPORT_2(0u, " SZ@NDS CalculateOffset: MofOffsetTranslate: packetOffset = %s, duration = %d ",
				XI64ToChar(&packetOffset), start_time2);

	XI64SetLong(&byteOffset, 0, g_XTVFS_PacketSize);
	XI64Mul(&byteOffset, &byteOffset, &packetOffset);
	XI64ShiftR(&byteOffset, &byteOffset, 9);
	XI64GetLong(&byteOffset, &high, psize);
	*psize = (*psize / g_StreamAllocationUnit) * g_StreamAllocationUnit;
	err = 0;
	XDEBUG_EXIT_POINT	
	return err;
}

static int  CalculateOffset(ot_fnode		address,	/* in file node */
							int				offset,
							int				seek,		/* reference: beginning or end ? */
							xtvfsFile* 		phandle,
							char *			fileName,
							XULONG*			psize,
							unsigned long*	mofHandle
						   ) {
	int			err = -1;
	XULONG		size = 0;
	xtvfsFile 	handle;
	XI64		numbytes, start_offset;
	unsigned long	start_sector_offset;
	long		high;
	XDEBUG_DEFINE_FUNC(CalculateOffset); 
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS CalculateOffset:  address = %u, offset = %d, seek = %d ", address, offset,seek);
#endif

	err = FnodeToName(address, fileName);
	if(err) {
		XDBG_Printf("\n SZ@NDS CalculateOffset: FnodeToName failed ");
/*		XTVFS_Close(handle);*/
		return err;
	}
	err = CalculateOffsetFromMdm(offset, seek, fileName, &size, mofHandle);
	if(err)
		return err;

	handle = LoopFileOpen(address);
	if(handle == -1) {
		MofClose(*mofHandle);
		XDBG_Printf("\n SZ@NDS CalculateOffset failed to open the file");
		return -1;
	}
	XTVFS_GetMinOffset(handle, &numbytes);						/* actual beginning of file */
	XI64ShiftR(&start_offset, &numbytes, 9);					/* actual beginning of file, sectors */
	XI64GetLong(&start_offset, &high, &start_sector_offset);
	if(start_sector_offset >= size) {
#ifdef DEBUG
		XDEBUG_ERROR_2(0u," SZ@NDS !!!!! CalculateOffset: start_sector_offset = %u >= absolute_offset = %u",
					start_sector_offset, size);
#endif

		MofClose(*mofHandle);
		XTVFS_Close(handle);
		return XTVFS_E_INVAL;
	}

	*phandle	= handle;
	*psize		= size;
	return 0;
}

/* sector to packets conversion */
static void Convert2Packet(
	XULONG size,		/* in, size in sectors */
	XI64* packetOffset	/* out, size in packets */
) {
	assert(!(size % 47));
	XI64SetLong(packetOffset, 0, size / 47);	/* g_XTVFS_PacketSize / 4 */
	XI64ShiftL(packetOffset,packetOffset, 7);			/* 9 - 2 */
}

static int  Mdm_OfwFileChop(
	XULONG			size,		/* offset in sectors */
	unsigned long	mofHandle,
	XI64*			timeOffset		/* out, offset in msec. */
) {
	XI64		packetOffset;	/* offset in packets */
	int err;
#ifdef DEBUG

	unsigned long		start_time, time;
	start_time = XtvCurrentTime();
#endif

	Convert2Packet(size, &packetOffset);
	err = MofCut(mofHandle, packetOffset, timeOffset);

#ifdef DEBUG

	time = XtvCurrentTime() - start_time;
	XDBG_Printf("\n SZ@NDS OfwFileChop: MofCut: packetOffset = %s duration = %d",
				XI64ToChar(&packetOffset), time);
#endif

	return err;
}

/* remove a section of the file from the seek position for the period specified in the offset. */
int  OfwFileChop(						/* Returns actual chop position or -1 on error. */
	ot_fnode	address,		/* file node. */
	int			offset,			/* position to chop in milliseconds. */
	int			seek			/* from begin or end. */
) {
	int				err = -1;
	XULONG			size = 0;		/* offset in sectors */
	XULONG			tsize = 0;		/* offset in msec */
	char			fileName[OTV_MAX_FILE_NAME_LENGTH + 1];
	xtvfsFile 		handle;
	XI64			timeOffset;		/* offset in msec. */
	long			high;
	unsigned long	mof_handle;
#ifdef DEBUG

	unsigned long		start_time, time;
	start_time = XtvCurrentTime();
#endif
	err = CalculateOffset(address, offset, seek, &handle, fileName, &size, &mof_handle);
	if(err)
		return -1;
	err = XTVFS_CutFromHead(handle, size);
	XTVFS_Close(handle);
	if(err) {
		MofClose(mof_handle);
		XDBG_Printf("\n SZ@NDS OfwFileChop: XTVFS_CutFromHead failed ");
		return -1;
	}
	err = Mdm_OfwFileChop(size, mof_handle, &timeOffset);
	if(err) {
		XDBG_Printf("\n SZ@NDS OfwFileChop: finished with err = %d ", err);
		return -1;
	}
	XI64GetLong(&timeOffset, &high, &tsize);
#ifdef DEBUG
	time = XtvCurrentTime() - start_time;
	XDBG_Printf("\n SZ@NDS OfwFileChop: ret = %d, from meta = %s, duration = %d", tsize, XI64ToChar(&timeOffset), time);
#endif
	return (int)tsize;
}

/* Move a section of the file from the seek position for the period specified in the
offset into a new file. */
int  OfwFileChopSave(				/* Returns actual chop position or –1 on error. */
	ot_fnode	address,		/* file node. */
	int			offset,			/* position to chop in milliseconds. */
	int			seek,			/* from begin or end. */
	ot_fnode	new_node		/* new file node. */
) {
	int err = -1;
	xtvfsFile 	handle;
	char		fileName[2*(OTV_MAX_FILE_NAME_LENGTH + 1)],
				newFileName[2*(OTV_MAX_FILE_NAME_LENGTH + 1)];
	XULONG		size = 0,				/* chop size, sectors */
				toffset,				/* offset in msec. */
				absolute_offset = 0,	/* offset in sectors */
									 start_sector_offset;	/* actual beginning of file, sectors */
	XI64		packetOffset,
				timeOffset,				/* offset in msec. */
				destOffset;				/* offset in destination file, packets */
				XI64		start_offset,			/* actual beginning of file, sectors */
				copyLength,				/* chop size, packets */
				packet_start_offset;	/* actual beginning of file, packets */
	XI64		numbytes;				/* actual beginning of file */
	long		high;
	unsigned long		start_time, start_time2, time;
	XTVFSSTATUS			stat;
	char				directory[15];
	unsigned long		mof_handle = 0;
	XDEBUG_DEFINE_FUNC(OfwFileChopSave); 
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS OfwFileChopSave: address = %u, offset = %d, new_node = %u",
				address, offset, new_node);
#endif

	start_time = XtvCurrentTime();
	err = StreamFileNameBuild(address, fileName);
	if(err)
		return err;
	err = StreamFileNameBuild(new_node, newFileName);
	if(err)
		return err;
	if((seek == OTV_SEEK_END) && (offset == 0)) {
#ifdef DEBUG
		XDBG_Printf("SZ@NDS OfwFileChopSave: Use rename \n");
#endif

		XTVFS_getCWD(directory);
		FnodeToName(address, fileName);
		FnodeToName(new_node, newFileName);
        stat = XTVFS_RmDir(newFileName);
        if ( XTVFS_SUCCEED != stat ) {
            XDEBUG_ERROR_2(0u,"OfwFileChopSave: XTVFS_RmDir() failed for: %s, stat = %d !!!!!", newFileName, stat);
            return -1;
        }
        stat = XTVFS_Rename(fileName, newFileName);
        if ( XTVFS_SUCCEED != stat ) {
            XDEBUG_ERROR_2(0u,"OfwFileChopSave: XTVFS_Rename() failed for: %s, stat = %d !!!!!", fileName, stat);
            return -1;
        }
		OfwFileFreeAttr(address);
		XTVFS_setCWD(newFileName);
		strcat(fileName, ".str");
		strcat(newFileName, ".str");
        stat = XTVFS_Rename(fileName, newFileName);
        if ( XTVFS_SUCCEED != stat ) {
            XDEBUG_ERROR_2(0u,"OfwFileChopSave: XTVFS_Rename() failed for: %s, stat = %d !!!!!", fileName, stat);
            return -1;
        }
		XTVFS_setCWD(directory);
		return 0;
	}
	err = CalculateOffset(address, offset, seek, &handle, fileName, &absolute_offset, &mof_handle);
	if(err || (handle == -1))
		return -1;
	XTVFS_GetMinOffset(handle, &numbytes);						/* actual beginning of file */
	XI64ShiftR(&start_offset, &numbytes, 9);					/* actual beginning of file, sectors */
	XI64GetLong(&start_offset, &high, &start_sector_offset);
	if(start_sector_offset >= absolute_offset) {
#ifdef DEBUG
		XDEBUG_ERROR_2(0u," SZ@NDS !!!!! OfwFileChopSave: start_sector_offset = %u >= absolute_offset = %u",
					start_sector_offset, absolute_offset);
#endif

		MofClose(mof_handle);
		XTVFS_Close(handle);
		return -1;
	}
	XTVFS_Delete(newFileName);
	size = absolute_offset - start_sector_offset;
	start_time2 = XtvCurrentTime();

	err = XTVFS_FileDivide(handle, size, newFileName);
	XTVFS_Close(handle);
	if(err) {
		MofClose(mof_handle);
		XDBG_Printf("\n SZ@NDS OfwFileChopSave: XTVFS_FileDivide failed ");
		return -1;
	}
	Convert2Packet(start_sector_offset, &packet_start_offset);
	Convert2Packet(size, &copyLength);
	Convert2Packet(absolute_offset, &packetOffset);
	XI64SetLong(&destOffset, 0, 0);
	time = XtvCurrentTime();
	XDBG_Printf("\n SZ@NDS OfwFileChopSave: CalculateOffset = %d msec, FileDivide = %d msec \n",
				start_time2 - start_time, time - start_time2);
/*	err = MetaSrvCutRecordingFile	((META_FILE_DIR)fileName, packetOffset, &timeOffset);*/
	FnodeToName(address, fileName);
	FnodeToName(new_node, newFileName);
	err = MofDivide	(mof_handle, packetOffset, newFileName, &timeOffset);
	if(err) {
		XDBG_Printf("\n SZ@NDS OfwFileChopSave: MofDivide failed, err = %d", err);
		return -1;
	}
	XI64GetLong(&timeOffset, &high, &toffset);

	start_time2 = XtvCurrentTime();
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS OfwFileChopSave: offset = %d, toffset = %d ", offset, toffset);
	XDBG_Printf("\n SZ@NDS OfwFileChopSave: MofDivide = %d msec, total = %d msec \n",
				start_time2 - time, start_time2 - start_time);
#endif
	return (int)toffset;
}

