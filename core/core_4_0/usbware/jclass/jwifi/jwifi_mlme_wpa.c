/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_md5.h"
#include "jwifi_aes.h"
#include "jwifi_arcfour.h"
#include "jrt_adapter.h"
#include "jwifi_wpa.h"
#include "jwifi_stm.h"
#include "jrt_mlme.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"
#include "jwifi_tx_data.h"
#include "jwifi_mlme_wpa.h"

#define MSG_TYPE_WPA_PAIR1		0x8800
#define MSG_TYPE_WPA1_PAIR3		0x8801
#define MSG_TYPE_WPA2_PAIR3		0x8813
#define MSG_TYPE_WPA1_GROUP1		0xb003
#define MSG_TYPE_WPA2_GROUP1		0x8003

#define KEY_INFO_WPA_MASK		0xb80f
#define KEY_INFO_WPA2_MASK		0x881f

#define SHA_DIGEST_LEN			20

#define WPARSNIE			0xdd
#define WPA2RSNIE			0x30

#define	PAIRWISE_KEY			1
#define	GROUP_KEY			2
#define GROUP_KEY_NO			4

#define RSN_KEY_DESC			0xfe
#define WPA_KEY_DESC			0xfe
#define WPA2_KEY_DESC			0x02

#define EAPOL_VER			1

/* WpaPsk EAPOL Key descriptor frame format related length */

#define LEN_KEY_DESC_NONCE		32
#define LEN_KEY_DESC_REPLAY		8
#define LEN_KEY_DESC_IV			16
#define LEN_KEY_DESC_RSC		8
#define LEN_KEY_DESC_ID			8
#define LEN_KEY_DESC_MIC		16

#define MAX_LEN_OF_RSNIE		80
#define LEN_MASTER_KEY			32

#define LEN_EAP_EK			16
#define LEN_EAP_MICK			16
#define LEN_EAP_KEY			((LEN_EAP_EK)+(LEN_EAP_MICK))

#define LEN_TKIP_EK			16
#define LEN_TKIP_RXMICK			8
#define LEN_TKIP_TXMICK			8
#define LEN_TKIP_KEY			\
    ((LEN_TKIP_EK)+(LEN_TKIP_RXMICK)+(LEN_TKIP_TXMICK))

#define LEN_PTK				((LEN_EAP_KEY)+(LEN_TKIP_KEY))

#define ROUND_UP(__x, __y) \
    (((uint32_t)((__x)+((__y)-1))) & ((uint32_t)~((__y)-1)))

/****************************************************************************/
/* Internal data                                                            */
/****************************************************************************/

typedef __PACKED_PRE__ struct jwifi_key_info_s {
    uint8_t	byte0;
    
#define JWIFI_KEY_INFO_KEY_MIC		0x01 /* 00000001 */
#define JWIFI_KEY_INFO_SECURE		0x02 /* 00000010 */
#define JWIFI_KEY_INFO_ERROR		0x04 /* 00000100 */
#define JWIFI_KEY_INFO_REQUEST		0x08 /* 00001000 */
#define JWIFI_KEY_INFO_EKD_DL		0x10 /* 00010000 */
#define JWIFI_KEY_INFO_RESERVED0	0xe0 /* 11100000 */

    uint8_t	byte1;
    
#define JWIFI_KEY_INFO_KEY_DESC_VER	0x07 /* 00000111 */
#define JWIFI_KEY_INFO_KEY_TYPE		0x08 /* 00001000 */
#define JWIFI_KEY_INFO_KEY_INDEX	0x30 /* 00110000 */
#define JWIFI_KEY_INFO_INSTALL		0x40 /* 01000000 */
#define JWIFI_KEY_INFO_KEY_ACK		0x80 /* 10000000 */
    
} __PACKED_POST__ jwifi_key_info_t;

typedef __PACKED_PRE__ struct jwifi_key_descriptor_s {
    uint8_t		type;
    jwifi_key_info_t	key_info;
    uint8_t		key_length[2];
    uint8_t		replay_counter[LEN_KEY_DESC_REPLAY];
    uint8_t		key_nonce[LEN_KEY_DESC_NONCE];
    uint8_t		key_iv[LEN_KEY_DESC_IV];
    uint8_t		key_rsc[LEN_KEY_DESC_RSC];
    uint8_t		key_id[LEN_KEY_DESC_ID];
    uint8_t		key_mic[LEN_KEY_DESC_MIC];
    uint8_t		key_data_len[2];     
    uint8_t		key_data[MAX_LEN_OF_RSNIE];
} __PACKED_POST__ jwifi_key_descriptor_t;

typedef __PACKED_PRE__ struct jwifi_eapol_packet_s {
    uint8_t			version;
    uint8_t			type;
    uint8_t			len[2];
    jwifi_key_descriptor_t	key_desc;
} __PACKED_POST__ jwifi_eapol_packet_t;

typedef __PACKED_PRE__ struct jwifi_802_11_key_s {
    uint32_t	length;
    uint32_t	key_index;           
    uint32_t	key_length;
    uint8_t	bssid[MAC_ADDR_LEN];
    uint8_t	key_rsc[8];
    uint8_t	key_data[1];
} __PACKED_POST__ jwifi_802_11_key_t;

static uint8_t template_cipher_wpa[] = {
    0xDD, 0x16,			/* RSN IE				*/
    0x00, 0x50, 0xf2, 0x01,	/* oui					*/
    0x01, 0x00,			/* Version				*/
    0x00, 0x50, 0xf2, 0x02,	/* Multicast				*/
    0x01, 0x00,			/* Number of unicast			*/
    0x00, 0x50, 0xf2, 0x02,	/* unicast				*/
    0x01, 0x00,			/* number of authentication method	*/
    0x00, 0x50, 0xf2, 0x02	/* authentication			*/
};

static uint8_t template_cipher_wpa_len = sizeof(template_cipher_wpa);

static uint8_t template_cipher_wpa2[] = {
    0x30,			/* RSN IE				*/
    0x14,			/* Length				*/
    0x01, 0x00,			/* Version				*/
    0x00, 0x0f, 0xac, 0x02,	/* group cipher, TKIP			*/
    0x01, 0x00,			/* number of pairwise			*/
    0x00, 0x0f, 0xac, 0x02,	/* unicast				*/
    0x01, 0x00,			/* number of authentication method	*/
    0x00, 0x0f, 0xac, 0x02,	/* authentication			*/
    0x00, 0x00,			/* RSN capability			*/
};

static uint8_t template_cipher_wpa2_len = sizeof(template_cipher_wpa2);

static uint8_t BROADCAST_ADDR[MAC_ADDR_LEN] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

typedef __PACKED_PRE__ struct gtk_encap_s {
    uint8_t	byte0;

#define GTK_ENCAP_KID		0x03 /* 00000011 */
#define GTK_ENCAP_TX		0x04 /* 00000100 */    
#define GTK_ENCAP_RSV		0xf8 /* 11111000 */
    
    uint8_t	rsv;
    uint8_t	gtk[32];
} __PACKED_POST__ gtk_encap_t;

typedef __PACKED_PRE__ struct kde_encap_s {
    uint8_t	type;
    uint8_t	len;
    uint8_t	oui[3];
    uint8_t	data_type;
    gtk_encap_t	gtk_encap;
} __PACKED_POST__ kde_encap_t;

typedef struct local_stm {
    void	*stm;
    jrt_softc_t	*sc;
} local_stm_t;

/****************************************************************************/
/* Internal functions                                                       */
/****************************************************************************/

static uint8_t convert_to_hex(uint8_t chr)
{
    chr &= 0x5f;

    if ((chr >= '0') && (chr <= '9'))
	return chr - '0';

    if ((chr >= 'A') && (chr <= 'F'))
	return chr - 'A' + 0x0a;

    return 0xff;
}

static void mac_header_init(jrt_softc_t *sc, bool_t wep, uint8_t *da, 
    uint8_t *bssid, jwifi_header_802_11_t *hdr)
{
    j_memset(hdr, 0, sizeof(jwifi_header_802_11_t));

    __SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_TYPE, BTYPE_DATA);
    __SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_TO_DS, 1);

    if (wep)
	__SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_WEP, 1);

    jwifi_mac_copy((uint8_t *)hdr->addr1, da);
    jwifi_mac_copy((uint8_t *)hdr->addr2, sc->mac_address);
    jwifi_mac_copy((uint8_t *)hdr->addr3, bssid);
}

static void hdr_8023_init(jrt_softc_t *sc, uint8_t *da, uint8_t *hdr) 
{    
    jwifi_mac_copy(hdr, da);
    jwifi_mac_copy(&hdr[MAC_ADDR_LEN], sc->mac_address);
    hdr[2 * MAC_ADDR_LEN] = 0x88;
    hdr[2 * MAC_ADDR_LEN + 1] = 0x8e;
}

static void send_as_data(jwifi_wpa_t *wpa, uint8_t *data, uint32_t len)
{
    jrt_softc_t *sc = wpa->sc;
    jwifi_packet_t *packet;

    DBG_V(DHOST_WIFI, ("send_as_data: Enter\n"));
    
    if (!data)
    {
	DBG_E(DHOST_WIFI, ("send_as_data: Invalid data pointer\n"));
	return;
    }

    if (!len)
    {
	DBG_E(DHOST_WIFI, ("send_as_data: Zero data length\n"));
	return;
    }

    packet = (jwifi_packet_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!packet)
    {
	DBG_E(DHOST_WIFI, ("send_as_data: No memory to allocate packet "
            "structure\n"));
	return;
    }
    
    packet->sc = (void *)sc;
    packet->len = len;
    packet->data = data;
    packet->is_internal = 1;

    jwifi_tx_data_send(sc, packet);
    
    DBG_V(DHOST_WIFI, ("send_as_data: OK\n"));
}

static void hash_key(jwifi_wpa_t *wpa, int_t iterations, int_t count, 
    uint8_t *output) 
{ 
    jrt_softc_t *sc = wpa->sc;
    uint8_t digest[36];
    uint8_t digest1[SHA_DIGEST_LEN]; 
    int_t i;
    int_t j;
    uint8_t ssid_len = sc->connect.ssid.len;

    j_memset(digest, 0, 36);
    j_memset(digest1, 0, SHA_DIGEST_LEN);
    
    j_memcpy(digest, sc->connect.ssid.ssid, sc->connect.ssid.len);
    
    digest[ssid_len] = (uint8_t)((count >> 24) & 0xff);
    digest[ssid_len + 1] = (uint8_t)((count >> 16) & 0xff);
    digest[ssid_len + 2] = (uint8_t)((count >> 8) & 0xff); 
    digest[ssid_len + 3] = (uint8_t)(count & 0xff); 
    
    hmac_sha1(digest, ssid_len + 4, wpa->key, (int_t)wpa->key_len, digest1);

    /* output = U1 */ 
    j_memcpy(output, digest1, SHA_DIGEST_LEN); 

    for (i = 1; i < iterations; i++) 
    { 
        /* Un = PRF(P, Un-1) */ 
	
        hmac_sha1(digest1, SHA_DIGEST_LEN, wpa->key, (int_t)wpa->key_len, 
            digest);
        j_memcpy(digest1, digest, SHA_DIGEST_LEN); 

        /* output = output xor Un */ 
        for (j = 0; j < SHA_DIGEST_LEN; j++) 
            output[j] ^= digest[j]; 
    } 
} 

static result_t set_key(jwifi_wpa_t *wpa, jwifi_802_11_key_t *key)
{
    jrt_softc_t *sc = (jrt_softc_t *)wpa->sc;
    uint32_t key_idx;
    uint8_t *tx_mic;
    uint8_t *rx_mic;
    bool_t is_tx_key;
    bool_t is_pairwise;
    bool_t is_key_rsc;
    bool_t is_authenticator;
    uint8_t *key_data = (uint8_t *)key->key_data;

    DBG_V(DHOST_WIFI, ("set_key: Enter\n"));
    
    key_idx = key->key_index & 0xff;
    is_tx_key = (key->key_index & 0x80000000) ? 1 : 0;
    is_pairwise = (key->key_index & 0x40000000) ? 1 : 0;
    is_key_rsc = (key->key_index & 0x20000000) ? 1 : 0;
    is_authenticator = (key->key_index & 0x10000000) ? 1 : 0;

    DBG_I(DHOST_WIFI, ("set_key: key_idx = %d, is_tx_key = %d, "
        "is_pairwise = %d, is_key_rsc = %d is_authenticator = %d\n", key_idx, 
        is_tx_key, is_pairwise, is_key_rsc, is_authenticator));
    
    /* Check Group / Pairwise Key */
    if (is_pairwise)
    {
	if ((key_idx) || (!is_tx_key))
	    return UWE_INVAL;

	if (jwifi_mac_equal((uint8_t *)key->bssid, BROADCAST_ADDR))
	    return UWE_INVAL;

	if ((wpa->sec_ctx->pair_cipher == JWIFI_ENCRYPTION_TKIP) &&
	    (key->key_length != LEN_TKIP_KEY))
	{
	    return UWE_INVAL;
	}

	wpa->sec_ctx->shared_key[key_idx].type = PAIRWISE_KEY;
    }
    else
    {
	if ((!jwifi_mac_equal((uint8_t *)key->bssid, BROADCAST_ADDR)) &&
            (!jwifi_mac_equal((uint8_t *)key->bssid,
            wpa->sc->link.bssid)))
	{
	    return UWE_INVAL;
	}

	if (key_idx >= GROUP_KEY_NO) 
	    return UWE_INVAL;

	wpa->sec_ctx->shared_key[key_idx].type = GROUP_KEY;
    }

    if (is_authenticator)
    {

	tx_mic = key_data + 16;
	rx_mic = key_data + 24;
    }
    else
    {
	rx_mic = key_data + 16;
	tx_mic = key_data + 24;
    }

    if (is_key_rsc)
	j_memcpy(wpa->sec_ctx->shared_key[key_idx].rx_tsc, &key->key_rsc, 6);
    else
	j_memset(wpa->sec_ctx->shared_key[key_idx].rx_tsc, 0, 6);

    wpa->sec_ctx->shared_key[key_idx].key_len = (uint8_t)key->key_length;
    j_memcpy(wpa->sec_ctx->shared_key[key_idx].key, &key->key_data, 16);
    
    if (key->key_length == LEN_TKIP_KEY)
    {
	j_memcpy(wpa->sec_ctx->shared_key[key_idx].rx_mic, rx_mic, 8);
	j_memcpy(wpa->sec_ctx->shared_key[key_idx].tx_mic, tx_mic, 8);
	wpa->sec_ctx->shared_key[key_idx].key_len = 16;
    }
    
    jwifi_mac_copy(wpa->sec_ctx->shared_key[key_idx].bssid, 
        (uint8_t *)key->bssid);

    wpa->sec_ctx->shared_key[key_idx].tx_tsc[0] = 1;
    wpa->sec_ctx->shared_key[key_idx].tx_tsc[1] = 0;
    wpa->sec_ctx->shared_key[key_idx].tx_tsc[2] = 0;
    wpa->sec_ctx->shared_key[key_idx].tx_tsc[3] = 0;
    wpa->sec_ctx->shared_key[key_idx].tx_tsc[4] = 0;
    wpa->sec_ctx->shared_key[key_idx].tx_tsc[5] = 0;

    if (is_tx_key)
	wpa->sec_ctx->default_key_id = (uint8_t)key_idx;

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
        wpa->sec_ctx->shared_key[key_idx].cipher_alg = JWIFI_CIPHER_ALG_AES;
        break;
    case JWIFI_ENCRYPTION_TKIP:
        wpa->sec_ctx->shared_key[key_idx].cipher_alg = JWIFI_CIPHER_ALG_TKIP;
        break;
    default:
        DBG_E(DHOST_WIFI, ("set_key: Unsupported encryption type\n"));
        return UWE_INVAL;
    }

    jwifi_adapter_add_shared_key(sc, 0, (uint8_t)key_idx,
	wpa->sec_ctx->shared_key[key_idx].cipher_alg,
	wpa->sec_ctx->shared_key[key_idx].key, 
	wpa->sec_ctx->shared_key[key_idx].tx_mic,
	wpa->sec_ctx->shared_key[key_idx].rx_mic);
    
    DBG_V(DHOST_WIFI, ("set_key: OK\n"));
    
    return UWE_OK;
}

static void remove_key(jwifi_wpa_t *wpa)
{
    jrt_softc_t *sc = (jrt_softc_t *)wpa->sc;
    jwifi_security_context_t *sec = (jwifi_security_context_t *)wpa->sec_ctx;
    int_t i;
    
    DBG_V(DHOST_WIFI, ("remove_key: Enter\n"));

    sec->default_key_id = 0;
    sec->auth_mode = JWIFI_AUTH_MODE_OPEN;
    sec->pair_cipher = JWIFI_ENCRYPTION_NONE;
    sec->group_cipher = JWIFI_ENCRYPTION_NONE;

    for (i = 0; i < 4; i ++)
    {
	j_memset(&sec->shared_key[i], 0, sizeof(jwifi_cipher_key_t));

	jwifi_adapter_remove_shared_key(sc, 0, i);
    }
    
    DBG_V(DHOST_WIFI, ("remove_key: OK\n"));
}

static void gen_random(jwifi_wpa_t *wpa, uint8_t *random)
{
    int_t i;
    int_t curr;
    uint8_t *local;
    uint8_t *key_counter;
    uint8_t *result;
    jtime_t current_time;
    uint8_t mpool[256];
    uint8_t prefix[] = { 
        'I', 'n', 'i', 't', ' ', 'C', 'o', 'u', 'n', 't', 'e', 'r'};

    local = (uint8_t *)ROUND_UP(mpool, 4);
    key_counter = (uint8_t *)ROUND_UP(local + 80, 4);
    result = (uint8_t *)ROUND_UP(key_counter + 32, 4);
    
    j_memset(result, 0, 80);
    j_memset(local, 0, 80);
    j_memset(key_counter, 0, 32);
    
    jwifi_mac_copy(local, wpa->sc->mac_address);

    for (i = 0; i < 32; i ++)
    {
	curr = MAC_ADDR_LEN;
	
	jget_time(&current_time);
	
	jwifi_mac_copy(local, wpa->sc->mac_address);
	
	curr += MAC_ADDR_LEN;
	
	j_memcpy(&local[curr], &current_time.tv_usec,
	    sizeof(current_time.tv_usec));
	
	curr += sizeof(current_time.tv_usec);
	
	j_memcpy(&local[curr], result, 32);
	
	curr += 32;
	
	j_memcpy(&local[curr],  &i,  2);
	
	curr += 2;

	prf(key_counter, 32, prefix, 12, local, curr, result, 32);
    }
    
    j_memcpy(random, result, 32);
}

static void count_ptk(uint8_t *pmk, uint8_t *a_nonce, uint8_t *aa, 
    uint8_t *s_nonce, uint8_t *sa,
    uint8_t *output, uint32_t len)        
{
    uint8_t concatenation[76];
    uint32_t curr_pos = 0;
    uint8_t temp[32];
    
    uint8_t prefix[] = {
	'P', 'a', 'i', 'r', 'w', 'i', 's', 'e', ' ',
	'k', 'e', 'y', ' ', 
	'e', 'x', 'p', 'a', 'n', 's', 'i', 'o', 'n' };

    j_memset(temp, 0, sizeof(temp));

    if (j_memcmp(sa, aa, 6) >= 0)
	j_memcpy(concatenation, aa, 6);
    else
	j_memcpy(concatenation, sa, 6);
    
    curr_pos += 6;

    if (j_memcmp(sa, aa, 6) >= 0)
	j_memcpy(&concatenation[curr_pos], sa, 6);
    else
	j_memcpy(&concatenation[curr_pos], aa, 6);
    
    curr_pos += 6;

    if (j_memcmp(a_nonce, s_nonce, 32) >= 0)
	j_memcpy(&concatenation[curr_pos], s_nonce, 32);
    else
	j_memcpy(&concatenation[curr_pos], a_nonce, 32);
    
    curr_pos += 32;

    if (j_memcmp(a_nonce, s_nonce, 32) >= 0)
	j_memcpy(&concatenation[curr_pos], a_nonce, 32);
    else
	j_memcpy(&concatenation[curr_pos], s_nonce, 32);
    
    curr_pos += 32;

    prf(pmk, LEN_MASTER_KEY, prefix, 22, concatenation, 76, output, len);
}

static void aes_gtk_key_unwrap(uint8_t *key, uint8_t *plaintext, uint8_t c_len,
    uint8_t *ciphertext)
{
    uint8_t *a;
    uint8_t *b_in;
    uint8_t *b_out;
    uint8_t xor;
    int_t i;
    int_t j;
    jwifi_aes_context_t aes_ctx;
    uint8_t *r;
    int_t num_blocks = c_len / 8;
    uint8_t *mpool;

    mpool = jmalloc(1024, M_ZERO);
    if (!mpool)
    {
	DBG_E(DHOST_WIFI, ("aes_gtk_key_unwrap: No memory\n"));	
	return;
    }

    a = (uint8_t *)ROUND_UP(mpool, 4);
    b_in = (uint8_t *)ROUND_UP(a + 8, 4);
    b_out = (uint8_t *)ROUND_UP(b_in + 16, 4);
    r = (uint8_t *)ROUND_UP(b_out + 16, 4);

    j_memcpy(a, ciphertext, 8);
    
    for (i = 0; i < (c_len - 8); i ++)
	r[i] = ciphertext[i + 8];

    jwifi_aes_set_key(&aes_ctx, key, 128);

    for (j = 5; j >= 0; j --)
    {
	for(i = (num_blocks - 1); i > 0; i --)
	{
	    xor = (num_blocks - 1 )* j + i;
	    
	    j_memcpy(b_in, a, 8);
	    
	    b_in[7] = a[7] ^ xor;
	    
	    j_memcpy(&b_in[8], &r[(i - 1) * 8], 8);
	    
	    jwifi_aes_decrypt(&aes_ctx, b_in, b_out);
	    
	    j_memcpy(a, &b_out[0], 8);
	    j_memcpy(&r[(i-1)*8], &b_out[8], 8);
	}
    }

    for (i = 0; i < c_len; i++)
	plaintext[i] = r[i];

    jfree(mpool);
}

static void parse_key_data(jwifi_wpa_t *wpa, uint8_t *key_data,
    uint8_t key_data_len, uint8_t key_idx, bool_t is_group_msg)
{
    uint8_t mpool[256];
    uint8_t *key_data_buff;
    uint8_t *tmp_key_data_buff;
    uint8_t tmp_key_data_len;
    kde_encap_t *kde = NULL;
    bool_t is_kde_key = 0;
    jwifi_802_11_key_t *group_key;
    uint8_t gtk_len;

    DBG_V(DHOST_WIFI, ("parse_key_data: Enter %d\n", key_data_len));

    key_data_buff = (uint8_t *)ROUND_UP(mpool, 4);
    j_memset(key_data_buff, 0, 256);

    j_memcpy(key_data_buff, key_data, key_data_len);
    
    tmp_key_data_buff =(uint8_t *)key_data_buff;
    tmp_key_data_len = key_data_len;
    
    if (!is_group_msg)
    {
	do {
	    if ((*tmp_key_data_buff == WPARSNIE) &&
		(*(tmp_key_data_buff + 1) != 0) &&
		(tmp_key_data_len >= (2 + *(tmp_key_data_buff + 1))))      
	    {
		if ((*(tmp_key_data_buff + 2) == 0x00) &&
		    (*(tmp_key_data_buff + 3) == 0x0f) &&
		    (*(tmp_key_data_buff + 4) == 0xac))
		{
		    break;
		}

		DBG_I(DHOST_WIFI, ("parse_key_data: WPA WPA_IE length %d "
                    "contained in this message \n",
		    (2 + *(tmp_key_data_buff + 1))));

		tmp_key_data_len -= (2 + *(tmp_key_data_buff + 1));
		tmp_key_data_buff += *(tmp_key_data_buff + 1) + 2;
	    }
	    
	    if ((*tmp_key_data_buff == WPA2RSNIE) &&
		(*(tmp_key_data_buff + 1) != 0) &&
		(tmp_key_data_len >= (2 + *(tmp_key_data_buff + 1))))       
	    {
		DBG_I(DHOST_WIFI, ("parse_key_data: WPA2 RSN_IE length %d "
                    "contained in this message \n",
		    (2 + *(tmp_key_data_buff + 1))));
		
		tmp_key_data_len -= (2 + *(tmp_key_data_buff + 1));
		tmp_key_data_buff += (*(tmp_key_data_buff + 1) + 2);
	    }
	} while(tmp_key_data_len > 0);
    }	
    
    DBG_I(DHOST_WIFI, ("parse_key_data: tmp_key_data_len  = %d\n",
	tmp_key_data_len));

    kde = (kde_encap_t *)tmp_key_data_buff;
    
    if((tmp_key_data_len >= 8) && (kde->type == WPARSNIE) &&
	(kde->oui[0] == 0x00) && (kde->oui[1]== 0x0f) &&
	(kde->oui[2]== 0x0ac) && (kde->data_type== 0x01))
    {
	DBG_I(DHOST_WIFI, ("parse_key_data: kde->type %02x\n", kde->type));
	DBG_I(DHOST_WIFI, ("parse_key_data: kde->len 0x%02x\n", kde->len));

	DBG_I(DHOST_WIFI, ("parse_key_data: kde->oui %02x %02x %02x\n",
	    kde->oui[0], kde->oui[1], kde->oui[2]));

	is_kde_key = 1;
    }   

    if ((is_kde_key) && (!__GF8(kde->gtk_encap.byte0, GTK_ENCAP_KID)))
    {
	DBG_E(DHOST_WIFI, ("parse_key_data: Error - GTK Key index  = 0\n"));
	return;
    }

    group_key = (jwifi_802_11_key_t *)jmalloc(2048, M_ZERO);

    if (!group_key)
    {
	DBG_E(DHOST_WIFI, ("parse_key_data: No memory\n"));
	return;
    }
	
    group_key->length = sizeof(jwifi_802_11_key_t) + LEN_EAP_KEY;
    
    jwifi_mac_copy((uint8_t *)group_key->bssid, wpa->sc->link.bssid);

    if (is_kde_key)
    {
	gtk_len = kde->len - 6;

	group_key->key_index = 0x20000000 |
            __GF8(kde->gtk_encap.byte0, GTK_ENCAP_KID);

	group_key->key_length = gtk_len;

        j_memcpy((uint8_t *)group_key->key_data, (uint8_t *)kde->gtk_encap.gtk,
            32);

	set_key(wpa, group_key);
    }		
    else if (key_idx)
    {
	group_key->key_index  = 0x20000000 | key_idx;
	group_key->key_length = 32;

        j_memcpy((uint8_t *)group_key->key_data, tmp_key_data_buff,
            LEN_EAP_KEY);

	set_key(wpa, group_key);
    }

    jfree(group_key);

    DBG_V(DHOST_WIFI, ("parse_key_data: OK\n"));
}

/****************************************************************************/
/* Default STM function                                                     */
/****************************************************************************/

static void wpa_default_func(void *adapter, void *data)
{
}

/****************************************************************************/
/* STM actions                                                              */
/****************************************************************************/

static void start(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    uint8_t group_index;
    uint8_t pair_index;
    uint8_t mode_index;
    uint8_t *template;
    uint8_t template_len;
    uint8_t tmp_key[40];
    
    DBG_V(DHOST_WIFI, ("start: Enter\n"));

    if (wpa->key_len <= 63)
    {

	hash_key(wpa, 4096, 1, tmp_key); 
	hash_key(wpa, 4096, 2, &tmp_key[SHA_DIGEST_LEN]);
    }
    else
    {
	int_t i;

	for (i = 0; i < 32; i++)
	{
	    tmp_key[i] = convert_to_hex(wpa->key[i * 2]) << 4;
	    tmp_key[i] |= convert_to_hex(wpa->key[i * 2 + 1]);
	}
    }

    j_memcpy(wpa->psk_key.key, tmp_key, 32);

    switch (wpa->sec_ctx->auth_mode)
    {
    case JWIFI_AUTH_MODE_WPA_PSK:
        DBG_I(DHOST_WIFI, ("start: Making RSN IE for WPA PSK\n"));

        template = template_cipher_wpa;
        template_len = template_cipher_wpa_len;
        group_index = 11;
        pair_index = 17;
        mode_index = 23;

        break;
    case JWIFI_AUTH_MODE_WPA2_PSK:
        DBG_I(DHOST_WIFI, ("start: Making RSN IE for WPA2 PSK\n"));

        template = template_cipher_wpa2;
        template_len = template_cipher_wpa2_len;
        group_index = 7;
        pair_index = 13;
        mode_index = 19;

        break;
    default:
        DBG_E(DHOST_WIFI, ("start: Incorrect authentification type\n"));
        return;
    }

    DBG_I(DHOST_WIFI, ("start: Pair = %d, Group = %d\n",
	wpa->sec_ctx->pair_cipher, wpa->sec_ctx->group_cipher));
    
    j_memcpy(wpa->rsn_ie, template, template_len);
    wpa->rsn_ie_len = template_len;
   
    wpa->rsn_ie[group_index] =
	((wpa->sec_ctx->group_cipher == JWIFI_ENCRYPTION_TKIP) ? 0x2 : 0x4);
    
    wpa->rsn_ie[pair_index] =
	((wpa->sec_ctx->pair_cipher == JWIFI_ENCRYPTION_TKIP) ? 0x2 : 0x4);
    
    wpa->rsn_ie[mode_index] = 0x02;

    wpa->encryption_type = wpa->sec_ctx->pair_cipher;

    wpa->sec_ctx->ready = 0;

    jwifi_stm_set_state(stm->stm, STM_WPA_STATE_STARTED);
    
    DBG_V(DHOST_WIFI, ("start: OK\n"));
}

void stop(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    uint8_t key[128];
    uint8_t key_len;
    
    DBG_V(DHOST_WIFI, ("stop: Enter\n"));

    key_len = wpa->key_len;
    j_memcpy(key, wpa->key, wpa->key_len);

    remove_key(wpa);

    jwifi_wpa_init(wpa, wpa->sc);
    jwifi_wpa_set_key(wpa, key, key_len);

    wpa->sec_ctx->ready = 0;

    jwifi_stm_set_state(stm->stm, STM_WPA_STATE_IDLE);
    
    DBG_V(DHOST_WIFI, ("stop: OK\n"));
}

static void eapol_key_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    jwifi_key_descriptor_t *key_desc;
    uint16_t msg_type;
    uint16_t mask;
    uint8_t key_desc_type;
    uint8_t zero_replay[LEN_KEY_DESC_REPLAY];
    uint32_t stm_msg_type;
    
    union {
	jwifi_key_info_t	s;
	uint16_t		w;
    } key_info;

    DBG_V(DHOST_WIFI, ("eapol_key_action: Enter\n"));

    key_desc = (jwifi_key_descriptor_t *)&elem->msg[
	(LENGTH_802_11 + LENGTH_802_1_H + LENGTH_EAPOL_H)];

    DBG_I(DHOST_WIFI, ("key_info Key Description Version  = %d\n", 
        __GF8(key_desc->key_info.byte1, JWIFI_KEY_INFO_KEY_DESC_VER)));
    DBG_I(DHOST_WIFI, ("key_info Key Type = %d\n", 
        __GF8(key_desc->key_info.byte1, JWIFI_KEY_INFO_KEY_TYPE)));
    DBG_I(DHOST_WIFI, ("key_info Key Index = %d\n", 
        __GF8(key_desc->key_info.byte1, JWIFI_KEY_INFO_KEY_INDEX)));
    DBG_I(DHOST_WIFI, ("key_info Install = %d\n", 
        __GF8(key_desc->key_info.byte1, JWIFI_KEY_INFO_INSTALL)));
    DBG_I(DHOST_WIFI, ("key_info Key Ack = %d\n", 
        __GF8(key_desc->key_info.byte1, JWIFI_KEY_INFO_KEY_ACK)));
    DBG_I(DHOST_WIFI, ("key_info Key MIC = %d\n", 
        __GF8(key_desc->key_info.byte0, JWIFI_KEY_INFO_KEY_MIC)));
    DBG_I(DHOST_WIFI, ("key_info Secure = %d\n", 
        __GF8(key_desc->key_info.byte0, JWIFI_KEY_INFO_SECURE)));
    DBG_I(DHOST_WIFI, ("key_info Error = %d\n", 
        __GF8(key_desc->key_info.byte0, JWIFI_KEY_INFO_ERROR)));
    DBG_I(DHOST_WIFI, ("key_info Request = %d\n", 
        __GF8(key_desc->key_info.byte0, JWIFI_KEY_INFO_REQUEST)));
    DBG_I(DHOST_WIFI, ("key_info EKD_DL = %d\n", 
        __GF8(key_desc->key_info.byte0, JWIFI_KEY_INFO_EKD_DL)));

    switch (wpa->sec_ctx->auth_mode)
    {
    case JWIFI_AUTH_MODE_WPA_PSK:
	{
	    DBG_I(DHOST_WIFI, ("eapol_key_action: WPA PSK\n"));

	    key_desc_type = WPA_KEY_DESC;
	    mask = KEY_INFO_WPA_MASK;

	    break;
	}

    case JWIFI_AUTH_MODE_WPA2_PSK:
	{
	    DBG_I(DHOST_WIFI, ("eapol_key_action: WPA2 PSK\n"));

	    key_desc_type = WPA2_KEY_DESC;
	    mask = KEY_INFO_WPA2_MASK;

	    break;
	}

    default:
	{
	    DBG_E(DHOST_WIFI, ("eapol_key_action: Unsupported auth type\n"));
	    return;
	}
    }

    if (key_desc->type != key_desc_type)
    {
	DBG_E(DHOST_WIFI, ("eapol_key_action: Incorrect descriptor type\n"));
	return;
    }

    j_memset(zero_replay, 0, LEN_KEY_DESC_REPLAY);

    if (j_memcmp(key_desc->replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY) <= 0)
    {
	if (j_memcmp(key_desc->replay_counter, zero_replay,
	    LEN_KEY_DESC_REPLAY))
	{
	    DBG_E(DHOST_WIFI, ("eapol_key_action: Incorrect replay counter\n"));
	    return;
	}
    }
   
    j_memcpy(&key_info.s, &key_desc->key_info, sizeof(jwifi_key_info_t));

    if (__GF8(key_info.s.byte1, JWIFI_KEY_INFO_KEY_INDEX))
	key_info.s.byte1 |= JWIFI_KEY_INFO_KEY_INDEX;

    msg_type = uw_letoh16(key_info.w) & mask;

    switch (msg_type)
    {
    case MSG_TYPE_WPA_PAIR1:
	stm_msg_type = STM_WPA_MSG_PAIR1;
	break;

    case MSG_TYPE_WPA1_PAIR3:
    case MSG_TYPE_WPA2_PAIR3:
	stm_msg_type = STM_WPA_MSG_PAIR3;
	break;

    case MSG_TYPE_WPA1_GROUP1:
    case MSG_TYPE_WPA2_GROUP1:
	stm_msg_type = STM_WPA_MSG_GROUP1;
	break;

    default:
	DBG_E(DHOST_WIFI, ("eapol_key_action: Unsupported message\n"));
	return;
    }
	
    jwifi_mlme_enqueue(sc->mlme, WPA_STATE_MACHINE, stm_msg_type,
	elem->msg_len, elem->msg);

    DBG_V(DHOST_WIFI, ("eapol_key_action: OK\n"));
}

static void pair_msg_1(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    uint8_t ptk[80];
    uint8_t *out_buff = NULL;
    jwifi_header_802_11_t out_hdr;
    uint8_t ack_rate = RATE_2;
    uint16_t ack_duration = 0;
    uint32_t frame_len = 0;
    jwifi_eapol_packet_t *msg1;
    jwifi_eapol_packet_t packet;
    uint8_t mic[16];
    
    uint8_t eap_head[8] = { 0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00, 0x88, 0x8e };
    
    DBG_V(DHOST_WIFI, ("pair_msg_1: Enter\n"));

    msg1 = (jwifi_eapol_packet_t *)&elem->msg[LENGTH_802_11 + LENGTH_802_1_H];

    j_memcpy(wpa->replay_counter, (uint8_t *)msg1->key_desc.replay_counter,
	LEN_KEY_DESC_REPLAY);
    
    j_memcpy(wpa->a_nonce, (uint8_t *)msg1->key_desc.key_nonce,
        LEN_KEY_DESC_NONCE);

    gen_random(wpa, wpa->s_nonce);  
    
    count_ptk(wpa->psk_key.key, wpa->a_nonce, sc->link.bssid,
	wpa->s_nonce, sc->mac_address, ptk, LEN_PTK);

    j_memcpy(wpa->ptk, ptk, LEN_PTK);

    sc->ad.sequence = ((sc->ad.sequence) + 1) & (MAX_SEQ_NUMBER);
    
    mac_header_init(sc, 0, sc->link.bssid, sc->link.bssid, &out_hdr);

    ack_rate = sc->ad.port_cfg.expected_ack_rate[sc->ad.port_cfg.tx_rate];
    ack_duration = jwifi_tx_calc_duration(sc, ack_rate, 14);
    out_hdr.duration = sc->ad.port_cfg.dsifs + ack_duration;
    
    j_memset(&packet, 0, sizeof(jwifi_eapol_packet_t));

    packet.version = EAPOL_VER;
    packet.type = EAP_TYPE_KEY;

    if (wpa->sec_ctx->auth_mode == JWIFI_AUTH_MODE_WPA_PSK)
	packet.key_desc.type = RSN_KEY_DESC;
    else
	packet.key_desc.type = WPA2_KEY_DESC;

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
        __SF8((uint8_t *)&packet.key_desc.key_info.byte1,
            JWIFI_KEY_INFO_KEY_DESC_VER, 2);
        break;
    case JWIFI_ENCRYPTION_TKIP:
        __SF8((uint8_t *)&packet.key_desc.key_info.byte1,
            JWIFI_KEY_INFO_KEY_DESC_VER, 1);
        break;
    default:
        DBG_E(DHOST_WIFI, ("pair_msg_1: Unsupported encryption type\n"));
        return;
    }
    
    packet.key_desc.key_data_len[1] = wpa->rsn_ie_len;
    
    j_memcpy((uint8_t *)packet.key_desc.key_data, wpa->rsn_ie, wpa->rsn_ie_len);
   
    packet.len[1] = sizeof(jwifi_key_descriptor_t) - MAX_LEN_OF_RSNIE + 
	packet.key_desc.key_data_len[1];

    packet.key_desc.key_length[0] = msg1->key_desc.key_length[0];
    packet.key_desc.key_length[1] = msg1->key_desc.key_length[1];
    __SF8((uint8_t *)&packet.key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_TYPE,
        1);
    __SF8((uint8_t *)&packet.key_desc.key_info.byte0, JWIFI_KEY_INFO_KEY_MIC,
        1);

    j_memcpy((uint8_t *)packet.key_desc.key_nonce, wpa->s_nonce,
        LEN_KEY_DESC_NONCE);

    j_memcpy((uint8_t *)packet.key_desc.replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY);

    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("pair_msg_1: Allocate memory failed\n"));
	return;
    }
    
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);

    j_memset(mic, 0, sizeof(mic));

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
	{
	    uint8_t digest[80];

	    hmac_sha1(out_buff, frame_len, ptk, LEN_EAP_MICK, digest);
	    j_memcpy(mic, digest, LEN_KEY_DESC_MIC);

	    break;
	}
    case JWIFI_ENCRYPTION_TKIP:
        hmac_md5(ptk, LEN_EAP_MICK, out_buff, frame_len, mic);
        break;
    default:
        DBG_E(DHOST_WIFI, ("pair_msg_1: Unsupported encryption type\n"));
        return;
    }
    
    j_memcpy((uint8_t *)packet.key_desc.key_mic, mic, LEN_KEY_DESC_MIC);

    frame_len = 0;

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &out_hdr, 
        sizeof(jwifi_header_802_11_t));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &eap_head, sizeof(eap_head));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);

    jwifi_tx_mgt_send(sc, out_buff, frame_len);

    jwifi_stm_set_state(stm->stm, STM_WPA_STATE_WAIT_PAIR3);
    
    DBG_V(DHOST_WIFI, ("pair_msg_1: OK\n"));
}

static void pair_msg_3(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    uint8_t *out_buff = NULL;
    jwifi_header_802_11_t out_hdr;
    uint8_t ack_rate = RATE_2;
    uint16_t ack_duration = 0;
    uint32_t frame_len = 0;
    jwifi_eapol_packet_t *msg3;
    jwifi_eapol_packet_t packet;
    uint8_t mic[16];
    uint8_t old_mic[16];
    jwifi_802_11_key_t *peer_key;
    uint8_t *key_buf;
    uint8_t eap_head[8] = { 0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00, 0x88, 0x8e };
    uint8_t key_desc_ver;
    uint8_t *key_data = NULL;
    uint8_t *mpool = NULL;
    uint8_t *desc_key_data = NULL;
    
    DBG_V(DHOST_WIFI, ("pair_msg_3: Enter\n"));

    msg3 = (jwifi_eapol_packet_t *)&elem->msg[LENGTH_802_11 + LENGTH_802_1_H];

    if (wpa->sec_ctx->auth_mode == JWIFI_AUTH_MODE_WPA2_PSK)
    {
	uint8_t *p = (uint8_t *)msg3;
	
	mpool = (uint8_t *)jmalloc(1056, M_ZERO);

	if (!mpool)
	{
	    DBG_E(DHOST_WIFI, ("pair_msg_3: No memory\n"));
	    return;
	}

	key_data = (uint8_t *)ROUND_UP(mpool, 4);
	desc_key_data = (uint8_t *)ROUND_UP(key_data + 512, 4);

	j_memset(desc_key_data, 0, 512);
	
	j_memcpy(desc_key_data,
	    &p[sizeof(jwifi_eapol_packet_t) - MAX_LEN_OF_RSNIE],
	    msg3->key_desc.key_data_len[1]);
    }
    
    key_desc_ver = __GF8(msg3->key_desc.key_info.byte1,
	JWIFI_KEY_INFO_KEY_DESC_VER);

    j_memcpy(old_mic, (uint8_t *)msg3->key_desc.key_mic, LEN_KEY_DESC_MIC);
    j_memset((uint8_t *)msg3->key_desc.key_mic, 0, LEN_KEY_DESC_MIC);

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
	{
	    uint8_t digest[80];

	    if (key_desc_ver != 2)
	    {
		DBG_E(DHOST_WIFI, ("pair_msg_3: Invalid key version\n"));
		goto Exit;
	    }

	    hmac_sha1((uint8_t *)msg3, msg3->len[1] + 4, wpa->ptk, 
                LEN_EAP_MICK, digest);

	    j_memcpy(mic, digest, LEN_KEY_DESC_MIC);

	    break;
	}
    case JWIFI_ENCRYPTION_TKIP:
        if (key_desc_ver != 1)
        {
            DBG_E(DHOST_WIFI, ("pair_msg_3: Invalid key version\n"));
            goto Exit;
        }

        hmac_md5(wpa->ptk, LEN_EAP_MICK, (uint8_t *)msg3, msg3->len[1] + 4,
            mic);
        break;
    default:
        DBG_E(DHOST_WIFI, ("pair_msg_3: Unsupported encryption type\n"));
        goto Exit;
    }

    if (j_memcmp(old_mic, mic, LEN_KEY_DESC_MIC))
    {
	DBG_E(DHOST_WIFI, ("pair_msg_3: MIC Different in msg 3 of 4-way "
            "handshake\n"));
	goto Exit;
    }

    DBG_I(DHOST_WIFI, ("pair_msg_3: MIC Valid in msg 3 of 4-way handshake\n"));

    if (j_memcmp((uint8_t *)msg3->key_desc.replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY) <= 0)
    {
	DBG_E(DHOST_WIFI, ("pair_msg_3: Replay counter less than exists\n"));
	goto Exit;
    }

    j_memcpy(wpa->replay_counter, (uint8_t *)msg3->key_desc.replay_counter,
	LEN_KEY_DESC_REPLAY);		

    if (j_memcmp(wpa->a_nonce, (uint8_t *)msg3->key_desc.key_nonce,
        LEN_KEY_DESC_NONCE))
    {
	DBG_E(DHOST_WIFI, ("pair_msg_3: Key nonce is not equal\n"));
	goto Exit;
    }

    if (wpa->sec_ctx->auth_mode == JWIFI_AUTH_MODE_WPA2_PSK)
    {
	DBG_I(DHOST_WIFI, ("pair_msg_3: Processing WPA2 addition\n"));
	
	switch (wpa->encryption_type)
	{
	case JWIFI_ENCRYPTION_AES:
	    {
		DBG_I(DHOST_WIFI, ("pair_msg_3: WPA2 --> AES\n"));
		
		aes_gtk_key_unwrap(&wpa->ptk[16], key_data,
		    msg3->key_desc.key_data_len[1], desc_key_data);

		break;
	    }

	case JWIFI_ENCRYPTION_TKIP:
	    {
		uint8_t key[32];
		int_t i;

		DBG_I(DHOST_WIFI, ("pair_msg_3: WPA2 --> TKIP\n"));
		
		j_memcpy(key, (uint8_t *)msg3->key_desc.key_iv, 16);
		j_memcpy(&key[16], &wpa->ptk[16], 16);

		jwifi_arcfour_init(&wpa->af_ctx, key, 32);

		for (i = 0; i < 256; i++)
		    jwifi_arcfour_byte(&wpa->af_ctx);

		jwifi_arcfour_decrypt(&wpa->af_ctx, key_data, desc_key_data,
		    msg3->key_desc.key_data_len[1]);

		break;
	    }
	    
	default:
	    {
		DBG_E(DHOST_WIFI, ("pair_msg_3: Unsupported encryption "
		    "type\n"));

		goto Exit;
	    }
	}

	parse_key_data(wpa, key_data, msg3->key_desc.key_data_len[1],
	    0, 0);

	DBG_I(DHOST_WIFI, ("pair_msg_3: WPA2 --> parse_key_data OK\n"));
    }

    sc->ad.sequence = ((sc->ad.sequence) + 1) & (MAX_SEQ_NUMBER);
    
    mac_header_init(sc, 0, sc->link.bssid, sc->link.bssid, &out_hdr);

    ack_rate = sc->ad.port_cfg.expected_ack_rate[sc->ad.port_cfg.tx_rate];
    ack_duration = jwifi_tx_calc_duration(sc, ack_rate, 14);
    out_hdr.duration = sc->ad.port_cfg.dsifs + ack_duration;
    
    j_memset(&packet, 0, sizeof(jwifi_eapol_packet_t));

    packet.version = EAPOL_VER;
    packet.type = EAP_TYPE_KEY;
    packet.key_desc.type = RSN_KEY_DESC;
    packet.len[1] = sizeof(jwifi_key_descriptor_t) - MAX_LEN_OF_RSNIE;

    __SF8((uint8_t *)&packet.key_desc.key_info.byte1,
        JWIFI_KEY_INFO_KEY_DESC_VER,
        __GF8(msg3->key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_DESC_VER));

    packet.key_desc.key_length[0] = msg3->key_desc.key_length[0];
    packet.key_desc.key_length[1] = msg3->key_desc.key_length[1];

    __SF8((uint8_t *)&packet.key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_TYPE,
        1);
    __SF8((uint8_t *)&packet.key_desc.key_info.byte0, JWIFI_KEY_INFO_KEY_MIC,
        1);

    __SF8((uint8_t *)&packet.key_desc.key_info.byte0, JWIFI_KEY_INFO_SECURE,
	__GF8(msg3->key_desc.key_info.byte0, JWIFI_KEY_INFO_SECURE));

    j_memcpy((uint8_t *)packet.key_desc.replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY);

    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("pair_msg_3: Allocate memory failed\n"));
	goto Exit;
    }

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);
    
    j_memset(mic, 0, sizeof(mic));
  
    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
	{
	    uint8_t digest[80];

	    hmac_sha1(out_buff, frame_len, wpa->ptk, LEN_EAP_MICK, digest);
	    j_memcpy(mic, digest, LEN_KEY_DESC_MIC);

	    break;
	}
	
    case JWIFI_ENCRYPTION_TKIP:
	{
	    hmac_md5(wpa->ptk, LEN_EAP_MICK, out_buff, frame_len, mic);
	    break;
	}
	
    default:
	{
	    DBG_E(DHOST_WIFI, ("pair_msg_3: Unsupported encryption type\n"));
	    goto Exit;
	}
    }

    j_memcpy((uint8_t *)packet.key_desc.key_mic, mic, LEN_KEY_DESC_MIC);
    
    frame_len = 0;

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &out_hdr, 
        sizeof(jwifi_header_802_11_t));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &eap_head, sizeof(eap_head));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);

    key_buf = (uint8_t *)jmalloc(2048, M_ZERO);

    if (!key_buf)
    {
	DBG_E(DHOST_WIFI, ("pair_msg_3: No memory\n"));
        goto Exit;
    }
  
    peer_key = (jwifi_802_11_key_t *)key_buf;

    peer_key->length = sizeof(jwifi_802_11_key_t) + LEN_EAP_KEY;
    peer_key->key_index = 0xe0000000;
    peer_key->key_length = msg3->key_desc.key_length[0] * 256 + 
        msg3->key_desc.key_length[1];

    jwifi_mac_copy((uint8_t *)peer_key->bssid, sc->link.bssid);
    j_memcpy(&peer_key->key_rsc, (uint8_t *)msg3->key_desc.key_rsc,
        LEN_KEY_DESC_RSC);
    j_memcpy((uint8_t *)peer_key->key_data, &wpa->ptk[32], LEN_EAP_KEY);

    set_key(wpa, peer_key);
    
    jwifi_tx_mgt_send(sc, out_buff, frame_len);
    out_buff = NULL;

    switch (wpa->sec_ctx->auth_mode)
    {
    case JWIFI_AUTH_MODE_WPA_PSK:
	jwifi_stm_set_state(stm->stm, STM_WPA_STATE_WAIT_GROUP1);
	break;

    case JWIFI_AUTH_MODE_WPA2_PSK:
	jwifi_stm_set_state(stm->stm, STM_WPA_STATE_READY);
	
	jwifi_mlme_enqueue(sc->mlme, WPA_STATE_MACHINE, STM_WPA_MSG_READY,
	    0, NULL);

	break;

    default:
	DBG_E(DHOST_WIFI, ("pair_msg_3: Incorrect auth type\n"));
	goto Exit;
    }

Exit:
    
    if (mpool)
	jfree(mpool);

    if (out_buff)
	jfree(out_buff);
   
    if (key_buf)
	jfree(key_buf);
    
    DBG_V(DHOST_WIFI, ("pair_msg_3: OK\n"));
}

static void group_msg_1(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    uint32_t msg_len = elem->msg_len;
    uint8_t *msg = (uint8_t *)elem->msg;
    uint8_t *out_buff = NULL;
    uint32_t frame_len = 0;
    jwifi_eapol_packet_t packet;
    jwifi_eapol_packet_t *group;
    uint8_t mic[16];
    uint8_t old_mic[16];
    uint8_t key[32];
    uint8_t *mpool;
    uint8_t *msg_buff;
    uint8_t *key_data;
    uint8_t hdr_802_3[14];
    uint8_t *desc_key_data;
    uint8_t eap_head[8] = { 0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00, 0x88, 0x8e };
    uint8_t key_desc_ver;

    DBG_V(DHOST_WIFI, ("group_msg_1: Enter\n"));

    mpool = (uint8_t *)jmalloc(3104, M_ZERO);

    if (!mpool)
    {
	DBG_E(DHOST_WIFI, ("group_msg_1: No memory\n"));
	goto Exit;
    }
    
    msg_buff = (uint8_t *)ROUND_UP(mpool, 4);
    key_data = (uint8_t *)ROUND_UP(msg_buff + 2048, 4);
    desc_key_data = (uint8_t *)ROUND_UP(key_data + 512, 4);

    if (!j_memcmp(&msg[LENGTH_802_11 + 8], eap_head, LENGTH_802_1_H))
    {
	DBG_E(DHOST_WIFI, ("group_msg_1: EAP Head\n"));
	j_memcpy(msg_buff, msg, LENGTH_802_11);
	j_memcpy(&msg_buff[LENGTH_802_11], &msg[LENGTH_802_11 + 8], (msg_len ));
    }
    else
    {
	j_memcpy(msg_buff, msg, msg_len);
    }

    /* Process Group message 1 frame */
    group = (jwifi_eapol_packet_t *)&msg_buff[LENGTH_802_11 + LENGTH_802_1_H];

    /* Store KeyData, protect received data more than MAX_LEN_OF_RSNIE */
    j_memset(desc_key_data, 0, 512);

    j_memcpy(desc_key_data, &msg_buff[LENGTH_802_11 + LENGTH_802_1_H +
	sizeof(jwifi_eapol_packet_t) - MAX_LEN_OF_RSNIE], 
	group->key_desc.key_data_len[1]);

    key_desc_ver = __GF8(group->key_desc.key_info.byte1,
	JWIFI_KEY_INFO_KEY_DESC_VER);

    j_memcpy(old_mic, (uint8_t *)group->key_desc.key_mic, LEN_KEY_DESC_MIC);
    j_memset((uint8_t *)group->key_desc.key_mic, 0, LEN_KEY_DESC_MIC);
    
    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
	{
	    uint8_t digest[80];

	    if (key_desc_ver != 2)
	    {
		DBG_E(DHOST_WIFI, ("group_msg_1: Invalid key version\n"));
		goto Exit;
	    }

	    hmac_sha1((uint8_t *)group, group->len[1] + 4, wpa->ptk, 
                LEN_EAP_MICK, digest);

	    j_memcpy(mic, digest, LEN_KEY_DESC_MIC);

	    break;
	}
    case JWIFI_ENCRYPTION_TKIP:
        if (key_desc_ver != 1)
        {
            DBG_E(DHOST_WIFI, ("group_msg_1: Invalid key version\n"));
            goto Exit;
        }

        hmac_md5(wpa->ptk, LEN_EAP_MICK, (uint8_t *)group, group->len[1] + 4, 
            mic);
        break;
    default:
        DBG_E(DHOST_WIFI, ("group_msg_1: Unsupported encryption type\n"));
        goto Exit;
    }
   
    if (j_memcmp((uint8_t *)group->key_desc.replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY) <= 0)
    {
	DBG_E(DHOST_WIFI, ("group_msg_1: Replay counter less than exists\n"));
	goto Exit;
    }
    
    j_memcpy(wpa->replay_counter, (uint8_t *)group->key_desc.replay_counter,
	LEN_KEY_DESC_REPLAY);

    if (j_memcmp(old_mic, mic, LEN_KEY_DESC_MIC))
    {
	DBG_E(DHOST_WIFI, ("group_msg_1: MIC Different in group msg 1 of 2-way "
            "handshake\n"));
	goto Exit;
    }

    DBG_I(DHOST_WIFI, ("group_msg_1: MIC Valid in group msg 1 of 2-way "
        "handshake\n"));

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
        j_memset(key_data, 0, 128);

        aes_gtk_key_unwrap(&wpa->ptk[16], key_data,
            group->key_desc.key_data_len[1], desc_key_data);       

        parse_key_data(wpa, key_data, group->key_desc.key_data_len[1],
            __GF8(group->key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_INDEX),
            1);

        break;
    case JWIFI_ENCRYPTION_TKIP:
	{
	    int_t i;

            j_memcpy(key, (uint8_t *)group->key_desc.key_iv, 16);
	    j_memcpy(&key[16], &wpa->ptk[16], 16);

	    jwifi_arcfour_init(&wpa->af_ctx, key, 32);

	    for (i = 0; i < 256; i ++)
		jwifi_arcfour_byte(&wpa->af_ctx);

	    jwifi_arcfour_decrypt(&wpa->af_ctx, key_data, desc_key_data,
		group->key_desc.key_data_len[1]);

	    parse_key_data(wpa, key_data, group->key_desc.key_data_len[1],
		__GF8(group->key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_INDEX),
		1);

	    break;
	}
    default:
        DBG_E(DHOST_WIFI, ("group_msg_1: Unsupported encryption type\n"));
        goto Exit;
    }

    sc->ad.sequence = ((sc->ad.sequence) + 1) & (MAX_SEQ_NUMBER);

    hdr_8023_init(sc, sc->link.bssid, hdr_802_3);

    j_memset(&packet, 0, sizeof(jwifi_eapol_packet_t));

    packet.version = EAPOL_VER;
    packet.type = EAP_TYPE_KEY;
    packet.key_desc.type = RSN_KEY_DESC;
    packet.len[1] = sizeof(jwifi_key_descriptor_t) - MAX_LEN_OF_RSNIE;

    __SF8((uint8_t *)&packet.key_desc.key_info.byte1,
        JWIFI_KEY_INFO_KEY_DESC_VER,
	__GF8(group->key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_DESC_VER));

    __SF8((uint8_t *)&packet.key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_INDEX,
	__GF8(group->key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_INDEX));

    packet.key_desc.key_length[0] = group->key_desc.key_length[0];
    packet.key_desc.key_length[1] = group->key_desc.key_length[1];
    
    __SF8((uint8_t *)&packet.key_desc.key_info.byte1, JWIFI_KEY_INFO_KEY_TYPE,
        0);
    __SF8((uint8_t *)&packet.key_desc.key_info.byte0, JWIFI_KEY_INFO_KEY_MIC,
        1);

    if (wpa->sec_ctx->auth_mode == JWIFI_AUTH_MODE_WPA_PSK)
    {
	__SF8((uint8_t *)&packet.key_desc.key_info.byte0,
	    JWIFI_KEY_INFO_SECURE, 1);
    }

    j_memcpy((uint8_t *)packet.key_desc.replay_counter, wpa->replay_counter,
	LEN_KEY_DESC_REPLAY);

    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("group_msg_1: Allocate memory failed\n"));
	goto Exit;
    }

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);
    
    j_memset(mic, 0, sizeof(mic));

    switch (wpa->encryption_type)
    {
    case JWIFI_ENCRYPTION_AES:
	{
	    uint8_t digest[80];

	    hmac_sha1(out_buff, frame_len, wpa->ptk, LEN_EAP_MICK, digest);
	    j_memcpy(mic, digest, LEN_KEY_DESC_MIC);

	    break;
	}
    case JWIFI_ENCRYPTION_TKIP:
        hmac_md5(wpa->ptk, LEN_EAP_MICK, out_buff, frame_len, mic);
        break;
    default:
        DBG_E(DHOST_WIFI, ("group_msg_1: Unsupported encryption type\n"));
        goto Exit;
    }
    
    j_memcpy((uint8_t *)packet.key_desc.key_mic, mic, LEN_KEY_DESC_MIC);
    
    frame_len = 0;

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, hdr_802_3, LENGTH_802_3);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &packet, packet.len[1] + 4);

    send_as_data(wpa, out_buff, frame_len);

    jwifi_stm_set_state(stm->stm, STM_WPA_STATE_READY);
    jwifi_mlme_enqueue(sc->mlme, WPA_STATE_MACHINE, STM_WPA_MSG_READY, 0, NULL);

Exit:

    if (mpool)
	jfree(mpool);
    
    DBG_V(DHOST_WIFI, ("group_msg_1: OK\n"));
}

void ready(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;
    
    DBG_V(DHOST_WIFI, ("ready: Enter\n"));

    wpa->sec_ctx->ready = 1;

    DBG_V(DHOST_WIFI, ("ready: OK\n"));
}

/****************************************************************************/
/* Common STM functions                                                     */
/****************************************************************************/

result_t jwifi_mlme_wpa_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_wpa_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }

    rc = jwifi_stm_init(STM_WPA_STATE_MAX, STM_WPA_MSG_MAX, STM_WPA_STATE_IDLE,
	wpa_default_func, (void *)stm, (void **)&stm->stm);
    
    if (rc)
	goto Error;

    /* Column 1 */
    
    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_IDLE,
	STM_WPA_MSG_START, start);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_IDLE,
	STM_WPA_MSG_STOP, stop);
    
    /* Column 2 */

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_STARTED,
	STM_WPA_MSG_STOP, stop);
    
    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_STARTED,
	STM_WPA_MSG_EAPOL_KEY, eapol_key_action);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_STARTED,
	STM_WPA_MSG_PAIR1, pair_msg_1);

    /* Column 3 */

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_PAIR3,
	STM_WPA_MSG_STOP, stop);
    
    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_PAIR3,
	STM_WPA_MSG_EAPOL_KEY, eapol_key_action);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_PAIR3,
	STM_WPA_MSG_PAIR1, pair_msg_1);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_PAIR3,
	STM_WPA_MSG_PAIR3, pair_msg_3);

    /* Column 4 */

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_GROUP1,
	STM_WPA_MSG_STOP, stop);
    
    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_GROUP1,
	STM_WPA_MSG_EAPOL_KEY, eapol_key_action);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_GROUP1,
	STM_WPA_MSG_PAIR1, pair_msg_1);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_GROUP1,
	STM_WPA_MSG_PAIR3, pair_msg_3);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_WAIT_GROUP1,
	STM_WPA_MSG_GROUP1, group_msg_1);
    
    /* Column 5 */

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_STOP, stop);
    
    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_EAPOL_KEY, eapol_key_action);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_PAIR1, pair_msg_1);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_PAIR3, pair_msg_3);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_GROUP1, group_msg_1);

    jwifi_stm_set_action(stm->stm, STM_WPA_STATE_READY,
	STM_WPA_MSG_READY, ready);
    
    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_wpa_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_wpa_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_wpa_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_wpa_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_wpa_reset((void *)stm);

    if (stm->stm)
    {
	jwifi_stm_uninit(stm->stm);
	stm->stm = NULL;
    }

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_wpa_uninit: OK\n"));
}

void *jwifi_mlme_wpa_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_wpa_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    jwifi_stm_reset(stm->stm);
}

