/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* truncate.c
 * Author: 
 * Date :  
 *
 * This source file implements the methods outlined in ms_deviceman.h
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* Truncate functionality is relevant only when a disk is enabled */
#ifdef ENABLE_PVR

#include "xi64_conversion.h" /* for xint64_t */
#include "ms_fusion.hpp"
#include "ms_truncate.h"
#include "ms_types.h"
#include "ms_common.hpp"
#include "ms_utils.hpp" /* for XI64 manipulations and MSUTILS_GetDirName() */

#include "ms_error.h"
#include "ms_xdebug.h"
#include "mdi_server.h" /* for mdi funcs */

#include "systemlocator.h" 

#include "xtvfsapi.h"
#include "mfs_low.h"
#include "meta_srv.h" /* for MetaSrvGetPacketSizeByDir() */
#include "ms_port_vfs.h"

#else 

#include "ms_truncate.h"
#include "ms_xdebug.h"
#include "mfs_low.h"

#endif /* ENABLE_PVR */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_API_FILE_ID, "MS_FUSION_API");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

#ifdef ENABLE_PVR

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC MS_STATUS HandleTruncate(
    _in_ SYSTEMLOCATOR_Handle shrec_locator,
    _in_ XI64 offset_in_bytes,
    _in_ XBOOL is_safe_time_needed,
    _in_ XI64 safety_time_milli,
    _out_ XI64 *p_final_offset_in_bytes);

PRVFUNC MS_STATUS GetWriteQuantum(
    _in_ unsigned int  packet_size, 
    _out_ unsigned int *p_write_quantum);

PRVFUNC MS_STATUS CalcCommonSafeOffset(
    _in_ const char    *dir_name,
    _in_ const char    *file_name,
    _in_ XI64          offset_in_bytes,
    _out_ XI64         *p_common_safe_offset);

PRVFUNC MS_STATUS SubstractSafetyTime(
    _in_ META_CONTEXT  meta_context,
    _in_ unsigned int  packet_size,
    _in_ XI64          common_safe_offset,
    _in_ XI64          safety_time_milli,
    _out_ XI64         *p_truncate_point);

PRVFUNC MS_STATUS TruncateAllFileData(
    _in_ SYSTEMLOCATOR_Handle shrec_locator,
    _in_ const char           *file_name,
    _in_ META_CONTEXT         meta_context,
    _in_ unsigned int         packet_size, 
    _in_ XI64                 truncate_point);

PRVFUNC MS_STATUS TruncateStreamFileRoundedUp(
    _in_ const char    *file_name,
    _in_ unsigned int  packet_size, 
    _in_ XI64          mfs_truncate_point);

PRVFUNC MS_STATUS TruncateStreamFile(
    _in_ const char    *file_name,
    _in_ XI64          rounded_up_truncate_point);

PRVFUNC MS_STATUS GetFileAndDirFromLocator(
    _in_ SYSTEMLOCATOR_Handle  shrec_locator,
    _in_ unsigned int          buf_size,
    _out_ char                 *file_name,
    _out_ char                 *dir_name);

PRVFUNC MS_STATUS GetPacketSizeAndContext(
    _in_   const char    *dir_name,
    _out_  unsigned int  *p_packet_size, 
    _out_  META_CONTEXT  *p_meta_context);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS MS_TRUNCATE_Truncate(
    SYSTEMLOCATOR_Handle shrec_locator,
    xint64_t             offset_in_bytes,
    XBOOL                is_safe_time_needed,
    xint64_t             safety_time_milli,
    xint64_t            *p_final_offset_in_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_DEVICEMAN_Truncate");
    SYSTEM_STATUS system_status = MSM_STATUS_OK;
    MS_STATUS     ms_status = MS_STATUS_OK;
    XI64          x_offset_in_bytes64;
    XI64          x_safety_time_milli64;
    XI64          real_offset64 = ms_minus_one64;

    xint64_t_to_XI64(&offset_in_bytes, &x_offset_in_bytes64);
    xint64_t_to_XI64(&safety_time_milli, &x_safety_time_milli64);

    XDEBUG_TRACE1_6("-MS_API- truncate locator=%lu, offset_in_bytes=[%ld, %lu]. "
		    "safe_time_needed=%s, safety_time_in_milli=[%ld, %lu].",
		    shrec_locator, 
		    XI64Hi(&x_offset_in_bytes64),
		    XI64Low(&x_offset_in_bytes64),
		    XBOOL_TO_STRING(is_safe_time_needed),
		    XI64Hi(&x_safety_time_milli64),
		    XI64Low(&x_safety_time_milli64));


    ms_status = HandleTruncate(shrec_locator, 
			       x_offset_in_bytes64,
			       is_safe_time_needed,
			       x_safety_time_milli64, 
			       &real_offset64);

    /* sanity: if safety time is not needed (i.e. truncate after garbage collection,
       not truncate after reboot), returned offset should be
       identical to the requested one */
    MS_ASSERT(XI64Equal(&real_offset64, &x_offset_in_bytes64) || 
	      (is_safe_time_needed == XTRUE));
    
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_5("-MS_API- failed to truncate locator=%lu, "
		      "offset_in_bytes=[%ld, %lu], "
		      "safety_time_in_milli=[%ld, %lu].",
		      shrec_locator, 
		      XI64Hi(&x_offset_in_bytes64),
		      XI64Low(&x_offset_in_bytes64),
		      XI64Hi(&x_safety_time_milli64),
		      XI64Low(&x_safety_time_milli64));

	MS_ASSERT_ZERO("Failed to truncate shrec!");
	system_status = MSM_STATUS_NOT_OK;
    }
    else
    {
	/* set returned offset */
	XI64_to_xint64_t(&real_offset64, p_final_offset_in_bytes);
	
	XDEBUG_TRACE1_3("-MS_API- truncated successfully locator=%lu "
			"to offset [%ld, %lu].",
			shrec_locator,
			XI64Hi(&real_offset64),
			XI64Low(&real_offset64));
	system_status = MSM_STATUS_OK;
    }

    return system_status;
}


/** 
 * @brief  Handle the truncate (synchronize MDI, XTVFS, MFS) request
 * to a given offset_in_bytes. 
 *
 *  This function can be used in 2 modes:
 *  1. safety is needed: safety_time and MDI+XTVFS safe positions should
 *     be taken into consideration for calculating truncate point.
 *     [used for recovery after power failure]
 *  2. no safety is needed, cut exactly at given offset.
 *     [used for garbage collecting]
 *
 * @post from MFS and MDI point of view, the file's end will be the 
 *       returned p_final_offset_in_bytes. 
 *       XTVFS (stream file) will hold more data (LCM rounded up of returned
 *       p_final_offset_in_bytes). This data will be considered garbage.
 *
 *  @param[in] shrec_locator - the locator of the Shrec to truncate
 *  @param[in] offset_in_bytes - the offset to truncate from start shrec
 *  @param[in] is_safe_time_needed - whether safety time and safe positions
 *                                   from metadata and xtvfs are needed or not
 *  @param[in] safety_time - truncate to (offset - safety time). Can be 0.
 *  @param[out] p_final_offset_in_bytes - returned point of truncate.
 * 
 * @return MS_STATUS_OK on success, or MS_STATUS_MDI_ERROR/MS_STATUS_FILE_ERROR
 *         upon error.
 * @temporal synchronous, long 
 */
PRVFUNC MS_STATUS HandleTruncate(
    _in_ SYSTEMLOCATOR_Handle shrec_locator,
    _in_ XI64 requested_offset_in_bytes,
    _in_ XBOOL is_safe_time_needed,
    _in_ XI64 safety_time_milli,
    _out_ XI64 *p_final_offset_in_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTruncate");
    MS_STATUS     ms_status = MS_STATUS_OK;
    META_STATUS   meta_stat = META_SUCCESS;
    XBOOL         meta_context_opened = XFALSE;

    META_CONTEXT  meta_context;     /* for MetaMstTruncateByPacket, 
				       and for time<->packet convertions*/
    unsigned int  packet_size = 0;    
    char          file_name[MS_MAX_FILE_NAME]; /* stream file name to open */
    char          dir_name[MFS_LOW_MAX_PATH_SIZE];  /* directory of file */

    /* safe offset for MDI and XTVFS. required only if safe time is needed */
    XI64          common_safe_offset = ms_minus_one64; 
    /* the offset in which mdi, mfs and stream file should be truncated to */
    XI64          truncate_point = ms_minus_one64; 

    /* get file name and directory name, from locator */
    ms_status = GetFileAndDirFromLocator(shrec_locator,
					 MS_MAX_FILE_NAME,
					 file_name,
					 dir_name);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* for explanation about is_safe_time_needed, read this function header, 
       or MS API (ms_truncate.h) */
    if (is_safe_time_needed == XFALSE)
    {
	/* if safe time not needed, MS is truncating all file data 
	   (MDI data, MFS data, stream file) *exactly* at given offset */
	truncate_point = requested_offset_in_bytes; 
    }
    else
    {
	/* Safe time is needed.
	   calculate the truncate point according to all safety parameters:
	   mdi safe offset, xtvfs safe offset, and safety_time given by user */
	ms_status = CalcCommonSafeOffset(dir_name,
					 file_name,
					 requested_offset_in_bytes,
					 &common_safe_offset);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
	
	/* if user's safety time was not requested, or common_safe_offset
	   is already 0, no need to substract safety time */
	if (XI64Equal0(&safety_time_milli) || 
	    (XI64GR(&common_safe_offset, &ms_zero64)))
	{
	    /* no user safety time - common safe offset is the truncate point */
	    truncate_point = common_safe_offset;
	}
	else
	{
	    /* Open MDI context and get packet size */
	    /* Note: can not be done before CalcCommonSafeOffset */
	    ms_status = GetPacketSizeAndContext(dir_name, &packet_size, &meta_context);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    meta_context_opened = XTRUE; /* need to close context at exit */
	    	    
	    /* substract from the common safe offset the user's safety time */
	    ms_status = SubstractSafetyTime(meta_context,
					    packet_size,
					    common_safe_offset,
					    safety_time_milli,
					    &truncate_point);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }

    /* From here, we know what is the exact truncate point */

    if (XI64GR(&truncate_point, &ms_zero64))
    {
	/* truncate point is non zero  - will truncate stream file, mdi, and MFS */ 
	/* get mdi context and packet size */
	if (meta_context_opened == XFALSE)
	{
	    /* get mdi context and packet size */
	    ms_status = GetPacketSizeAndContext(dir_name, &packet_size, &meta_context);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    meta_context_opened = XTRUE; /* from here, need to close context at exit */
	}	
	/* Truncate all the file data to the calculated truncate point.
	   I.e - truncate MDI data, MFS data, and stream file (XTVFS file) */
	ms_status = TruncateAllFileData(shrec_locator,
					file_name,
					meta_context,
					packet_size,
					truncate_point);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
	/* if truncate point is 0 or negative , then we don't touch the files, 
	   we just report the truncate point. 
	   Files will be deleted by upper layers, not by MS */
	XDEBUG_TRACE1_0("Do not cut files, as they should be entirely deleted");
	truncate_point = ms_zero64; /* make sure will return 0 */
    }

XDEBUG_EXIT_POINT:
    if (meta_context_opened == XTRUE) /* close MDI context if it was opened */
    {	
	meta_stat = MetaSrvCloseWriteContext(meta_context);	
	if((meta_stat != META_SUCCESS) && (ms_status == MS_STATUS_OK))
	{
	    /* close write context failed, set error and assert only if it is
	     the first error encountered */
	    MS_ASSERT_ZERO("failed to close MDI write context");
	    ms_status = MS_STATUS_MDI_ERROR; 
	}
    }	

    if (ms_status == MS_STATUS_OK)
    {
	/* set the file size that was set */
	*p_final_offset_in_bytes = truncate_point;
    }
    else
    {
	MS_ASSERT_ZERO("Truncate failed");
    }
    return ms_status;
}


/**
 * @brief calculate write quantum (aka lcm).
 * calculation is: 
 * write_quantum = lcm(packet_size, fs DMA alignment, fs sector size)
 */
PRVFUNC MS_STATUS GetWriteQuantum(
    _in_  unsigned int  packet_size, 
    _out_ unsigned int *p_write_quantum)
{
    XDEBUG_DEFINE_FUNC_INFO("GetWriteQuantum");
    MS_STATUS     	ms_status 	   = MS_STATUS_OK;
    XULONG 		required_alignment = 0;
    XULONG 		sector_size 	   = 0;
    unsigned int 	write_quantum 	   = 0;

    /* get xtvfs required alignment and sector size */
    if (MS_PORT_VFS_GetDiskProperties(&required_alignment, &sector_size) != 
	E_MS_PORT_VFS_STATUS_SUCCESS)
    {
	XDEBUG_ERR1_0("MS_PORT_VFS_GetDiskProperties() failed");
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

    /* sanity that all args are non-zero */
    MS_ASSERT((required_alignment != 0) && (sector_size != 0) && 
	      (packet_size != 0));
		  
    /* calculate write quantum = lcm(packet_size, sector_size, alignment_size) */
    write_quantum = MSUTILS_Lcm(required_alignment, sector_size);
    write_quantum = MSUTILS_Lcm(write_quantum, packet_size);

XDEBUG_EXIT_POINT:
    if(ms_status == MS_STATUS_OK)
    {
	*p_write_quantum = write_quantum;
    }
    return ms_status;
}


PRVFUNC MS_STATUS SubstractSafetyTime(
    _in_ META_CONTEXT  meta_context,
    _in_ unsigned int  packet_size,
    _in_ XI64          common_safe_offset,
    _in_ XI64          safety_time_milli,
    _out_ XI64         *p_truncate_point)
{
    XDEBUG_DEFINE_FUNC_INFO("SubstractSafetyTime");
    MS_STATUS        ms_status = MS_STATUS_OK;
    META_STATUS      meta_stat;
    META_PACKET_NUM  common_safe_meta_packet;
    META_TIME        common_safe_time;
    META_PACKET_NUM  new_packet; /* only for sanity */
    META_TIME        truncate_point_time;
    META_PACKET_NUM  truncate_point_packet;
    META_TIME        new_time; /* only for sanity */

    /* convert the common_safe_offset from bytes to metadata packets */
    MSUTILS_ConvertBytesToMdiPacketNumber(
	&common_safe_offset,
	packet_size,
	&common_safe_meta_packet);
					  
    /* request mdi to convert the common offset to time */
    meta_stat = MetaConvertPacket(meta_context,
				  common_safe_meta_packet,
				  &common_safe_time,  /* out */
				  &new_packet); /* out (sanity only) */

    XDEBUG_TRACE1_4("common_safe_offset: MDI packet is [%ld, %lu], "
		    "MDI time is [%ld, %lu].",
		    XI64Hi(&common_safe_meta_packet), 
		    XI64Low(&common_safe_meta_packet),
		    XI64Hi(&common_safe_time), 
		    XI64Low(&common_safe_time));
    
    if (meta_stat != META_WARN_BEFORE_BEGIN)
    {
	/* Note: meta warning status META_WARN_AFTER_END is
	   illegal here, as the common_safe_offset was calculated
	   according to mdi_safe_point. 
	   Also new_packet can not be different than given packet 
	   number (it means before beginning or after end)*/	
	if((meta_stat != META_SUCCESS) || 
	   (! XI64Equal(&new_packet, &common_safe_meta_packet)))

	{
	    XDEBUG_ERR1_3("error in packet to time convertion in MDI."
			  "status=%d new_packet=[%ld, %lu].",
			  meta_stat,
			  XI64Hi(&new_packet),
			  XI64Low(&new_packet));
	    XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
	}
	
	/* calculate the time of the truncation point */
	/* truncate point time = common_safe_time - safety_time */
	XI64Sub(&truncate_point_time, &common_safe_time, &safety_time_milli);
	XDEBUG_TRACE1_2("truncate point time is: [%ld, %lu]",
			  XI64Hi(&truncate_point_time),
			  XI64Low(&truncate_point_time));

	if (XI64GR(&truncate_point_time, &ms_zero64))
	{
	    /* Converting the truncation time to mdi packets number */
	    meta_stat = MetaMstConvertTime(meta_context,
					   (int)META_ORIGIN_RECORD_BEGIN,
					   truncate_point_time,
					   &new_time,  /* out (sanity only) */
					   &truncate_point_packet); /* out */

	    if ((meta_stat != META_WARN_BEFORE_BEGIN) &&
		(! XI64Equal0(&truncate_point_packet)))
	    {
		/* new_time must be identical to given truncate_point_time
		 (otherwise it means that we are before begin or after end) */
		if((meta_stat != META_SUCCESS) || 
		   (! XI64Equal(&new_time, &truncate_point_time)))		    
		{
		    XDEBUG_ERR1_3("error in time to packet convertion in MDI."
				  "status=%d new_time=[%ld, %lu].",
				  meta_stat,
				  XI64Hi(&new_packet),
				  XI64Low(&new_packet));
		    XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
		}
		
		/* we have a packet number that is not zero - 
		   we have found the truncate point packet number!!! */

		/* translate MDI packet number to byte offset */
		MSUTILS_ConvertMdiPacketNumberToBytes(
		    &truncate_point_packet, /* in */
		    packet_size,
		    p_truncate_point); /* out! */
	    }
	    else
	    {
		/* time is 0 or negative - whole file should be truncated  */
		XI64Set(p_truncate_point, &ms_zero64);
		XDEBUG_TRACE1_0("entire file should be truncated as truncate "
				"point is before MDI begining");
	    }
	}
	else /* else of if(XI64GR(&truncate_point_time, &ms_zero64)) */
	{
	    /* time is 0 or negative - whole file should be truncated  */
	    XI64Set(p_truncate_point, &ms_zero64);
	    XDEBUG_TRACE1_0("entire file should be truncated as truncate "
			    "point time is zero or negative");
	}
    }
    else /* else of if(meta_stat != META_WARN_BEFORE_BEGIN) */
    {
	/* whole file should be truncated (even before substracting safety time!) */
	/* (can happen if xtvfs safe offset is smaller than mdi safe offset) */
	XI64Set(p_truncate_point, &ms_zero64);
	XDEBUG_TRACE1_0("entire file should be truncated as common safe point "
			"is before MDI beginning");
    }

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("truncate point is: [%ld, %lu]",
		    XI64Hi(p_truncate_point),
		    XI64Low(p_truncate_point)); 
    return ms_status;    
}

/* Note: meta data context SHOULD NOT be open at this point,
   as MetaGetSafeLastTimeAndPacket is doing mdi cleanup, and requires
   NOT to have an open context */
PRVFUNC MS_STATUS CalcCommonSafeOffset(
    _in_ const char    *dir_name,
    _in_ const char    *file_name,
    _in_ XI64          requested_offset,
    _out_ XI64         *p_common_safe_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcCommonSafeOffset");
    MS_STATUS        ms_status = MS_STATUS_OK;
    META_STATUS      meta_stat;
    META_TIME        meta_safe_time; /* required by MDI api, not used */

    XTVFSSTATUS      xtvfs_status = XTVFS_SUCCEED;   

    XI64             xtvfs_safe_offset;
    META_PACKET_NUM  meta_safe_packet_offset;

    XI64             meta_safe_offset;
    XI64             common_safe_offset;
    unsigned int     packet_size = 0;

    /* mdi get safe position - IMPORTANT NOTE: will do mdi cleanup.
       No mdi context should be opened at this point */
    meta_stat = MetaGetSafeLastTimeAndPacket((META_FILE_DIR)dir_name,
					     &meta_safe_time,
					     &meta_safe_packet_offset);
    if (meta_stat != META_SUCCESS)
    {
	XDEBUG_ERR1_0("MetaGetSafeTimeAndPacket failed");
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }
    
    if (XI64Equal0(&meta_safe_packet_offset))
    {
	/* if mdi "safe point" is zero, it means that mdi files are corrupted.
	   can not even query the packet size from mdi.
	   Will just return to user that entire file has to be truncated */
	common_safe_offset = ms_zero64;
    }
    else
    {
	/* get packet size from MDI */
	/* NOTE: this has to be done AFTER MetaGetSafeTimeAndPacket, 
	   (can not query packet size before, mdi files may be corrupted */
	meta_stat = MetaSrvGetPacketSizeByDir((META_FILE_DIR)dir_name, 
					      &packet_size);
	if(meta_stat != META_SUCCESS)
	{
	    XDEBUG_ERR1_0("Failed to get packet size from MDI");
	    XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
	}
		
	/* translate MDI packet number to byte offset */
	MSUTILS_ConvertMdiPacketNumberToBytes(
	    &meta_safe_packet_offset, /* in */
	    packet_size,
	    &meta_safe_offset); /* out */
	
	XDEBUG_TRACE1_4("mdi: safe_packet_offset=[%ld, %lu], "
			"safe_byte_offset=[%ld, %lu]",
			XI64Hi(&meta_safe_packet_offset),
			XI64Low(&meta_safe_packet_offset),
			XI64Hi(&meta_safe_offset),
			XI64Low(&meta_safe_offset));
	
	/* xtvfs get safe position */
	xtvfs_status = XTVFS_GetSafeOffset((char*)file_name, &xtvfs_safe_offset);
	if ((xtvfs_status != XTVFS_SUCCEED) && (xtvfs_status != XTVFS_E_BOF))
	{
	    XDEBUG_ERR1_0("XTVFS_GetSafeOffset() failed");
	    MS_ASSERT_ZERO("XTVFS_GetSafeOffset() failed");
	    XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
	}
	
	XDEBUG_TRACE1_2("xtvfs: xtvfs_safe_offset=[%ld, %lu]",
			XI64Hi(&xtvfs_safe_offset), 
			XI64Low(&xtvfs_safe_offset));
	/* 
	   calc minimum from mdi, xtvfs, and input (requested_offset) 
	   common_safe_offset = min(requested_offset (from user),
	   meta_safe_offset,
	   xtvfs_safe_offset) 
	*/
	XI64Set(&common_safe_offset, &requested_offset);
	
	if(XI64GR(&common_safe_offset, &meta_safe_offset))
	{
	    XI64Set(&common_safe_offset, &meta_safe_offset);
	}
	
	if(XI64GR(&common_safe_offset, &xtvfs_safe_offset))
	{
	    XI64Set(&common_safe_offset, &xtvfs_safe_offset);
	}
	
	XDEBUG_TRACE1_2("common_safe_offset=[%ld, %lu]",
			XI64Hi(&common_safe_offset), 
			XI64Low(&common_safe_offset));
    }
XDEBUG_EXIT_POINT:
    if(ms_status == MS_STATUS_OK)
    {
	*p_common_safe_offset = common_safe_offset;
    }
    return ms_status;       
}

/*
 * @brief synchronizes between:
 * 1. stream file on disk (xtvfs)  
 * 2. its mdi files  
 * 3. the MFS boundaries of this file 
 
 * XTVFS (stream file) will hold more data (LCM rounded up of truncate point).
 * This data will be considered garbage.
 */
PRVFUNC MS_STATUS TruncateAllFileData(
    _in_ SYSTEMLOCATOR_Handle shrec_locator,
    _in_ const char           *file_name,
    _in_ META_CONTEXT         meta_context,
    _in_ unsigned int         packet_size, 
    _in_ XI64                 truncate_point)
{
    XDEBUG_DEFINE_FUNC_INFO("TruncateAllFileData");
    MS_STATUS       ms_status = MS_STATUS_OK;
    MS_META_STATUS  ms_meta_stat;
    SYSTEM_STATUS   sys_stat; 
    MDI_SERVER_TRUNCATE_END_BYTE_DATA  truncate_end_byte_data;

    /* truncate MDI files to given offset in bytes */
    ms_meta_stat = MDI_SERVER_SyncTruncateMdiToEndByte(
	meta_context,
	packet_size, 
	truncate_point,       
	&truncate_end_byte_data);

    /* raise erro if truncate failed, or if truncate returned offset 
       SMALLER than the one we have requested to truncate.
       This is a serious error as it means that MDI is smaller than
       truncate point -> we will have an inconsistency in file data */
    if((ms_meta_stat != MS_META_SUCCESS) ||
       (! XI64Equal(&truncate_end_byte_data.end_byte, &truncate_point)))
    {
	XDEBUG_ERR1_6("Failed to truncate MDI files. context %lu, stat=%d "
		      "truncate_point=[%ld, %lu], mdi end_byte=[%ld, %lu]",
		      meta_context,
		      ms_meta_stat,
		      XI64Hi(&truncate_point),
		      XI64Low(&truncate_point),
		      XI64Hi(&truncate_end_byte_data.end_byte),
		      XI64Low(&truncate_end_byte_data.end_byte));
	MS_ASSERT_ZERO("MDI file too short or mdi truncate failed. "
		       "inconsistency detected?");
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }
    			  
    /* - MFS truncate */
    sys_stat = MFS_LOW_MGMT_Truncate(
	shrec_locator, 
	truncate_point,                      /* endByte */
	truncate_end_byte_data.end_time_milli); /* endTime (received from MDI) */
    if (!SYSTEM_STATUS_IS_OK (sys_stat))
    {
	XDEBUG_ERR1_5("Failed to truncate MFS shrec file. shrec_locator=%lu, "
		      "offset=[%ld, %lu]. end_time=[%ld, %lu].",
		      shrec_locator, 
		      XI64Hi(&truncate_point),
		      XI64Low(&truncate_point),
		      XI64Hi(&truncate_end_byte_data.end_time_milli),
		      XI64Low(&truncate_end_byte_data.end_time_milli));
	MS_ASSERT_ZERO("Failed to truncate MFS");
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

    /* - Set the size of file to be the truncate_point rounded UP */
    ms_status = TruncateStreamFileRoundedUp(file_name, packet_size, truncate_point);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
   
XDEBUG_EXIT_POINT:
    return ms_status;

}

PRVFUNC MS_STATUS TruncateStreamFileRoundedUp(
    _in_ const char    *file_name,
    _in_ unsigned int  packet_size, 
    _in_ XI64          mfs_truncate_point)
{
    XDEBUG_DEFINE_FUNC_INFO("TruncateStreamFileRoundedUp");
    MS_STATUS     ms_status = MS_STATUS_OK;
    unsigned int write_quantum = 0; /* = lcm(packetsize, sector, fs alignment) */
    XI64 write_quantum_size64;  /* lcm of packet size, sector, fs alignment */
    XI64 rounded_up_truncate_point;  /* will hold the size to set of stream file */
    XTVFSFileStatus  file_info; /* holds current size of file */
    XI64 prev_file_size = ms_zero64;

    /* calculate write quantum (aka lcm) */
    ms_status = GetWriteQuantum(packet_size, &write_quantum);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* round UP mfs_truncate_point to write quantum */
    XI64SetLong(&write_quantum_size64, 0, write_quantum);
    MSUTILS_RoundUp64(&mfs_truncate_point, 
		      &write_quantum_size64,
		      &rounded_up_truncate_point);

    /* check previous file size (done for sanity) */
    if (XTVFS_stat((char*)file_name, &file_info) == XTVFS_SUCCEED)
    {
	XDEBUG_TRACE1_2("previous size of stream file is (%ld, %lu)",
			XI64Hi(&file_info.st_size), 
			XI64Low(&file_info.st_size));
	XI64Set(&prev_file_size, &file_info.st_size);
    }
    else
    {
	XDEBUG_ERR1_1("XTVFS_stat file %s, failed", file_name);
	MS_ASSERT_ZERO("XTVFS_stat failed");
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }
    
    /* sanity: check that we are not requested to cut stream file
       at a point that is LARGER than its previous size */
    if (XBOOLIFY(XI64GR(&mfs_truncate_point, &prev_file_size)) == XTRUE)
    {
	XDEBUG_ERR1_4("Truncation point [%ld, %lu] is larger than actual "
		      "file size [%ld, %lu].",
		      XI64Hi(&mfs_truncate_point),
		      XI64Low(&mfs_truncate_point),
		      XI64Hi(&prev_file_size),
		      XI64Low(&prev_file_size));
	
	MS_ASSERT_ZERO("file size on disk smaller than truncation point. "
		       "Inconsistency detected.");
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

    /* truncate stream file only if calculated truncation point is
       smaller than actual size */
    if (XBOOLIFY(XI64GR(&prev_file_size, &rounded_up_truncate_point)) == XTRUE)
    {    
	/* truncate stream file */
	ms_status = TruncateStreamFile(file_name, rounded_up_truncate_point);
	if (ms_status != MS_STATUS_OK)
	{
	    XDEBUG_ERR1_3("truncating stream file failed. file_name=%s, "
			  "rounded_up_truncate_point=[%ld, %lu].",
			  file_name,
			  XI64Hi(&rounded_up_truncate_point),
			  XI64Low(&rounded_up_truncate_point));
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    else
    {
	XDEBUG_TRACE1_4("Not truncating stream file, as rounded_up "
			"truncate point [%ld, %lu] is larger than prev "
			"size [%ld, %lu].",
			XI64Hi(&rounded_up_truncate_point),
			XI64Low(&rounded_up_truncate_point),
			XI64Hi(&prev_file_size),
			XI64Low(&prev_file_size));
    }
   
XDEBUG_EXIT_POINT:
    return ms_status;
}

PRVFUNC MS_STATUS TruncateStreamFile(
    _in_ const char    *file_name,
    _in_ XI64          rounded_up_truncate_point)
{
   XDEBUG_DEFINE_FUNC_INFO("TruncateStreamFile");
   MS_STATUS     ms_status = MS_STATUS_OK;   
   XTVFSSTATUS   xtvfs_status = XTVFS_SUCCEED;   
   xtvfsFile     file_handle;
   XBOOL file_opened = XFALSE;
        
   xtvfs_status = XTVFS_Open((char*)file_name,
			     (unsigned)XFS_MODE_VFS | (unsigned)XFS_MODE_RDWR,
			     NULL, /* pfilesize - for future use (set to 0) */
			     &file_handle);

   XDEBUG_TRACE1_3("file hande=%d was opened. file_name=%s, stat=%d.",
		    file_handle, file_name, xtvfs_status);
   if (xtvfs_status != XTVFS_SUCCEED)
   {
       XDEBUG_ERR1_2("XTVFS_Open() failed to open file_name=%s. stat =%d.",
		     file_name, xtvfs_status);
       MS_ASSERT_ZERO("XTVFS_Open() failed");
       XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
   }
   file_opened = XTRUE; /* mark file was opened. will need to be closed */

   xtvfs_status = XTVFS_SetMaxOffset(file_handle, &rounded_up_truncate_point);
   if (xtvfs_status != XTVFS_SUCCEED)
    {
	XDEBUG_ERR1_3("XTVFS_SetMaxOffset() failed. file_handle=%d, "
		      "max_offset=[%ld, %lu].",
		      file_handle,
		      XI64Hi(&rounded_up_truncate_point),
		      XI64Low(&rounded_up_truncate_point));
	MS_ASSERT_ZERO("XTVFS_SetMaxOffset() failed");
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }
   
XDEBUG_EXIT_POINT:
   if (file_opened == XTRUE)    /* if file was opened - close it */
   {
       if(XTVFS_Close(file_handle) != XTVFS_SUCCEED)
       {
	   XDEBUG_ERR1_1("XTVFS_Close failed. file_handle=%d.", file_handle);
	   MS_ASSERT_ZERO("XTVFS_Close failed");
	   ms_status = MS_STATUS_FILE_ERROR;
       }
   }
   return ms_status;   
}


PRVFUNC MS_STATUS GetFileAndDirFromLocator(
    _in_ SYSTEMLOCATOR_Handle  shrec_locator,
    _in_ unsigned int          buf_size,
    _out_ char                 *file_name,
    _out_ char                 *dir_name)
{
    XDEBUG_DEFINE_FUNC_INFO("GetFileAndDirFromLocator");
    MS_STATUS     ms_status = MS_STATUS_OK;
    char file_in_locator[MS_MAX_FILE_NAME];
    SYSTEM_STATUS sys_stat;

    MS_ASSERT(buf_size >= MS_MAX_FILE_NAME);

    /* - Convert shrec name to file name */
    XDEBUG_TRACE1_1("parse file name from shrec locator %lu", shrec_locator);
    ms_status = MS_FUSION_ParseFullFileNameFromShrecLocator(
	shrec_locator,
	buf_size,
	file_in_locator); /* only file name, no path */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* get dir_name from file name */
    sys_stat = MFS_LOW_SRVS_GetPFile_Directory_ByName((XCHAR *)file_in_locator,
						      (XCHAR *)dir_name);
    if (!SYSTEM_STATUS_IS_OK (sys_stat))
    {
	XDEBUG_ERR1_1("Failed to get directory name from MFS "
		      "(file_name=%s).", file_in_locator);
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

    /* get full path of file */
    sys_stat = MFS_LOW_SRVS_GetPFile_StreamFile_ByName((XCHAR *)file_in_locator,
						       (XCHAR *)file_name);
    if (!SYSTEM_STATUS_IS_OK (sys_stat))
    {
	XDEBUG_ERR1_1("Failed to get full stream file name from MFS "
		      "(file_name=%s).", file_in_locator);
	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }
    
    XDEBUG_TRACE1_2("file name is %s. dir_name=%s", file_name, dir_name);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 * @brief Get packet size and MDI context from metadata.
 * @pre has to be called AFTER MetaGetSafeTimeAndPacket, otherwise
 *      dependent on MDI files, and 
 * @post in case of success, metadata context is opened, (and should be closed)
 *       in case of error metadata context is not opened
 */
PRVFUNC MS_STATUS GetPacketSizeAndContext(
    _in_   const char    *dir_name,
    _out_  unsigned int  *p_packet_size, 
    _out_  META_CONTEXT  *p_meta_context)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPacketSizeAndContext");
    MS_STATUS     ms_status = MS_STATUS_OK;
    META_STATUS   meta_stat = META_SUCCESS;

    /* get packet size from MDI */
    meta_stat = MetaSrvGetPacketSizeByDir((META_FILE_DIR)dir_name, 
					  p_packet_size);
    if(meta_stat != META_SUCCESS)
    {
	XDEBUG_ERR1_0("Failed to get packet size from MDI");
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }

    /* Open MDI context */
    /* Note: context MUST NOT be opened before CalcCommonSafeOffset */
    meta_stat = MetaSrvOpenWriteContext((META_FILE_DIR)dir_name, 
					p_meta_context); 
    if (meta_stat != META_SUCCESS)
    {
	XDEBUG_ERR1_1("Failed to open MDI dir %s for truncate", dir_name);
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }

    /* from this point any other error should close the context */
    XDEBUG_TRACE1_1("opened mdi context is: %d", *p_meta_context);

XDEBUG_EXIT_POINT:
    return ms_status;
}

#else /* ENABLE_PVR is false */

SYSTEM_STATUS MS_TRUNCATE_Truncate(
    SYSTEMLOCATOR_Handle shrec_locator,
    xint64_t             offset_in_bytes,
    XBOOL                is_safe_time_needed,
    xint64_t             safety_time_milli,
    xint64_t            *p_final_offset_in_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_DEVICEMAN_Truncate");

    MS_ASSERT_ZERO("Not supported in non PVR mode");
    return MSM_STATUS_NOT_OK;
}

#endif /* ENABLE_PVR */
