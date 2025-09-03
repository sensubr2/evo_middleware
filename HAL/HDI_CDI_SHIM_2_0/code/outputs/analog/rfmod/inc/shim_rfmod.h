/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_scart.h
*  Author              :  
*  Originated          :  20/11/2008
*
*  Description         :  Scart and Remod code
*
*******************************************************************************/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
#ifdef SHIM_CONFIG_RFMOD_SUPPORT


#define RFMOD_NTRY       SHIM_LOG_INTERNAL_ENTRY
#define RFMOD_XIT          SHIM_LOG_INTERNAL_EXIT
#define RFMOD_MSG         SHIM_LOG_DEBUG_HIGH
#define RFMOD_ERR         SHIM_LOG_ERROR

#define RFMOD_POLL    poll
#define RFMOD_MALLOC  malloc
#define RFMOD_FREE    free


typedef enum{
    REMOD_CLOSED=0,
    REMOD_OPENED,
    REMOD_CONFIGURED,
}REMOD_STATE;



HDI_STATUS Remod_init(void);
HDI_STATUS ReMod_OperationMode(OPERATING_MODES opMod);

#endif /* SHIM_CONFIG_RFMOD_SUPPORT */

