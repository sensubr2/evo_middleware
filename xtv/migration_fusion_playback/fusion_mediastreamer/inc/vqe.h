/*****************************************************************************\
  Copyright (C) 2013  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Provides the VQEC API services

  ===========================================================================
  $Workfile: vqe.h $    $Revision:  $
  $Author: Sufaynber $    $Date: 18/03/13 14:09 $    $Modtime:  $

\*****************************************************************************/

#ifndef VQE_H
#define VQE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdint.h>

#include "xtvtypes.h" /* for XI64 */

/*****************************************************************************\
  \Defines
\*****************************************************************************/
#define VQE_CONF_FILE "/NDS/lib/vqe.conf"
#define MAX_VQE_TUNERS 10 /* needs to be at least the number of chunk input devices */


/*****************************************************************************\
  \enums
\*****************************************************************************/
/* VQE MODULE status */
typedef enum _VQE_MODULE_STATUS
{
    VQE_MODULE_STATUS_OK = 0,
    VQE_MODULE_STATUS_ERROR
}VQE_MODULE_STATUS;

typedef enum _VQEC_INFO_TYPE
{
    VQEC_INFO_TYPE_INVALID = 0,
    VQEC_INFO_TYPE_IS_RCC_ENABLED,
    VQEC_INFO_TYPE_IS_FASTFILL_ENABLED,
    VQEC_INFO_TYPE_LAST
} VQEC_INFO_TYPE;

typedef struct _VQEC_INFO
{
    VQEC_INFO_TYPE type;
    union
    {
	uint32_t is_rcc_enabled;
	uint32_t is_fastfill_enabled;
    } u;
} VQEC_INFO;


/* Params passed to the subscriber on fastfill start event */
typedef struct _VQEC_FASTFILL_START_NFY_DATA
{
    void     *p_user_data;
    uint32_t  fill_total_time;
    uint32_t  excess_bandwidth_factor;
    XI64      first_pcr64;
} VQEC_FASTFILL_START_NFY_DATA;


/* Fastfill start event callback */
typedef void (*VQEC_FASTFILL_START_NFY_CB)(VQEC_FASTFILL_START_NFY_DATA *p_nfy);

/* params passed by the subscriber to get called on fastfill start */
typedef struct _VQEC_FASTFILL_START_NFY_PAIR
{
    VQEC_FASTFILL_START_NFY_CB  cb;          /* callback to call on the event */
    void                       *p_user_data; /* user data */
} VQEC_FASTFILL_START_NFY_PAIR;


/*****************************************************************************\
  \Public Function API
\*****************************************************************************/


/** 
 * @brief this function will call vqec_ifclient_init with the defined VQE_CONF_FILE .
 *        this function will also create all the needed tuners (tuners_amount) by calling vqec_ifclient_tuner_create on each one
 *        this function will also create a new thread for the vqe client.
 *        a call to vqec_ifclient_start will be made on the new vqe client thread. 
 * 
 * @param tuners_amount the max number of tuners needed
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise
 * 
 * @temporal synchronous, immediate 
 */
VQE_MODULE_STATUS VQEC_Init(uint32_t tuners_amount);

/** 
 * @brief this function will register Fast fill callback for the given tuner_id
 * @pre 
 * 
 * @param tuner_id the given tuner_id to bind
 * @param p_ff_start_cb_pair callback info, including parameters for callback
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate 
 */
VQE_MODULE_STATUS VQEC_RegisterFastFillHandler(uint32_t tuner_id, VQEC_FASTFILL_START_NFY_PAIR *p_ff_start_cb_pair);

/** 
 * @brief this function will bind the given tuner_id to the given address
 *        this function will call vqec_ifclient_tuner_bind_chan for the bind action
 * @pre 
 * 
 * @param tuner_id the given tuner_id to bind
 * @param address the given address, in the format of "rtp://ip.ip.ip.ip:port"
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate 
 */
VQE_MODULE_STATUS VQEC_Bind( uint32_t tuner_id, const char *address);

/** 
 * @brief This function will receive data from the given vqec tuner
 * 
 * @param tuner_id the given tuner_id to read from
 * @param p_buffer the output buffer that will hold the data
 * @param buf_size the size of the buffer
 * @param read_time Timeout specified in milliseconds. A timeout
 * of -1 corresponds to an infinite timeout. In that case the call
 * will return only after buf_size num datagrams have been received. A timeout
 * of 0 corresponds to a non-blocking mode of operation.
 * Timeout is always truncated to VQEC_MSG_MAX_RECV_TIMEOUT.
 * @param actual_read  The total number of bytes copied. The value
 * shall be 0 if no data became availalbe within the specified read_time, which
 * itself maybe 0. The return code will be VQE_MODULE_STATUS_OK for these cases.
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise
 * 
 * @temporal synchronous, immediate
 */
VQE_MODULE_STATUS VQEC_Recv( uint32_t tuner_id,  char *p_buffer,  uint32_t buf_size, uint32_t read_time, uint32_t *actual_read);

/** 
 * @brief this function will Unbind the given tuner_id 
 *        this function will call vqec_ifclient_tuner_unbind_chan for the Unbind action
 * 
 * @param tuner_id the given tuner_id to Unbind
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise
 * 
 * @temporal synchronous, immediate 
 */
VQE_MODULE_STATUS VQEC_Unbind( uint32_t tuner_id);

/** 
 * @brief a generic function to query info from vqe client regarding the given tuner_id
 * 
 * @param tuner_id the given tuner_id
 * @param VQEC_INFO_TYPE the type of the needed query
 * @param p_info will hold the out param
 * 
 * @return VQE_MODULE_STATUS_OK upon success or VQE_MODULE_STATUS_ERROR otherwise
 * 
 * @temporal synchronous, immediate
 */
VQE_MODULE_STATUS VQEC_GetInfo( uint32_t tuner_id,  VQEC_INFO_TYPE,  VQEC_INFO *p_info);

/** 
 * @brief this function will terminate the vqe client. will call vqec_ifclient_stop and vqec_ifclient_deinit
 * 
 * @temporal synchronous, immediate 
 */
void VQEC_Term(void);

#endif /* VQE_H */

