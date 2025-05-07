/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JETH_ADAPTER_H_INCLUDED_
#define _JETH_ADAPTER_H_INCLUDED_

typedef void (*jeth_usb_transfer_complete_cb_t)(jeth_hw_t *hw, result_t status,
    mem_desc_h buffer, uint32_t length, uint32_t actlen, void *priv);

typedef struct {
        uint16_t    vendor_id;
        uint16_t    product_id;
} jeth_vendor_info_t;

struct jeth_adapter_s {
    jeth_vendor_info_t *vendor_info;
    uint16_t            vendor_info_size;
    uint16_t            interrupt_transfer_length;
    uint16_t            max_transfer_length;
    uint16_t            mcast_list_size;

    void                *ad_priv;

    /* Driver construct / destruct virtual methods */

    void        (*uninit)(struct jeth_adapter_s *ad);

    /* USB related virtual methods */

    bool_t      (*usb_probe)(jeth_adapter_t *ad, jdevice_t self);
    result_t    (*usb_attach)(jeth_adapter_t *ad, jdevice_t self,
                                        jeth_usb_t **usbh);
    void        (*usb_detach)(jeth_usb_t *usb);
    result_t    (*usb_resume)(jeth_usb_t *usb);
    result_t    (*usb_suspend)(jeth_usb_t *usb);
    result_t    (*usb_read_cmd)(jeth_usb_t *usb, uint8_t cmd, uint16_t value,
                                        uint16_t index, uint32_t length,
                                        void *buffer, uint32_t *actlen);
    result_t    (*usb_write_cmd)(jeth_usb_t *usb, uint8_t cmd, uint16_t value,
                                        uint16_t index, uint32_t length,
                                        void *buffer);
    result_t    (*usb_receive_data)(jeth_usb_t *usb, mem_desc_h buffer,
                                        uint32_t length, void *priv,
                                        jeth_usb_transfer_complete_cb_t cb);

    result_t    (*usb_send_data)(jeth_usb_t *usb, mem_desc_h buffer,
                                        uint32_t length, void *priv,
                                        jeth_usb_transfer_complete_cb_t cb);

    void        (*usb_abort_receive)(jeth_usb_t *usb);
    void        (*usb_abort_send)(jeth_usb_t *usb);

    /* Hardware related virtual methods */

    result_t    (*hw_attach)(jeth_adapter_t *ad, jeth_usb_t *usb,
                                        jeth_hw_t **hwh);
    void        (*hw_detach)(jeth_hw_t *hw);
    result_t    (*hw_resume)(jeth_hw_t *hw);
    result_t    (*hw_suspend)(jeth_hw_t *hw);
    result_t    (*hw_get_mac_address)(jeth_hw_t *hw, uint8_t *mac_address);
    result_t    (*hw_set_mac_address)(jeth_hw_t *hw, uint8_t *mac_address);
    result_t    (*hw_set_mcast_mode)(jeth_hw_t *hw, net_rx_info_t *mode);
    result_t    (*hw_mii_init)(jeth_hw_t *hw);
    result_t    (*hw_mii_reg_read)(jeth_hw_t *hw, uint16_t reg, 
                                        uint16_t *value);
    result_t    (*hw_mii_reg_write)(jeth_hw_t *hw, uint16_t reg,
                                        uint16_t value);
    result_t    (*hw_rx)(jeth_hw_t *hw);
    result_t    (*hw_tx)(jeth_hw_t *hw, mem_desc_h data, uint32_t length,
                                        void *priv);
    void        (*hw_abort_rx)(jeth_hw_t *hw);
    void        (*hw_abort_tx)(jeth_hw_t *hw);
    void        (*hw_interrupt_handler)(jeth_hw_t *hw, mem_desc_h buffer);

    struct jeth_adapter_s   *next;
};

jeth_adapter_t *jeth_adapter_init(jeth_adapter_t *ad);
void jeth_adapter_uninit(jeth_adapter_t *ad);

#endif
