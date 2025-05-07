/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jcdc_general.h"
#include <uw_host_cdc_acm.h>
#include <dev/usb/usbdevs.h>
#include "jcdc_acm.h"
#include "jcdc_acm_pl2303.h"

#define VENDOR_REQUEST_IN	(UT_READ  | UT_VENDOR)
#define VENDOR_REQUEST_OUT	(UT_WRITE | UT_VENDOR)

#define VENDOR_WRITE		0x01
#define VENDOR_READ		0x01

static uint32_t prolific2303_rate_tbl[] = {75, 150, 300, 600, 1200, 1800, 2400,
    3600, 4800, 7200, 9600, 14400, 19200, 28800, 38400, 57600, 115200, 230400,
    460800, 614400, 921600, 1228800};

static result_t vendor_request(jcdc_acm_softc_t *sc, uint8_t request_type,
    uint8_t request, uint16_t value, uint16_t index, uint32_t length,
    void *buffer)
{
    usb_device_request_t ureq;

    ureq.bmRequestType 	= request_type;
    ureq.bRequest 	= request;
    USETW(ureq.wValue, 	value);
    USETW(ureq.wIndex, 	index);
    USETW(ureq.wLength, length);

    return usbd_do_request(sc->cdc_sc.device, &ureq, buffer);
}

#define PL2303_IR(v, i) \
    do \
    { \
	rc = vendor_request(sc, VENDOR_REQUEST_IN, VENDOR_READ, v, i, 1,\
	    (void *)buff); \
	if (rc) \
	{ \
	    DBG_E(DHOST_CDC_ACM, ("%s: Read error (rc = %d, v = 0x%04x," \
		"i = %d\n", fname, rc, v, i)); \
	    return rc; \
	} \
    } while (0); 

#define PL2303_IW(v, i) \
    do \
    { \
	rc = vendor_request(sc, VENDOR_REQUEST_OUT, VENDOR_WRITE, v, i, 0,\
	    (void *)buff); \
	if (rc) \
	{ \
	    DBG_E(DHOST_CDC_ACM, ("%s: Write error (rc = %d, v = 0x%04x," \
		"i = %d\n", fname, rc, v, i)); \
	    return rc; \
	} \
    } while (0); 

result_t jcdc_acm_pl2303_init(jcdc_acm_softc_t *sc)
{
    result_t rc;
    uint8_t *buff[10];
    usb_device_descriptor_t *dev_d;

    DECLARE_FNAME("jcdc_acm_pl2303_init");

    /* This sequence was taken from working windows example */

    PL2303_IR(0x8484, 0);
    PL2303_IW(0x0404, 0);
    PL2303_IR(0x8484, 0);
    PL2303_IR(0x8383, 0);
    PL2303_IR(0x8484, 0);
    PL2303_IW(0x0404, 1);
    PL2303_IR(0x8484, 0);
    PL2303_IR(0x8383, 0);
    PL2303_IW(0, 1);
    PL2303_IW(1, 0);

    dev_d = usbd_get_device_descriptor(sc->cdc_sc.device);

    if ((dev_d->bDeviceClass != 0x02) && (dev_d->bMaxPacketSize == 64))
    {
        /* HX chip */
    PL2303_IW(2, 0x44);
    PL2303_IW(8, 0);
    PL2303_IW(9, 0);
    }
    else
    {
        PL2303_IW(2, 0x24);
    }
    sc->baudrates.entries = sizeof(prolific2303_rate_tbl) /
        sizeof(prolific2303_rate_tbl[0]);
    sc->baudrates.rates = prolific2303_rate_tbl;

    return UWE_OK;
}

result_t jcdc_acm_pl2303_check_baudrate(jcdc_acm_softc_t *sc, uint32_t rate)
{
    int i;

    for (i=0; i<sc->baudrates.entries; i++)
    {
        if (sc->baudrates.rates[i] == rate)
            return UWE_OK;
    }

    DBG_E(DPORT_ACM, ("check_baudrate: Baudrate %lu not supported\n", rate));
    return UWE_NOTSUP;
}
