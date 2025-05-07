/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JETH_ASIX8817X_H_INCLUDED_
#define _JETH_ASIX8817X_H_INCLUDED_

#include "../jeth.h"
#include "../jeth_adapter.h"
#include "../jeth_utils.h"
#include "../generic/jeth_adapter_generic.h"
#include "../generic/jeth_hw_generic.h"

#define JASIX_CMD_SET_SW_MII            0x06
#define JASIX_CMD_READ_MII_REG          0x07
#define JASIX_CMD_WRITE_MII_REG         0x08
#define JASIX_CMD_SET_HW_MII            0x0a
#define JASIX_CMD_READ_RX_CTL           0x0f
#define JASIX_CMD_WRITE_RX_CTL          0x10
#define JASIX_CMD_READ_IPGS             0x11
#define JASIX_CMD_WRITE_IPG0            0x12
#define JASIX_CMD_WRITE_IPG1            0x13
#define JASIX_CMD_WRITE_IPG2            0x14
#define JASIX_CMD_WRITE_MULTI_FILTER    0x16
#define JASIX_CMD_READ_NODE_ID          0x17
#define JASIX_CMD_READ_PHY_ID           0x19
#define JASIX_CMD_READ_MEDIUM_MODE      0x1a
#define JASIX_CMD_WRITE_MEDIUM_MODE     0x1b
#define JASIX_CMD_READ_GPIO             0x1e
#define JASIX_CMD_WRITE_GPIO            0x1f
#define JASIX_CMD_SW_RESET              0x20
#define JASIX_CMD_SW_PHY_SELECT         0x22

typedef struct jeth_hw_asix8817x_s {
    uint8_t                         ipg[3];
    uint8_t                         gpio;
    uint8_t                         rcr[2];
    uint8_t                         msr;
    jtask_h                         link_task_handle;
    jtask_h                         rx_task_handle;
} jeth_hw_asix8817x_t;

typedef struct jeth_adapter_asix8817x_s {
    void                            (*link_task)(void *data);
} jeth_adapter_asix8817x_t;

jeth_adapter_t *jeth_asix8817x_init(jeth_adapter_t *ad);

result_t jeth_asix8817x_read_cmd(jeth_hw_t *hw, uint8_t cmd,
    uint16_t value, uint16_t index, uint16_t size, uint8_t *buffer);
result_t jeth_asix8817x_write_cmd(jeth_hw_t *hw, uint8_t cmd,
    uint16_t value, uint16_t index, uint16_t size, uint8_t *buffer);

#endif
