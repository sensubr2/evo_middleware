/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: pvr_meta_utils.c
  Originated by  	: Nir Bukai
  Origination Date  : 03/2007
  ==============================================================================
  \Implementation Details: This module implements differnt metadata utils used by 
   pvr 
 \******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "xi64api.h"
#include "meta_def.h"
#include "pvr_meta_utils.h"
 

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PVR_META_UTIL", PVR)

/*****************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/

/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/**************************************************************************/

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_META_CloseMetaSession(_in_ META_SESSION meta_session)
{
	XDEBUG_DEFINE_FUNC(PVR_META_CloseMetaSession)
	META_STATUS meta_stat = X_OK;
  XSTATUS		stat		= X_OK;

	meta_stat = MetaSrvCloseSession(meta_session);
	if (meta_stat != X_OK) {
		XDEBUG_ASSERT_ZERO("metadata close session failed");
	}
  stat = meta_stat;
	return stat;
}


/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_META_OpenMetaSession(_in_ XUCHAR* file_name,
                                         _in_out_ META_SESSION *pMeta_session)
{
	XDEBUG_DEFINE_FUNC(PVR_META_OpenMetaSession)
	META_STATUS	meta_stat	= META_SUCCESS;
	XSTATUS		stat		= X_OK;

  XDEBUG_HIGH_REPORT_1(0u,"Start - file_name(%s)",file_name);
  *pMeta_session = META_SESSION_INVALID;
	meta_stat = MetaSrvOpenSessionByDir((META_FILE_DIR) file_name, pMeta_session);
	if ( (meta_stat != META_SUCCESS) || (*pMeta_session == META_SESSION_INVALID) ) {
		XDEBUG_HIGH_REPORT_2(0u,"open meta session failed meta_stat(%d), meta_session(%d)", meta_stat, *pMeta_session);
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS  PVR_META_KBytes2Time(
						_in_ META_SESSION meta_session,
						_in_ XULONG		KBytes,
						_out_ XDURATION	*pTime)
{
	XDEBUG_DEFINE_FUNC(PVR_META_KBytes2Time)
	XSTATUS		stat		= X_OK;
	META_STATUS meta_stat	= META_SUCCESS;

	XI64		KBytes_input_XI64;
	XI64		Bytes_input_XI64;
	XI64		Bytes_output_XI64;
  XI64 BytesPerKilobyte_XI64;
	
	META_TIME	time_output;

	XULONG		ignore;

  XI64SetLong(&BytesPerKilobyte_XI64, 0, 1024);
	/* Convert KBytes from 32-bit to 64-bit value. */
	XI64SetLong(&KBytes_input_XI64, 0, KBytes);

	/* Convert kbytes to bytes */
	XI64Mul(&Bytes_input_XI64, &KBytes_input_XI64, &BytesPerKilobyte_XI64);

	/* Convert bytes to time */
	meta_stat = MetaSrvConvertBytesToTime(meta_session,
					Bytes_input_XI64,
					&time_output,
					&Bytes_output_XI64);

	if ( (meta_stat == META_SUCCESS) || 
       (meta_stat == META_WARN_AFTER_END) || 
       (meta_stat == META_WARN_BEFORE_BEGIN) ) {
		/* Put the time into the higher bits of the XI64 */

		/* Convert 64-bit time to 32-bit signed value. */
		XI64ShiftL(&time_output, &time_output, 32);
		XI64GetLong(&time_output, pTime, &ignore);
		/*
		 * Note: If time > 31 bits, that fact is lost when shifting.
		 * But this is 4.29 million seconds (over 1100 hours or 49.7 days)
		 * so it shouldn't be a problem, even if it's a Cricket game!
		 */
	} else {
		stat = meta_stat;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_META_Time2KBytes(
						_in_ META_SESSION meta_session,
						_in_ XDURATION	pvr_time,
						_out_ XULONG		*pKBytes)
{
	XDEBUG_DEFINE_FUNC(PVR_META_Time2KBytes)
	XSTATUS stat = X_OK;
	META_STATUS	meta_stat = META_SUCCESS;

	META_TIME time_input;
	META_TIME time_output;

	XI64 Bytes_output_XI64;
	XI64 KBytes_output_XI64;
  XI64 BytesPerKilobyte_XI64;
	
	XLONG ignore;

  XI64SetLong(&BytesPerKilobyte_XI64, 0, 1024);
	/* Convert time from 32-bit to 64-bit value. */
	XI64SetLong(&time_input, 0, pvr_time);

	/* Convert time to bytes. */
	meta_stat = MetaSrvConvertTimeToBytes(
					meta_session,
					time_input,
					&time_output,
					&Bytes_output_XI64);

	if ( (meta_stat == META_SUCCESS) || 
       (meta_stat == META_WARN_AFTER_END) || 
       (meta_stat == META_WARN_BEFORE_BEGIN) ) {
		/* Convert bytes to kilobytes. */
		XI64Div(&KBytes_output_XI64, &Bytes_output_XI64, &BytesPerKilobyte_XI64);

		/* Convert 64-bit kilobytes to 32-bit value. */
		XI64GetLong(&KBytes_output_XI64, &ignore, pKBytes);

		if (ignore != 0) {
			XDEBUG_ASSERT_ZERO("KByte position too large!");
		}

	} else {
		stat = meta_stat;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS  PVR_META_Bytes2Time(
						_in_ META_SESSION meta_session,
						_in_ XI64		*bytes,
						_out_ XDURATION	*pTime)
{
	XDEBUG_DEFINE_FUNC(PVR_META_Bytes2Time)
	XSTATUS		stat		= X_OK;
	META_STATUS meta_stat	= META_SUCCESS;

	XI64		Bytes_output_XI64;

	META_TIME	time_output;

	XULONG		ignore;

	/* Convert bytes to time */
	meta_stat = MetaSrvConvertBytesToTime(meta_session,
					*bytes,
					&time_output,
					&Bytes_output_XI64);

	if ( (meta_stat == META_SUCCESS) || 
       (meta_stat == META_WARN_AFTER_END) || 
       (meta_stat == META_WARN_BEFORE_BEGIN) ) {
		/* Put the time into the higher bits of the XI64 */

		/* Convert 64-bit time to 32-bit signed value. */
		XI64ShiftL(&time_output, &time_output, 32);
		XI64GetLong(&time_output, pTime, &ignore);
		/*
		 * Note: If time > 31 bits, that fact is lost when shifting.
		 * But this is 4.29 million seconds (over 1100 hours or 49.7 days)
		 * so it shouldn't be a problem, even if it's a Cricket game!
		 */
	} else {
		stat = meta_stat;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_META_Time2Bytes(
						_in_ META_SESSION meta_session,
						_in_ XDURATION	pvr_time,
						_out_ XI64		*pBytes)
{
	XDEBUG_DEFINE_FUNC(PVR_META_Time2Bytes)
	XSTATUS stat = X_OK;
	META_STATUS	meta_stat = META_SUCCESS;

	META_TIME time_input;
	META_TIME time_output;

	/* Convert time from 32-bit to 64-bit value. */
	XI64SetLong(&time_input, 0, pvr_time);

	/* Convert time to bytes. */
	meta_stat = MetaSrvConvertTimeToBytes(
					meta_session,
					time_input,
					&time_output,
					pBytes);

  /* return meta_stat on a failure */
	if ( (meta_stat != META_SUCCESS) && 
       (meta_stat != META_WARN_AFTER_END) && 
       (meta_stat != META_WARN_BEFORE_BEGIN) ) {
    stat = meta_stat;
	}

	return stat;
}
