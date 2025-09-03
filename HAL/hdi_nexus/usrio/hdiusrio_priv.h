/***************************************************************************
 *     Copyright (c) 1998-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Revision: cnovak_NDS_HDI4_M3/2 $
 * $brcm_Date: 4/29/09 3:57p $
 *
 * Module Description: 
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/usrio/hdiusrio_priv.h $
 * 
 * cnovak_NDS_HDI4_M3/2   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * cnovak_NDS_HDI4_M3/1   9/9/08 5:30p cnovak
 * CSP180164: Initial Revision
 * 
 ***************************************************************************/

#ifndef _HDI_USRIO_PRIV_H_
#define _HDI_USRIO_PRIV_H_

/****************************************************************************
	Convert Broadcom RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_BrutusToNds(unsigned key);

/****************************************************************************
	Convert RCMM RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_RcmmToNds(unsigned key);

/****************************************************************************
	Convert DTV RCU code to NDS code
****************************************************************************/
unsigned
BCMUSRIO_P_DtvToNds(unsigned key);

#endif /* !defined( _HDI_USRIO_PRIV_H_ ) */

