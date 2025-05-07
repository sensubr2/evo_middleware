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
#include "jwifi_tx.h"
#include "jwifi_tx_data.h"
#include "jwifi_tx_mgt.h"

#define CW_MIN_IN_BITS	4
#define CW_MAX_IN_BITS	10

static uint16_t rate_id_to_500_kbps[] = { 
    2, 4, 11, 22, 12, 18, 24, 36, 48, 72, 96, 108, 144, 200};

static uint8_t rate_id_to_plcp_signal[12] = { 
	 0,	/* RATE_1 */	1,	/* RATE_2 */	2,	/* RATE_5_5 */
         3,	/* RATE_11 */  11,	/* RATE_6 */	15,	/* RATE_9 */
         10,	/* RATE_12 */  14,	/* RATE_18 */   9,	/* RATE_24 */
         13,	/* RATE_36 */	8,	/* RATE_48 */	12	/* RATE_54 */ };

uint16_t jwifi_tx_calc_duration(jrt_softc_t *sc, uint8_t rate, uint32_t size)
{
    uint32_t duration = 0;

    if (rate < RATE_FIRST_OFDM_RATE)
    {
	if ((rate > RATE_1) &&
	    (JRT_OPSTATUS_TEST_FLAG(sc, JRT_F_OP_STATUS_SHORT_PREAMBLE_INUSED)))
	{
	    duration = 96;
	}
	else
	{
	    duration = 192;
	}

	duration += (uint16_t)((size << 4) / rate_id_to_500_kbps[rate]);
	
	if ((size << 4) % rate_id_to_500_kbps[rate])
	    duration ++;
    }
    else
    {
	duration = 20 + 6;
	duration += 4 * (uint16_t)((11 + size * 4) / rate_id_to_500_kbps[rate]);
	
	if ((11 + size * 4) % rate_id_to_500_kbps[rate])
	    duration += 4;
    }

    return (uint16_t)duration;
}

void jwifi_tx_write_descriptor(jrt_softc_t *sc, jwifi_txd_t *source_txd, 
    uint8_t cipher_alg, uint8_t key_table, uint8_t key_idx, bool_t ack, 
    bool_t fragment, bool_t ins_timestamp, uint8_t retry_mode, uint8_t ifs, 
    uint32_t rate, uint32_t length, uint8_t pid, bool_t after_rts_cts)
{
    uint32_t residual;
    jwifi_txd_t *txd;

    DBG_V(DHOST_WIFI, ("jwifi_tx_write_descriptor: Enter\n"));

    txd = source_txd;

    __SF32(&txd->word1, JWIFI_TXD_HOST_Q_ID, 0);
    __SF32(&txd->word0, JWIFI_TXD_MORE_FRAG, fragment);
    __SF32(&txd->word0, JWIFI_TXD_ACK, ack);
    __SF32(&txd->word0, JWIFI_TXD_TIME_STAMP, ins_timestamp);
    __SF32(&txd->word0, JWIFI_TXD_RETRY_MD, retry_mode);
    __SF32(&txd->word0, JWIFI_TXD_OFDM, (rate < RATE_FIRST_OFDM_RATE)? 0:1);
    __SF32(&txd->word0, JWIFI_TXD_IFS, ifs);
    __SF32(&txd->word5, JWIFI_TXD_PKT_ID, pid);
    __SF32(&txd->word0, JWIFI_TXD_DROP, 1);
    __SF32(&txd->word1, JWIFI_TXD_HW_SEQ, 1); 
    __SF32(&txd->word5, JWIFI_TXD_BBP_TX_PWR, DEFAULT_BBP_TX_POWER);
    __SF32(&txd->word0, JWIFI_TXD_DATA_BYTE_CNT, length);

    jwifi_adapter_cck_bbp_tuning(sc, rate);

    __SF32(&txd->word0, JWIFI_TXD_CIPHER_ALG, cipher_alg);
    
    if (cipher_alg != CIPHER_NONE)
    {
	__SF32(&txd->word0, JWIFI_TXD_KEY_TABLE, key_table);
	__SF32(&txd->word0, JWIFI_TXD_KEY_INDEX, key_idx);
	__SF32(&txd->word0, JWIFI_TXD_TKIP_MIC, 1);

	if (cipher_alg == JWIFI_CIPHER_ALG_TKIP_NO_MIC)
	{
	    __SF32(&txd->word0, JWIFI_TXD_CIPHER_ALG, JWIFI_CIPHER_ALG_TKIP);
	    __SF32(&txd->word0, JWIFI_TXD_TKIP_MIC, 0);
	}
    }

    if (after_rts_cts)
    {
	__SF32(&txd->word1, JWIFI_TXD_CWMIN, 0);
	__SF32(&txd->word1, JWIFI_TXD_CWMAX, 0);
	__SF32(&txd->word1, JWIFI_TXD_AIFSN, 1);
	__SF32(&txd->word0, JWIFI_TXD_IFS, IFS_BACKOFF);
    }   
    else
    {
	__SF32(&txd->word1, JWIFI_TXD_CWMIN, CW_MIN_IN_BITS);
	__SF32(&txd->word1, JWIFI_TXD_CWMAX, CW_MAX_IN_BITS);
	__SF32(&txd->word1, JWIFI_TXD_AIFSN, 2);
    }

    __SF32(&txd->word2, JWIFI_TXD_PLPC_SIGNAL, rate_id_to_plcp_signal[rate]);
   
    if (((rate == RATE_2) || (rate == RATE_5_5) || (rate == RATE_11)) && 
	(JRT_OPSTATUS_TEST_FLAG(sc, JRT_F_OP_STATUS_SHORT_PREAMBLE_INUSED)))
    {
	__OF32(&txd->word2, JWIFI_TXD_PLPC_SIGNAL, 0x0008);
    }

    __SF32(&txd->word2, JWIFI_TXD_PLPC_SERVICE, 4);

    length += LENGTH_CRC;

    switch (cipher_alg) 
    {
    case JWIFI_CIPHER_ALG_WEP64:
    case JWIFI_CIPHER_ALG_WEP128:
    case JWIFI_CIPHER_ALG_CKIP64:
    case JWIFI_CIPHER_ALG_CKIP128:
        length += 8;
        break;
    case JWIFI_CIPHER_ALG_TKIP:
        length += 20;
        break;
    case JWIFI_CIPHER_ALG_AES:
        length += 16;
        break;
    case JWIFI_CIPHER_ALG_TKIP_NO_MIC:
        length += 12;
        break;
    default:
        break;
    }

    if (rate < RATE_FIRST_OFDM_RATE)
    {
	if ((rate == RATE_1) || ( rate == RATE_2))
	{
	    length = length * 8 / (rate + 1);
	}
	else
	{
	    residual = ((length * 16) % (11 * (1 + rate - RATE_5_5)));
	    length = length * 16 / (11 * (1 + rate - RATE_5_5));
	    
	    if (residual != 0)
		length ++;
	    
	    if ((residual <= (3 * (1 + rate - RATE_5_5))) && (residual != 0))
	    {
		if (rate == RATE_11)
		    __OF32(&txd->word2, JWIFI_TXD_PLPC_SERVICE, 0x80);
	    }
	}

	__SF32(&txd->word2, JWIFI_TXD_PLPC_LEN_HIGH, (length >> 8));
	__SF32(&txd->word2, JWIFI_TXD_PLPC_LEN_LOW, (length % 256));
    }
    else
    {
	__SF32(&txd->word2, JWIFI_TXD_PLPC_LEN_HIGH, (length >> 6));
	__SF32(&txd->word2, JWIFI_TXD_PLPC_LEN_LOW, (length % 64));
    }

    __SF32(&txd->word0, JWIFI_TXD_BURST, fragment);
    __SF32(&txd->word0, JWIFI_TXD_BURST2, fragment);

    DBG_V(DHOST_WIFI, ("jwifi_tx_write_descriptor: OK\n"));
}

void jwifi_tx_txd_h2le(jwifi_txd_t *txd)
{
    txd->word0 = uw_htole32(txd->word0);
    txd->word1 = uw_htole32(txd->word1);
    txd->word2 = uw_htole32(txd->word2);
    txd->word5 = uw_htole32(txd->word5);
}

void jwifi_tx_header_802_11_h2le(jwifi_header_802_11_t *hdr)
{
    uint8_t *buff = (uint8_t *)hdr;
    uint16_t hvalue;
    
    DBG_V(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: Enter\n"));
    
    if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_TYPE) != BTYPE_MGMT)
	goto Exit;
    
    DBG_I(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: Management\n"));

    switch (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE))
    {
    case SUBTYPE_ASSOC_REQ:
	DBG_I(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: "
	    "SUBTYPE_ASSOC_REQ\n"));

	/* swap 16 bit fields - CapabilityInfo field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Listen Interval field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    case SUBTYPE_AUTH:
	DBG_I(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: SUBTYPE_AUTH\n"));
	if (__GF16(hdr->fc, JWIFI_FRAME_CONTROL_WEP) == 1)
	{
	    DBG_I(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: SUBTYPE_AUTH -- "
		"WEP\n"));
	    break;
	}

	/* swap 16 bit fields - Auth Alg No. field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Auth Seq No. field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	/* swap 16 bit fields - Status Code field */

	buff += 2;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    case SUBTYPE_DISASSOC:
    case SUBTYPE_DEAUTH:
	DBG_I(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: SUBTYPE_DISASSOC | "
	    "SUBTYPE_DEAUTH\n"));

	/* swap 16 bit fields - Reason code field */

	buff += LENGTH_802_11;
	j_memcpy(&hvalue, buff, sizeof(uint16_t));
	hvalue = uw_htole16(hvalue);
	j_memcpy(buff, &hvalue, sizeof(uint16_t));

	break;
    default:
	DBG_W(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: Unsupported type "
	    "%02x\n", __GF16(hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE)));
	break;
    }

Exit:

    hdr->fc = uw_htole16(hdr->fc);
    hdr->duration = uw_htole16(hdr->duration);
    hdr->word0 = uw_htole16(hdr->word0);

    DBG_V(DHOST_WIFI, ("jwifi_tx_header_802_11_h2le: OK\n")); 
}

