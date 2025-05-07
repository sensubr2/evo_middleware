/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_blender.h
*  Description     : It contains prototypes for blender functions
*  Author          : Janakiram Raghumandala
*  Module/Component: Graphics
*  Date            : 30-01-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision: 1    $$Author: janakiramr     $$Date: 30-01-2012   $
*
********************************************************************************************** */
#ifndef CDI_BLENDER_H_INCLUDED
#define CDI_BLENDER_H_INCLUDED

int32_t cdiblender_getAllBlendersCapabilities(BlenderList *blenderList);
int32_t cdiblender_setPlatformResolutionCapabilities(BlenderList *blenderList);
BOOLEAN cdiblender_isHDBlenderAvailable(void);
BOOLEAN cdiblender_isSDBlenderAvailable(void);

#endif

