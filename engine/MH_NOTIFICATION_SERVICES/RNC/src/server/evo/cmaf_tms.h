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
*  Project Name        : CMAF TMS message
*  Task/Module Name    :
*  File Name           : cmaf_tms.h
*  Author              : Prabahar Karnamaharajan
*  Originated          :
*
*  Description         : To get notificaton from cmaf module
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

#ifndef CMAF_TMS_H_
#define CMAF_TMS_H_


/*****************************************************************************
 Defines
 ****************************************************************************/


typedef void (*CMAF_TMS_LISTENER)(void *data, size_t length, uint32_t user_tag);

/*===========================================================================*/
/**  @brief Initialize the CMAF TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS CMAF_TMS_Init(CMAF_TMS_LISTENER handler, uint32_t usertag);

/*===========================================================================*/
/**  @brief Terminate the CMAF TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS CMAF_TMS_Term(void);

#endif /* CMAF_TMS_H_ */

