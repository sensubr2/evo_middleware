/*****************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies Pvt Ltd.,
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPVR Interface
*  Task/Module Name    : pvr_internal.h
*
*  Description         : Interfaces for PPVR internal properties
*
*                      :
******************************************************************************/

#ifndef _PVR_INTERNAL_H_
#define _PVR_INTERNAL_H_

#define PVR_QUERY_SIZE                  (8 * 1024)

#define PVR_QUERY_SIZE_128              (128)

#define PVR_QUERY_SIZE_256              (256)

#define PVR_QUERY_SIZE_512              (512)

#define PVR_QUERY_SIZE_1024             (1024)

#define PVR_QUERY_SIZE_4k               (4096)

#define PVR_QUERY_SIZE_6K               (1024 * 6)

#define PVR_MAX_NO_OF_UPDATE_PROP       (30)

#define PVR_QUERY_SIZE_2048             (2048)

#define BIT_OFFSET_8                    (8)
#define BIT_OFFSET_16                   (16)
#define BIT_OFFSET_24                   (24)


#define DEFAULT_SQL_BIND_OFFSET             (1)                 /* default sqlite prepared statement bind col index, use for GET and INSERT */

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
void* PVRMalloc(uint32_t size);
void PVRFree(void *ptr);
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM || ENABLE_CDVR_CACHE_SUPPORT */

#endif /* _PVR_INTERNAL_H_ */

