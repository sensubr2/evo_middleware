/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_PPS
*  File Name         : dbo_pps_if.h
*  Author            : Dilip K
*  Originated        :
*
*  Description       : This is the interface to OD-Manager to initialize and use the functionality
*                      exposed from PPS-Plugin
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_PPS_IF_H_
#define _DBO_PPS_IF_H_

/**
 * extern variables
 */
extern DBO_PLUGIN_CLASS g_dbo_plugin_class_pps;

/**
 * external function prototypes
 */
/*******************************************************************************
 *
 *  Function Name : DBO_PPS_Init
 *  Description   : This function initializes DBO-PPS component. First this
 *                  creates an ITC queue and then a task which operates on
 *                  this ITC queue.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_PPS_Init(void);

#endif  /* _DBO_PPS_IF_H_ */

