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
*  Task/Module Name  : DBO_HEP
*  File Name         : dbo_hep_if.h
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : This is the interface to OD-Manager to initialize and use the functionality
*                      exposed from PPS-Plugin
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_HEP_IF_H_
#define _DBO_HEP_IF_H_

/* extern variable */
extern DBO_PLUGIN_CLASS g_dbo_plugin_class_hep;


/**
 * function prototypes
 */
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_Init
 *  Description   : This function initializes DBO-HEP component.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized successfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_HEP_Init(void);
#endif  /* _DBO_HEP_IF_H_ */

