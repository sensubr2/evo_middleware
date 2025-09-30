/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IVP/BYOUX
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : dpa_json_ref_ibsi_qc_task.h
*  Author              : :)
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/

#ifndef _DPA_JSON_REF_IBSI_QC_TASK_H_
#define _DPA_JSON_REF_IBSI_QC_TASK_H_


/* @brief : This function will create Queue */
SYSTEM_STATUS DP_IBSI_TaskInit(void);

/* @brief : This function will destroy already created Queue */
SYSTEM_STATUS DP_IBSI_PostEventToDPTask(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length);

#endif /* _DPA_JSON_REF_IBSI_QC_TASK_H_ */
