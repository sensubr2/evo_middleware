/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub

*  Description         : Simulation of some XSetup's functions - based on the simulation developed in RCM for labrat-testing.
*                      : The simulation is based on setting values for the XSetup's vars, by the MY_XSETUP_Set<> functions below,
*                      : and then getting them by the standard XSetup's APIs.
    
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "xsetup_ms_stubs.h"
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, STUB)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XULONG xsetup_threshold = 0;
XDEL_MODE disk_deletion_mode = E_XDEL_MODE_AUTO;
static XULONG g_max_sr = 0xFF;
static XULONG max_sr_fe[XLAST_FRONTEND] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
XDURATION guard_time = 5*60*1000;
XDURATION rbDepth = 30*60*1000;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PKGFUNC XSTATUS XSETUP_MS_STUB_GetMinimumRecordingDiskSize (_out_ XULONG *pSize)
{
	*pSize = xsetup_threshold;
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_MS_STUB_GetDeletionMode (_out_ XDEL_MODE *pMode)
{
	*pMode = disk_deletion_mode;
	return X_OK;
}

/**************************************************************************/

PUBFUNC XSTATUS MY_XSETUP_SetMinimumRecordingDiskSize (_in_ XULONG size)
{
	xsetup_threshold = size;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetDeletionMode (_out_ XDEL_MODE mode)
{
	disk_deletion_mode = mode;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_MS_SetMaxSR (_in_ XULONG max_sr)
{
	g_max_sr = max_sr;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_MS_GetMaxSR (_in_ XULONG *max_sr)
{
	if ( g_max_sr == 0xFF )
		return XSTATUS_NOT_INITIALIZED;

	*max_sr = g_max_sr;
	return X_OK;
}

XSTATUS MY_XSETUP_MS_SetMaxSRforFrontEnd( _in_ XFRONTEND_TYPE type, _in_ XULONG frontend_max_sr)
{
	max_sr_fe[type] = frontend_max_sr;
	return X_OK;
}


XSTATUS MY_XSETUP_MS_GetMaxSRforFrontEnd ( _in_ XFRONTEND_TYPE type, _out_ XULONG * frontend_max_sr)
{
	if ( max_sr_fe[type] == 0xFF )
		return XSTATUS_NOT_INITIALIZED;

	*frontend_max_sr = max_sr_fe[type];
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetEndRecordGuardTime(_in_ XDURATION duration)
{
	guard_time = duration;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_GetEndRecordGuardTime(XDURATION *pDuration)
{
	*pDuration = guard_time;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetStartRecordGuardTime(_in_ XDURATION duration)
{
	guard_time = duration;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_GetStartRecordGuardTime(XDURATION *pDuration)
{
	*pDuration = guard_time;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetReviewBufferDuration(_in_ XDURATION duration)
{
	rbDepth = duration;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_GetReviewBufferDuration(XDURATION *pDuration)
{
	*pDuration = rbDepth;
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_GetMaxNumOfDecoders(_out_ XULONG *p_max_num_of_decoders)
{
    *p_max_num_of_decoders = 2;
    
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_GetNumOfDecodersReservedForLocalLive(_out_ XULONG *p_num_of_reserved_decoders)
{
    *p_num_of_reserved_decoders = 1;    
    
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetNumOfDecodersForTranscodingActivity(_out_ XULONG *p_num_of_decoders)
{
    *p_num_of_decoders = 1;
    
	return X_OK;
}

