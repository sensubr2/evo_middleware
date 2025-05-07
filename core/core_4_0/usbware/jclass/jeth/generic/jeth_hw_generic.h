/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JETH_HW_H_GENERIC_INCLUDED_
#define _JETH_HW_H_GENERIC_INCLUDED_

#include "../jeth.h"
#include "../jeth_adapter.h"
#include "jeth_usb_generic.h"

typedef struct jeth_hw_generic_txrx_context_s {
    jeth_hw_t                       *hw;
    jdma_handle                     dma_handle;
    mem_desc_h                      buffer;
    void                            *priv;
    jeth_usb_transfer_complete_cb_t cb;
    uint32_t                        length;
    uint32_t                        actlen;
} jeth_hw_generic_txrx_context_t;

struct jeth_hw_s {
    jeth_adapter_t                  *ad;
    jeth_usb_t                      *usb;
    jeth_iface_t                    *iface;

    uint16_t                        phy_id;

    bool_t                          attached;
    bool_t                          up;
    bool_t                          connected;

    jeth_hw_generic_txrx_context_t  *rx_ctx;
    void                            *priv;
};

/*****************************************************************************/
/* Internal methods                                                          */
/*****************************************************************************/

result_t jeth_hw_generic_alloc_txrx_context(jeth_hw_t *hw,
    jeth_hw_generic_txrx_context_t **ctx);
void jeth_hw_generic_free_txrx_context(jeth_hw_generic_txrx_context_t *ctx);

/*****************************************************************************/
/* Virtual methods                                                           */
/*****************************************************************************/

result_t jeth_hw_generic_attach(jeth_adapter_t *ad, jeth_usb_t *usb,
    jeth_hw_t **hwh);
void jeth_hw_generic_detach(jeth_hw_t *hw);

result_t jeth_hw_generic_resume(jeth_hw_t *hw);
result_t jeth_hw_generic_suspend(jeth_hw_t *hw);

result_t jeth_hw_generic_rx(jeth_hw_t *hw);
result_t jeth_hw_generic_tx(jeth_hw_t *hw, mem_desc_h data, uint32_t length,
    void *priv);

#endif
