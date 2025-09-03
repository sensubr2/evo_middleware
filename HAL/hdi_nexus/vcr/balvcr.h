
/***************************************************************************
 *  Copyright (c) 2004-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile:
 *  $brcm_Revision:
 *  $brcm_Date:
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log:
 * 
 * 
 ***************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "xtvtypes.h"
#include "xtvlite.h"


XL_STATUS balvcr_Init(
    void
    );

XL_STATUS balvcr_LiveOpen(
    XCONNECTION xconnection
    , XULONG ul_tuner
    , XULONG ul_decoder
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
    );

XL_STATUS balvcr_LiveClose(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_LiveStart(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_LiveStop(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_RecordOpen(
    XCONNECTION xconnection
    , XULONG ul_tuner
    , XUCHAR *sz_file_name
    , XULONG *pul_file_tag
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
    , XBOOL f_append
    );

XL_STATUS balvcr_RecordClose(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_RecordStart(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_RecordStop(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_PlayOpen(
    XCONNECTION xconnection
    , XUCHAR *sz_file_name
    , XULONG *pul_file_tag
    , XULONG ul_decoder
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
	);

XL_STATUS balvcr_PlayClose(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_PlayStart(
    XCONNECTION xconnection
    );

XL_STATUS balvcr_PlayStop(
    XCONNECTION xconnection
    );


XL_STATUS balvcr_PlaySetPosition(
    XCONNECTION xconnection
    , XLONG l_time_offset
    , XL_SEEK_MODE xl_seek_mode
    );

XL_STATUS balvcr_PlaySetSpeed(
    XCONNECTION xconnection
    , XLONG l_speed
    );


XL_STATUS balvcr_PlayGetPosition
	(
	XCONNECTION 	xconnection,
    XL_SEEK_MODE 	xl_seek_mode,
	XULONG 			*pTimePositionMsec
	);

XL_STATUS balvcr_RecordPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    );


XL_STATUS balvcr_SavePmtData
(
	XCONNECTION 	xconnection, 
	USHORT 			data_length, 
	UBYTE 			*pPmtData
);

XL_STATUS balvcr_PlayPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    );
