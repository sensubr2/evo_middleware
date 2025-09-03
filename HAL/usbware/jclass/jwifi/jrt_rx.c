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
#include "jrt_adapter.h"
#include "jrt_mlme.h"
#include "jrt_rx.h"
#include "jrt_mlme.h"
#include "jwifi_arcfour.h"
#include "jwifi_wpa.h"

#define MAX_AGGREGATION_SIZE	4096

static uint8_t eapol[] = {0x88, 0x8e};
static uint8_t snap_802_1h[] = {0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00};
static uint8_t snap_bridge_tunnel[] = {0xaa, 0xaa, 0x03, 0x00, 0x00, 0xf8};
static uint8_t ipx[] = {0x81, 0x37};
static uint8_t apple_talk[] = {0x80, 0xf3};

static uint8_t eapol_llc_snap[]= {
    0xaa, 0xaa, 0x03, 0x00,
    0x00, 0x00, 0x88, 0x8e 
};

static char *cipher_name[] = {
    "none", "wep64", "wep128",
    "TKIP", "AES", "CKIP64", "CKIP128" 
};

static void make_802_3_header(uint8_t *hdr_802_3,
    uint8_t *mac1, uint8_t *mac2, uint8_t *type)
{
    j_memcpy(hdr_802_3, mac1, MAC_ADDR_LEN);
    j_memcpy((hdr_802_3 + MAC_ADDR_LEN), mac2, MAC_ADDR_LEN);
    j_memcpy((hdr_802_3 + MAC_ADDR_LEN * 2), type, LENGTH_802_3_TYPE);
}

static void convert_to_802_3(uint8_t *hdr_802_3, uint8_t *da, uint8_t *sa,
    uint8_t **data, uint16_t *data_size, uint8_t **removed_llc_snap)
{
    uint8_t llc_len[2];
    uint8_t *proto = *data + 6;

    *removed_llc_snap = NULL;

    if (j_memcmp(snap_802_1h, *data, 6) && 
	j_memcmp(snap_bridge_tunnel, *data, 6))
    {
	llc_len[0] = (uint8_t)(*data_size / 256);
	llc_len[1] = (uint8_t)(*data_size % 256);
	make_802_3_header(hdr_802_3, da, sa, llc_len);

	return;
    }

    if ((!j_memcmp(ipx, proto, 2) || !j_memcmp(apple_talk, proto, 2)) &&
	!j_memcmp(snap_802_1h, *data, 6))
    {
	llc_len[0] = (uint8_t)(*data_size / 256);
	llc_len[1] = (uint8_t)(*data_size % 256);
	make_802_3_header(hdr_802_3, da, sa, llc_len);

	return;
    }
    
    make_802_3_header(hdr_802_3, da, sa, proto);
    
    *removed_llc_snap = *data;
    *data_size -= LENGTH_802_1_H;
    *data += LENGTH_802_1_H;
}

static bool_t cache_search(jrt_softc_t *sc, jwifi_header_802_11_t *hdr)
{
    int_t i;
    
    for (i = 0; i < MAX_CLIENT; i ++)
    {
	if (!sc->rx_packet_cache[i].in_use)
	    continue;

	if ((jwifi_mac_equal(sc->rx_packet_cache[i].mac, 
            (uint8_t *)hdr->addr2)) &&
	    (sc->rx_packet_cache[i].sequence == 
	    __GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE)) &&
	    (sc->rx_packet_cache[i].frag == 
	    __GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG)))
	{
	    return 1;
	}
    }
    
    return 0;
}

static void cache_update(jrt_softc_t *sc, jwifi_header_802_11_t *hdr)
{
    int_t i;
    
    for (i = 0; i < MAX_CLIENT; i ++)
    {
	if (!sc->rx_packet_cache[i].in_use)
	{
	    sc->rx_packet_cache_last_inserted = i;
	    break;
	}
	
	if (jwifi_mac_equal(sc->rx_packet_cache[i].mac, (uint8_t *)hdr->addr2))
	{
	    sc->rx_packet_cache[i].sequence =
		__GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE);
	    
	    sc->rx_packet_cache[i].frag = 
		__GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG);
	    
	    return;
	}
    }

    if (i == MAX_CLIENT)
    {
	sc->rx_packet_cache_last_inserted ++;
	
	if (sc->rx_packet_cache_last_inserted >= MAX_CLIENT)
	    sc->rx_packet_cache_last_inserted = 0;
	
	i = sc->rx_packet_cache_last_inserted;
    }

    jwifi_mac_copy(sc->rx_packet_cache[i].mac, (uint8_t *)hdr->addr2);

    sc->rx_packet_cache[i].in_use = 1;
    
    sc->rx_packet_cache[i].sequence = 
	__GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE);
    
    sc->rx_packet_cache[i].frag = 
	__GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG);
}

static bool_t check_rx_descriptor(jrt_softc_t *sc, jwifi_header_802_11_t *hdr, 
    jwifi_rxd_t *rxd)
{	
    if (__GF32(rxd->word0, JWIFI_RXD_CRC))
    {	
	DBG_E(DHOST_WIFI, ("check_rx_descriptor: Drop - CRC error\n"));
	return 0;
    }

    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_TO_DS))
    {
	DBG_E(DHOST_WIFI, ("check_rx_descriptor: Drop - promiscous frame\n"));
	return 0;
    }
	
    if (__GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT) > MAX_AGGREGATION_SIZE)
    {
	DBG_E(DHOST_WIFI, ("check_rx_descriptor: Drop - frame too long\n"));
	return 0;
    }

    if (__GF32(rxd->word0, JWIFI_RXD_CIPHER_ERR))
    {
	DBG_E(DHOST_WIFI, ("check_rx_descriptor: Drop - "
	    "cipher error %d (len = %d, Mcast=%d, Cipher=%s, KeyId=%d)\n",
	    __GF32(rxd->word0, JWIFI_RXD_CIPHER_ERR),
	    __GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT), 
	    __GF32(rxd->word0, JWIFI_RXD_MCAST) | 
	    __GF32(rxd->word0, JWIFI_RXD_BCAST),
	    cipher_name[__GF32(rxd->word0, JWIFI_RXD_CIPHER_ALG)],
	    __GF32(rxd->word0, JWIFI_RXD_KEY_INDEX)));

	return 0;
    }

    return 1;
}

static void rx_os_notify(jrt_softc_t *sc, uint8_t *header, uint8_t *data, 
    uint16_t data_len)
    
{
    DBG_V(DHOST_WIFI, ("rx_os_notify: Enter\n"));

    if (!header)
    {
	DBG_E(DHOST_WIFI, ("rx_os_notify: header is NULL\n"));
	return;
    }

    if (!data)
    {
	DBG_E(DHOST_WIFI, ("rx_os_notify: data is NULL\n"));
	return;
    }
    
    if (!os_cbs)
    {
	DBG_E(DHOST_WIFI, ("rx_os_notify: os handlers is NULL\n"));
	return;
    }

    if (!os_cbs->rx_complete)
    {
	DBG_E(DHOST_WIFI, ("rx_os_notify: os receive handler is NULL\n"));
	return;
    }

    j_memcpy(data, header, LENGTH_802_3);

    os_cbs->rx_complete(sc->os_ctx, data, data_len);

    DBG_V(DHOST_WIFI, ("rx_os_notify: OK\n"));
}

static void rxd_le2h(jwifi_rxd_t *rxd)
{
    rxd->word0 = uw_letoh32(rxd->word0);
    rxd->word1 = uw_letoh32(rxd->word1);
    rxd->reserved_w4 = uw_letoh32(rxd->reserved_w4);
    rxd->reserved_w5 = uw_letoh32(rxd->reserved_w5);
}

static void header_802_11_le2h(jwifi_header_802_11_t *hdr)
{
    uint8_t *buff = (uint8_t *)hdr;
    uint16_t hvalue;
    
    DBG_V(DHOST_WIFI, ("header_802_11_le2h: Enter\n"));
    
    hdr->fc = uw_letoh16(hdr->fc);
    hdr->duration = uw_letoh16(hdr->duration);
    hdr->word0 = uw_letoh16(hdr->word0);

    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_TYPE) != BTYPE_MGMT)
	return;
    
    DBG_I(DHOST_WIFI, ("header_802_11_le2h: Management\n"));

    switch (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE))
    {
    case SUBTYPE_ASSOC_RSP:
	DBG_I(DHOST_WIFI, ("header_802_11_le2h: SUBTYPE_ASSOC_RSP\n"));

	/* swap 16 bit fields - CapabilityInfo field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Status Code field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - AID field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    case SUBTYPE_AUTH:
	DBG_I(DHOST_WIFI, ("header_802_11_le2h: SUBTYPE_AUTH\n"));
	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_WEP) == 1)
	{
	    DBG_I(DHOST_WIFI, ("header_802_11_le2h: SUBTYPE_AUTH -- WEP\n"));
	    break;
	}

	/* swap 16 bit fields - Auth Alg No. field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Auth Seq No. field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Status Code field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    case SUBTYPE_BEACON:
	DBG_I(DHOST_WIFI, ("header_802_11_le2h: SUBTYPE_BEACON\n"));
	/* swap 16 bit fields - BeaconInterval field */

	buff += LENGTH_802_11 + TIMESTAMP_LEN;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - CapabilityInfo field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    case SUBTYPE_DISASSOC:
    case SUBTYPE_DEAUTH:
	DBG_I(DHOST_WIFI, ("header_802_11_le2h: SUBTYPE_DISASSOC | "
	    "SUBTYPE_DEAUTH\n"));

	/* swap 16 bit fields - Reason code field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_letoh16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    default:
	DBG_W(DHOST_WIFI, ("header_802_11_le2h: Unsupported type %02x\n",
	    __GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE)));
	break;
    }

    DBG_V(DHOST_WIFI, ("header_802_11_le2h: OK\n")); 
}

#define GET_ALIGN(addr) ((void *)(addr))

#define RX_OS_NOTIFY(hdr, data, len) rx_os_notify(sc, hdr,\
                                data - LENGTH_802_3, len + LENGTH_802_3)

static void jrt_receive_packet(jwifi_rx_context_t *ctx)
{
    jrt_softc_t *sc;
    jwifi_rxd_t *rxd;
    jwifi_header_802_11_t *hdr;
    uint8_t *rx_data;
    uint8_t *da;
    uint8_t *sa;
    uint16_t data_size;
    int16_t msdu_2_size;
    uint8_t header_802_3[14];
    bool_t eapol_frame;

    DBG_V(DHOST_WIFI, ("jrt_receive_packet: Enter\n"));

    sc = ctx->sc;

    rx_data = ctx->transfer_buffer;
    rxd = (jwifi_rxd_t *)GET_ALIGN(rx_data);
    rxd_le2h(rxd);

    hdr	= (jwifi_header_802_11_t *)(rx_data + sizeof(jwifi_rxd_t));
    header_802_11_le2h(hdr);

    if (__GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT) < 4)
    {
	DBG_E(DHOST_WIFI, ("jrt_receive_packet: Packet corrupted\n"));
	goto Drop;
    }
    
    if (!check_rx_descriptor(sc, hdr, rxd))
    {
	DBG_E(DHOST_WIFI, ("jrt_receive_packet: Packet invalid descriptor\n"));
	goto Drop;
    }
   
    /* Check for retry bit, if this bit is on, search the cache
     * with SA & sequence as index, if matched, discard this frame,
     * otherwise, update cache
     * This check only apply to unicast data & management frames */
    
    if (__GF32(rxd->word0, JWIFI_RXD_U2M) &&
	__GF16(hdr->fc, JWIFI_FRAME_CONTROL_TYPE) != BTYPE_CNTL)
    {
	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_RETRY))
	{
	    if (cache_search(sc, hdr))
	    {
		DBG_W(DHOST_WIFI, ("jrt_receive_packet: Duplicate frame %d\n",
		    __GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE)));

		return;
	    }
	}
	
	cache_update(sc, hdr);
    }

    if ((__GF32(rxd->word0, JWIFI_RXD_U2M)) ||
	((__GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE) == SUBTYPE_BEACON) &&
	(jwifi_mac_equal(sc->link.bssid, hdr->addr2))))
    {
	sc->link.rssi = jwifi_adapter_calc_rssi(sc,
	    (uint8_t)__GF32(rxd->word1, JWIFI_RXD_PLPC_RSSI));

	sc->link.sum_rssi += sc->link.rssi;
	sc->link.count_rssi++;
    }
		
    /* Do RxD release operation for all failure frames */
    
    rx_data += LENGTH_802_11 + sizeof(jwifi_rxd_t);
    data_size = (uint16_t)__GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT) - 
	LENGTH_802_11;

    switch (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_TYPE))
    {
    case BTYPE_DATA:
	/* CASE I. receive a DATA frame */
	DBG_I(DHOST_WIFI, ("jrt_receive_packet: DATA FRAME\n"));

	if (!sc->connected)
	{
	    DBG_W(DHOST_WIFI, ("jrt_receive_packet: drop DATA frame before "
                "LINK UP(len=%d)\n",
		__GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT)));

	    break;
	}

	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE) & 0x08)
	{
	    rx_data += 2;
	    data_size -= 2;
	}

	msdu_2_size = 0;

	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_ORDER))
	{
	    msdu_2_size = *rx_data + (*(rx_data+1) << 8);

	    if ((msdu_2_size <= 1536) && (msdu_2_size < data_size))
	    {
		rx_data += 2;
		data_size -= 2;
	    }
	    else
            {
		msdu_2_size = 0;
            }
	}

	/* Drop not my BSS frame
	 *
	 * Not drop EAPOL frame, since this have happen on the first time that 
         * we link up And need some more time to set BSSID to asic
	 * So rxd->MyBss may be 0 */

	if (!j_memcmp(eapol, rx_data + 6, 2))
	    eapol_frame = 1;
	else
	    eapol_frame = 0;

	if ((!__GF32(rxd->word0, JWIFI_RXD_MY_BSS)) && (!eapol_frame))
	{
	    DBG_W(DHOST_WIFI, ("jrt_receive_packet: NOT MY BSS\n"));
	    break;
	}

	if ((__GF16(hdr->fc,
	    JWIFI_FRAME_CONTROL_SUB_TYPE) & 0x04) == 0x04)
	{
	    DBG_I(DHOST_WIFI, ("jrt_receive_packet: "
		"drop NULL frame(subtype=%d)\n",
		__GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE)));

	    break;
	}

	da = (uint8_t *)hdr->addr1;
	sa = (uint8_t *)hdr->addr3;

	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_WEP))
	{
	    if (__GF32(rxd->word0, JWIFI_RXD_CIPHER_ALG) ==
		JWIFI_CIPHER_ALG_NONE)
	    {
		DBG_W(DHOST_WIFI, ("jrt_receive_packet: "
		    "drop WEP frame with invalid cipher alg\n"));

		break;
	    }
	}

	/* Case I.1  Process Broadcast & Multicast data frame */

	if (__GF32(rxd->word0, JWIFI_RXD_BCAST) || 
	    __GF32(rxd->word0, JWIFI_RXD_MCAST))
	{
	    uint8_t *removed_llc_snap;

	    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_MORE_FRAG))
	    {
		DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 1\n"));
		break;
	    }

	    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_FROM_DS) &&
		jwifi_mac_equal((uint8_t *)hdr->addr3, sc->mac_address))
	    {
		DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 2\n"));
		break;
	    }

	    convert_to_802_3(header_802_3, da, sa, &rx_data, &data_size,
		&removed_llc_snap);

	    RX_OS_NOTIFY(header_802_3, rx_data, data_size);

	    DBG_I(DHOST_WIFI, ("jrt_receive_packet: "
		"Notify os BCAST DATA (len=%d)\n", data_size));

	    break;
	}

	/* Case I.2  Process unicast-to-me DATA frame */

	if (!__GF32(rxd->word0, JWIFI_RXD_U2M))
	{
	    DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 3\n"));
	    break;
	}

	if (!j_memcmp(eapol_llc_snap, rx_data, LENGTH_802_1_H))
	{
	    data_size += LENGTH_802_11;

	    DBG_I(DHOST_WIFI, ("jrt_receive_packet: EAPOL_LLC_SNAP\n"));

	    jwifi_mlme_enqueue_for_receive(sc->mlme,
		(uint8_t)__GF32(rxd->word1, JWIFI_RXD_PLPC_RSSI),
		data_size, hdr,
		(uint8_t)__GF32(rxd->word1, JWIFI_RXD_PLPC_SIGNAL));

	    break;
	}

	if (!__GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG))
	{
	    uint8_t *removed_llc_snap;
	    uint16_t payload_size_1;
	    uint16_t payload_size_2;
	    uint8_t *rx_data2;

	    convert_to_802_3(header_802_3, da, sa, &rx_data, &data_size,
		&removed_llc_snap);

	    sc->ad.frag_frame.flags &= 0xFFFFFFFE;

	    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_MORE_FRAG) &&
		removed_llc_snap)
	    {
		j_memcpy(sc->ad.frag_frame.header_llc, removed_llc_snap, 
		    LENGTH_802_1_H);
		sc->ad.frag_frame.flags |= 0x01;
	    }

	    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_MORE_FRAG))
	    {
		j_memcpy(&sc->ad.frag_frame.buffer[LENGTH_802_3], rx_data, 
		    data_size);
		j_memcpy(sc->ad.frag_frame.header_802_3, header_802_3, 
		    LENGTH_802_3);
		sc->ad.frag_frame.rx_size = data_size;

		sc->ad.frag_frame.sequence =
		    __GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE);

		sc->ad.frag_frame.last_frag =
		    __GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG);

		DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 4\n"));
		break;
	    }

	    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_ORDER) != 1 ||
		msdu_2_size <= 0)
	    {
		RX_OS_NOTIFY(header_802_3, rx_data, data_size);

		DBG_I(DHOST_WIFI, ("jrt_receive_packet: Notify os DATA "
                    "(no frag) (len=%d, proto=%02x:%02x) "
		    "%02x:%02x:%02x:%02x-%02x:%02x:%02x:%02x\n",
		    data_size, header_802_3[12], header_802_3[13],
		    *rx_data, *(rx_data + 1), *(rx_data + 2),
		    *(rx_data + 3), *(rx_data + 4), *(rx_data + 5),
		    *(rx_data + 6), *(rx_data + 7)));

		break;
	    }

	    payload_size_1 = data_size - msdu_2_size;
	    payload_size_2 = msdu_2_size - LENGTH_802_3;

	    RX_OS_NOTIFY(header_802_3, rx_data, payload_size_1);

	    DBG_E(DHOST_WIFI, ("jrt_receive_packet: Notify os segregated MSDU1 "
		"(len=%d, proto=%02x:%02x) "
                "%02x:%02x:%02x:%02x-%02x:%02x:%02x:%02x\n",
		LENGTH_802_3 + payload_size_1, header_802_3[12],
		header_802_3[13], *rx_data, *(rx_data + 1), *(rx_data + 2),
		*(rx_data + 3), *(rx_data + 4), *(rx_data + 5),
		*(rx_data + 6), *(rx_data + 7)));

	    rx_data2 = rx_data + payload_size_1 + LENGTH_802_3;

	    RX_OS_NOTIFY(rx_data + payload_size_1, rx_data2, payload_size_2);

	    DBG_E(DHOST_WIFI, ("jrt_receive_packet: Notify os segregated MSDU2 "
		"(len=%d, proto=%02x:%02x) "
		"%02x:%02x:%02x:%02x-%02x:%02x:%02x:%02x\n",
		LENGTH_802_3 + payload_size_2, *(rx_data2 - 2),
		*(rx_data2 - 1), *rx_data2, *(rx_data2 + 1), *(rx_data2 + 2),
		*(rx_data2 + 3), *(rx_data2 + 4), *(rx_data2 + 5),
		*(rx_data2 + 6), *(rx_data2 + 7)));

	    break;
	}

	if ((__GF16(hdr->word0, JWIFI_HEADER_802_11_SEQUENCE) !=
	    sc->ad.frag_frame.sequence) ||
	    (__GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG) !=
	    (sc->ad.frag_frame.last_frag + 1)))
	{
	    j_memset(&sc->ad.frag_frame, 0, sizeof(jrt_fragment_frame_t));

	    DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 5\n"));
	    break;
	}

	if ((sc->ad.frag_frame.rx_size + data_size) > MAX_FRAME_SIZE)
	{
	    j_memset(&sc->ad.frag_frame, 0, sizeof(jrt_fragment_frame_t));

	    DBG_W(DHOST_WIFI, ("jrt_receive_packet: Drop packet 6\n"));
	    break;
	}

	j_memcpy(
	    &sc->ad.frag_frame.buffer[LENGTH_802_3 + sc->ad.frag_frame.rx_size],
	    rx_data, data_size);

	sc->ad.frag_frame.rx_size += data_size;

	sc->ad.frag_frame.last_frag =
	    __GF16(hdr->word0, JWIFI_HEADER_802_11_FRAG);

	if (!__GF16(hdr->fc, JWIFI_FRAME_CONTROL_MORE_FRAG))
	{
	    rx_data = &sc->ad.frag_frame.buffer[LENGTH_802_3];

	    RX_OS_NOTIFY(sc->ad.frag_frame.header_802_3, rx_data,
		sc->ad.frag_frame.rx_size);

	    DBG_E(DHOST_WIFI, ("jrt_receive_packet: Notify os DATA (fragmented)"
		" (len=%d)\n", sc->ad.frag_frame.rx_size));
	}

	break;
    case BTYPE_MGMT:
	/* CASE II. receive a MGMT frame */

	DBG_I(DHOST_WIFI, ("jrt_receive_packet: MGMT FRAME\n"));

	jwifi_mlme_enqueue_for_receive(sc->mlme,
	    (uint8_t)__GF32(rxd->word1, JWIFI_RXD_PLPC_RSSI),
	    __GF32(rxd->word0, JWIFI_RXD_DATA_BYTE_CNT),
	    hdr, (uint8_t)__GF32(rxd->word1, JWIFI_RXD_PLPC_SIGNAL));

	break;
    case BTYPE_CNTL:
	/* CASE III. receive a CNTL frame */
	DBG_E(DHOST_WIFI, ("jrt_receive_packet: CNTL FRAME\n"));
	break;
    default:
	/* CASE IV. receive a frame of invalid type */
	DBG_E(DHOST_WIFI, ("jrt_receive_packet: Invalid FRAME\n"));
	break;
    }

    DBG_V(DHOST_WIFI, ("jrt_receive_packet: OK\n"));

    return;

Drop:

    DBG_E(DHOST_WIFI, ("jrt_receive_packet: Dropped\n"));
}

static void jrt_rx_cb(jwifi_usb_txrx_context_t *usb_ctx)
{
    result_t status = 0;
    jwifi_rx_context_t *ctx = NULL;
    jrt_softc_t *sc = NULL;

    DBG_V(DHOST_WIFI, ("jrt_rx_cb: Enter ctx = %p\n", usb_ctx));

    status = usb_ctx->status;
    ctx = (jwifi_rx_context_t *)usb_ctx->priv;

    sc = ctx->sc;

    if (status)
    {
	DBG_W(DHOST_WIFI, ("jrt_rx_cb: Exited with status %d\n", status));
	return;
    }

    if (!sc->dev_attached || !sc->dev_up)
	return;

    jrt_receive_packet(ctx);
    jrt_rx(sc);

    DBG_V(DHOST_WIFI, ("jrt_rx_cb: OK\n"));
}

result_t jwifi_rx_init(jrt_softc_t *sc)
{
    jwifi_rx_context_t *context = &sc->ad.rx_context;
    result_t rc = UWE_OK;
    jwifi_usb_txrx_context_t *usb_ctx = NULL;

    DBG_V(DHOST_WIFI, ("jwifi_rx_init: Enter\n"));

    rc = jwifi_usb_alloc_txrx_context(sc, BUFFER_SIZE, &usb_ctx,
	(void **)&context->transfer_buffer);

    context->usb_ctx = (void *)usb_ctx;

    if (rc)
	goto Error;

    context->sc = sc;
    
    DBG_V(DHOST_WIFI, ("jwifi_rx_init: OK\n"));

    return UWE_OK;

Error:

    jwifi_rx_uninit(sc);

    DBG_E(DHOST_WIFI, ("jwifi_rx_init: Error: %d\n", rc));

    return rc;
}

void jwifi_rx_uninit(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jwifi_rx_uninit: Enter\n"));

    if (sc->ad.rx_context.usb_ctx)
	jwifi_usb_free_txrx_context(sc->ad.rx_context.usb_ctx);

    DBG_V(DHOST_WIFI, ("jwifi_rx_uninit: OK\n"));
}

void jrt_rx(jrt_softc_t *sc)
{
    jwifi_usb_txrx_context_t *usb_ctx = NULL;
    jwifi_rx_context_t *ctx = NULL; 
    
    DBG_V(DHOST_WIFI, ("jrt_rx: Enter\n"));

    if (!sc->dev_attached || !sc->dev_up)
	return;

    ctx = &sc->ad.rx_context;
    
    j_memset(ctx->transfer_buffer, 0, BUFFER_SIZE);

    usb_ctx = (jwifi_usb_txrx_context_t *)ctx->usb_ctx;

    usb_ctx->size = BUFFER_SIZE;
    usb_ctx->priv = ctx;
    usb_ctx->cb = &jrt_rx_cb;

    jwifi_usb_bulk_receive(usb_ctx);
    
    DBG_V(DHOST_WIFI, ("jrt_rx: OK\n"));
}
