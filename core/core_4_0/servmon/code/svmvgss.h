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
*  Task/Module Name    :  VG Session Support
*  File Name           :  svmvgss.h
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  VG-Session related stuff.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/

#ifndef SVMVGSS_H
#define SVMVGSS_H

/* ULive01939462 */
VG_SESSION_TYPE VGSS_GetSessionTypeByXconnectionType (XCONNTYPE xconn_type,
                                                                     BOOLEAN ott_service,
                                                                     BOOLEAN drm_protected);

XCONN_EXT_INFO_TYPE VGSS_GetExtendedXconnType(XCONNTYPE conn_type);

STATUS VGSS_BuildSessionInfo(CORE_CONNECTION *pcc,
                                DRM_SESSION_INFO *session_params,
                                SESSION_INFO *session_info,
                                BOOLEAN drm_protected);
#endif /*SVMVGSS_H*/


