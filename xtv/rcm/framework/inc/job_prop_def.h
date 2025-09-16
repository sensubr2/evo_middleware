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
          For example: to access JOB_PROP_UNASSIGNED_RESOURCES property use E_JOB_PROP_UNASSIGNED_RESOURCES  */

/**********************************************************************************************************
Storing type      RCM property name                     Data type                    External ID		Number of uses
**********************************************************************************************************/

RCM_CACHED_PROP (COMMON_PROP_JOB_HANDLE,              E_PROP_DATA_TYPE_ULONG,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (COMMON_PROP_JOB_CHILD,				  E_PROP_DATA_TYPE_ULONG,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
RCM_CACHED_PROP (COMMON_PROP_JOB_PARENT,			  E_PROP_DATA_TYPE_ULONG,     EXTERNAL_PROP_UNDEF,	SINGLE_PROP_USE)
