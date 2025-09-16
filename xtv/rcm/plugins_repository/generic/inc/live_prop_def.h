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
RCM_CACHED_PROP (LIVE_PROP_DEST_ID,        E_PROP_DATA_TYPE_XDATA,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_LOCATOR_EVENT,  E_PROP_DATA_TYPE_XDATA,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_STRATEGY,       E_PROP_DATA_TYPE_ULONG,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_PRIORITY,       E_PROP_DATA_TYPE_ULONG,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_PHYSICAL_ID,    E_PROP_DATA_TYPE_ULONG,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_CREATION_TIME,  E_PROP_DATA_TYPE_ULONG,       EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_FRONTEND_TYPE,  E_PROP_DATA_TYPE_ULONG,	   	 EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_CACHED_PROP (LIVE_PROP_LIVE_PLAY_TYPE, E_PROP_DATA_TYPE_ULONG,       EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
#if defined (XTVSER_FEATURE_FCZ) || defined (FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING)
RCM_CACHED_PROP (LIVE_PROP_LIVE_SUBTYPE,   E_PROP_DATA_TYPE_ULONG,		 EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
#endif

RCM_BCACHED_PROP (LIVE_PROP_IS_PROTECTED,    E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_IS_BOOSTED,      E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_IS_FAKE_BOOSTED, E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_NOT_ASSIGNED,    E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_DUMMY_MONITORED, E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_IS_CONF_LOSER,   E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_JR_TERM,              E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_FORCE_PROCESSED, E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_IS_DEGRADED,	 E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
RCM_BCACHED_PROP (LIVE_PROP_IS_CC_SAME_SERVICE,	 E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,   SINGLE_PROP_USE)
