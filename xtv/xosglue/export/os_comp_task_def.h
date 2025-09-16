/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV OS priority list

  ===========================================================================
  VSS file:    $Workfile: xporting.h $    $Revision: 14 $
  VSS last change:    $Author: Sarmon $    $Date: 10/02/03 12:08p $    $Modtime: 8/17/03 5:27p $

\*****************************************************************************/

#ifndef _OS_COMP_TASK_DEF_H_
#define _OS_COMP_TASK_DEF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xporting.h"

/*****************************************************************************\
  \
\*****************************************************************************/

/*The XTV task priorities
  Please change the priorities during the OS integration according to this order and the comments below */
typedef enum _XTV_COMPONENT_TASK_PRIORITY
{
    E_XTV_COMPONENT_TASK_PRIORITY_UNDEF = -1,
    
    /***********************************************************/
    /*The highest task priority*/
    E_XTV_WCHDGHIGH_TASK_PRIORITY       = X_NDS_OS_PRIORITY_00,
    /***********************************************************/

    /***********************************************************/
    /*High task priorities*/
    /***********************************************************/

    /***********************************************************/
    /*XTVFS Disk calls level*/
    E_XTV_XTVFS_TASK_PRIORITY           = X_NDS_OS_PRIORITY_21,
    /***********************************************************/

    /***********************************************************/
    /*High level task under XTVFS*/
    E_XTV_CORELED_TASK_PRIORITY         = X_NDS_OS_PRIORITY_25,
    /***********************************************************/

    /***********************************************************/
    /*Medium tasks*/
#ifndef XTVSER_CONFIG_PROJECT_MOR
        E_XTV_XDBGD2D_TASK_PRIORITY         = X_NDS_OS_PRIORITY_51,
    E_XTV_XDBGD2S_TASK_PRIORITY         = X_NDS_OS_PRIORITY_53,
#endif /* XTVSER_CONFIG_PROJECT_MOR */
    E_XTV_SQLITE_TASK_PRIORITY          = X_NDS_OS_PRIORITY_65,
/* The following priorities (73-74)are not being used.Instead 77 and 88 are used respectively
    So the priorities are now being used by XApp .PLease see below*/    
    E_XTV_XDEVMAN_TASK_PRIORITY         = X_NDS_OS_PRIORITY_73,
    E_XTV_XDEV_DISCOVERY_TASK_PRIORITY  = X_NDS_OS_PRIORITY_74,
    E_XTV_DEVICEMAN_TASK_PRIORITY       = X_NDS_OS_PRIORITY_75,
    E_XTV_XCS_TASK_PRIORITY             = X_NDS_OS_PRIORITY_76,
    E_XTV_MLC_TASK_PRIORITY             = X_NDS_OS_PRIORITY_77,
    E_XTV_PSC_TASK_PRIORITY             = X_NDS_OS_PRIORITY_78,
#ifdef XTVSER_CONFIG_PROJECT_MOR
    E_XTV_XDBGD2D_TASK_PRIORITY         = X_NDS_OS_PRIORITY_79, /*cq263331*/
#endif /* XTVSER_CONFIG_PROJECT_MOR */
    E_XTV_XDBFLUSH_TASK_PRIORITY        = X_NDS_OS_PRIORITY_80,
    E_XTV_XINIT_TASK_PRIORITY           = X_NDS_OS_PRIORITY_81,
    E_XTV_BGTASK_TASK_PRIORITY          = X_NDS_OS_PRIORITY_82,
	
	/* MSCQ528735: XApp: duplicate priorities */
	
#ifndef XTVSER_CONFIG_PROJECT_MOR
	E_XTV_XCOM_TASK_PRIORITY          = X_NDS_OS_PRIORITY_86,
	E_XTV_XRPCLISTEN_TASK_PRIORITY    = X_NDS_OS_PRIORITY_87,
	E_XTV_XRPCTIMER_TASK_PRIORITY     = X_NDS_OS_PRIORITY_88,
	E_XTV_XRPCDOFUNC_TASK_PRIORITY    = X_NDS_OS_PRIORITY_89,
#else/* CQ 797520*/
	E_XTV_XCOM_TASK_PRIORITY	 	  = X_NDS_OS_PRIORITY_71,
	E_XTV_XRPCLISTEN_TASK_PRIORITY	  = X_NDS_OS_PRIORITY_73,
    E_XTV_XRPCTIMER_TASK_PRIORITY 	  = X_NDS_OS_PRIORITY_74,
	E_XTV_XRPCDOFUNC_TASK_PRIORITY	  = X_NDS_OS_PRIORITY_76,
#endif
	
	/* end of MSCQ528735: XApp: duplicate priorities */

#ifdef XTVSER_CONFIG_PROJECT_MOR
    E_XTV_XDBGD2S_TASK_PRIORITY         = X_NDS_OS_PRIORITY_90, /*CQ258295*/
#endif /* XTVSER_CONFIG_PROJECT_MOR */
    /***********************************************************/

    /***********************************************************/
    /*OTV high level tasks*/                                    
    /***********************************************************/

    /***********************************************************/
    /*OTV low level tasks*/                                     
    /*-> EPG/iApp task*/                                        
    /***********************************************************/

    /***********************************************************/
    /*Low level tasks below OTV tasks*/
    E_XTV_PDM_TASK_PRIORITY             = X_NDS_OS_PRIORITY_92,
    /***********************************************************/

    /***********************************************************/
    /*The lowest priority - saved for the watchdog task*/
    E_XTV_WCHDGLOW_TASK_PRIORITY        = X_NDS_OS_PRIORITY_99,
    /***********************************************************/

    E_XTV_COMPONENT_TASK_PRIORITY_LAST  = 100
}XTV_COMPONENT_TASK_PRIORITY;

/*We don't want to have two tasks with the same priority 
  but we afraid to change the priority of one of them.
  So , becuase we know that they probably will never live together 
  we will just duplicate the same priority (NA@nds.com)*/
#define E_XTV_XPUSH_TASK_PRIORITY E_XTV_BGTASK_TASK_PRIORITY

#endif /*_OS_COMP_TASK_DEF_H_*/


