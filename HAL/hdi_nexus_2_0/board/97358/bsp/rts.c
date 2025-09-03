/****************************************************************************
 *     Copyright (c) 2006-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: rts.c $
 * $brcm_Revision: 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 10/10/11 8:17p $
 *
 * Module Description:
 *
 * Revision History:
 * $brcm_Log: /HDI/Hdi_4/board/97358/bsp/rts.c $
 * 
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/10/11 8:17p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:09p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   12/21/10 3:18p ksk
 * CSP378124: 16UMA RTS for Dual display(576P + 576I)
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   12/15/10 8:36p ksk
 * CSP373514: Adding Hdmi support
 * 
 * cnovak_NDS_HDI4_M3/6   7/27/09 5:53p cnovak
 * CSP246018: Update 16b UMA RTS values.
 * 
 * cnovak_NDS_HDI4_M3/5   6/26/09 11:23a cnovak
 * CSP238705: Left 16b UMA path1 on by mistake.
 * 
 * cnovak_NDS_HDI4_M3/4   6/25/09 6:19p cnovak
 * CSP238653: Fill in 32bit UMA table.
 * 
 * cnovak_NDS_HDI4_M3/3   6/24/09 12:30p cnovak
 * CSP238705: Move 16b RTS check from display path1 to path0.
 * 
 * cnovak_NDS_HDI4_M3/2   6/23/09 11:35a cnovak
 * CSP238653: Turn down debug msgs.
 * 
 * cnovak_NDS_HDI4_M3/1   6/23/09 11:26a cnovak
 * CSP238653:
 * 
 ***************************************************************************/

#include "bstd.h"
#include "bkni.h"
#include "breg_mem.h"
#include "bchp_sun_top_ctrl.h"
#if (BCHP_CHIP == 7325)
#include "bchp_memc_0_1.h"
#endif

/* Nexus includes */
#include "priv/nexus_core.h" /* Magnum handles */

#include "bspcfg.h"

BDBG_MODULE(rts);

/****************************************************************************
    RTS register tables
****************************************************************************/
typedef struct {
    uint32_t clientId;
    uint32_t clientValue;
} RTS_CLIENT_VALUE;

RTS_CLIENT_VALUE rtsTable_7325_32b[] = {
    {0, 0x00037a11},
    {1, 0x0003058d},
    {2, 0x000f5fa9},
    {3, 0x001fffed},
    {4, 0x000000eb},
    {5, 0x0000a001},
    {6, 0x00040414},
    {7, 0x00034e0e},
    {8, 0x00036d10},
    {9, 0x0003d492},
    {10, 0x001fff7f},
    {11, 0x001fff7f},
    {12, 0x001fff7f},
    {13, 0x001fff7f},
    {14, 0x001fff7f},
    {15, 0x001fff7f},
    {16, 0x00195fad},
    {17, 0x001fff7f},
    {18, 0x001fff7f},
    {19, 0x00014205},
    {20, 0x00054e19},
    {21, 0x001fff7f},
    {22, 0x001516aa},
    {23, 0x001706ab},
    {24, 0x001fff7f},
    {25, 0x001a922f},
    {26, 0x001a922e},
    {27, 0x001fff7f},
    {28, 0x0003fd13},
    {29, 0x0000b802},
    {30, 0x001fff7f},
    {31, 0x001fff7f},
    {32, 0x00076f1f},
    {33, 0x00010904},
    {34, 0x0002b10c},
    {35, 0x001fff7f},
    {36, 0x001fff7f},
    {37, 0x00077e20},
    {38, 0x00015a06},
    {39, 0x001fff7f},
    {40, 0x0000c503},
    {41, 0x00086ea5},
    {42, 0x0003b4e8},
    {43, 0x001fff7f},
    {44, 0x0001dae6},
    {45, 0x0003e5e9},
    {46, 0x001fff7f},
    {47, 0x000136e5},
    {48, 0x001ffffe},
    {49, 0x001fff7f},
    {50, 0x001fff7f},
    {51, 0x000efa28},
    {52, 0x00041015},
    {53, 0x001fff7f},
    {54, 0x0001c60a},
    {55, 0x0006b11d},
    
    {58, 0x001fff7f},
    {59, 0x001fff7f},
    {60, 0x001fff7f},
    {61, 0x001fff7f},
    {62, 0x001fff7f},
    {63, 0x001fff7f},
    
    {120, 0x000000ec},
    {124, 0x0006529b},
    {125, 0x000000ff},
    {126, 0x001ffffd},
    {127, 0x0106951c},
    {-1, -1},
};

RTS_CLIENT_VALUE rtsTable_7325_16b_path0[] = {
    {0, 0x00053818},
    {1, 0x00048997},
    {2, 0x001710ac},
    {3, 0x001fffed},
    {4, 0x000000ea},
    {5, 0x0000a002},
    {6, 0x00076a1e},
    {7, 0x0007a021},
    {8, 0x00085824},
    {9, 0x0005c09a},
    {10, 0x001fff7f},
    {11, 0x001fff7f},
    {12, 0x001fff7f},
    {13, 0x001fff7f},
    {14, 0x001fff7f},
    {15, 0x001fff7f},
    {16, 0x001ffeb1},
    {17, 0x001fff7f},
    {18, 0x001fff7f},
    {19, 0x00014205},
    {20, 0x00054e19},
    {21, 0x001fff7f},
    {22, 0x001516aa},
    {23, 0x001ffeb0},
    {24, 0x001fff7f},
    {25, 0x001a922f},
    {26, 0x001a922e},
    {27, 0x001fff7f},
    {28, 0x001fff7f},
    {29, 0x0003fd13},
    {30, 0x001fff7f},
    {31, 0x001fff7f},
    {32, 0x001fff7f},
    {33, 0x00076f21},
    {34, 0x0002b10c},
    {35, 0x001fff7f},
    {36, 0x001fff7f},
    {37, 0x001fff7f},
    {38, 0x00077e23},
    {39, 0x001fff7f},
    {40, 0x00047516},
    {41, 0x00086ea5},
    {42, 0x0003b4e8},
    {43, 0x001fff7f},
    {44, 0x0001dae6},
    {45, 0x0007cce9},
    {46, 0x001fff7f},
    {47, 0x000136e5},
    {48, 0x0016dbff},
    {49, 0x001fff7f},
    {50, 0x001fff7f},
    {51, 0x000efa28},
    {52, 0x00041015},
    {53, 0x001fff7f},
    {54, 0x0001c608},
    {55, 0x0006b11d},

    {60, 0x001fff7f},
    {61, 0x001fff7f},
    {62, 0x001fff7f},
    {63, 0x001fff7f},
    
    {120, 0x000000ec},
    
    {124, 0x0006529b},
    {125, 0x000000ff},
    {126, 0x001ffffd},
    {127, 0x0106951c},
    {-1, -1},
};

RTS_CLIENT_VALUE rtsTable_7325_16b_path1[] = {
    {0, 0x00053818},
    {1, 0x00048997},
    {2, 0x001710ac},
    {3, 0x001fffed},
    {4, 0x000000ea},
    {5, 0x0000a002},
    {6, 0x00076a1e},
    {7, 0x0007a021},
    {8, 0x00085824},
    {9, 0x0005c09a},
    {10, 0x001fff7f},
    {11, 0x001fff7f},
    {12, 0x001fff7f},
    {13, 0x001fff7f},
    {14, 0x001fff7f},
    {15, 0x001fff7f},
    {16, 0x001ffeb1},
    {17, 0x001fff7f},
    {18, 0x001fff7f},
    {19, 0x00014205},
    {20, 0x00054e19},
    {21, 0x001fff7f},
    {22, 0x001516aa},
    {23, 0x001ffeb0},
    {24, 0x001fff7f},
    {25, 0x001a922f},
    {26, 0x001a922e},
    {27, 0x001fff7f},
    {28, 0x0003fd13},
    {29, 0x001fff7f},
    {30, 0x001fff7f},
    {31, 0x001fff7f},
    {32, 0x00076f1f},
    {33, 0x001fff7f},
    {34, 0x0002b10c},
    {35, 0x001fff7f},
    {36, 0x001fff7f},
    {37, 0x00077e20},
    {38, 0x001fff7f},
    {39, 0x001fff7f},
    {40, 0x00047516},
    {41, 0x00086ea5},
    {42, 0x0003b4e8},
    {43, 0x001fff7f},
    {44, 0x0001dae6},
    {45, 0x0003e5e9},
    {46, 0x001fff7f},
    {47, 0x000136e5},
    {48, 0x001ffffe},
    {49, 0x001fff7f},
    {50, 0x001fff7f},
    {51, 0x000efa28},
    {52, 0x00041015},
    {53, 0x001fff7f},
    {54, 0x001fff7f},
    {55, 0x001fff7f},

    {58, 0x001fff7f},
    {59, 0x001fff7f},
    {60, 0x001fff7f},
    {61, 0x001fff7f},
    {62, 0x001fff7f},
    {63, 0x001fff7f},
    
    {120, 0x000000ec},
    
    {124, 0x0006529b},
    {125, 0x000000ff},
    {126, 0x001ffffd},
    {127, 0x0106951c},
    {-1, -1},
};

/*                                                 
Transport    Two 108 Mbps streams                     
Primary display    576p, PIG(Full Range),  MAD support
Secondary display    PIG, Full ?1 video object        
Primary graphic    720 x 576p x 32bpp                 
Secondary graphic    720 x 576i  x 32bpp              
PVR    1 Playback                                      
MPEG/AVC decode    Single SD with MAD                 
SATA    n/a                                          
Mem-to-Mem DMA    RR only                            
PCM audio    1 playback, no transcode support         
ENET    none                                         
PCI    RR only                                        
USB1.1    RR only                                    
USB2.0    RR only                                    
Mem-to-Mem Graphics    RR only                        
VBI Encoding    2                                    
*/                                                         
RTS_CLIENT_VALUE rtsTable_7325_16b_path2[] = {          
{0, 0x0002ed06},  
{1, 0x00025b03},  
{2, 0x000cae97},  
{3, 0x001fffa2},  
{4, 0x00001e9e},  
{5, 0x00035c0b},  
{6, 0x00076a11},  
{7, 0x0007a013},  
{8, 0x00085814},  
{9, 0x00032a88},  
{10,    0x001fff3f},
{11,    0x001fff3f},
{12,    0x001fff3f},
{13,    0x001fff3f},
{14,    0x001fff3f},
{15,    0x001fff3f},
{16,    0x000cae98},
{17,    0x001fff3f},
{18,    0x001fff3f},
{19,    0x00014200},
{20,    0x00054e0e},
{21,    0x001fff3f},
{22,    0x00151619},
{23,    0x000b8296},
{24,    0x001fff3f},
{25,    0x001a921b},
{26,    0x001a921a},
{27,    0x001fff3f},
{28,    0x0003fd0c},
{29,    0x0001fd02},
{30,    0x001fff3f},
{31,    0x001fff3f},
{32,    0x0003570a},
{33,    0x0002c807},
{34,    0x0002b105},
{35,    0x001fff3f},
{36,    0x001fff3f},
{37,    0x00077d12},
{38,    0x0003fd0d},
{39,    0x001fff3f},
{40,    0x00023904},
{41,    0x00086e95},
{42,    0x001fffa3},
{43,    0x001fff3f},
{44,    0x0001bf9d},
{45,    0x001fff27},
{46,    0x001fff3f},
{47,    0x0001249c},
{48,    0x001fffa1},
{49,    0x001fff3f},
{50,    0x001fff3f},
{51,    0x001fff28},
{52,    0x001fff26},
{53,    0x001fff3f},
{54,    0x0001c601},
{55,    0x0006b110},
{56,    0x001fff3f},
{57,    0x001fff3f},
{58,    0x001fff3f},
{59,    0x001fff3f},
{60,    0x001fff3f},
{61,    0x001fff3f},
{62,    0x001fff3f},
{63,    0x001fff3f},
{64,    0x001fff3f},
{65,    0x001fffa5},
{66,    0x001fff3f},
{67,    0x001fff3f},
{68,    0x001fff3f},
{69,    0x001fff3f},
{70,    0x001fff3f},
{71,    0x001fff3f},
{72,    0x001fff3f},
{73,    0x001fff3f},
{74,    0x001fff3f},
{75,    0x001fff3f},
{76,    0x001fff3f},
{77,    0x001fff3f},
{78,    0x001fff3f},
{79,    0x001fff3f},
{80,    0x001fff3f},
{81,    0x001fff3f},
{82,    0x001fff3f},
{83,    0x001fff3f},
{84,    0x001fff3f},
{85,    0x001fff3f},
{86,    0x001fff3f},
{87,    0x001fff3f},
{88,    0x001fff3f},
{89,    0x001fff3f},
{90,    0x001fff3f},
{91,    0x001fff3f},
{92,    0x001fff3f},
{93,    0x001fff3f},
{94,    0x001fff3f},
{95,    0x001fff3f},
{96,    0x001fff3f},
{97,    0x001fff3f},
{98,    0x001fff3f},
{99,    0x001fff3f},
{100, 0x001fff3f},
{101, 0x001fff3f},
{102, 0x001fff3f},
{103, 0x001fff3f},
{104, 0x001fff3f},
{105, 0x001fff3f},
{106, 0x001fff3f},
{107, 0x001fff3f},
{108, 0x001fff3f},
{109, 0x001fff3f},
{110, 0x001fff3f},
{111, 0x001fff3f},
{112, 0x001fff3f},
{113, 0x001fff3f},
{114, 0x001fff3f},
{115, 0x001fff3f},
{116, 0x001fff3f},
{117, 0x001fff3f},
{118, 0x001fff3f},
{119, 0x001fff3f},
{120, 0x0000009f},
{121, 0x001fff3f},
{122, 0x001fff3f},
{123, 0x001fff3f},
{124, 0x0006528f},
{125, 0x000000a0},
{126, 0x001fffa4},
{-1, -1},
};

RTS_CLIENT_VALUE rtsTable_7325_16b_16b[] = {
    {-1, -1},
};

/****************************************************************************
****************************************************************************/
void
BCMRTS_LoadRtsTable(void) 
{
/* TODO - FIXIT */
#if 0
    int i;
    uint32_t reg;
    RTS_CLIENT_VALUE * rtsTableEntry = NULL;
    BREG_Handle hReg = g_NEXUS_pCoreHandles->reg;
    const BSPCFG_VideoConfig *pVideoConfig;

    BDBG_ASSERT(hReg);

    BSPCFG_GetVideoConfig(&pVideoConfig);
    reg = BREG_Read32(hReg, BCHP_SUN_TOP_CTRL_STRAP_VALUE_0);
    BDBG_WRN(("SUN_TOP_CTRL.STRAP_VALUE_0 = 0x%08x", reg));
    reg = BCHP_GET_FIELD_DATA(reg, SUN_TOP_CTRL_STRAP_VALUE_0, strap_ddr_configuration);

    switch (reg) {
        default:
        case 0: /* 00b - 32b UMA */
            BDBG_WRN(("32b UMA"));
            rtsTableEntry = rtsTable_7325_32b;
            break;
        case 1: /* 01b - 16b UMA */
            #if 1
                BDBG_WRN(("16b UMA, Path0"));
          if(pVideoConfig->bHasHdmiOutput){
                    rtsTableEntry = rtsTable_7325_16b_path2;
          }else{
                    rtsTableEntry = rtsTable_7325_16b_path0;
          }
            #else
                BDBG_WRN(("16b UMA, Path1"));
                rtsTableEntry = rtsTable_7325_16b_path1;
            #endif
            break;
        case 2: /* 10b - 16b+16b non-UMA */
            BDBG_WRN(("16b+16b Non-UMA"));
            rtsTableEntry = rtsTable_7325_16b_16b;
            break;
    }

    i = 0;
    while (1) {
        if (rtsTableEntry[i].clientId == -1) {
            /* We're done */
            break;
        }
        reg = BREG_Read32(hReg, BCHP_MEMC_0_1_CLIENT_INFO_0 + (rtsTableEntry[i].clientId * 4));
        if (reg != rtsTableEntry[i].clientValue) {
            BDBG_ERR(("Client %2d was 0x%08lx is 0x%08lx <==", rtsTableEntry[i].clientId, reg, rtsTableEntry[i].clientValue));
        } else {
            BDBG_WRN(("Client %2d was 0x%08lx is 0x%08lx", rtsTableEntry[i].clientId, reg, rtsTableEntry[i].clientValue));
        }
        BREG_Write32(hReg, BCHP_MEMC_0_1_CLIENT_INFO_0 + (rtsTableEntry[i].clientId * 4), rtsTableEntry[i].clientValue);
        i++;
    }
#endif    
}


