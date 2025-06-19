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
*  Project Name        : PPM TMS message
*  Task/Module Name    :
*  File Name           : ppm_tms.h
*  Author              : Shruthi Muralidhar
*  Originated          :
*
*  Description         : To get notificaton from PPM module 
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  Author:     Date:   Jan 15 2015 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/

#ifndef PPM_TMS_H_
#define PPM_TMS_H_


/*****************************************************************************
 Defines
 ****************************************************************************/
#define PPM_RNC_CLIENT_NAME    "PPM_RNC"


typedef void (*PPM_TMS_LISTENER)(void *data, size_t length, uint32_t user_tag);

/*===========================================================================*/
/**  @brief Initialize the PPM TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS PPM_TMS_Init(PPM_TMS_LISTENER handler, uintptr_t usertag);
#else
SYSTEM_STATUS PPM_TMS_Init(PPM_TMS_LISTENER handler, uint32_t usertag);
#endif /* ENABLE_LP64_SUPPORT */
/*===========================================================================*/
/**  @brief Terminate the PPM TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS PPM_TMS_Term(void);

#endif /* DP_TMS_H_ */

