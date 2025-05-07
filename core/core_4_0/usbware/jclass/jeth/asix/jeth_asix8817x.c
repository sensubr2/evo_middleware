/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "../jeth_mii.h"
#include "jeth_asix8817x.h"

#define JASIX_USB_EP_COUNT                  3
#define JASIX_MAX_TRANSFER_LENGTH           2048
#define JASIX_INTERRUPT_TRANSFER_LENGTH     8

#define JASIX_MCAST_LIST_SIZE               64

#define JASIX_RX_CONTROL_MODE_PROMISCUOUS   0x01
#define JASIX_RX_CONTROL_MODE_ALL_MCAST     0x02
#define JASIX_RX_CONTROL_MODE_SAVE_EPKT     0x04
#define JASIX_RX_CONTROL_MODE_ALL_BCAST     0x08
#define JASIX_RX_CONTROL_MODE_MCAST_FILTER  0x10
#define JASIX_RX_CONTROL_MODE_START_READ    0x80
#define JASIX_RX_CONTROL_MODE_DEFAULT       0x8c

#define	JASIX_GPIO_EN0                      0x01
#define	JASIX_GPIO_DATA0                    0x02
#define	JASIX_GPIO_EN1                      0x04
#define	JASIX_GPIO_DATA1                    0x08
#define	JASIX_GPIO_EN2                      0x10
#define	JASIX_GPIO_DATA2                    0x20

#define	JASIX_MSR_FDPX                      0x02    /* full duplex */
#define	JASIX_MSR_TXABT                     0x04    /* Tx abort allow */
#define	JASIX_MSR_FCEN                      0x10    /* flow control enable */

static jeth_vendor_info_t vendors[] = {
    { 0x0B95, 0x1720 }  /* SMC - SMC2209USB/ETH */
};

static void link_task(void *data)
{
    jeth_hw_t *hw = (jeth_hw_t *)data;
    jeth_adapter_asix8817x_t *ad8817x;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;
    uint16_t link_status;

    DBG_V(DHOST_ETH, ("link_task: Enter (hw: 0x%p)\n", hw));

    if ((!hw->attached) || (!hw->up))
        return;

    ad8817x = (jeth_adapter_asix8817x_t *)hw->ad->ad_priv;

    hw->ad->hw_mii_reg_read(hw, MII_BMSR, &link_status);

    link_status &= BMSR_LSTATUS;
    link_status >>= 2;

    if (link_status == hw->connected)
        goto Reschedule;

    if (link_status)
    {
        DBG_I(DHOST_ETH, ("link_task: link up %04X\n", link_status));

        jeth_iface_link_up(hw->iface);

        hw->connected = 1;

        if (hw->ad->hw_rx)
            hw->ad->hw_rx(hw);
    }
    else
    {
        DBG_I(DHOST_ETH, ("link_task: link down %04X\n", link_status));

        hw->connected = 0;
        jeth_iface_link_down(hw->iface);
    }

Reschedule:

    jtask_schedule(hw8817x->link_task_handle,
        CONFIG_JHOST_ETH_LINK_POLL_INTERVAL, ad8817x->link_task, hw);

    DBG_V(DHOST_ETH, ("link_task: Ok\n"));
}

static result_t reset_chip(jeth_hw_t *hw)
{
    result_t rc;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("reset_chip: Enter\n"));

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_GPIO, 0, 0, 1,
        &hw8817x->gpio);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("reset_chip: Read GPIO failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("reset_chip: GPIO: %02X\n", hw8817x->gpio));

    /* Reset the PHY */

    hw8817x->gpio |= (JASIX_GPIO_EN2 | JASIX_GPIO_DATA2);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, hw8817x->gpio, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("reset_chip: Write GPIO failed %d\n", rc));
        goto Error;
    }

    jdelay_us(100);

    hw8817x->gpio &= ~(JASIX_GPIO_DATA2);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, hw8817x->gpio, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("reset_chip: Write GPIO failed %d\n", rc));
        goto Error;
    }

    jdelay_us(1000);

    hw8817x->gpio &= ~(JASIX_GPIO_EN2);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, hw8817x->gpio, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("reset_chip: Write GPIO failed %d\n", rc));
        goto Error;
    }

    DBG_V(DHOST_ETH, ("reset_chip: OK\n"));

    return UWE_OK;

Error:

    return rc;
}

static result_t start_rx(jeth_hw_t *hw)
{
    result_t rc;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("start_rx: Enter\n"));

    hw8817x->rcr[0] |= JASIX_RX_CONTROL_MODE_START_READ;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL,
        hw8817x->rcr[0], hw8817x->rcr[1], 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("start_rx: Write RX_CTRL failed %d\n", rc));
        return rc;
    }

    DBG_V(DHOST_ETH, ("start_rx: OK\n"));

    return UWE_OK;
}

static result_t stop_rx(jeth_hw_t *hw)
{
    result_t rc;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("stop_rx: Enter\n"));

    hw8817x->rcr[0] &= ~JASIX_RX_CONTROL_MODE_START_READ;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL,
        hw8817x->rcr[0], hw8817x->rcr[1], 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("stop_rx: Write RX_CTRL failed %d\n", rc));
        return rc;
    }

    DBG_V(DHOST_ETH, ("stop_rx: OK\n"));

    return UWE_OK;
}

static result_t set_media(jeth_hw_t *hw)
{
    result_t rc;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("set_media: Enter\n"));

    /* Set medium mode to Full Duplex with flow control */

    hw8817x->msr |= (JASIX_MSR_FCEN | JASIX_MSR_FDPX);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_MEDIUM_MODE, hw8817x->msr,
        0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("set_media: Write MSR failed %d\n", rc));
        return rc;
    }

    DBG_V(DHOST_ETH, ("set_media: Ok\n"));

    return UWE_OK;
}

static result_t chip_init(jeth_hw_t *hw)
{
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;
    result_t rc;

    DBG_V(DHOST_ETH, ("chip_init: Enter\n"));

    /* Read IPGs */

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_IPGS, 0, 0, 3,
        hw8817x->ipg);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Read IPGs failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("chip_init: IPGs: %02X, %02X, %02X\n", 
        hw8817x->ipg[0], hw8817x->ipg[1], hw8817x->ipg[2]));

    /* Read GPIO and set it to default values */

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_GPIO, 0, 0, 1,
        &hw8817x->gpio);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Read GPIO failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("chip_init: GPIO: %02X\n", hw8817x->gpio));

	hw8817x->gpio &= (JASIX_GPIO_DATA0 | JASIX_GPIO_DATA1 | JASIX_GPIO_DATA2);
	hw8817x->gpio |= JASIX_GPIO_EN2;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, hw8817x->gpio, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write GPIO failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("chip_init: GPIO: %02X\n", hw8817x->gpio));

    /* Reset PHY */

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO,
        hw8817x->gpio | JASIX_GPIO_DATA2, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write GPIO failed %d\n", rc));
        goto Error;
    }

    jdelay_us(1000);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, hw8817x->gpio, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write GPIO failed %d\n", rc));
        goto Error;
    }

    /* Read RX Control register */

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_RX_CTL, 0, 0, 2,
        hw8817x->rcr);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Read RX_CTRL failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("chip_init: RX CTRL %02X %02X\n",
        hw8817x->rcr[0], hw8817x->rcr[1]));

    /* Stop read (default init mode) */

    hw8817x->rcr[0] &= ~JASIX_RX_CONTROL_MODE_START_READ;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL,
        hw8817x->rcr[0], hw8817x->rcr[1], 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write RX_CTRL failed %d\n", rc));
        goto Error;
    }

    /* Init medium mode */

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_MEDIUM_MODE, 0, 0, 1,
        &hw8817x->msr);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Read medium mode failed %d\n", rc));
        goto Error;
    }

    DBG_I(DHOST_ETH, ("chip_init: MSR %02X\n", hw8817x->msr));

    rc = set_media(hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Set medium mode failed %d\n", rc));
        goto Error;
    }

    /* Write IPGs */

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_IPG0, hw8817x->ipg[0], 0,
        0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write IPG0 failed %d\n", rc));
        goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_IPG1, hw8817x->ipg[1], 0,
        0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write IPG1 failed %d\n", rc));
        goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_IPG2, hw8817x->ipg[2], 0,
        0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("chip_init: Write IPG2 failed %d\n", rc));
        goto Error;
    }

    DBG_V(DHOST_ETH, ("chip_init: Ok\n"));

    return UWE_OK;

Error:

    return rc;
}

static result_t hw_attach(jeth_adapter_t *ad, jeth_usb_t *usb, jeth_hw_t **hwh)
{
    result_t rc;
    jeth_hw_t *hw;
    jeth_hw_asix8817x_t *hw8817x;
    jeth_adapter_asix8817x_t *ad8817x = (jeth_adapter_asix8817x_t *)ad->ad_priv;

    DBG_V(DHOST_ETH, ("hw_attach: Enter\n"));

    hw8817x = (jeth_hw_asix8817x_t *)jmalloc(sizeof(jeth_hw_asix8817x_t),
        M_ZERO);

    if (!hw8817x)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Allocation hw8817x failed\n"));
        return UWE_NOMEM;
    }

    hw = (jeth_hw_t *)jmalloc(sizeof(jeth_hw_t), M_ZERO);

    if (!hw)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Allocation hw failed\n"));
        rc = UWE_NOMEM;
        goto Error;
    }

    hw->ad = ad;
    hw->usb = usb;
    hw->priv = hw8817x;

    *hwh = hw;

    rc = chip_init(hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Chip init failed %d\n", rc));
        goto Error;
    }

    rc = start_rx(hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Start chip failed %d\n", rc));
        goto Error;
    }

    rc = jeth_hw_generic_attach(ad, usb, hwh);

    if (rc != UWE_OK)
        goto Error;

    rc = jtask_init(&hw8817x->link_task_handle, TASK_CLASS_DRIVER);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Init task failed %d\n", rc));
        goto Error;
    }

    rc = jtask_schedule(hw8817x->link_task_handle,
        CONFIG_JHOST_ETH_LINK_POLL_INTERVAL, ad8817x->link_task, hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Schedule task failed %d\n", rc));
        goto Error;
    }

    DBG_V(DHOST_ETH, ("hw_attach: OK\n"));

    return UWE_OK;

Error:

    if (ad->hw_detach)
        ad->hw_detach(hw);

    *hwh = NULL;

    DBG_E(DHOST_ETH, ("hw_attach: Error (%d)\n", rc));

    return rc;
}

static void hw_detach(jeth_hw_t *hw)
{
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;
    
    DBG_V(DHOST_ETH, ("hw_detach: Enter\n"));

    if (!hw)
    {
        DBG_E(DHOST_ETH, ("hw_detach: Invalid context\n"));
        return;
    }

    if (hw8817x)
    {
        if (hw8817x->link_task_handle)
            jtask_uninit(hw8817x->link_task_handle);

        if (hw8817x->rx_task_handle)
            jtask_uninit(hw8817x->rx_task_handle);

        jfree(hw8817x);
        hw->priv = NULL;
    }

    jeth_hw_generic_detach(hw);

    DBG_V(DHOST_ETH, ("hw_detach: OK\n"));
}

static result_t hw_resume(jeth_hw_t *hw)
{
    result_t rc;
    jeth_adapter_asix8817x_t *ad8817x;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("hw_resume: Enter\n"));

    rc = jeth_hw_generic_resume(hw);

    if (rc != UWE_OK)
        goto Error;

    rc = start_rx(hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_resume: Start chip failed %d\n", rc));
        goto Error;
    }

    ad8817x = (jeth_adapter_asix8817x_t *)hw->ad->ad_priv;

    rc = jtask_schedule(hw8817x->link_task_handle,
        CONFIG_JHOST_ETH_LINK_POLL_INTERVAL, ad8817x->link_task, hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_resume: Schedule task failed %d\n", rc));
        goto Error;
    }

    if (hw->connected)
        hw->ad->hw_rx(hw);

    DBG_V(DHOST_ETH, ("hw_resume: OK\n"));

    return UWE_OK;

Error:

    return rc;
}

static result_t hw_suspend(jeth_hw_t *hw)
{
    result_t rc;

    DBG_V(DHOST_ETH, ("hw_suspend: Enter\n"));

    rc = stop_rx(hw);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_suspend: Stop chip failed %d\n", rc));

        reset_chip(hw);

        goto Error;
    }

    rc = jeth_hw_generic_suspend(hw);

    if (rc != UWE_OK)
        goto Error;

    DBG_V(DHOST_ETH, ("hw_suspend: OK\n"));

    return UWE_OK;

Error:

    return rc;
}

static result_t hw_get_mac_address(jeth_hw_t *hw, uint8_t *mac_address)
{
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("hw_get_mac_address: Enter\n"));

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_NODE_ID, 0, 0, MAC_ADDR_LEN,
        mac_address);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_get_mac_address: Read MAC Address failed %d\n",
            rc));

        return rc;
    }

    DBG_I(DHOST_ETH, ("hw_get_mac_address: "
        "MAC = %02X:%02X:%02X:%02X:%02X:%02X\n",
        mac_address[0], mac_address[1], mac_address[2],
        mac_address[3], mac_address[4], mac_address[5]));

    DBG_V(DHOST_ETH, ("hw_get_mac_address: Ok\n"));

    return UWE_OK;
}

static result_t hw_set_mcast_mode(jeth_hw_t *hw, net_rx_info_t *mode)
{
    result_t rc;
    uint16_t rx_control = JASIX_RX_CONTROL_MODE_DEFAULT;

    DBG_V(DHOST_ETH, ("hw_set_mcast_mode: Enter\n"));

    switch (mode->mode)
    {
    case NET_RX_MODE_NONE:
        break;

    case NET_RX_MODE_PROMISCUOUS:
        rx_control |= JASIX_RX_CONTROL_MODE_PROMISCUOUS;
        break;

    case NET_RX_MODE_ACCEPT_MCAST:
        rx_control |= JASIX_RX_CONTROL_MODE_ALL_MCAST;
        break;

    case NET_RX_MODE_FILTER_MCAST:
        {
            uint8_t *mcast_filter;
            net_mcast_node_t *mc_list;

            if (!mode->mcast_list_count)
                break;

            if (mode->mcast_list_count > hw->ad->mcast_list_size)
            {
                rx_control |= JASIX_RX_CONTROL_MODE_ALL_MCAST;
                break;
            }

            mcast_filter = (uint8_t *)jmalloc(hw->ad->mcast_list_size, M_ZERO);

            if (!mcast_filter)
            {
                DBG_E(DHOST_ETH, ("hw_set_mcast_mode: Error to allocate "
                    "mcast_filter\n"));
                
                return UWE_NOMEM;
            }

            for (mc_list = mode->mcast_list; mc_list; mc_list = mc_list->next)
            {
                uint32_t crc_bits = jeth_mac_crc(mc_list->mac_address) >> 26;
                uint32_t index = crc_bits >> 3;
                uint8_t value = 1 << (crc_bits & 7);

                DBG_I(DHOST_ETH, ("hw_set_mcast_mode: crc_bits = %08X, "
                    "index = %d, value = %02X\n", crc_bits, index, value));

                mcast_filter[index] |= value;
            }

            rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_MULTI_FILTER, 0,
                0, hw->ad->mcast_list_size, mcast_filter);

            jfree(mcast_filter);

            if (rc != UWE_OK)
            {
                DBG_E(DHOST_ETH, ("hw_set_mcast_mode: Write RX_CTRL "
                    "failed %d\n", rc));

                return rc;
            }

            rx_control |= JASIX_RX_CONTROL_MODE_MCAST_FILTER;

            break;
        }

        default:
            DBG_E(DHOST_ETH, ("hw_set_mcast_mode: Invalid mode\n"));
            return UWE_INVAL;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL, rx_control, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_set_mcast_mode: Write RX_CTRL failed %d\n", rc));

        return rc;
    }
    
    DBG_V(DHOST_ETH, ("hw_set_mcast_mode: Ok\n"));

    return UWE_OK;
}

static result_t hw_mii_init(jeth_hw_t *hw)
{
    result_t rc = UWE_OK;
    uint16_t phy_tmp;

    DBG_V(DHOST_ETH, ("hw_mii_init: Enter\n"));

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_PHY_ID, 0, 0, 2,
        (uint8_t *)&phy_tmp);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_init: Read PHY ID failed %d\n", rc));

        return rc;
    }

    hw->phy_id = uw_letoh16(phy_tmp) >> 8;

    DBG_I(DHOST_ETH, ("hw_mii_init: PHY ID = %04X\n", hw->phy_id));

    DBG_V(DHOST_ETH, ("hw_mii_init: OK\n"));

    return UWE_OK;
}

static result_t hw_mii_reg_read(jeth_hw_t *hw, uint16_t reg, uint16_t *value)
{
    result_t rc;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_SW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_read: "
            "Set software MII operation failed %d\n", rc));

        return rc;
    }

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_MII_REG, hw->phy_id, reg, 2,
        (uint8_t *)value);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_read: Read MII register failed %d\n",
            rc));

        return rc;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_HW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_read: "
            "Set hardware MII operation failed %d\n", rc));

        return rc;
    }

    *value = uw_letoh16(*value);

    return UWE_OK;
}

static result_t hw_mii_reg_write(jeth_hw_t *hw, uint16_t reg, uint16_t value)
{
    result_t rc;

    value = uw_htole16(value);

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_SW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_write: "
            "Set software MII operation failed %d\n", rc));

        return rc;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_MII_REG, hw->phy_id, reg,
        2, (uint8_t *)&value);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_write: Write MII register failed %d\n",
            rc));

        return rc;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_HW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_mii_reg_write: "
            "Set hardware MII operation failed %d\n", rc));

        return rc;
    }

    return UWE_OK;
}

static void adapter_uninit(jeth_adapter_t *ad)
{
    if (!ad)
        return;

    if (ad->ad_priv)
    {
        jfree(ad->ad_priv);
        ad->ad_priv = NULL;
    }

    jeth_adapter_uninit(ad);
}

jeth_adapter_t *jeth_asix8817x_init(jeth_adapter_t *ad)
{
    jeth_adapter_asix8817x_t *ad8817x;

    ad8817x = (jeth_adapter_asix8817x_t *)jmalloc(
        sizeof(jeth_adapter_asix8817x_t), M_ZERO);

    if (!ad8817x)
        return NULL;

    ad = jeth_adapter_generic_init(ad);

    if (!ad)
    {
        jfree(ad8817x);
        return NULL;
    }

    ad->ad_priv = ad8817x;

    ad8817x->link_task = link_task;

    ad->vendor_info = vendors;
    ad->vendor_info_size = 1;

    ad->max_transfer_length = JASIX_MAX_TRANSFER_LENGTH;
    ad->interrupt_transfer_length = JASIX_INTERRUPT_TRANSFER_LENGTH;
    ad->mcast_list_size = JASIX_MCAST_LIST_SIZE;

    ad->uninit = adapter_uninit;

    ad->hw_attach = hw_attach;
    ad->hw_detach = hw_detach;
    ad->hw_resume = hw_resume;
    ad->hw_suspend = hw_suspend;
    ad->hw_get_mac_address = hw_get_mac_address;
    ad->hw_set_mcast_mode = hw_set_mcast_mode;
    ad->hw_mii_init = hw_mii_init;
    ad->hw_mii_reg_read = hw_mii_reg_read;
    ad->hw_mii_reg_write = hw_mii_reg_write;

    return ad;
}

result_t jeth_asix8817x_read_cmd(jeth_hw_t *hw, uint8_t cmd,
    uint16_t value, uint16_t index, uint16_t size, uint8_t *buffer)
{
    return hw->ad->usb_read_cmd(hw->usb, cmd, value, index, size,
        (void *)buffer, NULL);
}

result_t jeth_asix8817x_write_cmd(jeth_hw_t *hw, uint8_t cmd,
    uint16_t value, uint16_t index, uint16_t size, uint8_t *buffer)
{
    return hw->ad->usb_write_cmd(hw->usb, cmd, value, index, size,
        (void *)buffer);
}
