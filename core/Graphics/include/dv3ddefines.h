/* ****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Evolution3D
*  Task/Module Name    :  3D UI Engine
*  Description	       :  dv3d defines
*  File Name           :
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#ifndef _DV3DDEFINES_H
#define _DV3DDEFINES_H

#include <stdbool.h>
#include "type.h"

#ifdef __cplusplus
extern "C" {
#endif

#if !defined __int8_t_defined && !defined __BIT_TYPES_DEFINED__
typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;
#endif

#if !defined UNSIGNED_TYPES_DEFINED
#define UNSIGNED_TYPES_DEFINED
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
#endif


//typedef unsigned char UBYTE;
//typedef unsigned short USHORT;
//typedef signed short int   SHORT;     /* Signed   16 bit quantity  */
//typedef unsigned long  int  ULONG;      /* Unsigned 32 bit quantity  */
//typedef long  int  LONG;      /* Unsigned 32 bit quantity  */


typedef void* DV3D_SCN_MGR;
typedef void* DV3D_SCN;

typedef enum _dv3d_status
{
	DV3D_ERROR = 0,
	DV3D_OK = 1,
	DV3D_BADPARAM
}DV3D_STATUS;

#ifdef __cplusplus
}
#endif

#endif //_DV3DDEFINES_HPP