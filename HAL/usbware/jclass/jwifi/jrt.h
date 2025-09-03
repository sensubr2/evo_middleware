/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_H_INCLUDED_
#define _JRT_H_INCLUDED_

/* Macros for flag and ref count operations */

#define JRT_OPSTATUS_SET_FLAG(_sc, _F) \
    ((_sc)->ad.port_cfg.op_status_flags |= (_F))
#define JRT_OPSTATUS_CLEAR_FLAG(_sc, _F) \
    ((_sc)->ad.port_cfg.op_status_flags &= ~(_F))
#define JRT_OPSTATUS_TEST_FLAG(_sc, _F) \
    (((_sc)->ad.port_cfg.op_status_flags & (_F)) != 0)

#define NDIS_802_11_LENGTH_RATES	8

typedef enum jwifi_preamble {
    RT_802_11_PREAMBLE_LONG,
    RT_802_11_PREAMBLE_SHORT,
    RT_802_11_PREAMBLE_AUTO
} jwifi_preamble_t;

typedef enum jwifi_phy_mode {
    PHY_11BG_MIXED,
    PHY_11B,
    PHY_11A,
    PHY_11ABG_MIXED,
    PHY_11G
} jwifi_phy_mode_t;

typedef enum jwifi_abg_band_state {
    UNKNOWN_BAND,
    BG_BAND,
    A_BAND
} jwifi_abg_band_state_t;

/* Authentication modes */
typedef enum jwifi_auth_mode {
    JWIFI_AUTH_MODE_OPEN = 0,
    JWIFI_AUTH_MODE_SHARED,
    JWIFI_AUTH_MODE_AUTO_SWITCH,
    JWIFI_AUTH_MODE_WPA,
    JWIFI_AUTH_MODE_WPA_PSK,
    JWIFI_AUTH_MODE_WPA_NONE,
    JWIFI_AUTH_MODE_WPA2,
    JWIFI_AUTH_MODE_WPA2_PSK,    
    JWIFI_AUTH_MODE_MAX
} jwifi_auth_mode_t;

typedef uint8_t jrt_ndis_802_11_rates_t[NDIS_802_11_LENGTH_RATES];

/* Encryption types */
typedef enum jwifi_encryption_e {
    JWIFI_ENCRYPTION_WEP = 0,
    JWIFI_ENCRYPTION_NONE = 1,
    JWIFI_ENCRYPTION_TKIP = 4,
    JWIFI_ENCRYPTION_AES = 6
} jwifi_encryption_t;

/* Cipher alg */
typedef enum jwifi_chipher_alg_e {
    JWIFI_CIPHER_ALG_NONE = 0,
    JWIFI_CIPHER_ALG_WEP64,
    JWIFI_CIPHER_ALG_WEP128,
    JWIFI_CIPHER_ALG_TKIP,
    JWIFI_CIPHER_ALG_AES,
    JWIFI_CIPHER_ALG_CKIP64,
    JWIFI_CIPHER_ALG_CKIP128,
    JWIFI_CIPHER_ALG_TKIP_NO_MIC
} jwifi_chipher_alg_t;

/* Length definitions */
#define MAC_ADDR_LEN			6
#define TIMESTAMP_LEN			8
#define MAX_LEN_OF_SUPPORTED_RATES	12
#define MAX_NUM_OF_CHANNELS		43
#define MAX_NUM_OF_A_CHANNELS		24
#define J52_CHANNEL_START_OFFSET	38
#define MAX_LEN_OF_SSID			32
#define CIPHER_TEXT_LEN			128

#define MAX_TX_POWER_LEVEL		100	/* mW */
#define MAX_RSSI_TRIGGER		-10	/* dBm */
#define MIN_RSSI_TRIGGER		-200	/* dBm */
#define MAX_FRAG_THRESHOLD		2346	/* byte count */
#define MIN_FRAG_THRESHOLD		256	/* byte count */
#define MAX_RTS_THRESHOLD		2347	/* byte count */

/* Key definitions */
#define MAX_LEN_OF_SHARE_KEY		16

/* BSS Type definitions */
#define BSS_ADHOC			0
#define BSS_INFRA			1
#define BSS_ANY				2

/* IE code */
#define IE_SSID                           0
#define IE_SUPP_RATES                     1
#define IE_FH_PARM                        2
#define IE_DS_PARM                        3
#define IE_CF_PARM                        4
#define IE_TIM                            5
#define IE_IBSS_PARM                      6
#define IE_COUNTRY                        7
#define IE_802_11D_REQUEST                10
#define IE_QBSS_LOAD                      11
#define IE_EDCA_PARAMETER                 12
#define IE_TSPEC                          13 
#define IE_TCLAS                          14
#define IE_SCHEDULE                       15
#define IE_CHALLENGE_TEXT                 16
#define IE_POWER_CONSTRAINT               32
#define IE_POWER_CAPABILITY               33
#define IE_TPC_REQUEST                    34
#define IE_TPC_REPORT                     35
#define IE_SUPP_CHANNELS                  36
#define IE_CHANNEL_SWITCH_ANNOUNCEMENT    37
#define IE_MEASUREMENT_REQUEST            38
#define IE_MEASUREMENT_REPORT             39
#define IE_QUIET                          40
#define IE_IBSS_DFS                       41
#define IE_ERP                            42
#define IE_TS_DELAY                       43
#define IE_TCLAS_PROCESSING               44
#define IE_QOS_CAPABILITY                 45
#define IE_EXT_SUPP_RATES                 50
#define IE_WPA                            221
#define IE_VENDOR_SPECIFIC                221
#define IE_RSN                            48
#define IE_WPA2                           48 

/* Entry number for each DMA descriptor ring */
#define BUFFER_SIZE		2400
#define	MAX_FRAME_SIZE		2346
#define	MAX_CLIENT		2

/*****************************************************************************/
/* Flags                                                                     */
/*****************************************************************************/

/* STA operation status flags */
#define JRT_F_OP_STATUS_SHORT_SLOT_INUSED	0x00000008UL
#define JRT_F_OP_STATUS_SHORT_PREAMBLE_INUSED	0x00000010UL
#define JRT_F_OP_STATUS_RECEIVE_DTIM		0x00000020UL
#define JRT_F_OP_STATUS_TX_RATE_SWITCH_ENABLED	0x00000040UL

/*****************************************************************************/
/* MAC Header                                                                */
/*****************************************************************************/

#define BTYPE_MGMT	0
#define BTYPE_CNTL	1
#define BTYPE_DATA	2

/* Management frame */
#define SUBTYPE_ASSOC_REQ           0
#define SUBTYPE_ASSOC_RSP           1
#define SUBTYPE_REASSOC_REQ         2
#define SUBTYPE_REASSOC_RSP         3
#define SUBTYPE_PROBE_REQ           4
#define SUBTYPE_PROBE_RSP           5
#define SUBTYPE_BEACON              8
#define SUBTYPE_ATIM                9
#define SUBTYPE_DISASSOC            10
#define SUBTYPE_AUTH                11
#define SUBTYPE_DEAUTH              12
#define SUBTYPE_ACTION              13

/* Control Frame */
#define SUBTYPE_BLOCK_ACK_REQ       8
#define SUBTYPE_BLOCK_ACK           9
#define SUBTYPE_PS_POLL             10
#define SUBTYPE_RTS                 11
#define SUBTYPE_CTS                 12
#define SUBTYPE_ACK                 13
#define SUBTYPE_CFEND               14
#define SUBTYPE_CFEND_CFACK         15

/* Data Frame */
#define SUBTYPE_DATA                0
#define SUBTYPE_DATA_CFACK          1
#define SUBTYPE_DATA_CFPOLL         2
#define SUBTYPE_DATA_CFACK_CFPOLL   3
#define SUBTYPE_NULL_FUNC           4
#define SUBTYPE_CFACK               5
#define SUBTYPE_CFPOLL              6
#define SUBTYPE_CFACK_CFPOLL        7
#define SUBTYPE_QDATA               8
#define SUBTYPE_QDATA_CFACK         9
#define SUBTYPE_QDATA_CFPOLL        10
#define SUBTYPE_QDATA_CFACK_CFPOLL  11
#define SUBTYPE_QOS_NULL            12
#define SUBTYPE_QOS_CFACK           13
#define SUBTYPE_QOS_CFPOLL          14
#define SUBTYPE_QOS_CFACK_CFPOLL    15

#define	LENGTH_802_11			24
#define LENGTH_802_11_WITH_ADDR4	30
#define	LENGTH_802_11_AND_H		30
#define	LENGTH_802_11_CRC_H		34
#define	LENGTH_802_11_CRC		28
#define	LENGTH_802_3			14
#define LENGTH_802_3_TYPE		2
#define LENGTH_802_1_H			8
#define LENGTH_EAPOL_H			4
#define	LENGTH_CRC			4
#define	MAX_SEQ_NUMBER			0x0fff

/* MAC Control Registers - base address 0x3000 */
#define MAC_CSR0            0x3000
#define MAC_CSR1            0x3004
#define MAC_CSR2            0x3008
#define MAC_CSR3            0x300c
#define MAC_CSR4            0x3010
#define MAC_CSR5            0x3014
#define MAC_CSR6            0x3018
#define MAC_CSR7            0x301c
#define MAC_CSR8            0x3020  /* SIFS/EIFS */
#define MAC_CSR9            0x3024
#define MAC_CSR10           0x3028  /* power state configuration */
#define MAC_CSR11           0x302c  /* Power state transition time */
#define MAC_CSR12           0x3030  /* power state */
#define MAC_CSR13           0x3034  /* GPIO */
#define MAC_CSR14           0x3038  /* LED control */
#define MAC_CSR15           0x303c  /* NAV control */

/* TXRX control registers - base address 0x3000 */
#define TXRX_CSR0           0x3040
#define TXRX_CSR1           0x3044
#define TXRX_CSR2           0x3048
#define TXRX_CSR3           0x304c
#define TXRX_CSR4           0x3050
#define TXRX_CSR5           0x3054
#define TXRX_CSR6           0x3058  /* ACK/CTS payload consumed time */
#define TXRX_CSR7           0x305c  /* ACK/CTS payload consumed time */
#define TXRX_CSR8           0x3060  /* ACK/CTS payload consumed time */
#define TXRX_CSR9           0x3064  /* BEACON SYNC */
#define TXRX_CSR10          0x3068  /* BEACON alignment */
#define TXRX_CSR11          0x306c  /* AES mask */
#define TXRX_CSR12          0x3070  /* TSF low 32 */
#define TXRX_CSR13          0x3074  /* TSF high 32 */
#define TXRX_CSR14          0x3078  /* TBTT timer */
#define TXRX_CSR15          0x307c  /* TKIP MIC priority byte "AND" mask */

/* PHY control registers - base address 0x3000 */
#define PHY_CSR0            0x3080  /* RF/PS control */
#define PHY_CSR1            0x3084
#define PHY_CSR2            0x3088  /* pre-TX BBP control */
#define PHY_CSR3            0x308c  /* BBP access */
#define PHY_CSR4            0x3090  /* RF serial control */
#define PHY_CSR5            0x3094  /* RX to TX signal switch timing control */
#define PHY_CSR6            0x3098  /* TX to RX signal timing control */
#define PHY_CSR7            0x309c  /* TX DAC switching timing control */

/* Security control register - base address 0x3000 */
#define SEC_CSR0            0x30a0  /* shared key table control */
#define SEC_CSR1            0x30a4  /* shared key table security mode */
#define SEC_CSR2            0x30a8  /* pairwise key table valid bitmap 0 */
#define SEC_CSR3            0x30ac  /* pairwise key table valid bitmap 1 */
#define SEC_CSR4            0x30b0  /* pairwise key table lookup control */
#define SEC_CSR5            0x30b4  /* shared key table security mode */

/* STA control registers - base address 0x3000 */
#define STA_CSR0            0x30c0  /* CRC/PLCP error counter */
#define STA_CSR1            0x30c4  /* Long/False-CCA error counter */
#define STA_CSR2            0x30c8  /* RX FIFO overflow counter */
#define STA_CSR3            0x30cc  /* TX Beacon counter */
#define STA_CSR4            0x30d0  /* TX Retry (1) Counters */
#define STA_CSR5            0x30d4  /* TX Retry (2) Counters */

/* WMM Scheduler Register */
#define AIFSN_CSR               0x0400
#define CWMIN_CSR           	0x0404
#define CWMAX_CSR           	0x0408
#define AC_TXOP_CSR0        	0x040c
#define AC_TXOP_CSR1        	0x0410

/*****************************************************************************/
/* BBP & RF definition                                                       */
/*****************************************************************************/

#define	BBP_R0			 0
#define	BBP_R1			 1
#define	BBP_R2			 2
#define BBP_R3			 3
#define BBP_R4			 4
#define BBP_R5			 5
#define BBP_R6			 6
#define	BBP_R14			14
#define BBP_R16			16
#define BBP_R17			17
#define BBP_R18			18
#define BBP_R21			21
#define BBP_R22			22
#define BBP_R32			32
#define BBP_R62			62
#define BBP_R64			64
#define BBP_R66			66
#define BBP_R70			70
#define BBP_R77			77
#define BBP_R82			82
#define BBP_R83			83
#define BBP_R84			84
#define BBP_R94			94

#define BBPR94_DEFAULT		0x06

/*****************************************************************************/
/* EEPROM definitons                                                         */
/*****************************************************************************/

#define	NUM_EEPROM_BBP_PARMS		19
#define	NUM_EEPROM_TX_G_PARMS		7

#define EEPROM_VERSION_OFFSET		0x0002
#define	EEPROM_MAC_ADDRESS_BASE_OFFSET	0x0004
#define	EEPROM_BBP_BASE_OFFSET		0x0020
#define	EEPROM_G_TX_PWR_OFFSET		0x0046
#define	EEPROM_BG_TSSI_CALIBRAION	0x0054
#define	EEPROM_FREQ_OFFSET		0x005e
#define EEPROM_LED_OFFSET		0x0060
#define EEPROM_A_TX_PWR_OFFSET		0x0062
#define EEPROM_J52_TX_PWR_OFFSET	0x007c
#define	EEPROM_A_TSSI_CALIBRAION	0x0090
#define	EEPROM_RSSI_BG_OFFSET		0x009a
#define	EEPROM_RSSI_A_OFFSET		0x009c
#define EEPROM_TXPOWER_DELTA_OFFSET	0x009e

#define	RATE_1			0
#define	RATE_2			1
#define	RATE_5_5		2
#define	RATE_11			3
#define RATE_6			4 
#define RATE_9			5 
#define RATE_12			6 
#define RATE_18			7 
#define RATE_24			8 
#define RATE_36			9 
#define RATE_48			10
#define RATE_54			11
#define RATE_FIRST_OFDM_RATE	RATE_6
#define RATE_AUTO_SWITCH	255

#define	IFS_BACKOFF		0
#define	IFS_SIFS		1

#define	LONG_RETRY		1
#define	SHORT_RETRY		0

/*****************************************************************************/
/* Country Region definitions                                                */
/*****************************************************************************/

#define REGION_0_BG_BAND		0
#define REGION_1_BG_BAND		1
#define REGION_2_BG_BAND		2
#define REGION_3_BG_BAND		3
#define REGION_4_BG_BAND		4
#define REGION_5_BG_BAND		5
#define REGION_6_BG_BAND		6
#define REGION_7_BG_BAND		7
#define REGION_MAXIMUM_BG_BAND		REGION_7_BG_BAND

#define REGION_0_A_BAND			0
#define REGION_1_A_BAND			1
#define REGION_2_A_BAND			2
#define REGION_3_A_BAND			3
#define REGION_4_A_BAND			4
#define REGION_5_A_BAND			5
#define REGION_6_A_BAND			6
#define REGION_7_A_BAND			7
#define REGION_8_A_BAND			8
#define REGION_9_A_BAND			9
#define REGION_10_A_BAND		10
#define REGION_MAXIMUM_A_BAND		REGION_10_A_BAND

/*****************************************************************************/
/* Chipher Alg                                                               */
/*****************************************************************************/

#define	CIPHER_NONE			0

/*****************************************************************************/
/* Value domain for adapter->rf_ic_type                                      */
/*****************************************************************************/

#define RFIC_5226	1
#define RFIC_2528	2
#define RFIC_5225	3
#define RFIC_2527	4
#define RFIC_3020	5

/* Led modes */
#define LED_MODE_DEFAULT		0
#define LED_MODE_TWO_LED		1
#define LED_MODE_SIGNAL_STREGTH		2

/* Led status */
#define LED_LINK_DOWN			0
#define LED_LINK_UP			1
#define LED_RADIO_OFF			2
#define LED_RADIO_ON			3
#define LED_HALT			4

#define DEFAULT_BBP_TX_POWER		0
#define DEFAULT_RF_TX_POWER		5

#define __GF16	jwifi_get_field_16
#define __SF16	jwifi_set_field_16
#define __IF16	jwifi_inc_field_16
#define __GF32	jwifi_get_field_32
#define __SF32	jwifi_set_field_32
#define __OF32	jwifi_or_field_32
#define __GF8	jwifi_get_field_8
#define __SF8	jwifi_set_field_8

/* Frame control */
#define JWIFI_FRAME_CONTROL_VER		0x0003 /* 00000000 00000011 */
#define JWIFI_FRAME_CONTROL_TYPE	0x000c /* 00000000 00001100 */ 
#define JWIFI_FRAME_CONTROL_SUB_TYPE	0x00f0 /* 00000000 11110000 */
#define JWIFI_FRAME_CONTROL_TO_DS	0x0100 /* 00000001 00000000 */
#define JWIFI_FRAME_CONTROL_FROM_DS	0x0200 /* 00000010 00000000 */
#define JWIFI_FRAME_CONTROL_MORE_FRAG	0x0400 /* 00000100 00000000 */
#define JWIFI_FRAME_CONTROL_RETRY	0x0800 /* 00001000 00000000 */
#define JWIFI_FRAME_CONTROL_PWR_MGMT	0x1000 /* 00010000 00000000 */
#define JWIFI_FRAME_CONTROL_MORE_DATA	0x2000 /* 00100000 00000000 */
#define JWIFI_FRAME_CONTROL_WEP		0x4000 /* 01000000 00000000 */
#define JWIFI_FRAME_CONTROL_ORDER	0x8000 /* 10000000 00000000 */

typedef uint16_t jwifi_frame_control_t;

/* Header 802.11 */
#define JWIFI_HEADER_802_11_FRAG	0x000f /* 00000000 00001111 */
#define JWIFI_HEADER_802_11_SEQUENCE	0xfff0 /* 11111111 11110000 */

typedef	__PACKED_PRE__ struct jwifi_header_802_11 {
    jwifi_frame_control_t	fc;
    uint16_t			duration;
    uint8_t			addr1[MAC_ADDR_LEN];
    uint8_t			addr2[MAC_ADDR_LEN];
    uint8_t			addr3[MAC_ADDR_LEN];

    uint16_t			word0;
} __PACKED_POST__ jwifi_header_802_11_t;

/* Frame 802.11 */
typedef __PACKED_PRE__ struct jwifi_frame_802_11 {
    jwifi_header_802_11_t	hdr;
    int8_t			octet[1];
} __PACKED_POST__ jwifi_frame_802_11_t;

/* RTS/CTS Frame */
typedef __PACKED_PRE__ struct jwifi_rts_frame {
    jwifi_frame_control_t	fc;
    uint16_t			duration;
    uint8_t			addr1[MAC_ADDR_LEN];
    uint8_t			addr2[MAC_ADDR_LEN];
} __PACKED_POST__ jwifi_rts_frame_t;

/* TX descriptor */
typedef	struct jwifi_txd {
    uint32_t	word0;

#define JWIFI_TXD_BURST		0x00000001UL
#define JWIFI_TXD_DROP		0x00000002UL
#define JWIFI_TXD_MORE_FRAG	0x00000004UL
#define JWIFI_TXD_ACK		0x00000008UL
#define JWIFI_TXD_TIME_STAMP	0x00000010UL
#define JWIFI_TXD_OFDM		0x00000020UL
#define JWIFI_TXD_IFS		0x00000040UL
#define JWIFI_TXD_RETRY_MD	0x00000080UL
#define JWIFI_TXD_TKIP_MIC	0x00000100UL
#define JWIFI_TXD_KEY_TABLE	0x00000200UL
#define JWIFI_TXD_KEY_INDEX	0x0000fc00UL
#define JWIFI_TXD_DATA_BYTE_CNT	0x0fff0000UL
#define JWIFI_TXD_BURST2	0x10000000UL
#define JWIFI_TXD_CIPHER_ALG	0xe0000000UL
    
    uint32_t	word1;

#define JWIFI_TXD_HOST_Q_ID	0x0000000fUL
#define JWIFI_TXD_AIFSN		0x000000f0UL
#define JWIFI_TXD_CWMIN		0x00000f00UL
#define JWIFI_TXD_CWMAX		0x0000f000UL
#define JWIFI_TXD_IV_OFFSET	0x003f0000UL
#define JWIFI_TXD_RSV_W1	0x0fc00000UL
#define JWIFI_TXD_HW_SEQ	0x10000000UL
#define JWIFI_TXD_BUF_COUNT	0xe0000000UL
   
    uint32_t	word2;

#define JWIFI_TXD_PLPC_SIGNAL	0x000000ffUL
#define JWIFI_TXD_PLPC_SERVICE	0x0000ff00UL
#define JWIFI_TXD_PLPC_LEN_LOW	0x00ff0000UL
#define JWIFI_TXD_PLPC_LEN_HIGH	0xff000000UL
    
    /* Word 3 */
    uint32_t	iv;

    /* Word 4 */
    uint32_t	eiv;

    uint32_t	word5;

#define JWIFI_TXD_FRAME_OFFSET	0x000000ffUL
#define JWIFI_TXD_PKT_ID	0x0000ff00UL
#define JWIFI_TXD_BBP_TX_PWR	0x00ff0000UL
#define JWIFI_TXD_WAIT_DMA_DONE	0x01000000UL
#define JWIFI_TXD_RSV_W5	0xe0000000UL
} jwifi_txd_t;

/* TX buffer */
typedef struct jwifi_tx_buffer {
    jwifi_txd_t	tx_desc;
    
    union
    {
	uint8_t			wireless_packet[2342];
	jwifi_rts_frame_t	rts_frame;
	jwifi_header_802_11_t	null_frame;
    } tx_buff;
} jwifi_tx_buffer_t;

/* RX descriptor */
typedef struct jwifi_rxd {
    uint32_t	word0;
    
#define JWIFI_RXD_OWNER		0x00000001UL
#define JWIFI_RXD_DROP		0x00000002UL
#define JWIFI_RXD_U2M		0x00000004UL
#define JWIFI_RXD_MCAST		0x00000008UL
#define JWIFI_RXD_BCAST		0x00000010UL
#define JWIFI_RXD_MY_BSS	0x00000020UL
#define JWIFI_RXD_CRC		0x00000040UL
#define JWIFI_RXD_OFDM		0x00000080UL
#define JWIFI_RXD_CIPHER_ERR	0x00000300UL
#define JWIFI_RXD_KEY_INDEX	0x0000fc00UL
#define JWIFI_RXD_DATA_BYTE_CNT	0x0fff0000UL
#define JWIFI_RXD_RSV_W0	0x10000000UL
#define JWIFI_RXD_CIPHER_ALG	0xe0000000UL
    
    uint32_t	word1;
    
#define JWIFI_RXD_PLPC_SIGNAL	0x000000ffUL
#define JWIFI_RXD_PLPC_RSSI	0x0000ff00UL
#define JWIFI_RXD_RSV_W1_0	0x00ff0000UL
#define JWIFI_RXD_FRAME_OFFSET	0x7f000000UL
#define JWIFI_RXD_RSV_W1_1	0x80000000UL
    
    /* Word 2 */
    uint32_t	iv;			/* received IV if originally encrypted;
					   for replay attack checking */

    /* Word 3 */
    uint32_t	eiv;			/* received EIV if originally encrypted;
					   for replay attack checking */

    /* Word 4 */
    uint32_t	reserved_w4;

    /* The above 20-byte is called RXINFO and is prepared by MAC RX block
     * and passed the HOST driver.
     *
     * The following fields are for DMA block and HOST usage only.
     * Can't be touched by ASIC MAC block. */

    /* Word 5 */
    uint32_t	reserved_w5;
} jwifi_rxd_t;

/* RX Context */
typedef struct jwifi_rx_context {
    void	*sc;
    void	*usb_ctx;
    uint8_t	*transfer_buffer; 
} jwifi_rx_context_t;

/*****************************************************************************/
/* Fragment Frame structure                                                  */
/*****************************************************************************/

typedef struct jrt_fragment_frame {
    uint8_t	header_802_3[LENGTH_802_3];
    uint8_t	header_llc[LENGTH_802_1_H];
    uint8_t	buffer[LENGTH_802_3 + MAX_FRAME_SIZE];
    uint32_t	rx_size;
    uint16_t	sequence;
    uint16_t	last_frag;
    uint32_t	flags;
} jrt_fragment_frame_t;

typedef struct jrt_bbp_r17_tuning {
    bool_t	enable;
    uint8_t	r17_lower_bound_g;
    uint8_t	r17_lower_bound_a;
    uint8_t	r17_upper_bound_g;
    uint8_t	r17_upper_bound_a;
    uint16_t	false_cca_lower_threshold;
    uint16_t	false_cca_upper_threshold;
    uint8_t	r17_delta;
    uint8_t	r17_current_value;
    bool_t	r17_lower_upper_select;
} jrt_bbp_r17_tuning_t;

typedef struct jrt_soft_rx_ant_diversity {
    uint8_t	evaluate_period;
    uint8_t	pair1_primary_rx_ant;	
    uint8_t	pair1_secondary_rx_ant;	
    uint8_t	pair2_primary_rx_ant;	
    uint8_t	pair2_secondary_rx_ant;	
    uint16_t	pair1_avg_rssi[2];
    uint16_t	pair2_avg_rssi[2];
    uint16_t	pair1_last_avg_rssi;
    uint16_t	pair2_last_avg_rssi;
    uint32_t	rcv_pkt_num_when_evaluate;
    bool_t	first_pkt_arrived_when_evaluate;
} jrt_soft_rx_ant_diversity_t;

/* Structure to store channel TX power */
typedef struct jrt_channel_tx_power {
    uint8_t	channel;
    int8_t	power;
} jrt_channel_tx_power_t;

/* MCU LED Control Setting.  */
#define JWIFI_MCU_LEDS_LED_MODE		0x001f /* 00000000 00011111 */
#define JWIFI_MCU_LEDS_RADIO_STATUS	0x0020 /* 00000000 00100000 */
#define JWIFI_MCU_LEDS_LINK_G_STATUS	0x0040 /* 00000000 01000000 */
#define JWIFI_MCU_LEDS_LINK_A_STATUS	0x0080 /* 00000000 10000000 */
#define JWIFI_MCU_LEDS_POLARITY_GPIO_0	0x0100 /* 00000001 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_GPIO_1	0x0200 /* 00000010 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_GPIO_2	0x0400 /* 00000100 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_GPIO_3	0x0800 /* 00001000 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_GPIO_4	0x1000 /* 00010000 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_ACT	0x2000 /* 00100000 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_RDY_G	0x4000 /* 01000000 00000000 */
#define JWIFI_MCU_LEDS_POLARITY_RDY_A	0x8000 /* 10000000 00000000 */

typedef uint16_t jwifi_mcu_leds_t;

/*****************************************************************************/
/* Register format                                                           */
/*****************************************************************************/

/* Register set pair for initialzation register set definition */
typedef struct	jwifi_rf_regs {
    uint8_t	channel;
    uint32_t	r1;
    uint32_t	r2;
    uint32_t	r3;
    uint32_t	r4;
} jwifi_rf_regs_t;

/*****************************************************************************/
/* EEPROM format                                                             */
/*****************************************************************************/

/* EEPROM Antenna */
#define JWIFI_EEPROM_ANTENNA_ANT_COUNT		0x0003 /* 00000000 00000011 */
#define JWIFI_EEPROM_ANTENNA_TX_DEF_ANT		0x000c /* 00000000 00001100 */
#define JWIFI_EEPROM_ANTENNA_RX_DEF_ANT		0x0030 /* 00000000 00110000 */
#define JWIFI_EEPROM_ANTENNA_FRAME_TYPE		0x0040 /* 00000000 01000000 */
#define JWIFI_EEPROM_ANTENNA_RSV		0x0180 /* 00000001 10000000 */
#define JWIFI_EEPROM_ANTENNA_TX_AGC_CNTL	0x0200 /* 00000010 00000000 */
#define JWIFI_EEPROM_ANTENNA_HW_RADIO_CNTL	0x0400 /* 00000100 00000000 */
#define JWIFI_EEPROM_ANTENNA_RF_IC_TYPE		0xf800 /* 11111000 00000000 */
typedef uint16_t jwifi_eeprom_antenna_t;

/* EEPRON NIC Config 2 */
#define JWIFI_EEPROM_NIC_CFG2_RSV1	0x000f /* 00000000 00001111 */
#define JWIFI_EEPROM_NIC_CFG2_EXT_LNA	0x0010 /* 00000000 00010000 */
#define JWIFI_EEPROM_NIC_CFG2_RSV2	0xffe0 /* 11111111 11100000 */
typedef uint16_t jwifi_eeprom_nic_config2_t;

/* EEPROM Power delta config */
#define JWIFI_EEPROM_TX_PWR_DELTA_VALUE		0x3f /* 00111111 */
#define JWIFI_EEPROM_TX_PWR_DELTA_TYPE		0x40 /* 01000000 */
#define JWIFI_EEPROM_TX_PWR_DELTA_TX_PWR_ENABLE	0x80 /* 10000000 */
typedef uint8_t jwifi_eeprom_tx_pwr_delta_t;

/*****************************************************************************/
/* Port configuration structure                                              */
/*****************************************************************************/

typedef struct jrt_port_config {
    uint16_t			rts_threshold;
    uint16_t			fragment_threshold;

    uint8_t			tx_power;
    uint32_t			tx_power_percentage;
    uint32_t			tx_power_default;

    uint8_t			country_region;
    uint8_t			country_region_for_a_band;

    uint8_t			sup_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t			sup_rate_len;
    uint8_t			ext_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t			ext_rate_len;
    uint8_t			expected_ack_rate[MAX_LEN_OF_SUPPORTED_RATES];

    uint32_t			basic_rate_bitmap;

    uint8_t			desire_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t			max_desired_rate;
    uint8_t			default_max_desired_rate;
    uint8_t			basic_mlme_rate;
    uint8_t			mlme_rate;
    uint8_t			rts_rate;
    uint8_t			tx_rate;
    uint8_t			max_tx_rate;


    uint16_t			default_listen_count;

    bool_t			sw_radio;
    bool_t			hw_radio;
    bool_t			radio;
    bool_t			hardware_radio;

    uint8_t			phy_mode;
    uint16_t			dsifs;
    uint16_t			tx_preamble;

    uint32_t			use_bg_protection;
    uint32_t			use_short_slot_time;

    bool_t			enable_tx_burst;

    uint32_t			op_status_flags;

    jwifi_abg_band_state_t	band_state;
} jrt_port_config_t;

typedef struct jwifi_ssid {
    uint8_t     len;
    uint8_t     ssid[MAX_LEN_OF_SSID];
} jwifi_ssid_t;

typedef struct jwifi_link_s {
    uint8_t		bssid[MAC_ADDR_LEN];
    jwifi_ssid_t	ssid;
    
    uint8_t		channel;

    uint8_t		bss_type;
    uint16_t		beacon_period; 
    
    uint16_t		aid;
    uint16_t		capability_info;
    uint16_t		cfp_max_duration;
    uint16_t		cfp_period;
    
    uint8_t		sup_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		ext_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		sup_rate_len;
    uint8_t		ext_rate_len;

    bool_t		is_secured;
    jwifi_auth_mode_t	auth_mode;
    
    uint32_t		max_rate_mbps;
    uint8_t		rssi;
    uint16_t         	sum_rssi;
    uint16_t        	count_rssi;
    uint8_t		avg_rssi;
} jwifi_link_t;

/*****************************************************************************/
/* Adapter structure                                                         */
/*****************************************************************************/

typedef struct jrt_adapter {
    /* STA specific configuration */
    jrt_port_config_t		port_cfg;
    
    /* Boolean control for packet filter */
    bool_t			accept_direct;
    bool_t			accept_multicast;
    bool_t			accept_broadcast;
    bool_t			accept_all_multicast;

    jrt_fragment_frame_t	frag_frame;

    uint16_t			sequence;
    
    /* Configuration (EEPROM) */
    uint32_t			eeprom_version;
    uint16_t			eeprom_default_value[NUM_EEPROM_BBP_PARMS];
    
    uint8_t			eeprom_mac[MAC_ADDR_LEN];

    /* BBP Control */
    uint8_t			bbp_write_latch[110];
    uint8_t			bbp_rssi_to_dbm_delta;
    jrt_bbp_r17_tuning_t	bbp_tuning;
    
    /* RFIC control */
    uint8_t			rf_ic_type;
    uint32_t			rf_freq_offset;
    jwifi_rf_regs_t		latch_rf_regs;
    uint8_t			rf_prog_seq;

    jwifi_eeprom_antenna_t	antenna;
    jwifi_eeprom_nic_config2_t	nic_config2;
    
    jrt_channel_tx_power_t	tx_power[MAX_NUM_OF_CHANNELS];
    jrt_channel_tx_power_t	channel_list[MAX_NUM_OF_CHANNELS];
    uint8_t			channel_list_num;
    jwifi_eeprom_tx_pwr_delta_t	tx_power_delta_config;
    uint8_t			bbp94;
    bool_t			bbp_for_cck;

    jrt_soft_rx_ant_diversity_t rx_ant;
    
    uint8_t			auto_tx_agc_a;			
    uint8_t			tssi_ref_a;			 
    uint8_t			tssi_plus_boundary_a[5];	
    uint8_t			tssi_minus_boundary_a[5];	
    uint8_t			tx_agc_step_a;			
    int8_t			tx_agc_compensate_a;		
    
    uint8_t			auto_tx_agc_g;			
    uint8_t			tssi_ref_g;			
    uint8_t			tssi_plus_boundary_g[5];	
    uint8_t			tssi_minus_boundary_g[5];	
    uint8_t			tx_agc_step_g;			
    int8_t			tx_agc_compensate_g;		

    int8_t			bg_rssi_offset1;		
    int8_t			bg_rssi_offset2;		
    int8_t			a_rssi_offset1;			
    int8_t			a_rssi_offset2;

    /* LED control */
    jwifi_mcu_leds_t		led_cntl;
    uint16_t			led_indicator_strength;

    /* Receive */
    jwifi_rx_context_t		rx_context;
} jrt_adapter_t;

#include "uw_host_wifi.h"

extern uwh_wifi_callbacks_t *os_cbs;

typedef struct jwifi_packet {
    uint32_t		len;
    uint8_t		fragments;
    uint8_t		rts;
    uint8_t		tx_rate;
    uint8_t		*data;
    result_t		status;
    void		*priv;
    void		*sc;
    bool_t		is_internal;
} jwifi_packet_t;

typedef struct jwifi_cipher_s {
    jwifi_encryption_t	pair;
    jwifi_encryption_t	group;
    bool_t		mixed;
} jwifi_cipher_t;

typedef struct jwifi_bss {
    uint8_t		bssid[MAC_ADDR_LEN];
    uint8_t		channel;
    uint8_t		bss_type;
    uint16_t		atim_win;
    uint16_t		beacon_period;
    uint8_t		sup_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		sup_rate_len;
    uint8_t		ext_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		ext_rate_len;
    uint8_t		rssi;
    uint8_t		hidden;
    uint16_t		dtim_period;
    uint16_t		capability_info;
    uint16_t		cfp_count;
    uint16_t		cfp_period;
    uint16_t		cfp_max_duration;
    uint16_t		cfp_dur_remaining;
    jwifi_ssid_t	ssid;
    bool_t		is_secured;
    uint32_t		max_rate_mbps;

    jwifi_auth_mode_t	auth_mode;
    jwifi_cipher_t	cipher;
} jwifi_bss_t;

typedef struct jwifi_bss_table_entry {
    jwifi_bss_t				bss;
    TAILQ_ENTRY(jwifi_bss_table_entry)	next;
} jwifi_bss_table_entry_t;

typedef struct jwifi_bss_table {
    TAILQ_HEAD(bss_table, jwifi_bss_table_entry)	t;
    jwifi_bss_table_entry_t				*ce;
} jwifi_bss_table_t;

typedef struct jwifi_connect {
    bool_t		in_progress;

    uint8_t		bss_type;
    uint8_t		bssid[MAC_ADDR_LEN];
    jwifi_ssid_t	ssid;
    jwifi_ssid_t	auto_reconnect_ssid;
    uint16_t		alg;
    uint8_t		scan_type;
    uint8_t		channel;
    uint16_t		aid;
    uint16_t		capability_info;
    uint16_t		beacon_period;
    uint16_t		cfp_max_duration;
    uint16_t		cfp_period;

    uint8_t		sup_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		ext_rate[MAX_LEN_OF_SUPPORTED_RATES];
    uint8_t		sup_rate_len;
    uint8_t		ext_rate_len;

    jwifi_bss_t		bss;
} jwifi_connect_t;

typedef struct jwifi_packet_cahce {
    bool_t	in_use;
    uint8_t	mac[MAC_ADDR_LEN];
    uint16_t	sequence; 
    uint16_t	frag;
} jwifi_packet_cache_t;

typedef struct jwifi_cipher_key_s {
    uint8_t	bssid[6];
    /* 0-none, 1:WEP64, 2:WEP128, 3:TKIP, 4:AES, 5:CKIP64, 6:CKIP128 */
    uint8_t	cipher_alg;
    /* Key length for each key, 0: entry is invalid */
    uint8_t	key_len; 			
    /* right now we implement 4 keys, 128 bits max */
    uint8_t	key[16];			
    uint8_t	rx_mic[8];
    uint8_t	tx_mic[8];
    /* 48bit TSC value */
    uint8_t	tx_tsc[6];			
    /* 48bit TSC value */
    uint8_t	rx_tsc[6];			
    /* Indicate Pairwise/Group when reporting MIC error */
    uint8_t	type;				
} jwifi_cipher_key_t;

typedef struct jwifi_security_context_s {
    jwifi_auth_mode_t	auth_mode;
    
    uint8_t		default_key_id;
    jwifi_cipher_key_t	shared_key[4];
    
    jwifi_encryption_t	pair_cipher;
    jwifi_encryption_t	group_cipher;

    bool_t		ready;
} jwifi_security_context_t;

/* jwifi software context */
typedef struct jrt_softc {
    jdevice_t                   sc_dev;         
    usbd_device_handle          dev;           
    usbd_interface_handle       iface;         
    usbd_pipe_handle            bulk_pipe_out;
    usbd_pipe_handle            bulk_pipe_in;

    bool_t			dev_attached;
    bool_t			dev_up;
    bool_t                      suspended;
    bool_t			connected;
    bool_t			scanning;

    jrt_adapter_t		ad;

    uint8_t			mac_address[MAC_ADDR_LEN];
    jwifi_bss_table_t		scan_table;

    jwifi_connect_t		connect;
    jwifi_link_t		link;

    void			*mlme;

    void			*wpa;
    void			*wep;

    jtask_h			service_task;

    jwifi_security_context_t	sec_ctx;

    jwifi_packet_cache_t	rx_packet_cache[MAX_CLIENT];
    uint16_t			rx_packet_cache_last_inserted;

    void			*txrx_pool;
    uint16_t			txrx_pool_size;
    uint16_t			txrx_pool_in_use;

    uint16_t			keep_alive_round;

    uwh_wifi_app_context_t	*os_ctx;
} jrt_softc_t;

#endif

