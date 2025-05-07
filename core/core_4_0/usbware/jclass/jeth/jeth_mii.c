/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth.h"
#include "jeth_adapter.h"
#include "jeth_mii.h"

static void mii_reset(jeth_iface_t *iface)
{
    iface->ad->hw_mii_reg_write(iface->hw, MII_BMCR, BMCR_RESET);
    iface->ad->hw_mii_reg_write(iface->hw, MII_ADVERTISE,
        ADVERTISE_ALL | ADVERTISE_CSMA | ADVERTISE_PAUSE_CAP);
    iface->ad->hw_mii_reg_write(iface->hw, MII_BMCR,
        BMCR_ANRESTART | BMCR_ANENABLE);
}

result_t jeth_mii_init(jeth_iface_t *iface)
{
    result_t rc;

    DBG_V(DHOST_ETH, ("jeth_mii_init: Enter\n"));

    if (!iface->ad->hw_mii_init)
    {
        DBG_W(DHOST_ETH, ("jeth_mii_init: Not supported\n"));
        return UWE_NOTSUP;
    }

    rc = iface->ad->hw_mii_init(iface->hw);

    if (rc != UWE_OK)
        return rc;

    mii_reset(iface);

    DBG_V(DHOST_ETH, ("jeth_mii_init: Ok\n"));

    return UWE_OK;
}
