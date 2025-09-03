/***************************************************************************
*     Copyright (c) 2002-2009, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_impl.h $
* $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/3 $
* $brcm_Date: 4/29/09 3:56p $
*
* Module Description: 
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_impl.h $
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/3   4/29/09 3:56p cnovak
* CSP226228: Move towards a standard naming convention for our functions.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   4/23/09 2:57p agadre
* CSP225586: Add BCMSatIsDeviceValid declaration.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/1   8/27/08 6:32p cnovak
* CSP179515: Change names for consistency.
* 
* 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/1   5/15/08 11:48a agadre
* CSP162906: Add BCMFrontEndGetTuningParams
* 
* cnovak_97454_NDS_HDI4/3   9/23/07 4:48p cnovak
* CSP114980: Check point. Initial development.
* 
* cnovak_97454_NDS_HDI4/2   9/20/07 12:51p cnovak
* CSP114980: HDI 4 implemenation
* 
***************************************************************************/

#ifndef _HDI_FRONT_END_IMPLEMENTATION_
#define _HDI_FRONT_END_IMPLEMENTATION_

#include "type.h"
#include "hditype.h"
#include "hdifront.h"


/****************************************************************************
	Defines
****************************************************************************/
/* Maximum number of xconnections that can be associated with each 
   frontend device 
*/
#define BCMFRONT_MAX_XCONNECTIONS	16

/****************************************************************************
	Function Prototypes
****************************************************************************/
HDI_STATUS FRONT_Init(void);

/* hdifront.c provides a generic FrontEnd interface. Break FE support into
   FE types
*/
/****************************************************************************
	SATELLITE
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_Init(int *num_sat_frontends);
HDI_STATUS BCMFRONT_Sat_FrontEndReport(void);
HDI_STATUS BCMFRONT_Sat_GetRfSignalStrengthCapXt(DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p);
HDI_STATUS BCMFRONT_Sat_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p);
HDI_STATUS BCMFRONT_Sat_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p);
HDI_STATUS BCMFRONT_Sat_GetRfCNRCapabilityXt(DEVICE_NO device_no, RF_CNR_CAPS *cnr_caps_p);
HDI_STATUS BCMFRONT_Sat_GetRfCNRXtEx(DEVICE_NO device_no, USHORT* cnr_p);
HDI_STATUS BCMFRONT_Sat_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Sat_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Sat_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode);
HDI_STATUS BCMFRONT_Sat_SetLnbPolarisationXt(DEVICE_NO device_no, POLARISATION signal_polarisation);
HDI_STATUS BCMFRONT_Sat_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state);
BOOLEAN BCMFRONT_Sat_IsDeviceValid(DEVICE_NO device_no);
void BCMFrontEndGetTuningParams(DEVICE_NO TunerNum, RATE_PARAMS **ppRateParams, MODULATION_PARAMS_EX **ppModParams, POLARISATION **ppPolar);
BOOLEAN BCMSatIsDeviceValid(DEVICE_NO device_no);

/****************************************************************************
	DTTV (Terrestrial)
****************************************************************************/
HDI_STATUS BCMFRONT_Dttv_Init(int *num_dttv_frontends);
HDI_STATUS BCMFRONT_Dttv_FrontEndReport(void);
HDI_STATUS BCMFRONT_Dttv_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p);
HDI_STATUS BCMFRONT_Dttv_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p);
HDI_STATUS BCMFRONT_Dttv_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Dttv_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Dttv_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode);
HDI_STATUS BCMFRONT_Dttv_SetLnbPolarisationXt(DEVICE_NO device_no, POLARISATION signal_polarisation);
HDI_STATUS BCMFRONT_Dttv_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state);
BOOLEAN BCMFRONT_Dttv_IsDeviceValid(DEVICE_NO device_no);

/****************************************************************************
	CABLE
****************************************************************************/
HDI_STATUS BCMFRONT_Cable_Init(int *num_cable_frontends);
HDI_STATUS BCMFRONT_Cable_FrontEndReport(void);
HDI_STATUS BCMFRONT_Cable_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p);
HDI_STATUS BCMFRONT_Cable_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p);
HDI_STATUS BCMFRONT_Cable_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Cable_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no);
HDI_STATUS BCMFRONT_Cable_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode);
HDI_STATUS BCMFRONT_Cable_SetLnbPolarisationXt(DEVICE_NO device_no, POLARISATION signal_polarisation);
HDI_STATUS BCMFRONT_Cable_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state);
BOOLEAN BCMFRONT_Cable_IsDeviceValid(DEVICE_NO device_no);



#endif /* !defined( _HDI_FRONT_END_IMPLEMENTATION_ ) */

