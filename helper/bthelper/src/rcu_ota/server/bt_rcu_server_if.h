#ifndef __BT_RCU_SERVER_IF_H__
#define __BT_RCU_SERVER_IF_H__

/*****************************************************************************
        Copyright (c) Synamedia Limited 
     
        P R O P R I E T A R Y & C O N F I D E N T I A L
     
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name             : EvoConnect
* Task/Module Name         : BT HELPER
* File Name                : bt_rcu_server_if.h
* Author                   : Prabhu Sammandam
* Description              : RCU OTA server interface functions
***********************************************************************/

#include <stdint.h>

typedef struct tag_bt_server_rcu_ota_ops
{
    void (*ota_rcv_client_req)(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
} bt_server_rcu_ota_ops_t;

int32_t bt_server_rcu_ota_init(bt_server_rcu_ota_ops_t **ppst_rcu_ota_ops);

#endif /* __BT_RCU_SERVER_IF_H__ */
