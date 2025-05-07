/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :   MH CORE
*  Task/Module Name    :  Param Bag
*  File Name           : parambag_types.h
*  Author              : Chandrashekar D Kadlajji
*  Originated          :
*
*  Description         : This defines the data types for Param bag module.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#ifndef _PARAMBAG_TYPES_H_
#define _PARAMBAG_TYPES_H_


typedef unsigned int  PARAMBAG_UINT32;
typedef int  PARAMBAG_INT32;
typedef signed char PARAMBAG_BYTE;
typedef signed short  PARAMBAG_SHORT;
typedef unsigned char PARAMBAG_UBYTE;
typedef unsigned short PARAMBAG_USHORT;

typedef signed long PARAMBAG_LONG;
typedef unsigned long PARAMBAG_ULONG;


 /*! \brief  navigator boolean types */
 typedef enum parambag_bool
 {
     PARAMBAG_FALSE,
     PARAMBAG_TRUE
 } PARAMBAG_BOOL;


#define PARAMBAG_INS_FILE_LINE __FILE__,__LINE__


#define PARAMBAG_IN
#define PARAMBAG_OUT
#define PARAMBAG_IN_OUT


#endif
