/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_viewport.h
*  Description     : It contains prototypes for viewport functions
*  Author          : Janakiram Raghumandala
*  Module/Component: Graphics
*  Date            : 12-12-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision: 1    $$Author: janakiramr     $$Date: 12-12-2011   $
*
********************************************************************************************** */
#ifndef CDI_VIEWPORT_H_INCLUDED
#define CDI_VIEWPORT_H_INCLUDED

typedef enum __osdViewport
{
    OSD_VIEWPORT_HD = 0,
    OSD_VIEWPORT_SD 
}OSD_VIEWPORT_ENUM;

int32_t cdiviewport_identifyViewport(ViewportList *viewportList, BlenderList *blenderList, int viewportFeature, int resolution);
int32_t cdiviewport_getCapabilities(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections);
int32_t cdiviewport_getAllViewportsCapabilities(ViewportList *viewportList);
void cdiviewport_closeDiscardedViewports(ViewportList *viewportList);
int32_t cdiviewport_publishAll(ViewportList *viewportList);
ViewportInfo* cdiviewport_getGFXViewport(ViewportList *viewportList, int resolution, int viewportFeature);
BOOLEAN doesSurfaceExist(int item, int listSize, int surfaceConnetionID[]);
ViewportInfo* cdiviewport_getSelectedViewport(ViewportList *viewportList, int viewportFeature, int resolution);
int32_t cdiviewport_getCapabilitiesVersion(uint32_t fd, uint32_t *version);
void cdiviewport_setHlgGain (int fd, uint32_t functionalityMask, uint32_t version);

#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
uint32_t getSDViewportCaps(void);
#endif

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
int32_t openGfxViewports();
#endif

#endif

