/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider TMS message
*  Task/Module Name    :
*  File Name           : dp_tms.c
*  Author              : Vamsi U
*  Originated          :
*
*  Description         : To get notificaton from data provider module 
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  Author:     Date:   Nov 24 2014 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/

#ifndef DP_TMS_H_
#define DP_TMS_H_


/*****************************************************************************
 Defines
 ****************************************************************************/
#define RNC_CLIENT_NAME "RNC_CLIENT"
#define RNC_CLIENT_NAME_SIZE (16)

typedef void (*DP_TMS_LISTENER)(void *data, size_t length, uint32_t user_tag);

/*===========================================================================*/
/**  @brief Initialize the App Engine TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS DP_TMS_Init(DP_TMS_LISTENER handler, uintptr_t usertag);
#else
SYSTEM_STATUS DP_TMS_Init(DP_TMS_LISTENER handler, uint32_t usertag);
#endif /* ENABLE_LP64_SUPPORT */
/*===========================================================================*/
/**  @brief Terminate the App Engine TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS DP_TMS_Term(void);

#endif /* DP_TMS_H_ */

