/***************************************************************************
 *     Copyright (c) 2004-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiusrio_priv.c $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/5 $
 * $brcm_Date: 11/6/09 2:08p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/usrio/hdiusrio_priv.c $
 *
 * cnovak_NDS_HDI4_M3/5   11/6/09 2:08p cnovak
 * CSP268971: Add "back" key, same as "cancel".
 *
 * cnovak_NDS_HDI4_M3/4   11/4/09 12:24p cnovak
 * CSP268971: Update to the RCMM keymap.
 *
 * cnovak_NDS_HDI4_M3/3   7/30/09 5:32p cnovak
 * CSP241752: Add more detail to RCMM type.
 *
 * cnovak_NDS_HDI4_M3/2   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * cnovak_NDS_HDI4_M3/1   9/9/08 5:29p cnovak
 * CSP180164: Initial Revision
 *
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdievent.h"

#include "bstd.h"

#include "hdiusrio_priv.h"

BDBG_MODULE(hdiusrio);

/****************************************************************************
    Convert Broadcom RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_BrutusToNds(unsigned key)
{
    printf("%d %s>>%s() - key 0x%X\n", __LINE__, __FILE__, __FUNCTION__, key);

    switch (key) {
        case 0x6019: /* menu */         return HDI_EV_IR_KEY_MENU;
        case 0xa033: /* info */         return HDI_EV_IR_KEY_INFO;
        case 0xd030: /* guide */        return HDI_EV_IR_KEY_GUIDE;
        case 0xd012: /* exit */         return 0;
        case 0x9034: /* up */           return HDI_EV_IR_KEY_UP;
        case 0x7036: /* left */         return HDI_EV_IR_KEY_LEFT;
        case 0xe011: /* select */       return HDI_EV_IR_KEY_SELECT;
        case 0x6037: /* right */        return HDI_EV_IR_KEY_RIGHT;
        case 0x8035: /* down */         return HDI_EV_IR_KEY_DOWN;
        case 0x500b: /* fav */
                     /* chan up */      return HDI_EV_IR_KEY_CHAN_UP;
        case 0x400c: /* chan down */    return HDI_EV_IR_KEY_CHAN_DN;
        case 0xc013: /* prev */         return HDI_EV_IR_KEY_PREV_CHAN;
        case 0xf001: /* 1 */            return HDI_EV_IR_KEY_ONE;
        case 0xe002: /* 2 */            return HDI_EV_IR_KEY_TWO;
        case 0xd003: /* 3 */            return HDI_EV_IR_KEY_THREE;
        case 0xc004: /* 4 */            return HDI_EV_IR_KEY_FOUR;
        case 0xb005: /* 5 */            return HDI_EV_IR_KEY_FIVE;
        case 0xa006: /* 6 */            return HDI_EV_IR_KEY_SIX;
        case 0x9007: /* 7 */            return HDI_EV_IR_KEY_SEVEN;
        case 0x8008: /* 8 */            return HDI_EV_IR_KEY_EIGHT;
        case 0x7009: /* 9 */            return HDI_EV_IR_KEY_NINE;
        case 0x0000: /* 0 */            return HDI_EV_IR_KEY_ZERO;
        case 0xb014: /* tv/vid */       return 0;
        default:
        	{
				printf("%d %s>>%s() - default\n", __LINE__, __FILE__, __FUNCTION__);
        	}
        	break;
            //BDBG_ERR(("Uknown Key: %x", key));
    }
    return 0;
}

/****************************************************************************
    Convert RCMM RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_RcmmToNds(unsigned key)
{
#if 0
    {
        unsigned oemId;
        unsigned data;
        unsigned subMode;
        unsigned address;

        if ((key & 0xE0000000) == 0x20000000) {
            /* OEM Long ID */
            oemId = ((key & 0x1FF00000) >> 20);
        } else {
            if ((key & 0xFC000000) == 0x0C000000) {
                oemId = ((key & 0x03F00000) >> 20);
            }
        }
        subMode = ((key & 0x000C0000) >> 18);
        address = ((key & 0x00030000) >> 16);
        data = (key & 0x0000FFFF);
    }
#endif

    /* For RCMM OEM Mode: Remote Control, bit 15 is the toggle bit and indicates
       whether the key is repeat or not.
    */

	printf("%d %s>>%s() - key 0x%X\n", __LINE__, __FILE__, __FUNCTION__, (key & 0x7FFF));

    switch (key & 0x7FFF) {
        case 0x270c: /* Standby */      return HDI_EV_IR_KEY_STANDBY;
        case 0x2781: /* Guide */        return HDI_EV_IR_KEY_GUIDE;
        case 0x27cb: /* Info */         return HDI_EV_IR_KEY_INFO;
        case 0x2715: /* Cancel */       return HDI_EV_IR_KEY_CANCEL;
        case 0x2783: /* Back */         return HDI_EV_IR_KEY_CANCEL;
        case 0x275c: /* Select/OK */    return HDI_EV_IR_KEY_SELECT;
        case 0x2714: /* Enter */        return HDI_EV_IR_KEY_ENTER;
        case 0x2754: /* Menu */         return HDI_EV_IR_KEY_MENU;
        case 0x270d: /* Mute */         return HDI_EV_IR_KEY_MUTE;

        case 0x2700: /* Key 0 */        return HDI_EV_IR_KEY_ZERO;
        case 0x2701: /* Key 1 */        return HDI_EV_IR_KEY_ONE;
        case 0x2702: /* Key 2 */        return HDI_EV_IR_KEY_TWO;
        case 0x2703: /* Key 3 */        return HDI_EV_IR_KEY_THREE;
        case 0x2704: /* Key 4 */        return HDI_EV_IR_KEY_FOUR;
        case 0x2705: /* Key 5 */        return HDI_EV_IR_KEY_FIVE;
        case 0x2706: /* Key 6 */        return HDI_EV_IR_KEY_SIX;
        case 0x2707: /* Key 7 */        return HDI_EV_IR_KEY_SEVEN;
        case 0x2708: /* Key 8 */        return HDI_EV_IR_KEY_EIGHT;
        case 0x2709: /* Key 9 */        return HDI_EV_IR_KEY_NINE;

        case 0x2758: /* Up */           return HDI_EV_IR_KEY_UP;
        case 0x2759: /* Down */         return HDI_EV_IR_KEY_DOWN;
        case 0x275a: /* Left */         return HDI_EV_IR_KEY_LEFT;
        case 0x275b: /* Right */        return HDI_EV_IR_KEY_RIGHT;

        case 0x27be: /* Red */          return HDI_EV_IR_KEY_RED;
        case 0x27bf: /* Green */        return HDI_EV_IR_KEY_GREEN;
        case 0x27c0: /* Yellow */       return HDI_EV_IR_KEY_YELLOW;
        case 0x27c1: /* Blue */         return HDI_EV_IR_KEY_BLUE;

        case 0x2710: /* Vol+ */         return HDI_EV_IR_KEY_VOLUME_UP;
        case 0x2711: /* Vol- */         return HDI_EV_IR_KEY_VOLUME_DN;
        case 0x2720: /* Chan+ */        return HDI_EV_IR_KEY_CHAN_UP;
        case 0x2721: /* Chan- */        return HDI_EV_IR_KEY_CHAN_DN;

        case 0x2713: /* iTV */          return HDI_EV_IR_KEY_INTERACTIVE;

        /* Private key mapping */
        case 0x2784: /* Fav */          return HDI_EV_IR_KEY_PRIVATE_001;
        case 0x27F7: /* Widgets */      return HDI_EV_IR_KEY_PRIVATE_002;
        case 0x2716: /* Games */        return HDI_EV_IR_KEY_PRIVATE_003;
        case 0x2712: /* Live */         return HDI_EV_IR_KEY_PRIVATE_005;

        default:
            BDBG_ERR(("Uknown Key: %x", key & 0x7FFF));
            return 0;
    }
}

/****************************************************************************
    Convert DTV RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_DtvToNds(unsigned key)
{
	printf("%d %s>>%s() - key 0x%X\n", __LINE__, __FILE__, __FUNCTION__, (key & 0xffff));

    switch (key & 0xffff) {
        case 0xc105: /* PWR */          return 0;
        case 0xc5b5: /* tv input */
                     /* tv power */
                     /* off */
                     /* vol+ */
                     /* vol- */
                     /* mute */         return HDI_EV_IR_SAT_TV_NOT_PROGRAMMED;
        case 0xc364: /* skip rewind */  return HDI_EV_IR_KEY_SKIP_REWIND;
        case 0xc310: /* stop */         return HDI_EV_IR_KEY_STOP;
        case 0xc375: /* skip forward */ return HDI_EV_IR_KEY_SKIP_FORWARD;
        case 0xc332: /* rewind */       return HDI_EV_IR_KEY_REWIND;
        case 0xc30f: /* play */         return HDI_EV_IR_KEY_PLAY;
        case 0xc342: /* fast forward */ return HDI_EV_IR_KEY_FASTFORWARD;
        case 0xc321: /* pause */        return HDI_EV_IR_KEY_PAUSE;
        case 0xc353: /* record */       return HDI_EV_IR_KEY_RECORD;
        case 0xc280: /* guide */        return HDI_EV_IR_KEY_GUIDE;
        case 0xc291: /* active */       return 0;
        case 0xc2a2: /* list */         return HDI_EV_IR_KEY_LIST;
        case 0xc26f: /* exit */         return 0;
        case 0xc21b: /* up */           return HDI_EV_IR_KEY_UP;
        case 0xc23d: /* left */         return HDI_EV_IR_KEY_LEFT;
        case 0xc25e: /* select */       return HDI_EV_IR_KEY_SELECT;
        case 0xc24d: /* right */        return HDI_EV_IR_KEY_RIGHT;
        case 0xc22c: /* down */         return HDI_EV_IR_KEY_DOWN;
        case 0xc270: /* back */         return 0;
        case 0xc20a: /* menu */         return HDI_EV_IR_KEY_MENU;
        case 0xc2e5: /* info */         return HDI_EV_IR_KEY_INFO;
        case 0xc418: /* red */          return HDI_EV_IR_KEY_RED;
        case 0xc43a: /* green */        return HDI_EV_IR_KEY_GREEN;
        case 0xc429: /* yellow */       return HDI_EV_IR_KEY_YELLOW;
        case 0xc44a: /* blue */         return HDI_EV_IR_KEY_BLUE;
        case 0xc0da: /* chan up */      return HDI_EV_IR_KEY_CHAN_UP;
        case 0xc0eb: /* chan down */    return HDI_EV_IR_KEY_CHAN_DN;
        case 0xc0fc: /* prev */         return HDI_EV_IR_KEY_PREV_CHAN;
        case 0xc011: /* 1 */            return HDI_EV_IR_KEY_ONE;
        case 0xc022: /* 2 */            return HDI_EV_IR_KEY_TWO;
        case 0xc033: /* 3 */            return HDI_EV_IR_KEY_THREE;
        case 0xc043: /* 4 */            return HDI_EV_IR_KEY_FOUR;
        case 0xc054: /* 5 */            return HDI_EV_IR_KEY_FIVE;
        case 0xc065: /* 6 */            return HDI_EV_IR_KEY_SIX;
        case 0xc076: /* 7 */            return HDI_EV_IR_KEY_SEVEN;
        case 0xc086: /* 8 */            return HDI_EV_IR_KEY_EIGHT;
        case 0xc097: /* 9 */            return HDI_EV_IR_KEY_NINE;
        case 0xc127: /* - */            return HDI_EV_IR_KEY_DASH;
        case 0xc116: /* 0 */            return HDI_EV_IR_KEY_ZERO;
        case 0xc138: /* enter */        return HDI_EV_IR_KEY_ENTER;
    }
    return 0;
}

