/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  network_cons.h
*  Author              :  Ramesh babu P
*  Originated          :  20-09-01
*
*  Description         :  This file contain the prototypes of public functions
*                         in module network_cons.c (network consumer handling code).
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************/

#ifndef NETWORK_CONS_H
#define NETWORK_CONS_H

void XCNetworkConsumerInitConstruct(XC_NETWORK_CONSUMER *pfc, DEVICE_NO indx);

void XCNetworkConsumerInitMethods(CONSUMER_CLASS *cons_class);

STATUS SendLicenseDataToClientVerticalDevice(XCONNECTION xconnection, CA_DRM_LICENSE_INFO *drm_license_info);

STATUS GetClientVerticalDeviceSAC4SessionId(XCONNECTION xconnection, ULONG *drm_session_id);

STATUS GetClientHorizontalDeviceSAC4SessionId(XCONNECTION xconnection, ULONG *drm_session_id);

STATUS XCNetworkConsumerHandleCADRMViewingProblem(SVM_PL_CADRM_VIEWING_PROBLEM *problem);

STATUS XCNetworkConsumerHandleCADRMFingerPrintInfo(SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info);

STATUS SendParentalRatingToClientVerticalDevice(XCONNECTION xconnection, PL_MW_PARENTAL_RATING_INFO pr_info);

#endif /* NETWORK_CONS_H */

