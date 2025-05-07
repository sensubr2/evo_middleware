/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_tkip.h"
#include "jrt_usb.h"
#include "jrt_reg_access.h"
#include "jrt_adapter.h"
#include "jrt_mlme.h"
#include "jwifi_arcfour.h"
#include "jwifi_wpa.h"
#include "jwifi_wep.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"
#include "jwifi_tx_data.h"

static uint8_t eapol[] = {0x88, 0x8e};
static uint8_t snap_802_1h[] = {0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00};
static uint8_t snap_bridge_tunnel[] = {0xaa, 0xaa, 0x03, 0x00, 0x00, 0xf8};
static uint8_t ipx[] = {0x81, 0x37};
static uint8_t apple_talk[] = {0x80, 0xf3};

static void tx_os_notify(jwifi_packet_t *packet)
{
    jrt_softc_t *sc;
    uwh_wifi_tx_h tx_h;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("tx_os_notify: Enter packet = %p\n", packet));

    if (!packet)
    {
        DBG_E(DHOST_WIFI, ("tx_os_notify: packet is NULL\n"));
        return;
    }

    sc = (jrt_softc_t *)packet->sc;

    if (!sc)
    {
        DBG_E(DHOST_WIFI, ("tx_os_notify: sc is NULL\n"));
        return;
    }

    if (packet->is_internal)
    {
        DBG_I(DHOST_WIFI, ("tx_os_notify: Finishing internal packet\n"));

        jfree(packet->data);

        goto Exit;
    }

    tx_h = (uwh_wifi_tx_h)packet->priv;
    status = packet->status;

    if (!os_cbs)
    {
        DBG_E(DHOST_WIFI, ("tx_os_notify: os handlers is NULL\n"));
        goto Exit;
    }

    if (!os_cbs->tx_complete)
    {
        DBG_E(DHOST_WIFI, ("tx_os_notify: os transmit handler is NULL\n"));
        goto Exit;
    }

    os_cbs->tx_complete(sc->os_ctx, tx_h, status);
    
Exit:
    
    jfree(packet);

    DBG_V(DHOST_WIFI, ("tx_os_notify: OK Status: %d\n", status));
}

static void tx_cb(jwifi_usb_txrx_context_t *usb_ctx)
{
    jrt_softc_t *sc = (jrt_softc_t *)usb_ctx->sc;

    DBG_V(DHOST_WIFI, ("tx_cb: Enter ctx = %p\n", usb_ctx));

    sc->keep_alive_round = 0;

    jwifi_usb_free_txrx_context(usb_ctx);

    DBG_V(DHOST_WIFI, ("tx_cb: OK\n"));
}

static bool_t check_dhcp_frame(jrt_softc_t *sc, jwifi_packet_t *packet)
{
    uint8_t *src;
    uint32_t src_len = 0;

    DBG_V(DHOST_WIFI, ("check_dhcp_frame: Enter\n"));
    
    src = packet->data;
    src_len = packet->len;

    if (src_len >= 13)
    {
        if ((src[12] == 0x08) && (src[13] == 0x06))
        {
            DBG_I(DHOST_WIFI, ("check_dhcp_frame: ARP packet\n"));
            return 1;
        }
    }

    if (src_len >= 37)
    {
        if ((src[35] == 0x43) && (src[37] == 0x44))
        {
            DBG_I(DHOST_WIFI, ("check_dhcp_frame: DHCP packet\n"));
            return 1;
        }
    }
    
    DBG_V(DHOST_WIFI, ("check_dhcp_frame: OK\n"));

    return 0;
}

static void send_rts_cts_frame(jrt_softc_t *sc, uint8_t *da,
    uint32_t next_mpdu_size, uint8_t tx_rate, uint8_t rts_rate,
    uint16_t ack_duration, uint8_t frame_gap, uint8_t type)
{
    jwifi_txd_t *txd;
    jwifi_rts_frame_t *rts_frame;
    uint32_t length = 0;
    uint32_t transfer_buffer_length = 0;
    jwifi_usb_txrx_context_t *usb_ctx;
    jwifi_tx_buffer_t *transfer_buffer;
    result_t rc;

    DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Enter\n"));

    if ((type != SUBTYPE_RTS) && ( type != SUBTYPE_CTS))
    {
        DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Error - Type not matched!\n"));
        return;
    }
    
    if ((type == SUBTYPE_RTS) && ((*da) & 0x01))
    {
        DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Not use RTS Frame to proect "
            "MCAST frame\n"));

        return;
    }

    rc = jwifi_usb_alloc_txrx_context(sc, sizeof(jwifi_tx_buffer_t), &usb_ctx,
        (void **)&transfer_buffer);

    if (rc)
    {
        DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Can not allocate usb "
            "context\n"));
        return;
    }
    
    txd = (jwifi_txd_t *)&transfer_buffer->tx_desc;

    rts_frame = (jwifi_rts_frame_t *)&transfer_buffer->tx_buff.rts_frame;

    j_memset(rts_frame, 0, sizeof(jwifi_rts_frame_t));

    __SF16((uint16_t *)&rts_frame->fc, JWIFI_FRAME_CONTROL_TYPE, BTYPE_CNTL);

    rts_frame->duration = (2 * sc->ad.port_cfg.dsifs) +
        jwifi_tx_calc_duration(sc, tx_rate, next_mpdu_size) + ack_duration;

    switch (type)
    {
    case SUBTYPE_RTS:
        DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Making RTS Frame\n"));

        __SF16((uint16_t *)&rts_frame->fc, JWIFI_FRAME_CONTROL_SUB_TYPE, 
            SUBTYPE_RTS);
        jwifi_mac_copy((uint8_t *)rts_frame->addr1, da);
        jwifi_mac_copy((uint8_t *)rts_frame->addr2, sc->mac_address);

        rts_frame->duration += 
            (sc->ad.port_cfg.dsifs + jwifi_tx_calc_duration(sc, rts_rate, 14));

        length = sizeof(jwifi_rts_frame_t);

        break;
    case SUBTYPE_CTS:
        DBG_E(DHOST_WIFI, ("send_rts_cts_frame: Making CTS Frame\n"));

        __SF16((uint16_t *)&rts_frame->fc, JWIFI_FRAME_CONTROL_SUB_TYPE, 
            SUBTYPE_CTS);
        jwifi_mac_copy((uint8_t *)rts_frame->addr1, sc->mac_address);

        length = 10;

        break;
    }

    jwifi_tx_write_descriptor(sc, txd, CIPHER_NONE, 0, 0, 0, 1, 0,
        SHORT_RETRY, frame_gap, rts_rate, length, 0, 0);            

    transfer_buffer_length = sizeof(jwifi_txd_t) + length;
    
    if ((transfer_buffer_length % 2) == 1)
        transfer_buffer_length ++;
   
    usb_ctx->size = transfer_buffer_length;
    usb_ctx->priv = NULL;
    usb_ctx->cb = &tx_cb;

    jwifi_usb_bulk_send(usb_ctx);

    DBG_E(DHOST_WIFI, ("send_rts_cts_frame: OK\n"));
}

#define INC_TX_TSC(_tsc)         \
    do {                         \
        int_t i=0;               \
        while (++_tsc[i] == 0x0) \
        {                        \
            i ++;                \
            if (i == 6)          \
            {                    \
                break;           \
            }                    \
        }                        \
    } while (0)

static result_t hard_transmit(jrt_softc_t *sc, jwifi_packet_t *packet, 
    uint8_t number_required)
{
    uint32_t length_qos_pad = 0;
    uint32_t bytes_copied;
    uint32_t tx_size;
    uint32_t free_mpdu_size;
    uint32_t src_remaining_bytes;
    uint16_t protocol;
    uint8_t frame_gap;
    jwifi_header_802_11_t hdr_802_11;
    jwifi_header_802_11_t *p_hdr_802_11;        
    uint8_t *dest;
    jwifi_txd_t *txd;
    bool_t start_of_frame;
    bool_t eapol_frame;
    uint32_t transfer_buffer_length;
    uint16_t ack_duration = 0;
    uint16_t encryption_overhead = 0;
    uint8_t cipher_alg;
    bool_t ack_required;
    uint8_t retry_mode = SHORT_RETRY;
    uint8_t mpdu_required;
    uint8_t rts_required;
    uint8_t tx_rate;            
    uint8_t *src_buff = NULL;
    uint32_t src_buff_len;
    uint8_t *extra_llc_snap_encap = NULL;
    uint8_t key_idx = 0xff;
    uint8_t *wireless_packet;
    uint32_t next_mpdu_size;
    bool_t rts_cts_frame = 0;
    uint16_t word0;
    jwifi_encryption_t cipher;
    jwifi_security_context_t *sec_ctx = &sc->sec_ctx;
    jwifi_cipher_key_t *key;
    bool_t mic_frag;
    uint32_t iv16;
    uint32_t iv32;

    DBG_V(DHOST_WIFI, ("hard_transmit: Enter\n"));

    tx_rate = packet->tx_rate;
    mpdu_required = packet->fragments;
    rts_required = packet->rts;

    src_buff = packet->data;
    src_buff_len = packet->len;

    if (src_buff == NULL)
    {
        DBG_E(DHOST_WIFI, ("hard_transmit: Error - src_buff == NULL\n"));
        return UWE_INVAL;
    }
    
    if (src_buff_len < 14)
    {
        DBG_E(DHOST_WIFI, ("hard_transmit: Error - Buffer error\n"));
        return UWE_INVAL;
    }

    /* If DHCP datagram or ARP datagram , we need to send it as Low rates. */
    if (sc->link.channel <= 14)
    {
        if ((tx_rate != RATE_1) && check_dhcp_frame(sc, packet))
            tx_rate = RATE_1;
    }
    else if ((tx_rate != RATE_6) && check_dhcp_frame(sc, packet))
    {
        tx_rate = RATE_6;
    }

    /* STEP 0.1 Add 802.1x protocol check. */
    if (!j_memcmp(eapol, src_buff + 12, 2))
        eapol_frame = 1;
    else
        eapol_frame = 0;

    if ((sec_ctx->auth_mode != JWIFI_AUTH_MODE_OPEN) && (!eapol_frame) && 
        (!sec_ctx->ready))
    {
        DBG_W(DHOST_WIFI, ("hard_transmit: authentification not done\n"));
        return UWE_PERM;
    }

    if (*src_buff & 0x01) /* Multicast or Broadcast */
    {
        ack_required = 0;
        cipher = sec_ctx->group_cipher;
    }
    else
    {
        ack_required = 1;
        cipher = sec_ctx->pair_cipher;
    }
    
    if (sc->ad.port_cfg.enable_tx_burst && (sc->ad.sequence & 0x7))
        frame_gap = IFS_SIFS;  
    else
        frame_gap = IFS_BACKOFF;

    protocol = *(src_buff + 12) * 256 + *(src_buff + 13);
    
    if (protocol > 1500)
    {
        extra_llc_snap_encap = snap_802_1h;
        
        if (!j_memcmp(ipx, src_buff + 12, 2) || 
            !j_memcmp(apple_talk, src_buff + 12, 2))
        {
            extra_llc_snap_encap = snap_bridge_tunnel;
        }
    }
    else
    {
        extra_llc_snap_encap = NULL;
    }

    /* STEP 2. MAKE A COMMON 802.11 HEADER SHARED BY ENTIRE FRAGMENT BURST. */
    sc->ad.sequence = ((sc->ad.sequence) + 1) & (MAX_SEQ_NUMBER);
    
    j_memset(&hdr_802_11, 0, sizeof(jwifi_header_802_11_t));

    jwifi_mac_copy((uint8_t *)hdr_802_11.addr1, sc->link.bssid);
    jwifi_mac_copy((uint8_t *)hdr_802_11.addr3, src_buff);
    jwifi_mac_copy((uint8_t *)hdr_802_11.addr2, sc->mac_address);
    word0 = hdr_802_11.word0;
    __SF16(&word0, JWIFI_HEADER_802_11_SEQUENCE, sc->ad.sequence);
    hdr_802_11.word0 = word0;
    __SF16((uint16_t *)&hdr_802_11.fc, JWIFI_FRAME_CONTROL_TO_DS, 1);
    __SF16((uint16_t *)&hdr_802_11.fc, JWIFI_FRAME_CONTROL_TYPE, BTYPE_DATA);
    __SF16((uint16_t *)&hdr_802_11.fc, JWIFI_FRAME_CONTROL_PWR_MGMT, 0);

    cipher_alg = CIPHER_NONE;
    key_idx = 0xff;

    if (eapol_frame)
    {
        if ((sec_ctx->shared_key[0].cipher_alg) &&
            (sec_ctx->shared_key[0].key_len))
        {
            cipher_alg = sec_ctx->shared_key[0].cipher_alg;
            key_idx = 0;
        }
    }
    else
    {
        switch (cipher)
        {
        case JWIFI_ENCRYPTION_WEP:
            key_idx = sec_ctx->default_key_id;
            break;
        case JWIFI_ENCRYPTION_TKIP:
        case JWIFI_ENCRYPTION_AES:
            key_idx = sec_ctx->default_key_id;

            if (hdr_802_11.addr1[0] & 0x01)
                break;

            if (sec_ctx->shared_key[0].key_len)
                key_idx = 0;

            break;
        default:
            key_idx = 0xff;
            break;
        }
    }

    if (key_idx != 0xff)
    {
        __SF16((uint16_t *)&hdr_802_11.fc, JWIFI_FRAME_CONTROL_WEP, 1);
        cipher_alg = sec_ctx->shared_key[key_idx].cipher_alg;
        key = &sec_ctx->shared_key[key_idx];
    }

    if ((mpdu_required > 1) && (cipher_alg == JWIFI_CIPHER_ALG_TKIP))
    {
        packet->len += 8;
        cipher_alg = JWIFI_CIPHER_ALG_TKIP_NO_MIC;
    }

    /* STEP 4. Make RTS frame or CTS-to-self frame if required */
    switch (cipher_alg)
    {
    case JWIFI_CIPHER_ALG_WEP64:
    case JWIFI_CIPHER_ALG_WEP128:
        encryption_overhead = 8;
        break;
    case JWIFI_CIPHER_ALG_TKIP_NO_MIC:
        encryption_overhead = 12;
        break;
    case JWIFI_CIPHER_ALG_TKIP:
        encryption_overhead = 20;
        break;
    case JWIFI_CIPHER_ALG_AES:
        encryption_overhead = 16;
        break;
    default:
        encryption_overhead = 0;
        break;
    }

    ack_duration = jwifi_tx_calc_duration(sc, 
        sc->ad.port_cfg.expected_ack_rate[tx_rate], 14);

    if (mpdu_required > 1)
    {
        next_mpdu_size = sc->ad.port_cfg.fragment_threshold;
    }
    else
    {
        next_mpdu_size = packet->len + LENGTH_802_11 + LENGTH_CRC - 
            LENGTH_802_3;
        
        if (extra_llc_snap_encap)
            next_mpdu_size += LENGTH_802_1_H;
    }

    if (rts_required)
    {
        send_rts_cts_frame(sc, (uint8_t *)hdr_802_11.addr1,
            next_mpdu_size + encryption_overhead, tx_rate,
            sc->ad.port_cfg.rts_rate, ack_duration, frame_gap,
            SUBTYPE_RTS);

        retry_mode = LONG_RETRY;
        frame_gap = IFS_SIFS;
        rts_cts_frame = 1;

        if (rts_required)
            number_required --;
    }

    /*
     * STEP 5. START MAKING MPDU(s)
     *          Start Copy Ndis Packet into Ring buffer.
     *          For frame required more than one ring buffer (fragment),
     *          all ring buffers have to be filled before kicking start tx bit.
     *          Make sure TX ring resource won't be used by other threads
     */
    
    src_remaining_bytes = packet->len - LENGTH_802_3;
    src_buff_len -= LENGTH_802_3;

    start_of_frame = 1;
    mic_frag = 0;

    /* Start Copy Ndis Packet into Ring buffer.
     * For frame required more than one ring buffer (fragment),
     * all ring buffers have to be filled before kicking start tx bit. */
    
    do
    {
        result_t rc;
        jwifi_usb_txrx_context_t *usb_ctx;
        jwifi_tx_buffer_t *transfer_buffer;

        /* STEP 5.1 Get the Tx Ring descriptor & Dma Buffer address */

        rc = jwifi_usb_alloc_txrx_context(sc, sizeof(jwifi_tx_buffer_t),
            &usb_ctx, (void **)&transfer_buffer);

        if (rc)
        {
            DBG_E(DHOST_WIFI, ("hard_transmit: Can not allocate usb "
                "context\n"));
            return rc;
        }
        
        txd  = (jwifi_txd_t *)&transfer_buffer->tx_desc;
        
        j_memset(txd, 0, sizeof(jwifi_txd_t));
        
        wireless_packet = transfer_buffer->tx_buff.wireless_packet;

        /* STEP 5.2 Pup IVOFFSET, IV, EIV into TXD */

        __SF32(&txd->word1, JWIFI_TXD_IV_OFFSET, LENGTH_802_11);

        switch (cipher_alg)
        {
        case JWIFI_CIPHER_ALG_WEP64:
        case JWIFI_CIPHER_ALG_WEP128:
            {
                uint8_t *p;
                jwifi_wep_t *wep = (jwifi_wep_t *)sc->wep;
                
                p = (uint8_t *)&txd->iv;
                
                *p = jwifi_wep_random_byte(wep);
                *(p + 1) = jwifi_wep_random_byte(wep);
                *(p + 2) = jwifi_wep_random_byte(wep);
                
                *(p + 3) = (key_idx << 6);

                break;
            }
        case JWIFI_CIPHER_ALG_TKIP:
        case JWIFI_CIPHER_ALG_TKIP_NO_MIC:
            jwifi_tkip_init(key_idx, key->tx_tsc, &iv16, &iv32);

            j_memcpy(&txd->iv, &iv16, 4);
            j_memcpy(&txd->eiv, &iv32, 4);

            INC_TX_TSC(key->tx_tsc);

            break;
        case JWIFI_CIPHER_ALG_AES:
            {
                uint8_t *p;
                
                p = (uint8_t *)&iv16;
                
                *p = key->tx_tsc[0];
                *(p + 1) = key->tx_tsc[1];
                *(p + 2) = 0;
                *(p + 3) = (sec_ctx->default_key_id << 6) | 0x20;
                
                j_memcpy(&iv32, &key->tx_tsc[2], sizeof(uint32_t));

                j_memcpy(&txd->iv, &iv16, 4);
                j_memcpy(&txd->eiv, &iv32, 4);
                
                INC_TX_TSC(key->tx_tsc);

                break;
            }
        }

        /* STEP 5.3 COPY 802.11 HEADER INTO 1ST DMA BUFFER */
        
        dest = wireless_packet;
        j_memcpy(dest, &hdr_802_11, sizeof(hdr_802_11));
        dest += sizeof(hdr_802_11);

        /* Fragmentation is not allowed on multicast & broadcast
         *  So, we need to used the MAX_FRAG_THRESHOLD instead of
         *  sc->ad.port_cfg.fragment_threshold
         *  otherwise if packet->len > sc->ad.port_cfg.fragment_threshold then
         *  packet will be fragment on multicast & broadcast.
         *  
         *  mpdu_required equals to 1 means this could be Aggretaion case.*/

        if ((hdr_802_11.addr1[0] & 0x01) || mpdu_required == 1)
        {
            free_mpdu_size = MAX_FRAG_THRESHOLD - sizeof(hdr_802_11) - 
                LENGTH_CRC;
        }
        else
        {
            free_mpdu_size = sc->ad.port_cfg.fragment_threshold - 
                sizeof(hdr_802_11) - LENGTH_CRC;
        }

        /*
         * STEP 5.4 COPY LLC/SNAP, CKIP MIC INTO 1ST DMA BUFFER ONLY WHEN THIS
         * MPDU IS THE 1ST OR ONLY FRAGMENT
         */

        if (!__GF16(hdr_802_11.word0, JWIFI_HEADER_802_11_FRAG))
        {
            if (extra_llc_snap_encap)
            {
                if ((cipher_alg == JWIFI_CIPHER_ALG_TKIP_NO_MIC) && (key))
                {
                    DBG_E(DHOST_WIFI, ("hard_transmit: need to calc mic "
                        "value\n"));
                }
                    
                j_memcpy(dest, extra_llc_snap_encap, 6);
                dest += 6;
                
                j_memcpy(dest, src_buff + 12, 2);
                dest += 2;
                
                src_buff += LENGTH_802_3;
                free_mpdu_size -= LENGTH_802_1_H;
            }
            else
            {
                if ((cipher_alg == JWIFI_CIPHER_ALG_TKIP_NO_MIC) && (key))
                {
                    DBG_E(DHOST_WIFI, ("hard_transmit: need to calc mic "
                        "value\n"));
                }
                
                src_buff += LENGTH_802_3;
            }
        }

        bytes_copied = 0;

        if (src_buff_len >= free_mpdu_size)
        {
            j_memcpy(dest, src_buff, free_mpdu_size);

            bytes_copied += free_mpdu_size;
            src_buff += free_mpdu_size;
            dest += free_mpdu_size;
            src_buff_len -= free_mpdu_size;
        }
        else
        {
            j_memcpy(dest, src_buff, src_buff_len);

            bytes_copied += src_buff_len;
            dest += src_buff_len;
            free_mpdu_size -= src_buff_len;

            if ((cipher_alg == JWIFI_CIPHER_ALG_TKIP_NO_MIC) &&
                (!mic_frag) &&
                (key))
            {
                DBG_E(DHOST_WIFI, ("hard_transmit: SET MIC Value !!!\n"));
            }
        }

        if ((start_of_frame) && (extra_llc_snap_encap))
        {
            tx_size = bytes_copied + LENGTH_802_11 + LENGTH_802_1_H + 
                length_qos_pad;
        }
        else
        {
            tx_size = bytes_copied + LENGTH_802_11 + length_qos_pad;
        }

        src_remaining_bytes -= bytes_copied;

        /* STEP 5.6 MODIFY MORE_FRAGMENT BIT & DURATION FIELD. WRITE TXD */
        p_hdr_802_11 = (jwifi_header_802_11_t *)wireless_packet;
        
        if (src_remaining_bytes > 0)
        {
            uint32_t next_mpdu_size;

            __SF16((uint16_t *)&p_hdr_802_11->fc, JWIFI_FRAME_CONTROL_MORE_FRAG,
                1);
            
            next_mpdu_size = MIN((uint32_t)src_remaining_bytes,
                    (uint32_t)sc->ad.port_cfg.fragment_threshold);

            if (next_mpdu_size < sc->ad.port_cfg.fragment_threshold)
            {
                p_hdr_802_11->duration = (3 * sc->ad.port_cfg.dsifs) + 
                    (2 * ack_duration) + jwifi_tx_calc_duration(sc, tx_rate,
                        next_mpdu_size + encryption_overhead +
                        LENGTH_802_11 + LENGTH_CRC);
            }
            else
            {
                p_hdr_802_11->duration = (3 * sc->ad.port_cfg.dsifs) + 
                    (2 * ack_duration) + jwifi_tx_calc_duration(sc, tx_rate,
                        next_mpdu_size + encryption_overhead);
            }

            jwifi_tx_write_descriptor(sc, txd, cipher_alg, 0, key_idx,
            ack_required, 1, 0, retry_mode, frame_gap, tx_rate, 
            tx_size, 0, rts_cts_frame);

            frame_gap = IFS_SIFS;

            word0 = hdr_802_11.word0;
            __IF16(&word0, JWIFI_HEADER_802_11_FRAG, 1);
            hdr_802_11.word0 = word0;
        }
        else
        {
            __SF16((uint16_t *)&p_hdr_802_11->fc, JWIFI_FRAME_CONTROL_MORE_FRAG,
                0);
            
            if (p_hdr_802_11->addr1[0] & 0x01)
                p_hdr_802_11->duration = 0;
            else
                p_hdr_802_11->duration = sc->ad.port_cfg.dsifs + ack_duration;

            if ((eapol_frame) && (tx_rate > RATE_6))
                tx_rate = RATE_6;

            jwifi_tx_write_descriptor(sc, txd, cipher_alg, 0, key_idx,
                ack_required, 0, 0, retry_mode, frame_gap, tx_rate, 
                tx_size, 0, rts_cts_frame);
        }

        jwifi_tx_txd_h2le(txd);
        jwifi_tx_header_802_11_h2le(p_hdr_802_11);

        transfer_buffer_length = tx_size + sizeof(jwifi_txd_t);

        if ((transfer_buffer_length % 4) == 1)
            transfer_buffer_length += 3;
        else if ((transfer_buffer_length % 4) == 2)
            transfer_buffer_length += 2;
        else if ((transfer_buffer_length % 4) == 3)
            transfer_buffer_length += 1;

        start_of_frame = 0;
        number_required --;

        usb_ctx->size = transfer_buffer_length;
        usb_ctx->priv = NULL;
        usb_ctx->cb = &tx_cb;

        jwifi_usb_bulk_send(usb_ctx);
    } while (number_required > 0);

    DBG_V(DHOST_WIFI, ("hard_transmit: OK\n"));

    return UWE_OK;
}

void jwifi_tx_data_send(jrt_softc_t *sc, jwifi_packet_t *packet)
{
    uint8_t *src_buf = packet->data;
    uint32_t allow_frag_size;
    uint8_t number_of_frag;
    uint8_t rts_required;
    uint8_t fragment_required;

    DBG_V(DHOST_WIFI, ("jwifi_tx_data_send: Enter size = %d\n", packet->len));

    if (!packet->data)
    {
        packet->status = UWE_INVAL;
        goto Exit;
    }

    if ((!sc->dev_attached) || (!sc->dev_up))
    {
        packet->status = UWE_NODEV;
        goto Exit;
    }
    
    if (!sc->connected)
    {
        packet->status = UWE_NODEV;
        goto Exit;
    }

    if (sc->scanning)
    {
        packet->status = UWE_BUSY;
        goto Exit;
    }
    
    /* Check for multicast or broadcast (First byte of DA) */
    if ((*src_buf & 0x01))
    {
        number_of_frag = 1;
    }
    else
    {
        allow_frag_size = sc->ad.port_cfg.fragment_threshold - LENGTH_802_11 - 
            LENGTH_CRC;

        number_of_frag = ((packet->len - LENGTH_802_3 + LENGTH_802_1_H) / 
                allow_frag_size) + 1;

        if (!((packet->len - LENGTH_802_3 + LENGTH_802_1_H) % allow_frag_size))
            number_of_frag --;
    }

    packet->fragments = number_of_frag;

    if (number_of_frag > 1)
    {
        rts_required = (sc->ad.port_cfg.fragment_threshold > 
                sc->ad.port_cfg.rts_threshold) ? 1 : 0;
    }
    else
    {
        rts_required = (packet->len > sc->ad.port_cfg.rts_threshold) ? 1 : 0;
    }

    packet->rts = rts_required;
    packet->tx_rate = sc->ad.port_cfg.tx_rate;

    fragment_required = packet->fragments + packet->rts;
    
    packet->status = hard_transmit(sc, packet, fragment_required);
    
Exit:

    tx_os_notify(packet);

    DBG_V(DHOST_WIFI, ("jwifi_tx_data_send: OK\n"));
}

void jwifi_tx_data_send_null_frame(jrt_softc_t *sc, uint8_t tx_rate)
{
    jwifi_txd_t *txd;
    jwifi_header_802_11_t *null_frame;
    uint32_t length = sizeof(jwifi_header_802_11_t);
    uint32_t transfer_buffer_length = 0;
    jwifi_usb_txrx_context_t *usb_ctx;
    jwifi_tx_buffer_t *transfer_buffer;
    result_t rc;

    DBG_V(DHOST_WIFI, ("jwifi_tx_data_send_null_frame: Enter\n"));

    rc = jwifi_usb_alloc_txrx_context(sc, sizeof(jwifi_tx_buffer_t), &usb_ctx,
        (void **)&transfer_buffer);

    if (rc)
    {
        DBG_E(DHOST_WIFI, ("jwifi_tx_data_send_null_frame: Can not allocate usb "
            "context\n"));
        return;
    }
    
    txd = (jwifi_txd_t *)&transfer_buffer->tx_desc;
    j_memset(txd, 0, sizeof(jwifi_txd_t));

    null_frame = (jwifi_header_802_11_t *)&transfer_buffer->tx_buff.null_frame;
    j_memset(null_frame, 0, sizeof(jwifi_header_802_11_t));

    jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_NULL_FUNC, 1, sc->link.bssid,
        sc->link.bssid, null_frame);

    null_frame->duration = jwifi_tx_calc_duration(sc, tx_rate, 14);

    __SF16((uint16_t *)&null_frame->fc, JWIFI_FRAME_CONTROL_TYPE, BTYPE_DATA);

    jwifi_tx_write_descriptor(sc, txd, CIPHER_NONE, 0, 0, 0, 0, 0,
        SHORT_RETRY, IFS_BACKOFF, tx_rate, length, 0, 0);

    jwifi_tx_txd_h2le(txd);
    jwifi_tx_header_802_11_h2le(null_frame);

    transfer_buffer_length = length + sizeof(jwifi_txd_t);

    if ((transfer_buffer_length % 2) == 1)
        transfer_buffer_length++;

    usb_ctx->size = transfer_buffer_length;
    usb_ctx->priv = NULL;
    usb_ctx->cb = tx_cb;

    jwifi_usb_bulk_send(usb_ctx);

    DBG_V(DHOST_WIFI, ("jwifi_tx_data_send_null_frame: OK\n"));
}
