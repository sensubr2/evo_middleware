/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "../jeth_mii.h"
#include "jeth_asix88772.h"

#define JASIX88772_CMD_READ_ROM         0x0b
#define JASIX88772_CMD_READ_NODE_ID     0x13
#define JASIX88772_CMD_WRITE_NODE_ID    0x14

#define JASIX88772_RX_CONTROL_MODE_DEFAULT  0x8c
#define JASIX88772_IPG0_DEFAULT             0x15
#define JASIX88772_IPG1_DEFAULT             0x0c00
#define JASIX88772_IPG2_DEFAULT             0x0E
#define JASIX88772_MEDIUM_FULL_DUPLEX       0x0002
#define JASIX88772_MEDIUM_RESERVED          0x0004
#define JASIX88772_MEDIUM_RX_FC_ENABLE      0x0010
#define JASIX88772_MEDIUM_TX_FC_ENABLE      0x0020
#define JASIX88772_MEDIUM_PAUSE_FORMAT      0x0080
#define JASIX88772_MEDIUM_RX_ENABLE         0x0100
#define JASIX88772_MEDIUM_100MB             0x0200
#define JASIX88772_MEDIUM_DEFAULT           (JASIX88772_MEDIUM_FULL_DUPLEX  | \
                                             JASIX88772_MEDIUM_RX_FC_ENABLE | \
                                             JASIX88772_MEDIUM_TX_FC_ENABLE | \
                                             JASIX88772_MEDIUM_100MB        | \
                                             JASIX88772_MEDIUM_RESERVED     | \
                                             JASIX88772_MEDIUM_RX_ENABLE)
 
#define JASIX_SWRESET_CLEAR             0x00
#define JASIX_SWRESET_PRL               0x08
#define JASIX_SWRESET_IPRL              0x20
#define JASIX_SWRESET_IPPD              0x40

#define JASIX88772_VENDORS_COUNT        4

static jeth_vendor_info_t vendors[] = {
    { 0x13B1, 0x0018 },  /* LINKSYS  - USB200M    */
    { 0x0b95, 0x7720 },  /* ASIX     - 88772,     */
                         /* TRENDNET - TU2-ET100, */
                         /* WII                   */
    { 0x2001, 0x3c05 },  /* D-LINK - DUB-E100     */
    { 0x05ac, 0x1402 }   /* APPLE    - A1277      */
};

typedef struct {
    uint16_t    len;
    uint16_t    ilen;
} hw_frame_header_t;

static void link_task(void *data)
{
    jeth_hw_t *hw = (jeth_hw_t *)data;
    jeth_adapter_asix8817x_t *ad8817x;
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;
    uint16_t bmsr;
    bool_t link_status;
    
    DBG_V(DHOST_ETH, ("link_task: Enter (hw: 0x%p)\n", hw));

    if ((!hw->attached) || (!hw->up))
        return;

    ad8817x = (jeth_adapter_asix8817x_t *)hw->ad->ad_priv;

    hw->ad->hw_mii_reg_read(hw, MII_BMSR, &bmsr);

    link_status = (bmsr & BMSR_LSTATUS) ? 1 : 0;

    if (link_status == hw->connected)
        goto Reschedule;

    if (link_status)
    {
        uint16_t bmcr;
        bool_t speed_100;
        bool_t full_duplex;
        uint16_t medium_mode = JASIX88772_MEDIUM_DEFAULT;

        hw->ad->hw_mii_reg_read(hw, MII_BMCR, &bmcr);

        if ((bmcr & BMCR_ANENABLE) && (!(bmsr & BMSR_ANEGCOMPLETE)))
            goto Reschedule;

        speed_100 = (bmcr & BMCR_SPEED100) ? 1 : 0;
        full_duplex = (bmcr & BMCR_FULLDPLX) ? 1 : 0;

        DBG_I(DHOST_ETH, ("link_task: link up %d Mbps %s duplex\n",
            ((speed_100) ? 100 : 10), ((full_duplex) ? "full" : "half")));

        if (!speed_100)
            medium_mode &= ~(JASIX88772_MEDIUM_100MB);

        if (!full_duplex)
            medium_mode &= ~(JASIX88772_MEDIUM_FULL_DUPLEX);

        jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_MEDIUM_MODE, medium_mode,
            0, 0, NULL);

        jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL,
            JASIX88772_RX_CONTROL_MODE_DEFAULT, 0, 0, NULL);

        jeth_iface_link_up(hw->iface);

        hw->connected = 1;

        if (hw->ad->hw_rx)
            hw->ad->hw_rx(hw);
    }
    else
    {
        DBG_I(DHOST_ETH, ("link_task: link down\n"));

        jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL,
            0, 0, 0, NULL);

        hw->connected = 0;
        jeth_iface_link_down(hw->iface);
    }

Reschedule:

    jtask_schedule(hw8817x->link_task_handle,
        CONFIG_JHOST_ETH_LINK_POLL_INTERVAL, ad8817x->link_task, hw);

    DBG_V(DHOST_ETH, ("link_task: Ok\n"));
}

static void rx_task(void *data)
{
    jeth_hw_t *hw = (jeth_hw_t *)data;
    mem_desc_h buffer;
    uint32_t length;
    uint32_t actlen;
    uint8_t *buff_to_process;

    DBG_V(DHOST_ETH, ("rx_task: Enter, ctx = 0x%08X\n", data));

    if (!hw)
    {
        DBG_E(DHOST_ETH, ("rx_task: hw is NULL\n"));
        return;
    }

    buffer = hw->rx_ctx->buffer;
    length = hw->rx_ctx->length;
    actlen = hw->rx_ctx->actlen;

    DBG_I(DHOST_ETH, ("rx_task: length = %lu, act_len = %lu\n", length,
        actlen));

    if (!hw->attached || !hw->up || !hw->connected)
        return;

    buff_to_process = (uint8_t *)buffer->vaddr;

    if (!buff_to_process)
    {
        DBG_E(DHOST_ETH, ("rx_task: Incorrect buffer received\n"));
        return;
    }

    while (actlen > sizeof(hw_frame_header_t))
    {
        hw_frame_header_t *hdr = (hw_frame_header_t *)buff_to_process;
        mem_desc_t out_buff;

        hdr->len = letoh16(hdr->len);
        hdr->ilen = letoh16(hdr->ilen);

        if (((hdr->len ^ hdr->ilen) != 0xffff) ||
            (hdr->len > actlen))
        {
            DBG_W(DHOST_ETH, ("rx_task: Incorrect header received, "
                "len %d, actlen %d\n", hdr->len, actlen));
            break;
        }

        if ((hdr->len % 2))
            hdr->len++;

        buff_to_process += sizeof(hw_frame_header_t);
        actlen -= sizeof(hw_frame_header_t);

        out_buff.vaddr = buff_to_process;

        jeth_iface_rx_complete(hw->iface, &out_buff, hdr->len);

        buff_to_process += hdr->len;
        actlen -= hdr->len;
    }

    hw->ad->hw_rx(hw);

    DBG_V(DHOST_ETH, ("rx_task: OK\n"));
}

static void rx_cb(jeth_hw_t *hw, result_t status, mem_desc_h buffer,
    uint32_t length, uint32_t actlen, void *priv)
{
    jeth_hw_asix8817x_t *hw8817x = (jeth_hw_asix8817x_t *)hw->priv;

    DBG_V(DHOST_ETH, ("rx_cb: Enter, length = %lu, act_len = %lu\n",
        length, actlen));

    if (!hw->attached || !hw->up || !hw->connected)
        return;

    if (status != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("rx_cb: Exited with status %d\n", status));
        return;
    }

    hw->rx_ctx->length = length;
    hw->rx_ctx->actlen = actlen;

    jtask_schedule(hw8817x->rx_task_handle, 0, rx_task, hw);

    DBG_V(DHOST_ETH, ("rx_cb: OK\n"));
}

static void tx_cb(jeth_hw_t *hw, result_t status, mem_desc_h buffer,
    uint32_t length, uint32_t actlen, void *priv)
{
    DBG_V(DHOST_ETH, ("tx_cb: Enter\n"));

    jeth_hw_generic_free_txrx_context((jeth_hw_generic_txrx_context_t *)priv);

    DBG_V(DHOST_ETH, ("tx_cb: OK\n"));
}

static result_t phy_select(jeth_hw_t *hw, uint16_t phy_id)
{
    result_t rc;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SW_PHY_SELECT,
        (phy_id == 0x10) ? 0x0001 : 0x0000, 0, 0, NULL);

    DBG_IF(rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("phy_select: Write JASIX_CMD_SW_PHY_SELECT "
            "failed %d\n", rc));
    }

    return rc;
}

static result_t sw_reset(jeth_hw_t *hw, uint16_t reset_flags)
{
    result_t rc;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SW_RESET, reset_flags, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("sw_reset: Write JASIX_CMD_SW_RESET failed %d\n",
            rc));

        return rc;
    }

    jdelay_ms(150);

    return UWE_OK;
}

static result_t hw_attach(jeth_adapter_t *ad, jeth_usb_t *usb, jeth_hw_t **hwh)
{
    result_t rc;
    jeth_hw_t *hw;
    uint16_t phy_id;
    uint16_t main_rst_flags;
    uint16_t reg;
    jeth_hw_asix8817x_t *hw8817x;
    jeth_adapter_asix8817x_t *ad8817x = (jeth_adapter_asix8817x_t *)ad->ad_priv;

    DBG_V(DHOST_ETH, ("hw_attach: Enter\n"));

    /* allocating hw8817x, note: free is in hw_detach in jeth_aix8817x.c */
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
        return UWE_NOMEM;
    }

    hw->ad = ad;
    hw->usb = usb;
    hw->priv = hw8817x;

    *hwh = hw;

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_GPIO, 0x00b0, 0, 0,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write JASIX_CMD_WRITE_GPIOS failed %d\n",
            rc));

        rc = UWE_NOMEM;
        goto Error;
    }

    jdelay_ms(5);

    rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_PHY_ID, 0, 0, 2,
        (uint8_t *)&phy_id);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Read PHY ID failed %d\n", rc));

        goto Error;
    }

    phy_id = uw_letoh16(phy_id) >> 8;

    DBG_I(DHOST_ETH, ("hw_attach: PHY ID = %04X\n", phy_id));

    rc = phy_select(hw, phy_id);

    if (rc != UWE_OK)
        goto Error;

    /* Asix 88772 has 2 version of chip with different initializations */
    /* phy_id points to which initializations will be selected         */
    /* (for phy_id 0x10 or others)                                     */

    main_rst_flags = JASIX_SWRESET_IPPD |
        ((phy_id == 0x10) ? 0 : JASIX_SWRESET_PRL);

    rc = sw_reset(hw, main_rst_flags);

    if (rc != UWE_OK)
        goto Error;

    if (phy_id == 0x10)
    {
        rc = sw_reset(hw, JASIX_SWRESET_CLEAR);

        if (rc != UWE_OK)
            goto Error;

        rc = sw_reset(hw, JASIX_SWRESET_IPRL | JASIX_SWRESET_PRL);

        if (rc != UWE_OK)
            goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_RX_CTL, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write RX_CTRL failed %d\n", rc));

        goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_SW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write JASIX_CMD_SET_SW_MII failed %d\n",
            rc));

        goto Error;
    }

    if (phy_id == 0x10)
    {
        rc = jeth_asix8817x_read_cmd(hw, JASIX_CMD_READ_MII_REG, 0x0010, 2, 2,
            (uint8_t *)&reg);

        if (rc != UWE_OK)
        {
            DBG_E(DHOST_ETH, ("hw_attach: Read JASIX_CMD_READ_MII_REG "
                "failed %d\n", rc));

            goto Error;
        }

        reg = letoh16(reg);

        DBG_I(DHOST_ETH, ("hw_attach: reg = %04X\n", reg));

        if (reg != 0x003b)
        {
            DBG_E(DHOST_ETH, ("hw_attach: Incorrect phy reg value %04X, "
                "must be 003B\n", reg));
            
            rc = UWE_INVAL;
            goto Error;
        }

        rc = sw_reset(hw, JASIX_SWRESET_PRL);

        if (rc != UWE_OK)
            goto Error;

        rc = sw_reset(hw, JASIX_SWRESET_IPRL | JASIX_SWRESET_PRL);

        if (rc != UWE_OK)
            goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_MEDIUM_MODE,
        JASIX88772_MEDIUM_DEFAULT, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write JASIX_CMD_WRITE_MEDIUM_MODE "
            "failed %d\n", rc));

        goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_WRITE_IPG0,
        JASIX88772_IPG0_DEFAULT | JASIX88772_IPG1_DEFAULT,
         JASIX88772_IPG2_DEFAULT, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write JASIX_CMD_WRITE_IPG0 failed %d\n",
            rc));

        goto Error;
    }

    rc = jeth_asix8817x_write_cmd(hw, JASIX_CMD_SET_HW_MII, 0, 0, 0, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Write JASIX_CMD_SET_HW_MII failed %d\n",
            rc));

        goto Error;
    }
        
    rc = jeth_hw_generic_attach(ad, usb, hwh);

    if (rc != UWE_OK)
        goto Error;

    hw->rx_ctx->cb = rx_cb;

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

    rc = jtask_init(&hw8817x->rx_task_handle, TASK_CLASS_DRIVER);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_attach: Init task failed %d\n", rc));
        goto Error;
    }

    DBG_V(DHOST_ETH, ("hw_attach: OK\n"));

    return UWE_OK;

Error:

    if (ad->hw_detach)
        ad->hw_detach(hw);

    *hwh = NULL;

    DBG_V(DHOST_ETH, ("hw_attach: Error (%d)\n", rc));

    return rc;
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

    hw->rx_ctx->cb = rx_cb;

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

    rc = jeth_hw_generic_suspend(hw);

    if (rc != UWE_OK)
        return rc;

    DBG_V(DHOST_ETH, ("hw_suspend: OK\n"));

    return UWE_OK;
}

static result_t hw_get_mac_address(jeth_hw_t *hw, uint8_t *mac_address)
{
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("hw_get_mac_address: Enter\n"));

    rc = jeth_asix8817x_read_cmd(hw, JASIX88772_CMD_READ_NODE_ID, 0, 0,
        MAC_ADDR_LEN, mac_address);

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

static result_t hw_set_mac_address(jeth_hw_t *hw, uint8_t *mac_address)
{
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("hw_set_mac_address: Enter\n"));

    DBG_I(DHOST_ETH, ("hw_set_mac_address: "
        "MAC = %02X:%02X:%02X:%02X:%02X:%02X\n",
        mac_address[0], mac_address[1], mac_address[2],
        mac_address[3], mac_address[4], mac_address[5]));

    rc = jeth_asix8817x_write_cmd(hw, JASIX88772_CMD_WRITE_NODE_ID, 0, 0,
        MAC_ADDR_LEN, mac_address);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_set_mac_address: Write MAC Address failed %d\n",
            rc));

        return rc;
    }

    DBG_V(DHOST_ETH, ("hw_set_mac_address: Ok\n"));

    return UWE_OK;
}

static result_t hw_tx(jeth_hw_t *hw, mem_desc_h data, uint32_t length,
    void *priv)
{
    result_t rc;
    jeth_hw_generic_txrx_context_t *tx_ctx;
    uint8_t *out_buff;
    uint32_t pad_bytes = 0xffff0000;
    hw_frame_header_t hdr;

    DBG_V(DHOST_ETH, ("hw_tx: Enter size = %d\n", length));

    if ((!data) || (!data->vaddr) || (length < 14))
    {
        rc = UWE_INVAL;
        goto Exit;
    }

    if ((!hw) ||(!hw->ad->usb_send_data))
    {
        rc = UWE_INVAL;
        goto Exit;
    }

    if ((!hw->attached) || (!hw->up) || (!hw->connected))
    {
        rc = UWE_NODEV;
        goto Exit;
    }
    
    rc = jeth_hw_generic_alloc_txrx_context(hw, &tx_ctx);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("hw_tx: Can not allocate tx context\n"));
        goto Exit;
    }

    out_buff = (uint8_t *)tx_ctx->buffer->vaddr;

    hdr.len = (uint16_t)length;
    hdr.ilen = hdr.len ^ 0xffff;

    hdr.len = htole16(hdr.len);
    hdr.ilen = htole16(hdr.ilen);

    j_memcpy(out_buff, &hdr, sizeof(hdr));
    j_memcpy(&out_buff[sizeof(hdr)], data->vaddr, length);

    length += sizeof(hdr);

    if (!(length % 512))
    {
        j_memcpy(&out_buff[length], &pad_bytes, sizeof(pad_bytes));
        length += sizeof(pad_bytes);
    }

    rc = hw->ad->usb_send_data(hw->usb, tx_ctx->buffer, length, (void *)tx_ctx,
        tx_cb);

    if ((rc != UWE_OK) && (rc != UWE_INPROGRESS))
    {
        jeth_hw_generic_free_txrx_context(tx_ctx);
        goto Exit;
    }

    rc = UWE_OK;
    
Exit:

    jeth_iface_tx_complete(hw->iface, data, priv);

    DBG_V(DHOST_ETH, ("jeth_hw_generic_tx: Done %d\n", rc));

    return UWE_OK;
}

jeth_adapter_t *jeth_asix88772_init(jeth_adapter_t *ad)
{
    jeth_adapter_asix8817x_t *ad8817x;

    ad = jeth_asix8817x_init(ad);

    if (!ad)
    {
        DBG_E(DHOST_ETH, ("jeth_asix88772_init: No memory\n"));
        return NULL;
    }

    ad8817x = (jeth_adapter_asix8817x_t *)ad->ad_priv;

    ad8817x->link_task = link_task;

    ad->vendor_info = vendors;
    ad->vendor_info_size = JASIX88772_VENDORS_COUNT;

    ad->hw_attach = hw_attach;
    ad->hw_resume = hw_resume;
    ad->hw_suspend = hw_suspend;
    ad->hw_get_mac_address = hw_get_mac_address;
    ad->hw_set_mac_address = hw_set_mac_address;

    ad->hw_tx = hw_tx;

    return ad;
}
