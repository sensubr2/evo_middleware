/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jrt_usb.h"
#include "jrt_reg_access.h"

#define	JRT_RETRY_LIMIT	3

/* PHY_CSR3: BBP serial control register */
#define JWIFI_PHY_CSR3_VALUE	0x000000ffUL
#define JWIFI_PHY_CSR3_REG_NUM	0x00007f00UL
#define JWIFI_PHY_CSR3_F_READ	0x00008000UL
#define JWIFI_PHY_CSR3_BUSY	0x00010000UL
#define JWIFI_PHY_CSR3_RSV	0xfffe0000UL
typedef uint32_t jwifi_phy_csr3_t;

/* PHY_CSR4: RF serial control register */
#define JWIFI_PHY_CSR4_VALUE		0x00ffffffUL
#define JWIFI_PHY_CSR4_BIT_COUNT	0x1f000000UL
#define JWIFI_PHY_CSR4_IF_SELECT	0x20000000UL
#define JWIFI_PHY_CSR4_PLL_LD		0x40000000UL
#define JWIFI_PHY_CSR4_BUSY		0x80000000UL
typedef uint32_t jwifi_phy_csr4_t;

result_t jrt_read_bbp_register(jrt_softc_t *sc, uint8_t reg, uint8_t *value)
{
    jwifi_phy_csr3_t phy_csr3;
    int_t i = 0;

    /* Verify the busy condition */
    if (!sc->dev_attached)
	goto Error;
    
    for (i = 0; i < JRT_RETRY_LIMIT; i ++)
    {
	jrt_usb_reg_read_4(sc, PHY_CSR3, &phy_csr3);

	if (!__GF32(phy_csr3, JWIFI_PHY_CSR3_BUSY))
	    break;
    }

    if (i == JRT_RETRY_LIMIT)
	goto Error;

    /* Prepare for write material */
    phy_csr3 = 0;
    
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_F_READ, 1);
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_BUSY, 1);
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_REG_NUM, reg);
    
    jrt_usb_reg_write_4(sc, PHY_CSR3, phy_csr3);
   
    /* Verify the busy condition */
    for (i = 0; i < JRT_RETRY_LIMIT; i ++)
    {
	jrt_usb_reg_read_4(sc, PHY_CSR3, &phy_csr3);

	if (!__GF32(phy_csr3, JWIFI_PHY_CSR3_BUSY))
	{
	    *value = (uint8_t)__GF32(phy_csr3, JWIFI_PHY_CSR3_VALUE);
	    return UWE_OK;
	}
    }

Error:

    *value = sc->ad.bbp_write_latch[reg];

    DBG_E(DHOST_WIFI, ("jrt_read_bbp_register: Retry count exhausted or device "
        "removed.\n"));

    return UWE_INVAL;
}

result_t jrt_write_bbp_register(jrt_softc_t *sc, uint8_t reg, uint8_t value)
{
    jwifi_phy_csr3_t phy_csr3;
    int_t i = 0;

    /* Verify the busy condition */
    if (!sc->dev_attached)
	goto Error;
    
    for (i = 0; i < JRT_RETRY_LIMIT; i ++)
    {
	jrt_usb_reg_read_4(sc, PHY_CSR3, &phy_csr3);

	if (!__GF32(phy_csr3, JWIFI_PHY_CSR3_BUSY))
	    break;
    }

    if (i == JRT_RETRY_LIMIT)
	goto Error;

    /* Prepare for write material */
    phy_csr3 = 0;

    __SF32(&phy_csr3, JWIFI_PHY_CSR3_F_READ, 0);
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_BUSY, 1);
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_REG_NUM, reg);
    __SF32(&phy_csr3, JWIFI_PHY_CSR3_VALUE, value);
    
    jrt_usb_reg_write_4(sc, PHY_CSR3, phy_csr3);

    sc->ad.bbp_write_latch[reg] = value;
    
    return UWE_OK;

Error:

    DBG_E(DHOST_WIFI, ("jrt_write_bbp_register: Retry count exhausted or "
        "device removed.\n"));

    return UWE_INVAL;
}

result_t jrt_write_rf_register(jrt_softc_t *sc, uint32_t value)
{
    jwifi_phy_csr4_t phy_csr4;
    int_t i = 0;

    /* Verify the busy condition */
    if (!sc->dev_attached)
	goto Error;
    
    for (i = 0; i < JRT_RETRY_LIMIT; i ++)
    {
	jrt_usb_reg_read_4(sc, PHY_CSR4, &phy_csr4);

	if (!__GF32(phy_csr4, JWIFI_PHY_CSR4_BUSY))
	    break;
    }

    if (i == JRT_RETRY_LIMIT)
	goto Error;

    jrt_usb_reg_write_4(sc, PHY_CSR4, value);

    return UWE_OK;

Error:

    DBG_E(DHOST_WIFI, ("jrt_write_rf_register: Retry count exhausted or device "
        "removed.\n"));

    return UWE_INVAL;
}

