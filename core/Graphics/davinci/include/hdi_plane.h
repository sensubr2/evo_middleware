/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : hdi_plane.h
*  Description     : It contains HDI Plane Dependent Defines
*  Author          : 
*  Module/Component: Graphics
*  Date            : 22-09-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef HDI_PLANE_H_INCLUDED
#define HDI_PLANE_H_INCLUDED

#define NO_OF_PLANES_SUPPORTED (15)
#define INVALID_SURFACE_ID 0xFF
#define SURFACE_ID_START_INDEX 0x10

typedef struct tagAvailableSurfaceID	
{
    BOOLEAN isAvailable;
}AvailableSurfaceID;

#endif

