/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _ROOT_HUB_H_
#define _ROOT_HUB_H_

#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>

/* Root hub intr endpoint number */
#define HCD_INTR_ENDPT	1

/* Root hub descriptor */
typedef struct root_hub_desc_s {
    uint_t pwr_on_2_pwr_good 		: 8;
    uint_t noport 			: 8;
    uint_t speed 			: 3;
    uint_t self_powered 		: 1;
    uint_t port_indication 		: 1;
    uint_t remote_wakeup 		: 1;
} root_hub_desc_t;

/* Host Controller Driver (HCD) root hub callback methods */
struct root_hub_methods {
    /* Handle a port change request from the hub driver */
    result_t (*port_do_change)(void *context, uint8_t index, int_t value,
	bool_t set);

    /* Get port status */
    uint16_t (*port_get_status)(void *context, uint8_t index);

    /* Get port change status */
    uint16_t (*port_get_change)(void *context, uint8_t index);

    /* Enable/Disable port change interrupt */
    void (*port_enable_intr)(void *context, bool_t enable);
};

typedef struct root_hub_softc {
    uint16_t conf;		/* Selected configuration */
    uint8_t addr;		/* Device address */
    usbd_xfer_handle xfer;	/* xfer of hub interrupt pipe */
    jtask_h intr_enable;	/* Callout for port change interrupt enable */
    struct root_hub_methods *methods;
    root_hub_desc_t *desc;
    void *context;		/* Controller context */
} root_hub_softc_t;

/* Notify root hub of a port change */
void root_hub_port_change(root_hub_softc_t *sc);

/* Open a pipe to the root hub */
result_t root_hub_open_pipe(usbd_pipe_handle pipe);

/* Get root hub device address */
uint8_t root_hub_get_address(root_hub_softc_t *sc);

void root_hub_uninit(root_hub_softc_t *sc);
void root_hub_init(root_hub_softc_t *sc, struct root_hub_methods *methods,
    root_hub_desc_t *desc, void *context);

#endif

