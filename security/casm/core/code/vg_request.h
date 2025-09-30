/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    VG-Session support module
*  File Name                  :    vg_request.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration
*                                  :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_REQUEST_H
#define VG_REQUEST_H

#define VGSS_MAX_PMT_REQUEST_IDENTIFIER_SIZE        (0xFFFFFFFF)

ULONG VGSS_GenerateRequestIdentifierForPMTRequest(void);
STATUS VGSS_SendPMTRequest(VG_SESSION *session, PMT_REQUEST_DATA *request);
STATUS  VGSS_SendCATRequest(ULONG xconnection,
                        UBYTE *cat_request_descp,
                        ULONG cat_request_descp_len);


#endif /*VG_REQUEST_H*/

