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
#include "jrt_adapter.h"

#define SOFTWARE_DIVERSITY	0
#define ANTENNA_A		1
#define ANTENNA_B		2
#define HARDWARE_DIVERSITY	3

/* MAC_CSR2: STA MAC register 0 */

#define JWIFI_MAC_CSR2_BYTE0	0x000000ffUL
#define JWIFI_MAC_CSR2_BYTE1	0x0000ff00UL
#define JWIFI_MAC_CSR2_BYTE2	0x00ff0000UL
#define JWIFI_MAC_CSR2_BYTE3	0xff000000UL
typedef uint32_t jwifi_mac_csr2_t;

/* MAC_CSR3: STA MAC register 1 */

#define JWIFI_MAC_CSR3_BYTE4	0x000000ffUL
#define JWIFI_MAC_CSR3_BYTE5	0x0000ff00UL
#define JWIFI_MAC_CSR3_U2M_MASK	0x00ff0000UL
#define JWIFI_MAC_CSR3_RSV	0xff000000UL
typedef uint32_t jwifi_mac_csr3_t;

/* MAC_CSR9: Back-Off control register */

#define JWIFI_MAC_CSR9_SLOT_TIME	0x000000ffUL
#define JWIFI_MAC_CSR9_CW_MIN		0x00000f00UL
#define JWIFI_MAC_CSR9_CW_MAX		0x0000f000UL
#define JWIFI_MAC_CSR9_CW_SELECTED	0x00010000UL
#define JWIFI_MAC_CSR9_RSV		0xfffe0000UL
typedef uint32_t jwifi_mac_csr9_t;

/* TXRX_CSR9: Synchronization control register */

#define JWIFI_TXRX_CSR9_BEACON_INTERVAL		0x0000ffffUL
#define JWIFI_TXRX_CSR9_TSF_TICKING		0x00010000UL
#define JWIFI_TXRX_CSR9_TSF_SYNC_MODE		0x00060000UL
#define JWIFI_TXRX_CSR9_TBTT_ENABLE		0x00080000UL
#define JWIFI_TXRX_CSR9_BEACON_GEN		0x00100000UL
#define JWIFI_TXRX_CSR9_RSV			0x00e00000UL
#define JWIFI_TXRX_CSR9_TX_TIMESTAMP_COMPENSATE	0xff000000UL
typedef uint32_t jwifi_txrx_csr9_t;

/* SEC_CSR1: Shared key table security mode register */
#define JWIFI_SEC_CSR1_BSS0_KEY0		0x00000007UL
#define JWIFI_SEC_CSR1_RSV0			0x00000008UL
#define JWIFI_SEC_CSR1_BSS0_KEY1		0x00000070UL
#define JWIFI_SEC_CSR1_RSV1			0x00000080UL
#define JWIFI_SEC_CSR1_BSS0_KEY2		0x00000700UL
#define JWIFI_SEC_CSR1_RSV2			0x00000800UL
#define JWIFI_SEC_CSR1_BSS0_KEY3		0x00007000UL
#define JWIFI_SEC_CSR1_RSV3			0x00008000UL
#define JWIFI_SEC_CSR1_BSS1_KEY0		0x00070000UL
#define JWIFI_SEC_CSR1_RSV4			0x00080000UL
#define JWIFI_SEC_CSR1_BSS1_KEY1		0x00700000UL
#define JWIFI_SEC_CSR1_RSV5			0x00800000UL
#define JWIFI_SEC_CSR1_BSS1_KEY2		0x07000000UL
#define JWIFI_SEC_CSR1_RSV6			0x08000000UL
#define JWIFI_SEC_CSR1_BSS1_KEY3		0x70000000UL
#define JWIFI_SEC_CSR1_RSV7			0x80000000UL
typedef uint32_t jwifi_sec_csr1_t;


static char *ant_str[3] = {"DIVERSITY","Ant-A","Ant-B"};

static uint32_t bit32[] = {
    0x00000001, 0x00000002, 0x00000004, 0x00000008,
    0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800,
    0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000,
    0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000 };

static jwifi_rf_regs_t rf_2528_reg_table[] = {
    {1,  0x94002c0c, 0x94000786, 0x94068255, 0x940fea0b},
    {2,  0x94002c0c, 0x94000786, 0x94068255, 0x940fea1f},
    {3,  0x94002c0c, 0x9400078a, 0x94068255, 0x940fea0b},
    {4,  0x94002c0c, 0x9400078a, 0x94068255, 0x940fea1f},
    {5,  0x94002c0c, 0x9400078e, 0x94068255, 0x940fea0b},
    {6,  0x94002c0c, 0x9400078e, 0x94068255, 0x940fea1f},
    {7,  0x94002c0c, 0x94000792, 0x94068255, 0x940fea0b},
    {8,  0x94002c0c, 0x94000792, 0x94068255, 0x940fea1f},
    {9,  0x94002c0c, 0x94000796, 0x94068255, 0x940fea0b},
    {10, 0x94002c0c, 0x94000796, 0x94068255, 0x940fea1f},
    {11, 0x94002c0c, 0x9400079a, 0x94068255, 0x940fea0b},
    {12, 0x94002c0c, 0x9400079a, 0x94068255, 0x940fea1f},
    {13, 0x94002c0c, 0x9400079e, 0x94068255, 0x940fea0b},
    {14, 0x94002c0c, 0x940007a2, 0x94068255, 0x940fea13}
};

#define NUM_OF_2528_CHNL (sizeof(rf_2528_reg_table) / sizeof(jwifi_rf_regs_t))

static jwifi_rf_regs_t rf_5226_reg_table[] = {
    {1,   0x94002c0c, 0x94000786, 0x94068255, 0x940fea0b},
    {2,   0x94002c0c, 0x94000786, 0x94068255, 0x940fea1f},
    {3,   0x94002c0c, 0x9400078a, 0x94068255, 0x940fea0b},
    {4,   0x94002c0c, 0x9400078a, 0x94068255, 0x940fea1f},
    {5,   0x94002c0c, 0x9400078e, 0x94068255, 0x940fea0b},
    {6,   0x94002c0c, 0x9400078e, 0x94068255, 0x940fea1f},
    {7,   0x94002c0c, 0x94000792, 0x94068255, 0x940fea0b},
    {8,   0x94002c0c, 0x94000792, 0x94068255, 0x940fea1f},
    {9,   0x94002c0c, 0x94000796, 0x94068255, 0x940fea0b},
    {10,  0x94002c0c, 0x94000796, 0x94068255, 0x940fea1f},
    {11,  0x94002c0c, 0x9400079a, 0x94068255, 0x940fea0b},
    {12,  0x94002c0c, 0x9400079a, 0x94068255, 0x940fea1f},
    {13,  0x94002c0c, 0x9400079e, 0x94068255, 0x940fea0b},
    {14,  0x94002c0c, 0x940007a2, 0x94068255, 0x940fea13},
    {36,  0x94002c0c, 0x9400099a, 0x94098255, 0x940fea23},
    {40,  0x94002c0c, 0x940009a2, 0x94098255, 0x940fea03},
    {44,  0x94002c0c, 0x940009a6, 0x94098255, 0x940fea0b},
    {48,  0x94002c0c, 0x940009aa, 0x94098255, 0x940fea13},
    {52,  0x94002c0c, 0x940009ae, 0x94098255, 0x940fea1b},
    {56,  0x94002c0c, 0x940009b2, 0x94098255, 0x940fea23},
    {60,  0x94002c0c, 0x940009ba, 0x94098255, 0x940fea03},
    {64,  0x94002c0c, 0x940009be, 0x94098255, 0x940fea0b},
    {100, 0x94002c0c, 0x94000a2a, 0x940b8255, 0x940fea03},
    {104, 0x94002c0c, 0x94000a2e, 0x940b8255, 0x940fea0b},
    {108, 0x94002c0c, 0x94000a32, 0x940b8255, 0x940fea13},
    {112, 0x94002c0c, 0x94000a36, 0x940b8255, 0x940fea1b},
    {116, 0x94002c0c, 0x94000a3a, 0x940b8255, 0x940fea23},
    {120, 0x94002c0c, 0x94000a82, 0x940b8255, 0x940fea03},
    {124, 0x94002c0c, 0x94000a86, 0x940b8255, 0x940fea0b},
    {128, 0x94002c0c, 0x94000a8a, 0x940b8255, 0x940fea13},
    {132, 0x94002c0c, 0x94000a8e, 0x940b8255, 0x940fea1b},
    {136, 0x94002c0c, 0x94000a92, 0x940b8255, 0x940fea23},
    {140, 0x94002c0c, 0x94000a9a, 0x940b8255, 0x940fea03},
    {149, 0x94002c0c, 0x94000aa2, 0x940b8255, 0x940fea1f},
    {153, 0x94002c0c, 0x94000aa6, 0x940b8255, 0x940fea27},
    {157, 0x94002c0c, 0x94000aae, 0x940b8255, 0x940fea07},
    {161, 0x94002c0c, 0x94000ab2, 0x940b8255, 0x940fea0f},
    {165, 0x94002c0c, 0x94000ab6, 0x940b8255, 0x940fea17},
    {34,  0x94002c0c, 0x9408099a, 0x940da255, 0x940d3a0b},
    {38,  0x94002c0c, 0x9408099e, 0x940da255, 0x940d3a13},
    {42,  0x94002c0c, 0x940809a2, 0x940da255, 0x940d3a1b},
    {46,  0x94002c0c, 0x940809a6, 0x940da255, 0x940d3a23},
};

#define NUM_OF_5226_CHNL (sizeof(rf_5226_reg_table) / sizeof(jwifi_rf_regs_t))

static jwifi_rf_regs_t rf_5225_reg_table[] = {
    {1,   0x95002ccc, 0x95004786, 0x95068455, 0x950ffa0b},
    {2,   0x95002ccc, 0x95004786, 0x95068455, 0x950ffa1f},
    {3,   0x95002ccc, 0x9500478a, 0x95068455, 0x950ffa0b},
    {4,   0x95002ccc, 0x9500478a, 0x95068455, 0x950ffa1f},
    {5,   0x95002ccc, 0x9500478e, 0x95068455, 0x950ffa0b},
    {6,   0x95002ccc, 0x9500478e, 0x95068455, 0x950ffa1f},
    {7,   0x95002ccc, 0x95004792, 0x95068455, 0x950ffa0b},
    {8,   0x95002ccc, 0x95004792, 0x95068455, 0x950ffa1f},
    {9,   0x95002ccc, 0x95004796, 0x95068455, 0x950ffa0b},
    {10,  0x95002ccc, 0x95004796, 0x95068455, 0x950ffa1f},
    {11,  0x95002ccc, 0x9500479a, 0x95068455, 0x950ffa0b},
    {12,  0x95002ccc, 0x9500479a, 0x95068455, 0x950ffa1f},
    {13,  0x95002ccc, 0x9500479e, 0x95068455, 0x950ffa0b},
    {14,  0x95002ccc, 0x950047a2, 0x95068455, 0x950ffa13},
    {36,  0x95002ccc, 0x9500499a, 0x9509be55, 0x950ffa23},
    {40,  0x95002ccc, 0x950049a2, 0x9509be55, 0x950ffa03},
    {44,  0x95002ccc, 0x950049a6, 0x9509be55, 0x950ffa0b},
    {48,  0x95002ccc, 0x950049aa, 0x9509be55, 0x950ffa13},
    {52,  0x95002ccc, 0x950049ae, 0x9509ae55, 0x950ffa1b},
    {56,  0x95002ccc, 0x950049b2, 0x9509ae55, 0x950ffa23},
    {60,  0x95002ccc, 0x950049ba, 0x9509ae55, 0x950ffa03},
    {64,  0x95002ccc, 0x950049be, 0x9509ae55, 0x950ffa0b},
    {100, 0x95002ccc, 0x95004a2a, 0x950bae55, 0x950ffa03},
    {104, 0x95002ccc, 0x95004a2e, 0x950bae55, 0x950ffa0b},
    {108, 0x95002ccc, 0x95004a32, 0x950bae55, 0x950ffa13},
    {112, 0x95002ccc, 0x95004a36, 0x950bae55, 0x950ffa1b},
    {116, 0x95002ccc, 0x95004a3a, 0x950bbe55, 0x950ffa23},
    {120, 0x95002ccc, 0x95004a82, 0x950bbe55, 0x950ffa03},
    {124, 0x95002ccc, 0x95004a86, 0x950bbe55, 0x950ffa0b},
    {128, 0x95002ccc, 0x95004a8a, 0x950bbe55, 0x950ffa13},
    {132, 0x95002ccc, 0x95004a8e, 0x950bbe55, 0x950ffa1b},
    {136, 0x95002ccc, 0x95004a92, 0x950bbe55, 0x950ffa23},
    {140, 0x95002ccc, 0x95004a9a, 0x950bbe55, 0x950ffa03},
    {149, 0x95002ccc, 0x95004aa2, 0x950bbe55, 0x950ffa1f},
    {153, 0x95002ccc, 0x95004aa6, 0x950bbe55, 0x950ffa27},
    {157, 0x95002ccc, 0x95004aae, 0x950bbe55, 0x950ffa07},
    {161, 0x95002ccc, 0x95004ab2, 0x950bbe55, 0x950ffa0f},
    {165, 0x95002ccc, 0x95004ab6, 0x950bbe55, 0x950ffa17},
    {34,  0x95002ccc, 0x9500499a, 0x9509be55, 0x950ffa0b},
    {38,  0x95002ccc, 0x9500499e, 0x9509be55, 0x950ffa13},
    {42,  0x95002ccc, 0x950049a2, 0x9509be55, 0x950ffa1b},
    {46,  0x95002ccc, 0x950049a6, 0x9509be55, 0x950ffa23},
};

#define NUM_OF_5225_CHNL (sizeof(rf_5225_reg_table) / sizeof(jwifi_rf_regs_t))

static jwifi_rf_regs_t rf_3020_reg_table[] = {
    {1,  0x95012ccc, 0x95004786, 0x95068455, 0x9503fa0b},
    {2,  0x95012ccc, 0x95004786, 0x95068455, 0x9503fa1f},
    {3,  0x95012ccc, 0x9500478a, 0x95068455, 0x9503fa0b},
    {4,  0x95012ccc, 0x9500478a, 0x95068455, 0x9503fa1f},
    {5,  0x95012ccc, 0x9500478e, 0x95068455, 0x9503fa0b},
    {6,  0x95012ccc, 0x9500478e, 0x95068455, 0x9503fa1f},
    {7,  0x95012ccc, 0x95004792, 0x95068455, 0x9503fa0b},
    {8,  0x95012ccc, 0x95004792, 0x95068455, 0x9503fa1f},
    {9,  0x95012ccc, 0x95004796, 0x95068455, 0x9503fa0b},
    {10, 0x95012ccc, 0x95004796, 0x95068455, 0x9503fa1f},
    {11, 0x95012ccc, 0x9500479a, 0x95068455, 0x9503fa0b},
    {12, 0x95012ccc, 0x9500479a, 0x95068455, 0x9503fa1f},
    {13, 0x95012ccc, 0x9500479e, 0x95068455, 0x9503fa0b},
    {14, 0x95012ccc, 0x950047a2, 0x95068455, 0x9503fa13},
};

#define NUM_OF_3020_CHNL (sizeof(rf_3020_reg_table) / sizeof(jwifi_rf_regs_t))

/* 2.4 Ghz channel plan index in the TxPower arrays. */
#define	BG_BAND_REGION_0_START	0
#define	BG_BAND_REGION_0_SIZE	11
#define	BG_BAND_REGION_1_START	0
#define	BG_BAND_REGION_1_SIZE	13
#define	BG_BAND_REGION_2_START	9
#define	BG_BAND_REGION_2_SIZE	2
#define	BG_BAND_REGION_3_START	9
#define	BG_BAND_REGION_3_SIZE	4
#define	BG_BAND_REGION_4_START	13
#define	BG_BAND_REGION_4_SIZE	1
#define	BG_BAND_REGION_5_START	0
#define	BG_BAND_REGION_5_SIZE	14
#define	BG_BAND_REGION_6_START	2
#define	BG_BAND_REGION_6_SIZE	7
#define	BG_BAND_REGION_7_START	4
#define	BG_BAND_REGION_7_SIZE	9

uint8_t a_band_region_00_channel_list[] = { 
    36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165 };
uint8_t a_band_region_01_channel_list[] = { 
    36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132,
    136, 140 };
uint8_t a_band_region_02_channel_list[] = { 36, 40, 44, 48, 52, 56, 60, 64 };
uint8_t a_band_region_03_channel_list[] = {
    52, 56, 60, 64, 149, 153, 157, 161 };
uint8_t a_band_region_04_channel_list[] = { 149, 153, 157, 161, 165 };
uint8_t a_band_region_05_channel_list[] = { 149, 153, 157, 161 };
uint8_t a_band_region_06_channel_list[] = { 36, 40, 44, 48 };
uint8_t a_band_region_07_channel_list[] = { 
    36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132,
    136, 140, 149, 153, 157, 161, 165 };
uint8_t a_band_region_08_channel_list[] = { 52, 56, 60, 64 };
uint8_t a_band_region_09_channel_list[] = { 34, 38, 42, 46 };
uint8_t a_band_region_10_channel_list[] = { 
    34, 36, 38, 40, 42, 44, 46, 48, 52, 56, 60, 64 };

uint8_t	rate_id_to_mbps[] = {
    1, 2, 5, 11, 6, 9, 12, 18, 24, 36, 48, 54, 72, 100 };

static void build_channels_list(jrt_softc_t *sc)
{
    int_t channel_index = 0;
    int_t power_index = 0;
    int_t size = 0;
    uint8_t *channel_list = NULL;
    int_t i = 0;
    int_t j = 0;
    
    DBG_V(DHOST_WIFI, ("build_channels_list: Enter\n"));

    j_memset(sc->ad.channel_list, 0, 
        MAX_NUM_OF_CHANNELS * sizeof(jrt_channel_tx_power_t));

    if (sc->ad.port_cfg.phy_mode != PHY_11A)
    {
	switch (sc->ad.port_cfg.country_region & 0x7f)
	{
	case REGION_0_BG_BAND:
            power_index = BG_BAND_REGION_0_START;
            size = BG_BAND_REGION_0_SIZE;
            break;
        case REGION_1_BG_BAND:
            power_index = BG_BAND_REGION_1_START;
            size = BG_BAND_REGION_1_SIZE;
            break;
	case REGION_2_BG_BAND:
            power_index = BG_BAND_REGION_2_START;
            size = BG_BAND_REGION_2_SIZE;
            break;
	case REGION_3_BG_BAND:
            power_index = BG_BAND_REGION_3_START;
            size = BG_BAND_REGION_3_SIZE;
            break;
	case REGION_4_BG_BAND:
            power_index = BG_BAND_REGION_4_START;
            size = BG_BAND_REGION_4_SIZE;
            break;
	case REGION_5_BG_BAND:
            power_index = BG_BAND_REGION_5_START;
            size = BG_BAND_REGION_5_SIZE;
            break;
	case REGION_6_BG_BAND:
            power_index = BG_BAND_REGION_6_START;
            size = BG_BAND_REGION_6_SIZE;
            break;
	case REGION_7_BG_BAND:
            power_index = BG_BAND_REGION_7_START;
            size = BG_BAND_REGION_7_SIZE;
            break;
	default:
            DBG_E(DHOST_WIFI, ("build_channels_list: Unknown region %d\n",
                sc->ad.port_cfg.country_region & 0x7f));

            break;
	}

	j_memcpy(&sc->ad.channel_list[channel_index],
	    &sc->ad.tx_power[power_index],
	    sizeof(jrt_channel_tx_power_t) * size);

	channel_index += size;
    }

    if ((sc->ad.port_cfg.phy_mode == PHY_11A) ||
	(sc->ad.port_cfg.phy_mode == PHY_11ABG_MIXED))
    {
	size = 0;
	
	switch (sc->ad.port_cfg.country_region_for_a_band & 0x7f)
	{
	case REGION_0_A_BAND:
            channel_list = a_band_region_00_channel_list;
            size = sizeof(a_band_region_00_channel_list) / sizeof(uint8_t);
            break;
	case REGION_1_A_BAND:
            channel_list = a_band_region_01_channel_list;
            size = sizeof(a_band_region_01_channel_list) / sizeof(uint8_t);
            break;
        case REGION_2_A_BAND:
            channel_list = a_band_region_02_channel_list;
            size = sizeof(a_band_region_02_channel_list) / sizeof(uint8_t);
            break;
        case REGION_3_A_BAND:
            channel_list = a_band_region_03_channel_list;
            size = sizeof(a_band_region_03_channel_list) / sizeof(uint8_t);
            break;
        case REGION_4_A_BAND:
            channel_list = a_band_region_04_channel_list;
            size = sizeof(a_band_region_04_channel_list) / sizeof(uint8_t);
            break;
	case REGION_5_A_BAND:
            channel_list = a_band_region_05_channel_list;
            size = sizeof(a_band_region_05_channel_list) / sizeof(uint8_t);
            break;
	case REGION_6_A_BAND:
            channel_list = a_band_region_06_channel_list;
            size = sizeof(a_band_region_06_channel_list) / sizeof(uint8_t);
            break;
	case REGION_7_A_BAND:
            channel_list = a_band_region_07_channel_list;
            size = sizeof(a_band_region_07_channel_list) / sizeof(uint8_t);
            break;
	case REGION_8_A_BAND:
            channel_list = a_band_region_08_channel_list;
            size = sizeof(a_band_region_08_channel_list) / sizeof(uint8_t);
            break;
	case REGION_9_A_BAND:
            channel_list = a_band_region_09_channel_list;
            size = sizeof(a_band_region_09_channel_list) / sizeof(uint8_t);
            break;
	case REGION_10_A_BAND:
            channel_list = a_band_region_10_channel_list;
            size = sizeof(a_band_region_10_channel_list) / sizeof(uint8_t);
            break;
	default:
            DBG_E(DHOST_WIFI, ("build_channels_list: Unknown region %d\n",
                sc->ad.port_cfg.country_region_for_a_band & 0x7f));
            break;
	}

	if (size)
	{
	    for (i = 0; i < size; i ++)
	    {
		for (j = 0; j < MAX_NUM_OF_CHANNELS; j ++)
		{
		    if (channel_list[i] == sc->ad.tx_power[j].channel)
		    {
			j_memcpy(&sc->ad.channel_list[channel_index + i],
			    &sc->ad.tx_power[j],
			    sizeof(jrt_channel_tx_power_t));
		    }
		}
	    }

	    channel_index += size;
	}
    }

    sc->ad.channel_list_num = (uint8_t)channel_index;

    DBG_I(DHOST_WIFI, ("build_channels_list: OK\n" "country code=%d/%d, "
        "RFIC=%d, PHY mode=%d, support %d channels\n", 
        sc->ad.port_cfg.country_region,
	sc->ad.port_cfg.country_region_for_a_band, sc->ad.rf_ic_type,
	sc->ad.port_cfg.phy_mode, sc->ad.channel_list_num));

#ifdef DEBUG
    for (i = 0; i < channel_index; i ++)
    {
	DBG_I(DHOST_WIFI, ("build_channels_list: channel #%d\n",
	    sc->ad.channel_list[i].channel));
    }
#endif

    DBG_V(DHOST_WIFI, ("build_channels_list: OK\n"));
}

static void update_tx_rates(jrt_softc_t *sc, bool_t link_up)
{
    int_t i = 0;
    int_t num = 0;
    uint8_t rate = 0;
    uint8_t max_desire = RATE_1;
    uint8_t max_support = RATE_1;
    uint8_t *sup_rate;
    uint8_t *ext_rate;
    uint8_t sup_rate_len;
    uint8_t ext_rate_len;
    uint32_t basic_rate_bitmap = 0;
    uint8_t curr_basic_rate = RATE_1;
    
    DBG_V(DHOST_WIFI, ("update_tx_rates: Enter\n"));

    for (i = 0; i < MAX_LEN_OF_SUPPORTED_RATES; i ++)
    {
	switch (sc->ad.port_cfg.desire_rate[i] & 0x7f)
        {
        case 2:
            rate = RATE_1;
            num++;
            break;
        case 4:
            rate = RATE_2;
            num++;
            break;
        case 11:
            rate = RATE_5_5;
            num++;
            break;
        case 22:
            rate = RATE_11;
            num++;
            break;
        case 12:
            rate = RATE_6;
            num++;
            break;
        case 18:
            rate = RATE_9;
            num++;
            break;
        case 24:
            rate = RATE_2;
            num++;
            break;
        case 36:
            rate = RATE_18;
            num++;
            break;
        case 48:
            rate = RATE_24;
            num++;
            break;
        case 72:
            rate = RATE_36;
            num++;
            break;
        case 96:
            rate = RATE_48;
            num++;
            break;
        case 108:
            rate = RATE_54;
            num++;
            break;
        default:
            rate = RATE_1;
            break;
        }

        if (max_desire < rate)
	    max_desire = rate;
    }

    if ((sc->link.bss_type == BSS_ADHOC) &&
	(sc->ad.port_cfg.phy_mode == PHY_11BG_MIXED) &&
	(max_desire > RATE_11))
    {
	max_desire = RATE_11;
    }

    sc->ad.port_cfg.max_desired_rate = max_desire;

    if (num <= 1)
	JRT_OPSTATUS_CLEAR_FLAG(sc, JRT_F_OP_STATUS_TX_RATE_SWITCH_ENABLED);
    else
	JRT_OPSTATUS_SET_FLAG(sc, JRT_F_OP_STATUS_TX_RATE_SWITCH_ENABLED);

    if (sc->connected)
    {
	sup_rate = &sc->link.sup_rate[0];
	ext_rate = &sc->link.ext_rate[0];
	sup_rate_len = sc->link.sup_rate_len;
	ext_rate_len = sc->link.ext_rate_len;
    }
    else
    {
	sup_rate = &sc->ad.port_cfg.sup_rate[0];
	ext_rate = &sc->ad.port_cfg.ext_rate[0];
	sup_rate_len = sc->ad.port_cfg.sup_rate_len;
	ext_rate_len = sc->ad.port_cfg.ext_rate_len;
    }

    for (i=0; i<sup_rate_len; i++)
    {	
	switch (sup_rate[i] & 0x7f)
        {
        case 2:
            rate = RATE_1;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0001;
            break;
        case 4:
            rate = RATE_2;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0002;
            break;
        case 11:
            rate = RATE_5_5;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0004;
            break;
        case 22:
            rate = RATE_11;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0008;
            break;
        case 12:
            rate = RATE_6;
            basic_rate_bitmap |= 0x0010;
            break;
        case 18:
            rate = RATE_9;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0020;
            break;
        case 24:
            rate = RATE_12;
            basic_rate_bitmap |= 0x0040;
            break;
        case 36:
            rate = RATE_18;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0080;
            break;
        case 48:
            rate = RATE_24;
            basic_rate_bitmap |= 0x0100;
            break;
        case 72:
            rate = RATE_36;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0200;
            break;
        case 96:
            rate = RATE_48;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0400;
            break;
        case 108:
            rate = RATE_54;
            if (sup_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0800;
            break;
        default:
            rate = RATE_1;
            break;
        }

        if (max_support < rate)
            max_support = rate;
    }
	
    for (i=0; i<ext_rate_len; i++)
    {
	switch (ext_rate[i] & 0x7f)
        {
        case 2:
            rate = RATE_1;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0001;
            break;
        case 4:
            rate = RATE_2;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0002;
            break;
        case 11:
            rate = RATE_5_5;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0004;
            break;
        case 22:
            rate = RATE_11;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0008;
            break;
        case 12:
            rate = RATE_6;
            basic_rate_bitmap |= 0x0010;
            break;
        case 18:
            rate = RATE_9;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0020;
            break;
        case 24:
            rate = RATE_12;
            basic_rate_bitmap |= 0x0040;
            break;
        case 36:
            rate = RATE_18;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0080;
            break;
        case 48:
            rate = RATE_24;
            basic_rate_bitmap |= 0x0100;
            break;
        case 72:
            rate = RATE_36;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0200;
            break;
        case 96:
            rate = RATE_48;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0400;
            break;
        case 108:
            rate = RATE_54;
            if (ext_rate[i] & 0x80)
                basic_rate_bitmap |= 0x0800;
            break;
        default:
            rate = RATE_1;
            break;
	}

	if (max_support < rate)
	    max_support = rate;
    }
    
    jrt_usb_reg_write_4(sc, TXRX_CSR5, basic_rate_bitmap);

    sc->ad.port_cfg.basic_rate_bitmap = basic_rate_bitmap;

    for(i = 0; i < MAX_LEN_OF_SUPPORTED_RATES; i ++)
    {
	if (basic_rate_bitmap & (0x01 << i))
	    curr_basic_rate = (uint8_t)i;

	sc->ad.port_cfg.expected_ack_rate[i] = curr_basic_rate;
	
	DBG_I(DHOST_WIFI, ("update_tx_rates: Exptected ACK rate[%d] = %d "
            "Mbps\n", rate_id_to_mbps[i],rate_id_to_mbps[curr_basic_rate]));
    }

    if (max_support < max_desire)
	sc->ad.port_cfg.max_tx_rate = max_support;
    else
	sc->ad.port_cfg.max_tx_rate = max_desire;
	
    sc->ad.port_cfg.tx_rate = sc->ad.port_cfg.max_tx_rate;
    
    if (!link_up)
    {
	switch (sc->ad.port_cfg.phy_mode) 
        {
        case PHY_11BG_MIXED:
        case PHY_11B:
            sc->ad.port_cfg.mlme_rate = RATE_2;
            sc->ad.port_cfg.rts_rate = RATE_2;
            break;
        case PHY_11A:
            sc->ad.port_cfg.mlme_rate = RATE_6;
            sc->ad.port_cfg.rts_rate = RATE_6;
            break;
        case PHY_11ABG_MIXED:
            if (sc->link.channel <= 14)
            {
                sc->ad.port_cfg.mlme_rate = RATE_2;
                sc->ad.port_cfg.rts_rate = RATE_2;
            }
            else
            {
                sc->ad.port_cfg.mlme_rate = RATE_6;
                sc->ad.port_cfg.rts_rate = RATE_6;
            }
            break;
        default:
            sc->ad.port_cfg.mlme_rate = RATE_2;
            sc->ad.port_cfg.rts_rate = RATE_2;
            break;
        }

        /* Keep Basic Mlme Rate. */

	sc->ad.port_cfg.basic_mlme_rate = sc->ad.port_cfg.mlme_rate;
    }

    /*
     * Update mlme_rate & rts_rate for G only & A only on Adhoc mode.
     */
    
    DBG_I(DHOST_WIFI, ("update_tx_rates: MaxDesire=%d, MaxSupport=%d, "
        "MaxTxRate=%d, Rate Switching =%d\n", rate_id_to_mbps[max_desire], 
        rate_id_to_mbps[max_support], 
        rate_id_to_mbps[sc->ad.port_cfg.max_tx_rate],
	JRT_OPSTATUS_TEST_FLAG(sc, JRT_F_OP_STATUS_TX_RATE_SWITCH_ENABLED)));

    DBG_I(DHOST_WIFI, ("update_tx_rates: TxRate=%d, rts_rate=%d, "
        "BasicRateBitmap=0x%04x\n", rate_id_to_mbps[sc->ad.port_cfg.tx_rate],
	rate_id_to_mbps[sc->ad.port_cfg.rts_rate], basic_rate_bitmap));
    
    DBG_V(DHOST_WIFI, ("update_tx_rates: OK\n"));
}

static void asic_set_rx_antenna(jrt_softc_t *sc, uint8_t pair1, uint8_t pair2)
{
    uint8_t r77 = 0;

    DBG_V(DHOST_WIFI, ("asic_set_rx_antenna: Enter pair1 = %d, pair2 = %d\n",
        pair1, pair2));

    jrt_read_bbp_register(sc, BBP_R77, &r77);

    r77 &= ~0x03;

    switch(sc->ad.rf_ic_type)
    {
    case RFIC_2527:
    case RFIC_2528:
    case RFIC_3020:
        if (!pair1)
            r77 |= 0x03;
        break;
    case RFIC_5226:
    case RFIC_5225:
        /* Support 11B/G/A */
        if (sc->ad.port_cfg.band_state == BG_BAND)
        {
            if (!pair1)
                r77 |= 0x03;
        }
        else
        {
            if (pair1)
                r77 |= 0x03;
        }
        break;
    }

    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x0257b032);
    jrt_write_bbp_register(sc, BBP_R77, r77);

    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x025eb032);

    DBG_V(DHOST_WIFI, ("asic_set_rx_antenna: OK\n"));
}

static void asic_antenna_setting(jrt_softc_t *sc,
    jwifi_abg_band_state_t band_state)
{
    uint8_t r3 = 0;
    uint8_t r4 = 0;
    uint8_t r77 = 0;
    uint8_t frame_type_mask_bit5 = 0;
    uint8_t r4_and = 0;

    DBG_V(DHOST_WIFI, ("asic_antenna_setting: Enter band_state = %d\n",
        band_state));

    /*
     * Driver must disable Rx when switching antenna,
     * otherwise ASIC will keep default state
     * after switching, driver needs to re-enable Rx later
     */

    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x0257b032);

    /* Update antenna registers */

    jrt_read_bbp_register(sc, BBP_R3, &r3);	
    jrt_read_bbp_register(sc, BBP_R4, &r4);
    jrt_read_bbp_register(sc, BBP_R77, &r77);

    r3	&= 0xfe;
    r4	&= ~0x23;

    frame_type_mask_bit5 =
        ~(__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE) << 5);

    if (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE) == RFIC_5225)
        r4_and = 0xff;

    switch (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RX_DEF_ANT))
    {
    case ANTENNA_A:
        switch (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE))
        {
        case RFIC_5225:
        case RFIC_5226:
            r4 |= 0x01;

            if (band_state == BG_BAND)
                r77 |= 0x03;
            else
                r77 &= 0xfc;

            break;
        case RFIC_3020:
        case RFIC_2528:
        case RFIC_2527:
            r4 |= 0x21;
            r77 |= 0x03;
            break;
        }

        jrt_write_bbp_register(sc, BBP_R77, r77);
        break;
    case ANTENNA_B:
        switch (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE))
        {
        case RFIC_5225:
        case RFIC_5226:
            r4 |= 0x01;
            if (band_state == BG_BAND)
                r77 &= 0xfc;
            else
                r77 |= 0x03;
            break;
        case RFIC_3020:
        case RFIC_2528:
        case RFIC_2527:
            r4 |= 0x21;
            r77 &= 0xfc;
            break;
        }

        jrt_write_bbp_register(sc, BBP_R77, r77);

        break;
    case HARDWARE_DIVERSITY:
        switch (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE))
        {
        case RFIC_5225:
        case RFIC_5226:
            if (band_state == BG_BAND)
                r4 |= 0x22;
            else
                r4 |= 0x02;
            break;
        case RFIC_3020:
        case RFIC_2528:
        case RFIC_2527:
            r4 |= 0x22;
            break;
        }
        break;
    default: 
        switch (__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE))
        {
        case RFIC_5225:
        case RFIC_5226:
            r4 = r4 | 0x01;
            break;
        case RFIC_3020:
        case RFIC_2528:
        case RFIC_2527:
            r4 |= 0x21;
            break;
        }

        sc->ad.rx_ant.pair1_primary_rx_ant   = 1;
        sc->ad.rx_ant.pair1_secondary_rx_ant = 0;
        asic_set_rx_antenna(sc, sc->ad.rx_ant.pair1_primary_rx_ant,
            sc->ad.rx_ant.pair2_primary_rx_ant);

        break;
    }

    r4 = r4 & (frame_type_mask_bit5 | r4_and);

    jrt_write_bbp_register(sc, BBP_R3, r3);
    jrt_write_bbp_register(sc, BBP_R4, r4);

    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x025eb032);

    DBG_V(DHOST_WIFI, ("asic_antenna_setting: OK\n"));
}

/* Need optimization */
static void asic_antenna_select(jrt_softc_t *sc, uint8_t channel)
{
    jwifi_abg_band_state_t band_state;
    uint32_t value;

    DBG_V(DHOST_WIFI, ("asic_antenna_select: Enter channel = %d\n", channel));

    DBG_I(DHOST_WIFI, ("asic_antenna_select: ch = %d - Tx = %s, Rx = %s\n",
        channel,
        ant_str[__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_TX_DEF_ANT)],
        ant_str[__GF16(sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RX_DEF_ANT)]));

    if (channel <= 14)
        band_state = BG_BAND;
    else
        band_state = A_BAND;

    /*
     * Only the first time switch from g to a or a to g
     * and then will be reset the BBP, otherwise do nothing.
     */

    if (band_state == sc->ad.port_cfg.band_state)
        return;

    /* Change BBP setting during siwtch from a->g, g->a */
    if (channel <= 14)		
    {
        if (__GF16(sc->ad.nic_config2, JWIFI_EEPROM_NIC_CFG2_EXT_LNA))
        {
            /* if external LNA enable, this value need to be offset 0x10 */
            jrt_write_bbp_register(sc, 17, 0x30);
            /* if external LNA enable, R96 need to shit 0x20 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 96, 0x68);	
            /* if external LNA enable, R104 need to shit 0x10 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 104, 0x3C);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 75, 0x80);	
            /* if external LNA enable, set this to 0x80 on B/G mode,
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 86, 0x80);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 88, 0x80);	
        }
        else
        {
            jrt_write_bbp_register(sc, 17, 0x20);
            jrt_write_bbp_register(sc, 96, 0x48);
            jrt_write_bbp_register(sc, 104, 0x2C);
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 75, 0xFE);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 86, 0xFE);	
            jrt_write_bbp_register(sc, 88, 0xFE);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
        }

        jrt_write_bbp_register(sc, 35, 0x50);		 
        jrt_write_bbp_register(sc, 97, 0x48);
        jrt_write_bbp_register(sc, 98, 0x48);
    }
    else
    {
        if (__GF16(sc->ad.nic_config2, JWIFI_EEPROM_NIC_CFG2_EXT_LNA))
        {
            /* if external LNA enable, this value need to be offset 0x10 */
            jrt_write_bbp_register(sc, 17, 0x38);	
            /* if external LNA enable, R96 need to shit 0x20 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 96, 0x78);	
            /* if external LNA enable, R104 need to shit 0x10 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 104, 0x48);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 75, 0x80);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 86, 0x80);	
            /* if external LNA enable, set this to 0x80 on B/G mode, 
             * Request by David 2005/05/12 */
            jrt_write_bbp_register(sc, 88, 0x80);	
        }
        else
        {
            jrt_write_bbp_register(sc, 17, 0x28);
            jrt_write_bbp_register(sc, 96, 0x58);
            jrt_write_bbp_register(sc, 104, 0x38);
        }

        jrt_write_bbp_register(sc, 35, 0x60);		 
        jrt_write_bbp_register(sc, 97, 0x58);
        jrt_write_bbp_register(sc, 98, 0x58);
    }

    jrt_usb_reg_read_4(sc, PHY_CSR0, &value);

    value &= 0xfffcffff;

    if (channel <= 14)
        value |= bit32[16];
    else
        value |= bit32[17];

    jrt_usb_reg_write_4(sc, PHY_CSR0, value);	

    sc->ad.port_cfg.band_state = band_state;

    asic_antenna_setting(sc, band_state);

    DBG_V(DHOST_WIFI, ("asic_antenna_select: OK\n"));
}

void jwifi_asic_switch_channel(jrt_softc_t *sc, uint8_t channel)
{
    uint32_t r3 = DEFAULT_RF_TX_POWER;
    uint32_t r4 = 0;
    int8_t tx_power = 0;
    int8_t bbp94 = BBPR94_DEFAULT;
    uint8_t index = 0;
    uint8_t bbp_reg = 0;
    jwifi_rf_regs_t *rf_reg_table = NULL;
    uint8_t rf_reg_table_count = 0;

    DBG_V(DHOST_WIFI, ("jwifi_asic_switch_channel: Enter channel = %d\n",
        channel));

    /* Select antenna */
    asic_antenna_select(sc, channel);

    /* Search Tx power value */
    for (index = 0; index < sc->ad.channel_list_num; index ++)
    {
        if (channel == sc->ad.channel_list[index].channel)
        {
            tx_power = sc->ad.channel_list[index].power;
            break;
        }
    }

    if (tx_power > 31)  
    {
        /* R3 can't large than 36 (0x24), 31 ~ 36 used by BBP 94 */
        r3 = 31;

        if (tx_power <= 36)
            bbp94 = BBPR94_DEFAULT + (uint8_t)(tx_power - 31);
    }
    else if (tx_power < 0)
    {
        /* R3 can't less than 0, -1 ~ -6 used by BBP 94 */
        r3 = 0;

        if (tx_power >= -6)
            bbp94 = BBPR94_DEFAULT + tx_power;
    }
    else
    {  
        /* 0 ~ 31 */
        r3 = (uint32_t)tx_power;
    }

    /*
     * E2PROM setting is calibrated for maximum TX power (i.e. 100%)
     * We lower TX power here according to the percentage specified from UI
     */

    /* 91 ~ 100%, treat as 100% in terms of mW */
    if (sc->ad.port_cfg.tx_power_percentage < 90)		
    {
        /* 61 ~ 90%, treat as 75% in terms of mW */
        if (sc->ad.port_cfg.tx_power_percentage > 60)		
        {
            if (r3 > 2)
                r3 -= 2;
            else 
                r3 = 0;
        }
        /* 31 ~ 60%, treat as 50% in terms of mW */
        else if (sc->ad.port_cfg.tx_power_percentage > 30)	
        {
            if (r3 > 6)
                r3 -= 6;
            else
                r3 = 0;
        }
        /* 16 ~ 30%, treat as 25% in terms of mW */
        else if (sc->ad.port_cfg.tx_power_percentage > 15)	
        {
            if (r3 > 12)
                r3 -= 12;
            else 
                r3 = 0;
        }
        /* 10 ~ 15%, treat as 12.5% in terms of mW */
        else if (sc->ad.port_cfg.tx_power_percentage > 9)	
        {
            if (r3 > 18)
                r3 -= 18;
            else 
                r3 = 0;
        }
        /* 0 ~ 9 %, treat as 6.25% in terms of mW */
        else 
        {
            if (r3 > 24)
                r3 -= 24;
            else 
                r3 = 0;
        }
    }

    if (r3 > 31)
        r3 = 31;

    if (bbp94 < 0)
        bbp94 = 0; 

    r3 = r3 << 9;

    switch (sc->ad.rf_ic_type)
    {
    case RFIC_2528:
        rf_reg_table = rf_2528_reg_table;
        rf_reg_table_count = NUM_OF_2528_CHNL;
        break;
    case RFIC_5226:
        rf_reg_table = rf_5226_reg_table;
        rf_reg_table_count = NUM_OF_5226_CHNL;
        break;
    case RFIC_5225:
    case RFIC_2527:
        rf_reg_table = rf_5225_reg_table;
        rf_reg_table_count = NUM_OF_5225_CHNL;

        jrt_read_bbp_register(sc, BBP_R3, &bbp_reg);

        if ((sc->ad.rf_ic_type == RFIC_5225) ||
            (sc->ad.rf_ic_type == RFIC_2527))
        {
            bbp_reg &= 0xFE;
        }
        else
        {
            bbp_reg |= 0x01;
        }

        jrt_write_bbp_register(sc, BBP_R3, bbp_reg);

        break;
    case RFIC_3020:
        rf_reg_table = rf_3020_reg_table;
        rf_reg_table_count = NUM_OF_3020_CHNL;
        break;
    default:
        break;
    }

    if (rf_reg_table)
    {
        for (index = 0; index < rf_reg_table_count; index ++)
        {
            if (channel == rf_reg_table[index].channel)
            {
                r3 |= (rf_reg_table[index].r3 & 0xffffc1ff);
                r4 = (rf_reg_table[index].r4 & (~0x0003f000)) | 
                    (sc->ad.rf_freq_offset << 12);

                /* Update variables */
                sc->ad.latch_rf_regs.channel = channel;
                sc->ad.latch_rf_regs.r1 = rf_reg_table[index].r1;
                sc->ad.latch_rf_regs.r2 = rf_reg_table[index].r2;
                sc->ad.latch_rf_regs.r3 = r3;
                sc->ad.latch_rf_regs.r4 = r4;

                break;
            }
        }
    }


    if (bbp94 != BBPR94_DEFAULT)
    {
        jrt_write_bbp_register(sc, BBP_R94, bbp94);
        sc->ad.bbp94 = bbp94;
    }

    if (!sc->connected)
    {
        if (channel <= 14)
        {
            if (sc->ad.bbp_tuning.r17_lower_upper_select == 0)
            {
                jrt_write_bbp_register(sc, BBP_R17, 
                    sc->ad.bbp_tuning.r17_lower_bound_g);
            }
            else
            {
                jrt_write_bbp_register(sc, BBP_R17, 
                    sc->ad.bbp_tuning.r17_upper_bound_g);
            }
        }
        else
        {
            if (sc->ad.bbp_tuning.r17_lower_upper_select == 0)
            {
                jrt_write_bbp_register(sc, BBP_R17, 
                    sc->ad.bbp_tuning.r17_lower_bound_a);
            }
            else
            {
                jrt_write_bbp_register(sc, BBP_R17, 
                    sc->ad.bbp_tuning.r17_upper_bound_a);
            }
        }
    }

    /* Set RF value 1's set R3[bit2] = [0] */
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r1);
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r2);
    jrt_write_rf_register(sc, (sc->ad.latch_rf_regs.r3 & (~0x04)));
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r4);

    /* Set RF value 2's set R3[bit2] = [1] */
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r1);
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r2);
    jrt_write_rf_register(sc, (sc->ad.latch_rf_regs.r3 | 0x04));
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r4);

    /* Set RF value 3's set R3[bit2] = [0] */
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r1);
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r2);
    jrt_write_rf_register(sc, (sc->ad.latch_rf_regs.r3 & (~0x04)));
    jrt_write_rf_register(sc, sc->ad.latch_rf_regs.r4);

    /*
     * On 11A/11G, We should delay and wait RF/BBP to be stable
     * and the appropriate time should be 10 micro seconds 
     * It's not recommend to use NdisStallExecution on PASSIVE_LEVEL
     * use NdisMSleep to dealy 10 microsecond instead.
     */

    jdelay_us(10);

    DBG_I(DHOST_WIFI, ("jwifi_asic_switch_channel: (RF=%d) to #%d, TXPwr=%d%%, "
        "R1=0x%08x, R2=0x%08x, R3=0x%08x, R4=0x%08x\n", sc->ad.rf_ic_type, 
        sc->ad.latch_rf_regs.channel, (r3 & 0x00003e00) >> 9,
        sc->ad.latch_rf_regs.r1, sc->ad.latch_rf_regs.r2, 
        sc->ad.latch_rf_regs.r3, sc->ad.latch_rf_regs.r4));

    DBG_V(DHOST_WIFI, ("jwifi_asic_switch_channel: OK\n"));
}

void jwifi_asic_set_bssid(jrt_softc_t *sc, uint8_t *bssid)
{
    uint32_t addr4;

    DBG_V(DHOST_WIFI, ("jwifi_asic_set_bssid: Enter\n"));

    addr4 = (uint32_t)(bssid[0]) | (uint32_t)(bssid[1] << 8) | 
        (uint32_t)(bssid[2] << 16) | (uint32_t)(bssid[3] << 24);

    jrt_usb_reg_write_4(sc, MAC_CSR4, addr4);

    addr4 = (uint32_t)(bssid[4]) | (uint32_t)(bssid[5] << 8) | 0x00030000;

    jrt_usb_reg_write_4(sc, MAC_CSR5, addr4);

    DBG_V(DHOST_WIFI, ("jwifi_asic_set_bssid: OK\n"));
}

void jwifi_asic_set_slot_time(jrt_softc_t *sc, bool_t short_time)
{
    jwifi_mac_csr9_t csr9;

    DBG_V(DHOST_WIFI, ("jwifi_asic_set_slot_time: Enter short_time = %d\n", 
        short_time));

    if (sc->link.channel > 14)
        short_time = 1;

    if ((short_time) &&
        (JRT_OPSTATUS_TEST_FLAG(sc, JRT_F_OP_STATUS_SHORT_SLOT_INUSED)))
    {
        return;
    }
    else
    {
        if ((!short_time) &&
            (!JRT_OPSTATUS_TEST_FLAG(sc, JRT_F_OP_STATUS_SHORT_SLOT_INUSED)))
        {
            return;
        }
    }

    if (short_time)
        JRT_OPSTATUS_SET_FLAG(sc, JRT_F_OP_STATUS_SHORT_SLOT_INUSED);
    else
        JRT_OPSTATUS_CLEAR_FLAG(sc, JRT_F_OP_STATUS_SHORT_SLOT_INUSED);

    jrt_usb_reg_read_4(sc, MAC_CSR9, &csr9);

    __SF32(&csr9, JWIFI_MAC_CSR9_SLOT_TIME, (short_time)? 9 : 20);

    /* force using short SLOT time for FAE to demo performance when TxBurst 
     * is ON */
    if (sc->ad.port_cfg.enable_tx_burst)
        __SF32(&csr9, JWIFI_MAC_CSR9_SLOT_TIME, 9);

    if (sc->link.bss_type == BSS_ADHOC)
        __SF32(&csr9, JWIFI_MAC_CSR9_SLOT_TIME, 20);

    jrt_usb_reg_write_4(sc, MAC_CSR9, csr9);

    DBG_I(DHOST_WIFI, ("jwifi_asic_set_slot_time: slot time(=%d us)\n",
        __GF32(csr9, JWIFI_MAC_CSR9_SLOT_TIME)));

    DBG_V(DHOST_WIFI, ("jwifi_asic_set_slot_time: OK\n"));
}

void jwifi_asic_enable_bss_sync(jrt_softc_t *sc)
{
    jwifi_txrx_csr9_t csr;

    DBG_V(DHOST_WIFI, ("jwifi_asic_enable_bss_sync: Enter\n"));

    jrt_usb_reg_read_4(sc, TXRX_CSR9, &csr);

    __SF32(&csr, JWIFI_TXRX_CSR9_BEACON_INTERVAL, sc->link.beacon_period << 4);
    __SF32(&csr, JWIFI_TXRX_CSR9_TSF_TICKING, 1);
    __SF32(&csr, JWIFI_TXRX_CSR9_TSF_SYNC_MODE, 1);
    __SF32(&csr, JWIFI_TXRX_CSR9_BEACON_GEN, 0);
    __SF32(&csr, JWIFI_TXRX_CSR9_TBTT_ENABLE, 1);

    jrt_usb_reg_write_4(sc, TXRX_CSR9, csr);

    DBG_V(DHOST_WIFI, ("jwifi_asic_enable_bss_sync: OK\n"));
}

void jwifi_asic_disable_bss_sync(jrt_softc_t *sc)
{
    jwifi_txrx_csr9_t csr;

    DBG_V(DHOST_WIFI, ("jwifi_asic_disable_bss_sync: Enter\n"));

    jrt_usb_reg_read_4(sc, TXRX_CSR9, &csr);

    __SF32(&csr, JWIFI_TXRX_CSR9_BEACON_GEN, 0);
    __SF32(&csr, JWIFI_TXRX_CSR9_TSF_SYNC_MODE, 0);
    __SF32(&csr, JWIFI_TXRX_CSR9_TBTT_ENABLE, 0);
    __SF32(&csr, JWIFI_TXRX_CSR9_TSF_TICKING, 0);

    jrt_usb_reg_write_4(sc, TXRX_CSR9, csr);

    DBG_V(DHOST_WIFI, ("jwifi_asic_disable_bss_sync: OK\n"));
}

void jwifi_set_led(jrt_softc_t *sc, uint8_t status)
{
    switch(status)
    {
    case LED_LINK_DOWN:
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_G_STATUS, 0);
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_A_STATUS, 0);
        sc->ad.led_indicator_strength = 0;
        break;
    case LED_LINK_UP:
        if (sc->link.channel <= 14)
        {
            /* 11 G Mode */
            __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_G_STATUS, 1);
            __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_A_STATUS, 0);
        }
        else
        {
            /* 11 A Mode */
            __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_G_STATUS, 0);
            __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_A_STATUS, 1);
        }

        break;
    case LED_RADIO_ON:
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_RADIO_STATUS, 1);
        break;
    case LED_HALT:
    case LED_RADIO_OFF:
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_RADIO_STATUS, 0);
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_G_STATUS, 0);
        __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LINK_A_STATUS, 0);

        sc->ad.led_indicator_strength = 0;

        break;
    default:
        DBG_E(DHOST_WIFI, ("jwifi_set_led: Unknown status %d\n", status));
        return;
    }

    jrt_usb_set_led(sc, sc->ad.led_cntl, sc->ad.led_indicator_strength);
}

void jwifi_adapter_cck_bbp_tuning(jrt_softc_t *sc, uint32_t tx_rate)
{
    int8_t bbp94 = (int8_t)0xFF;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_cck_bbp_tuning: Enter\n"));

    /* Do nothing if TxPowerEnable == 0 */

    if (!__GF8(sc->ad.tx_power_delta_config,
        JWIFI_EEPROM_TX_PWR_DELTA_TX_PWR_ENABLE))
    {
        return;
    }

    if ((tx_rate < RATE_FIRST_OFDM_RATE) && (sc->ad.bbp_for_cck == 0))
    {
        bbp94 = sc->ad.bbp94;

        if (__GF8(sc->ad.tx_power_delta_config, JWIFI_EEPROM_TX_PWR_DELTA_TYPE))
        {
            bbp94 += __GF8(sc->ad.tx_power_delta_config,
                JWIFI_EEPROM_TX_PWR_DELTA_VALUE);
        }
        else
        {
            bbp94 -= __GF8(sc->ad.tx_power_delta_config,
                JWIFI_EEPROM_TX_PWR_DELTA_VALUE);
        }

        sc->ad.bbp_for_cck = 1;
    }
    else if ((tx_rate >= RATE_FIRST_OFDM_RATE) && (sc->ad.bbp_for_cck == 1))
    {
        bbp94 = sc->ad.bbp94;
        sc->ad.bbp_for_cck = 0;
    }

    DBG_IF((bbp94 >= 0) && (bbp94 <= 0x0C))
    {
        DBG_E(DHOST_WIFI, ("jwifi_adapter_cck_bbp_tuning: DO THIS: "
            "RTUSBEnqueueCmdFromNdis(pAd, RT_OID_VENDOR_WRITE_BBP, 1, "
            "(PVOID) &Value, sizeof(Value));"));
    }

    DBG_V(DHOST_WIFI, ("jwifi_adapter_cck_bbp_tuning: OK\n"));
}

void jwifi_adapter_radio_on(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jwifi_adapter_radio_on: Enter\n"));

    jrt_usb_reg_write_4(sc, MAC_CSR10, 0x00000718);
    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x0257b032);

    jrt_usb_reg_write_4(sc, TXRX_CSR0, 0x025eb032);

    jwifi_set_led(sc, LED_RADIO_ON);

    DBG_V(DHOST_WIFI, ("jwifi_adapter_radio_on: OK\n"));
}

#define SHARED_KEY_TABLE_BASE 0x1000	/* 32-byte * 16-entry = 512-byte */

typedef struct hw_key_entry_s {
    uint8_t	key[16];
    uint8_t	tx_mic[8];
    uint8_t	rx_mic[8];
} hw_key_entry_t; 

static char *cipher_name[] = {
    "none","wep64","wep128","TKIP","AES","CKIP64","CKIP128" };

void jwifi_adapter_add_shared_key(jrt_softc_t *sc, uint8_t bss_index, 
    uint8_t key_idx, uint8_t cipher_alg, uint8_t *key, uint8_t *tx_mic, 
    uint8_t *rx_mic)
{
    int_t i;
    uint32_t offset;
    uint32_t csr0;
    jwifi_sec_csr1_t csr1;

    union w32_u
    {
        uint32_t w;
        struct b_s {
            uint8_t b1;
            uint8_t b2;
            uint8_t b3;
            uint8_t b4;
        } b;
    } w32;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_add_shared_key: Enter -> %s key #%d\n",
        cipher_name[cipher_alg], bss_index * 4 + key_idx));

    /* Enable this key entry */
    jrt_usb_reg_read_4(sc, SEC_CSR0, &csr0);
    csr0 = csr0 & ~bit32[bss_index * 4 + key_idx];
    jrt_usb_reg_write_4(sc, SEC_CSR0, csr0);

    /* Fill key material - key + TX MIC + RX MIC */
    offset = SHARED_KEY_TABLE_BASE + (4 * bss_index + key_idx) * 
        sizeof(hw_key_entry_t);

    for (i = 0; i < MAX_LEN_OF_SHARE_KEY; i+= 4) 
    {
	w32.b.b1  = key[i];
	w32.b.b2 =  key[i + 1];
	w32.b.b3 =  key[i + 2];
	w32.b.b4 =  key[i + 3];

	/* value is already in little endian, so we have to convert to host
	 * endian, because jrt_usb_reg_write_4 converts it to bus endian */

	jrt_usb_reg_write_4(sc, (uint16_t)(offset + i), uw_htole32(w32.w));
    }

    offset += MAX_LEN_OF_SHARE_KEY;

    if (tx_mic)
    {
        for (i = 0; i < 8; i += 4)
        {
            w32.b.b1  = tx_mic[i];
            w32.b.b2 =  tx_mic[i + 1];
            w32.b.b3 =  tx_mic[i + 2];
            w32.b.b4 =  tx_mic[i + 3];

	    /* value is already in little endian, so we have to convert to host
	     * endian, because jrt_usb_reg_write_4 converts it to bus endian */
	    
            jrt_usb_reg_write_4(sc, (uint16_t)(offset + i), uw_htole32(w32.w));
        }
    }

    offset += 8;

    if (rx_mic)
    {
        for (i=0; i<8; i = i+4)
        {
            w32.b.b1  = rx_mic[i];
            w32.b.b2 =  rx_mic[i + 1];
            w32.b.b3 =  rx_mic[i + 2];
            w32.b.b4 =  rx_mic[i + 3];
	    
	    /* value is already in little endian, so we have to convert to host
	     * endian, because jrt_usb_reg_write_4 converts it to bus endian */

            jrt_usb_reg_write_4(sc, (uint16_t)(offset + i), uw_htole32(w32.w));
        }
    }

    /* Update cipher algorithm. STA always use BSS0 */
    jrt_usb_reg_read_4(sc, SEC_CSR1, &csr1);

    switch (key_idx)
    {
    case 0:
        __SF32(&csr1, JWIFI_SEC_CSR1_BSS0_KEY0, cipher_alg);
        break;
    case 1:
        __SF32(&csr1, JWIFI_SEC_CSR1_BSS0_KEY1, cipher_alg);
        break;
    case 2:
        __SF32(&csr1, JWIFI_SEC_CSR1_BSS0_KEY2, cipher_alg);
        break;
    case 3:
        __SF32(&csr1, JWIFI_SEC_CSR1_BSS0_KEY3, cipher_alg);
        break;
    }

    jrt_usb_reg_write_4(sc, SEC_CSR1, csr1);

    /* Enable this key entry */
    jrt_usb_reg_read_4(sc, SEC_CSR0, &csr0);
    csr0 |= bit32[bss_index * 4 + key_idx];
    jrt_usb_reg_write_4(sc, SEC_CSR0, csr0);

    DBG_V(DHOST_WIFI, ("jwifi_adapter_add_shared_key: OK\n"));
}

void jwifi_adapter_remove_shared_key(jrt_softc_t *sc, uint8_t bss_index, 
    uint8_t key_idx)
{
    uint32_t csr0;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_remove_shared_key: Enter -> key #%d\n",
        bss_index * 4 + key_idx));

    jrt_usb_reg_read_4(sc, SEC_CSR0, &csr0);
    csr0 &= ~bit32[bss_index * 4 + key_idx];
    jrt_usb_reg_write_4(sc, SEC_CSR0, csr0);

    DBG_V(DHOST_WIFI, ("jwifi_adapter_remove_shared_key: OK\n"));
}

#define	LNA_AGC_AGC	0x1f	/* 0001 1111 */
#define	LNA_AGC_LNA	0x60	/* 0110 0000 */
#define	LNA_AGC_RSV	0x80	/* 1000 0000 */

uint8_t jwifi_adapter_calc_rssi(jrt_softc_t *sc, uint8_t rssi)
{
    uint8_t channel = sc->link.channel;
    uint8_t lna = __GF8(rssi, LNA_AGC_LNA);
    uint8_t agc = __GF8(rssi, LNA_AGC_AGC);
    uint8_t rssi_offset = 0;
    uint8_t deltas[3];
    int8_t real_rssi;

    if ((lna < 0x01) || (lna > 0x03))
    {
        DBG_W(DHOST_WIFI, ("jwifi_adapter_calc_rssi: lna is incorrect %d\n",
            lna));
        lna = 1;
    }
	
    rssi_offset = (channel <= 14) ? 
	sc->ad.bg_rssi_offset1 : sc->ad.a_rssi_offset1;

    if (__GF16(sc->ad.nic_config2, JWIFI_EEPROM_NIC_CFG2_EXT_LNA))
    {
	if (channel <= 14)
	{
	    deltas[0] = 78;
	    deltas[1] = 88;
	    deltas[2] = 104;
	}
	else
	{
	    deltas[0] = 78;
	    deltas[1] = 100;
	    deltas[2] = 114;
	}
    }
    else
    {
	if (channel <= 14)
	{
	    deltas[0] = 64;
	    deltas[1] = 74;
	    deltas[2] = 90;
	}
	else
	{
	    deltas[0] = 64;
	    deltas[1] = 82;
	    deltas[2] = 96;
	}
    }

    real_rssi = agc * 2 - deltas[lna - 1] + rssi_offset;
    real_rssi += sc->ad.bbp_rssi_to_dbm_delta;

    return (uint8_t)real_rssi;
}

void jwifi_adapter_set_mac_address(jrt_softc_t *sc)
{
    jwifi_mac_csr2_t mac_csr2;
    jwifi_mac_csr3_t mac_csr3;
    
    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_mac_address: Enter\n"));

    __SF32(&mac_csr2, JWIFI_MAC_CSR2_BYTE0, (uint32_t)sc->mac_address[0]);
    __SF32(&mac_csr2, JWIFI_MAC_CSR2_BYTE1, (uint32_t)sc->mac_address[1]);
    __SF32(&mac_csr2, JWIFI_MAC_CSR2_BYTE2, (uint32_t)sc->mac_address[2]);
    __SF32(&mac_csr2, JWIFI_MAC_CSR2_BYTE3, (uint32_t)sc->mac_address[3]);
    __SF32(&mac_csr3, JWIFI_MAC_CSR3_BYTE4, (uint32_t)sc->mac_address[4]);
    __SF32(&mac_csr3, JWIFI_MAC_CSR3_BYTE5, (uint32_t)sc->mac_address[5]);
    __SF32(&mac_csr3, JWIFI_MAC_CSR3_U2M_MASK, (uint32_t)0xff);
   
    jrt_usb_reg_write_4(sc, MAC_CSR2, mac_csr2);
    jrt_usb_reg_write_4(sc, MAC_CSR3, mac_csr3);

    DBG_I(DHOST_WIFI, ("jwifi_adapter_set_mac_address: "
	"Local MAC = %02x:%02x:%02x:%02x:%02x:%02x\n", 
	sc->mac_address[0], sc->mac_address[1], sc->mac_address[2],
	sc->mac_address[3], sc->mac_address[4], sc->mac_address[5]));
    
    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_mac_address: OK\n"));
}

void jwifi_adapter_set_phy_mode(jrt_softc_t *sc, uint8_t phy_mode)
{
    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_phy_mode: Enter phy_mode = %d\n", phy_mode));

    if (sc->ad.port_cfg.phy_mode == phy_mode)
    {
	DBG_I(DHOST_WIFI, ("jwifi_adapter_set_phy_mode: OK - No changes made\n"));
	return;
    }

    sc->ad.port_cfg.phy_mode = phy_mode;
    build_channels_list(sc);

    sc->link.channel = sc->ad.channel_list[0].channel;

    j_memset(sc->ad.port_cfg.sup_rate, 0, MAX_LEN_OF_SUPPORTED_RATES);
    j_memset(sc->ad.port_cfg.ext_rate, 0, MAX_LEN_OF_SUPPORTED_RATES);
    j_memset(sc->ad.port_cfg.desire_rate, 0, MAX_LEN_OF_SUPPORTED_RATES);

    switch (phy_mode)
    {
    case PHY_11B:
        /* 1 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[0] = 0x82;		
        /* 2 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[1] = 0x84;		
        /* 5.5 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[2] = 0x8B;		
        /* 11 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[3] = 0x96;		

        sc->ad.port_cfg.sup_rate_len = 4;
        sc->ad.port_cfg.ext_rate_len = 0;

        /* 1 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[0] = 2;		
        /* 2 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[1] = 4;		
        /* 5.5 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[2] = 11;	
        /* 11 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[3] = 22;	

        break;
    case PHY_11G:
    case PHY_11BG_MIXED:
    case PHY_11ABG_MIXED:
        /* 1 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[0] = 0x82;		
        /* 2 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[1] = 0x84;		
        /* 5.5 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[2] = 0x8B;		
        /* 11 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[3] = 0x96;		
        /* 9 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[4] = 0x12;		
        /* 18 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[5] = 0x24;		
        /* 36 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[6] = 0x48;		
        /* 54 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[7] = 0x6c;		

        sc->ad.port_cfg.sup_rate_len  = 8;

        /* 6 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.ext_rate[0] = 0x8C;		
        /* 12 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.ext_rate[1] = 0x98;		
        /* 24 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.ext_rate[2] = 0xb0;		
        /* 48 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.ext_rate[3] = 0x60;		

        sc->ad.port_cfg.ext_rate_len  = 4;

        /* 1 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[0] = 2;		
        /* 2 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[1] = 4;		
        /* 5.5 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[2] = 11;	
        /* 11 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[3] = 22;	
        /* 6 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[4] = 12;	
        /* 9 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[5] = 18;	
        /* 12 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[6] = 24;	
        /* 18 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[7] = 36;	
        /* 24 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[8] = 48;	
        /* 36 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[9] = 72;	
        /* 48 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[10] = 96;	
        /* 54 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[11] = 108;	

        break;
    case PHY_11A:
        /* 6 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[0] = 0x8C;		
        /* 9 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[1] = 0x12;		
        /* 12 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[2] = 0x98;		
        /* 18 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[3] = 0x24;		
        /* 24 mbps, in units of 0.5 Mbps, basic rate */
        sc->ad.port_cfg.sup_rate[4] = 0xb0;		
        /* 36 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[5] = 0x48;		
        /* 48 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[6] = 0x60;		
        /* 54 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.sup_rate[7] = 0x6c;		

        sc->ad.port_cfg.sup_rate_len  = 8;
        sc->ad.port_cfg.ext_rate_len  = 0;

        /* 6 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[0] = 12;	
        /* 9 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[1] = 18;	
        /* 12 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[2] = 24;	
        /* 18 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[3] = 36;	
        /* 24 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[4] = 48;	
        /* 36 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[5] = 72;	
        /* 48 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[6] = 96;	
        /* 54 mbps, in units of 0.5 Mbps */
        sc->ad.port_cfg.desire_rate[7] = 108;	

        break;
    default:
        break;
    }

    update_tx_rates(sc, 0);
    jwifi_asic_set_slot_time(sc, (bool_t)sc->ad.port_cfg.use_short_slot_time);

    sc->ad.port_cfg.band_state = UNKNOWN_BAND;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_phy_mode: OK\n"));
}

void jwifi_adapter_set_desired_rates(jrt_softc_t *sc, int32_t rates)
{
    jrt_ndis_802_11_rates_t ary_rates;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_desired_rates: Enter rates = %d\n", rates));

    j_memset(&ary_rates, 0, sizeof(ary_rates));

    switch (sc->ad.port_cfg.phy_mode)
    {
    case PHY_11A:
        switch (rates)
        {
        case 6000000: /* 6M */
            ary_rates[0] = 0x0c;
            break;
        case 9000000: /* 9M */
            ary_rates[0] = 0x12;
            break;
        case 12000000: /* 12M */
            ary_rates[0] = 0x18;
            break;
        case 18000000: /* 18M */
            ary_rates[0] = 0x24;
            break;
        case 24000000: /* 24M */
            ary_rates[0] = 0x30;
            break;
        case 36000000: /* 36M */
            ary_rates[0] = 0x48;
            break;
        case 48000000: /* 48M */
            ary_rates[0] = 0x60;
            break;
        case 54000000: /* 54M */
            ary_rates[0] = 0x6c;
            break;
        case -1: /* Auto */
        default:
            ary_rates[0] = 0x6c; /* 54Mbps */
            ary_rates[1] = 0x60; /* 48Mbps */
            ary_rates[2] = 0x48; /* 36Mbps */
            ary_rates[3] = 0x30; /* 24Mbps */
            ary_rates[4] = 0x24; /* 18M */
            ary_rates[5] = 0x18; /* 12M */
            ary_rates[6] = 0x12; /* 9M */
            ary_rates[7] = 0x0c; /* 6M */

            break;
        }

        break;
    case PHY_11BG_MIXED:
    case PHY_11B:
    case PHY_11ABG_MIXED:
    default:
        switch (rates)
        {
        case 1000000: /* 1M */
            ary_rates[0] = 0x02;
            break;
        case 2000000: /* 2M */
            ary_rates[0] = 0x04;
            break;
        case 5000000: /* 5.5M */
            ary_rates[0] = 0x0b;
            break;
        case 11000000: /* 11M */
            ary_rates[0] = 0x16;
            break;
        case 6000000: /* 6M */
            ary_rates[0] = 0x0c;
            break;
        case 9000000: /* 9M */
            ary_rates[0] = 0x12;
            break;
        case 12000000: /* 12M */
            ary_rates[0] = 0x18;
            break;
        case 18000000: /* 18M */
            ary_rates[0] = 0x24;
            break;
        case 24000000: /* 24M */
            ary_rates[0] = 0x30;
            break;
        case 36000000: /* 36M */
            ary_rates[0] = 0x48;
            break;
        case 48000000: /* 48M */
            ary_rates[0] = 0x60;
            break;
        case 54000000: /* 54M */
            ary_rates[0] = 0x6c;
            break;
        case -1: /* Auto */
        default:
            if (sc->ad.port_cfg.phy_mode == PHY_11B)
            {
                /* B Only */

                ary_rates[0] = 0x16; /* 11Mbps */
                ary_rates[1] = 0x0b; /* 5.5Mbps */
                ary_rates[2] = 0x04; /* 2Mbps */
                ary_rates[3] = 0x02; /* 1Mbps */
            }
            else
            {
                /* (B/G) Mixed or (A/B/G) Mixed */

                ary_rates[0] = 0x6c; /* 54Mbps */
                ary_rates[1] = 0x60; /* 48Mbps */
                ary_rates[2] = 0x48; /* 36Mbps */
                ary_rates[3] = 0x30; /* 24Mbps */
                ary_rates[4] = 0x16; /* 11Mbps */
                ary_rates[5] = 0x0b; /* 5.5Mbps */
                ary_rates[6] = 0x04; /* 2Mbps */
                ary_rates[7] = 0x02; /* 1Mbps */
            }

            break;
        }

        break;
    }

    j_memset(sc->ad.port_cfg.desire_rate, 0, MAX_LEN_OF_SUPPORTED_RATES);
    j_memcpy(sc->ad.port_cfg.desire_rate, &ary_rates, sizeof(ary_rates));

    DBG_I(DHOST_WIFI, ("jwifi_adapter_set_desired_rates: "
        "RTMPSetDesiredRates (%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x)\n",
        sc->ad.port_cfg.desire_rate[0],sc->ad.port_cfg.desire_rate[1],
        sc->ad.port_cfg.desire_rate[2],sc->ad.port_cfg.desire_rate[3],
        sc->ad.port_cfg.desire_rate[4],sc->ad.port_cfg.desire_rate[5],
        sc->ad.port_cfg.desire_rate[6],sc->ad.port_cfg.desire_rate[7]));

    /* Changing DesiredRate may affect the MAX TX rate we used to TX frames 
     * out */

    update_tx_rates(sc, 0);

    DBG_V(DHOST_WIFI, ("jwifi_adapter_set_desired_rates: OK\n"));
}

#define RSSI_FOR_VERY_LOW_SENSITIVITY   -35
#define RSSI_FOR_LOW_SENSITIVITY        -58
#define RSSI_FOR_MID_LOW_SENSITIVITY    -66
#define RSSI_FOR_MID_SENSITIVITY        -74

void jwifi_adapter_bbp_tuning(jrt_softc_t *sc, uint8_t rssi)
{
    uint8_t curr_r17;
    uint8_t r17;
    uint8_t r17_upper_bound;
    uint8_t r17_lower_bound;
    int_t dbm;

    DBG_V(DHOST_WIFI, ("jwifi_adapter_bbp_tuning: Enter\n"));

    r17 = curr_r17 = sc->ad.bbp_write_latch[17];
    dbm = rssi - sc->ad.bbp_rssi_to_dbm_delta;

    DBG_I(DHOST_WIFI, ("jwifi_adapter_bbp_tuning: Avg RSSI (dbm) = %d\n", dbm));

        /* for best RX sensibility */
        sc->ad.bbp_tuning.r17_lower_bound_g = 0x1C;

    /* Decide R17 Upper bound for best RX noise isolation. */

    if (dbm > -82)
        sc->ad.bbp_tuning.r17_upper_bound_g = 0x40;
    else if (dbm > -84)
        sc->ad.bbp_tuning.r17_upper_bound_g = 0x20;
    else
        sc->ad.bbp_tuning.r17_upper_bound_g = 0x1C;

    /* external LNA has different R17 base */

    if (__GF16(sc->ad.nic_config2, JWIFI_EEPROM_NIC_CFG2_EXT_LNA))
    {
        sc->ad.bbp_tuning.r17_lower_bound_g += 0x14;
        sc->ad.bbp_tuning.r17_upper_bound_g += 0x10;
    }	

    if (sc->ad.latch_rf_regs.channel <= 14)
    {
        r17_upper_bound = sc->ad.bbp_tuning.r17_upper_bound_g;
        r17_lower_bound = sc->ad.bbp_tuning.r17_lower_bound_g;
    }
    else
    {
        r17_upper_bound = sc->ad.bbp_tuning.r17_upper_bound_a;
        r17_lower_bound = sc->ad.bbp_tuning.r17_lower_bound_a;
    }

    if (dbm >= RSSI_FOR_VERY_LOW_SENSITIVITY)
    {
        r17 = 0x60;
    }
    else if (dbm >= RSSI_FOR_LOW_SENSITIVITY)
    {
        r17 = r17_upper_bound;
    }
    else if (dbm >= RSSI_FOR_MID_LOW_SENSITIVITY)
    {
        r17 = r17_lower_bound + 0x10;
    }
    else if (dbm >= RSSI_FOR_MID_SENSITIVITY) 
    {
        r17 = r17_lower_bound + 0x08;
    }
    else
    {
        /* lower r17_upper_bound when RSSI weaker than -70 dbm */
        r17_upper_bound -= 2 * (RSSI_FOR_MID_SENSITIVITY - dbm);

        if (r17_upper_bound < r17_lower_bound)
            r17_upper_bound = r17_lower_bound;

        if (curr_r17 > r17_upper_bound)
            r17 = r17_upper_bound;
    }

    if (r17 != curr_r17)
    {
        jrt_write_bbp_register(sc, 17, r17);

        DBG_E(DHOST_WIFI, ("jwifi_adapter_bbp_tuning: RSSI=%d, fixed R17 at "
            "0x%x\n", dbm, r17));
    }

    DBG_V(DHOST_WIFI, ("jwifi_adapter_bbp_tuning: OK\n"));
}
