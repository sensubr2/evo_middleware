/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef APPENG_TMS_H_
#define APPENG_TMS_H_



#ifdef __cplusplus
extern "C"
{
#endif

/* For fixing Warning Type -[-Wint-to-pointer-cast] */
typedef void (*APPENG_TMS_LISTENER)(void *data, size_t length, uintptr_t user_tag);

/*===========================================================================*/
/**  @brief Initialize the App Engine TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS APPENGINE_TMS_Init(APPENG_TMS_LISTENER handler, uintptr_t usertag);
#else
SYSTEM_STATUS APPENGINE_TMS_Init(APPENG_TMS_LISTENER handler, uint32_t usertag);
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
SYSTEM_STATUS APPENGINE_TMS_Term(void);

/*===========================================================================*/
/**  @brief     shall be called by RNC to provide xmpp connection status
  *
  *  @param[in] BOOLEAN connected
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS APPENGINE_TMS_XmppConnectionStatusUpdate( BOOLEAN connected);

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
/*===========================================================================*/
/**  @brief     shall be called when MGW system state gets changed to provide
  *             xmpp connection status.
  *
  *  @param[in] prop_name - The property which needs to be updated
  *             str - Value of the property
  *
  *  @retval    None
  */
/*===========================================================================*/
void APPENGINE_TMS_SendMGWSystemState(const char *prop_name, const char *str);
#endif /*ENABLE_NOTIFICATION_SERVER_SUPPORT*/

#ifdef __cplusplus
};
#endif

#endif /* APPENG_TMS_H_ */

