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
#ifndef RNC_2_CA_GET_ID_H_
#if  (!defined RNC_DISABLE_SIGNED_MESSAGES  || defined RNC_WITH_CA_VIDEOGUARD)
#define RNC_2_CA_GET_ID_H_

#include "system_common.h"
#include "src_adpt_common.h"
#include <stdbool.h>

#if RNC_WITH_CA_VIDEOGUARD
/*Enable only PAM clear message support, disabled VGC dependency*/
#ifdef RNC_WITH_CLEAR_PAM_MESSAGE_ONLY
typedef uint32_t VGC_API_Handle;    /*!<  @brief VGC API interface handle type */
#else
#include "vgc_api.h"
#endif /* #ifdef RNC_WITH_CLEAR_PAM_MESSAGE_ONLY */
#endif

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct DVB_CARD_INFO_tag
{
#if RNC_WITH_CA_VIDEOGUARD
    VGC_API_Handle  obj_handle;
#endif
    uint32_t        card_status;
    uint32_t        card_type;
    uint32_t        card_id;
    uint8_t         id_check_digit;
} DVB_CARD_INFO;

typedef struct RNC_2_CA_GET_ID_Imp_tag
{
/*===========================================================================*/
/**  @brief internal init
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*_init) (MSGSRC_CONTEXT *context);

/*===========================================================================*/
/**  @brief internal terminate
  *
  */
/*===========================================================================*/
    RNC_MSG_STAT (*_term) (void);
} RNC_2_CA_GET_ID_Imp;

const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_SCMS_ID_Imp(void);
const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_VIEWING_CARD_ID_Imp(void);
const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_SUBSCRIBER_ID_Imp(void);
const RNC_2_CA_GET_ID_Imp* _RNC_2_CA_GET_STUB_Imp(void);

RNC_MSG_STAT RNC_2_CA_GET_ID_Init(MSGSRC_CONTEXT *context);
RNC_MSG_STAT RNC_2_CA_GET_ID_Term(void);

#ifdef __cplusplus
};
#endif

#endif /*(!defined RNC_DISABLE_SIGNED_MESSAGES  || defined RNC_WITH_CA_VIDEOGUARD)*/
#endif /*RNC_2_CA_GET_ID_H_*/

