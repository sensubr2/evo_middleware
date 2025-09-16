/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

\*****************************************************************************/

/*  Note: The first entry, 'RCM property name'  is the property enumeration.
		  Should be accessed by adding 'E_' to the property name.
          For example: to access REC_PROP_PROG_HANDLE property use E_REC_PROP_PROG_HANDLE  */
/**************************************************************************************************************************************************************
Storing type      RCM property name           Data type                     External ID							Number of concurrent uses			Description
***************************************************************************************************************************************************************/
RCM_CACHED_PROP (TRANSCODE_JOB_PROP_PROG_ID,		      E_PROP_DATA_TYPE_ULONG,       E_XCATALOG_PROP_UNDEF,				SINGLE_PROP_USE)
RCM_CACHED_PROP (TRANSCODE_JOB_PROP_PROG_HANDLE,        E_PROP_DATA_TYPE_USHORT,      E_XCATALOG_PROP_UNDEF,				SINGLE_PROP_USE)
RCM_CACHED_PROP (TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS,	E_PROP_DATA_TYPE_USHORT, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,	SINGLE_PROP_USE)

RCM_BCACHED_PROP (TRANSCODE_JOB_PROP_INVISIBLE,		  E_PROP_DATA_TYPE_BOOL,		E_XCATALOG_PROP_UNDEF,				SINGLE_PROP_USE)

RCM_NON_CACHED_PROP (TRANSCODE_JOB_QUOTA_ID,       E_PROP_DATA_TYPE_ULONG,       E_XCATALOG_PROP_DISK_QUOTA_ID,		SINGLE_PROP_USE)
RCM_NON_CACHED_PROP (TRANSCODE_JOB_PROP_PROGRAM_SIZE_KB, E_PROP_DATA_TYPE_ULONG,		 E_XCATALOG_PROP_PROGRAM_SIZE_KB, 			SINGLE_PROP_USE)
RCM_NON_CACHED_PROP (TRANSCODE_JOB_PROP_MSP_LIST_POSITION, E_PROP_DATA_TYPE_USHORT,		 E_XCATALOG_PROP_MSP_LIST_POSITION, 			SINGLE_PROP_USE)

