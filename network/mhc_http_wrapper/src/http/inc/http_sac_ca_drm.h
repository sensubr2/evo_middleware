/*
 * Copyright (c) NDS Limited 2005-2011
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _HTTP_SAC_CA_DRM_H_
#define _HTTP_SAC_CA_DRM_H_

#include <http_sac.h>

#define HTTP_VGV_SECURITY_ITEM_MAX_LENGTH   (2048U + 512U)

/* Handle CA DRM */
SYSTEM_STATUS HTTP_SAC_CA_DRM_Init(HTTP_SAC_SESSION_INFO *backChanHdl);

SYSTEM_STATUS HTTP_SAC_CA_DRM_Term(HTTP_SAC_SESSION_INFO backChanHdl);

#endif /* _HTTP_SAC_CA_DRM_H_*/
