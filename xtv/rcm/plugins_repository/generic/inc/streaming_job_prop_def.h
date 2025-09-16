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
          For example: to access LIVE_PROP_DEST_ID property use E_LIVE_PROP_DEST_ID  */
/**********************************************************************************************************
Storing type      RCM property name           Data type                     External ID
**********************************************************************************************************/
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_DESTINATION, E_PROP_DATA_TYPE_XDATA, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_SOURCE, E_PROP_DATA_TYPE_XDATA, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_STREAMING_TYPE, E_PROP_DATA_TYPE_ULONG, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_PRIORITY, E_PROP_DATA_TYPE_ULONG, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_CREATION_TIME, E_PROP_DATA_TYPE_ULONG, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP(E_STREAMING_JOB_PROP_FRONTEND_TYPE, E_PROP_DATA_TYPE_ULONG, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_BCACHED_PROP(E_STREAMING_JOB_PROP_JR_TERMINATED, E_PROP_DATA_TYPE_BOOL, EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
