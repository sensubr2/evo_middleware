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
*  File Name         : dbo_hep_task.h
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : Task for the HEP on-demand manager
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_HEP_TASK_H_
#define _DBO_HEP_TASK_H_

/*******************************************************************************
 *
 *  Function Name : CreateDBOHEPEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with DBO-HEP Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO-HEP Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOHEPEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : DestroyDBOHEPEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO-HEP Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-HEP Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DestroyDBOHEPEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : CreateDBOHEPTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO-HEP component. Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY are read from
 *                  DBO_CONFIG_FILE. Absence of this config-file(in /NDS/config)
 *                  or absence of mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO-HEP Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOHEPTask(void);

#endif