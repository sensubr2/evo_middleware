/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_USB_H_INCLUDED_
#define _JRT_USB_H_INCLUDED_

#define JRT_USB_VENDOR_REQUEST_IN	(UT_READ  | UT_VENDOR | UT_STANDARD)
#define JRT_USB_CMD_REG_READ_4		0x07

typedef struct jwifi_usb_txrx_context_s {
    void *sc;
    jdma_handle	dma_handle;
    usbd_xfer_handle xfer;
    mem_desc_h buffer;
    uint32_t size;
    result_t status;
    void *priv;
    void (*cb)(struct jwifi_usb_txrx_context_s *ctx);
    struct jwifi_usb_txrx_context_s *next;
} jwifi_usb_txrx_context_t;

result_t jwifi_usb_attach(jdevice_t self);
void jwifi_usb_detach(jdevice_t self);

result_t jrt_usb_firmware_run(jrt_softc_t *sc);

result_t jrt_usb_read_eeprom(jrt_softc_t *sc, uint16_t address, uint16_t size, 
    uint8_t *buffer);

result_t jrt_usb_set_led(jrt_softc_t *sc, uint16_t status, uint16_t strenght);

result_t jrt_usb_reg_read_4(jrt_softc_t *sc, uint16_t reg, uint32_t *value);
result_t jrt_usb_reg_write_4(jrt_softc_t *sc, uint16_t reg, uint32_t value);

result_t jrt_usb_mult_write(jrt_softc_t *sc, uint16_t address, void *buffer, 
    uint16_t size);

result_t jwifi_usb_alloc_txrx_context(jrt_softc_t *sc, uint32_t max_size,
    jwifi_usb_txrx_context_t **ctx, void **vaddr);

void jwifi_usb_free_txrx_context(jwifi_usb_txrx_context_t *ctx);
void jwifi_usb_free_txrx_pool(jrt_softc_t *sc);

result_t jwifi_usb_bulk_receive(jwifi_usb_txrx_context_t *ctx);
result_t jwifi_usb_bulk_send(jwifi_usb_txrx_context_t *ctx);
    
#endif
