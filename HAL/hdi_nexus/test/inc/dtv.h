/***************************************************************************
*     Copyright (c) 2004-2005, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: dtv.h $
* $brcm_Revision: 2 $
* $brcm_Date: 5/12/05 11:03a $
*
* Module Description:
* DirecTv satellite channel map
*
* Revision History:
*
* $brcm_Log: /nds/api/inc/dtv.h $
*
* 2   5/12/05 11:03a fassl
* Use number for sat instead of letter.
*
* 1   12/23/04 2:07p fassl
* Common DirecTV channel mapping.
*
* 2   12/7/04 11:40a diepl
* Handle both satellite and terrestrial frontends
*
* 1   11/11/04 10:53a cnovak
* Simple Audio/Video test case.
*
***************************************************************************/

#ifndef _BROADCOM_DTV_HEADER_
#define _BROADCOM_DTV_HEADER_

typedef struct {
	int				sat; /* 0 (101), 1 (95), 2 (110), 3 (119), or 7 (72.5) */
	int				transponder;
	POLARISATION	polarization;
	FEC_RATES       code_rate;
	unsigned int    freq; /* kHz */
} DIRECTV_CHANNEL_T;

DIRECTV_CHANNEL_T DirecTvChannelList[] = {
	{0, 1,  RHCP, FEC_6_7,  974000},
	{0, 2,  LHCP, FEC_6_7,  988580},
	{0, 3,  RHCP, FEC_6_7, 1003160},
	{0, 4,  LHCP, FEC_6_7, 1017740},
	{0, 5,  RHCP, FEC_6_7, 1032320},
	{0, 6,  LHCP, FEC_6_7, 1046900},
	{0, 7,  RHCP, FEC_6_7, 1061480},
	{0, 8,  LHCP, FEC_6_7, 1076060},
	{0, 9,  RHCP, FEC_6_7, 1090640},
	{0, 10, LHCP, FEC_6_7, 1105220},
	{0, 11, RHCP, FEC_6_7, 1119800},
	{0, 12, LHCP, FEC_6_7, 1134380},
	{0, 13, RHCP, FEC_6_7, 1148960},
	{0, 14, LHCP, FEC_6_7, 1163540},
	{0, 15, RHCP, FEC_6_7, 1178120},
	{0, 16, LHCP, FEC_6_7, 1192700},
	{0, 17, RHCP, FEC_6_7, 1207280},
	{0, 18, LHCP, FEC_6_7, 1221860},
	{0, 19, RHCP, FEC_6_7, 1236440},
	{0, 20, LHCP, FEC_6_7, 1251020},
	{0, 21, RHCP, FEC_6_7, 1265600},
	{0, 22, LHCP, FEC_6_7, 1280180},
	{0, 23, RHCP, FEC_6_7, 1294760},
	{0, 24, LHCP, FEC_6_7, 1309340},
	{0, 25, RHCP, FEC_6_7, 1323920},
	{0, 26, LHCP, FEC_6_7, 1338500},
	{0, 27, RHCP, FEC_6_7, 1353080},
	{0, 28, LHCP, FEC_6_7, 1367660},
	{0, 29, RHCP, FEC_6_7, 1382240},
	{0, 30, LHCP, FEC_6_7, 1396820},
	{0, 31, RHCP, FEC_6_7, 1411400},
	{0, 32, LHCP, FEC_6_7, 1425980},

	{3, 22, LHCP, FEC_6_7, 1280180},
	{3, 23, RHCP, FEC_6_7, 1294760},
	{3, 24, LHCP, FEC_6_7, 1309340},
	{3, 25, RHCP, FEC_6_7, 1323920},
	{3, 26, LHCP, FEC_6_7, 1338500},
	{3, 27, RHCP, FEC_6_7, 1353080},
	{3, 28, LHCP, FEC_6_7, 1367660},
	{3, 29, RHCP, FEC_6_7, 1382240},
	{3, 30, LHCP, FEC_6_7, 1396820},
	{3, 31, RHCP, FEC_6_7, 1411400},
	{3, 32, LHCP, FEC_6_7, 1425980},

	{2, 8,  LHCP, FEC_6_7, 1076660},
	{2, 10, LHCP, FEC_6_7, 1105220},
	{2, 12, LHCP, FEC_6_7, 1134380},
};

#endif /* _BROADCOM_DTV_HEADER_ */

