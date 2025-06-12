/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV
*  File Name         : prv_json_encoder.h
*  Author            : Amit Katyal
*  Originated        : 12/02/2015
*
*  Description       : Prototypes of PRV json encoder interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PRV_JSON_ENCODER_H_
#define _PRV_JSON_ENCODER_H_

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_API_REQUEST_PARAMETERS PRMC_API_REQUEST_PARAMETERS
#else
#define PRV_API_REQUEST_PARAMETERS MDRM_API_REQUEST_PARAMETERS
#endif
PRV_STATUS PRV_Encode_JsonObject(PRV_API_REQUEST_PARAMETERS *request_params, char **json_object);
#endif /* _PRV_TASK_H_ */