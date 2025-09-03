/***************************************************************************
*     Copyright (c) 2004-2006, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: atsc.h $
* $brcm_Revision: HDI97401_Integration/fcwu_97401_NDS_HDI42/2 $
* $brcm_Date: 8/18/06 10:38a $
*
* Module Description: 
* ATSC terrestrial channel map
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4_2/test/inc/atsc.h $ 
* 
* HDI97401_Integration/fcwu_97401_NDS_HDI42/2   8/18/06 10:38a fcwu
* Fix gaps in freq map that would crash the system.
* 
* 2   6/21/05 11:13a fassl
* Had to rename AtscChannelList because of conflict with native app.
* 
* 1   12/23/04 2:07p fassl
* Common ATSC frequencies.
* 
* 2   12/15/04 5:17p fassl
* Added ABC (channel 53) to the list.
* 
* 1   12/14/04 5:06p fassl
* Holds ATSC channel map.
* 
* 1   12/7/04 2:48p diepl
* ATSC channel map
***************************************************************************/

typedef struct {
    unsigned int channel;
    unsigned long    freq; /* Hz */
} ATSC_CHANNEL_T;

#define MAX_ATSC_CHANNELS 65

ATSC_CHANNEL_T BcmAtscChannelList[] = {
    {2,  57000000}, 	/* 0 */
    {3,  63000000},
    {4,  69000000},
    {5,  79000000},
    {6,  85000000},
    {7,  177000000},	/* 5 */
    {8,  183000000},
    {9,  189000000},
    {10, 195000000},
    {11, 201000000},
    {12, 207000000},	/* 10 */ /* SF: NBC11 */
    {13, 213000000},
    {14, 473000000},
    {15, 479000000},
    {16, 485000000},
    {17, 491000000},	/* 15 */
    {18, 497000000},
    {19, 503000000},
    {20, 509000000},
    {21, 515000000},
    {22, 521000000},	/* 20 */
    {23, 527000000},
    {24, 533000000}, /* SF: ABC */
    {25, 539000000},
    {26, 545000000},
    {27, 551000000},	/* 25 */
    {28, 557000000},
    {29, 563000000}, /* SF: CBS */
    {30, 569000000}, /* SF: KQED */
    {31, 575000000},    /* 29, KTLA */
    {32, 581000000},	/* 30 */
    {33, 587000000}, /* SF: KMTP */
    {34, 593000000},
    {35, 599000000},
    {36, 605000000},    /* 34, NBC */
    {37, 611000000},	/* 35 */
    {38, 617000000},
    {39, 623000000}, /*dummy*/
    {40, 629000000},
    {41, 635000000},
    {42, 641000000},
    {43, 647000000},	/* 40, KCAL */
    {44, 653000000},
    {45, 659000000},
    {46, 665000000},
    {47, 671000000},    
    {48, 677000000},    /* 44, KOCE PBS */
    {49, 683000000},	/* 45 */
    {50, 689000000},
    {51, 695000000},
    {52, 701000000},
    {53, 707000000},    /* 48, ABC */
    {54, 713000000},
    {55, 719000000},	/* 50 */
    {56, 725000000},
    {57, 731000000}, /* SF: KWON4 */
    {58, 737000000},
    {59, 743000000},    /* 54, KCET PBS */
    {60, 749000000},    /* 55, CBS */
    {61, 755000000},
    {62, 761000000},
    {63, 767000000},
    {64, 773000000},
    {65, 779000000},    /* 60, FOX */
    {66, 785000000},	/* 61, KCOP (UPN) */
    {67, 791000000},
    {68, 797000000},
    {69, 803000000},
    {70, 339000000} /* Streamer 4 Slot 0 */
};


static inline ATSC_CHANNEL_T * 
atscGetChannel(int channelNo)  
{
	int i;
	int tableSize = sizeof(BcmAtscChannelList) / sizeof(BcmAtscChannelList[0]);
	for (i = 0; i < tableSize; i++)  {
		if (BcmAtscChannelList[i].channel == channelNo)  {
			return &BcmAtscChannelList[i];
		}
	}
	return NULL;
}

