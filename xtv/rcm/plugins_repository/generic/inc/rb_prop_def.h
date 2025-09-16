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
          For example: to access RB_PROP_HANDLE property use E_RB_PROP_HANDLE  */


/**********************************************************************************************************
Storing type      RCM property name          Data type                    External ID
**********************************************************************************************************/
RCM_CACHED_PROP     (RB_PROP_HANDLE,          E_PROP_DATA_TYPE_ULONG,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP     (RB_PROP_DESTINATION,     E_PROP_DATA_TYPE_XDATA,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP     (RB_PROP_EVENT,			  E_PROP_DATA_TYPE_XDATA,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP 	(RB_PROP_FRONTEND_TYPE,   E_PROP_DATA_TYPE_ULONG,	   EXTERNAL_PROP_UNDEF, SINGLE_PROP_USE)
RCM_BCACHED_PROP    (RB_JR_TERM,			  E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_BCACHED_PROP    (RB_JR_CONFLICTED,		  E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP    (RB_PROP_IS_FOREGROUND,    E_PROP_DATA_TYPE_BOOL,      EXTERNAL_PROP_UNDEF,  SINGLE_PROP_USE)
RCM_CACHED_PROP    (RB_PROP_USER_PRIORITY,    E_PROP_DATA_TYPE_ULONG,     EXTERNAL_PROP_UNDEF,  SINGLE_PROP_USE)
