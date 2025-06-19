/* ****************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Internal basic data types for animagik Modules
*  File Name           :  axtype.h
*  Author              :  Vamsi Palla
*  Originated          :
*
******************************************************************************/

#ifndef _AXTYPE_H
#define _AXTYPE_H

typedef unsigned long int AX_UINT32;
typedef signed long int AX_INT32;
typedef unsigned short int AX_UINT16;
typedef signed short int AX_INT16;
typedef unsigned char AX_UINT8;
typedef signed char AX_INT8;
typedef unsigned long int AX_GROUP_TAG;
typedef unsigned char AX_CLIENT_ID;

#ifndef NULL
#define NULL 0
#endif

typedef enum _ax_bool
{
    AX_FALSE = 0,
    AX_TRUE  = 1
}AX_BOOL;

typedef enum _ax_plane_refresh
{
	AX_REFRESH_NOT_REQUIRED = 0,
	AX_REFRESH_REQUIRED = 1,
	AX_REFRESH_REQUIRED_ON_COMPOSITION = 2 /* 	The animation plane has to be refreshed along with OSD plane only if there are only stopped animations with retain frame as true,
									otherwise we see the dissapearing of animation if the OSD dirty area overlaps with the animation object
								*/
}AX_REFRESH_FLAG;

#endif /* _AXTYPE_H */

