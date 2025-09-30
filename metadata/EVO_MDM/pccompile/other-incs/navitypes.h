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
*  Task/Module Name    :  NAVIGATOR
*  File Name           : navi_types.h
*  Author              : Raghavendra
*  Originated          :
*
*  Description         : 
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#ifndef _NAV_TYPES_H_
#define _NAV_TYPES_H_


typedef unsigned int  NAV_UINT32;
typedef int  NAV_INT32;
typedef signed char NAV_BYTE;
typedef signed short  NAV_SHORT;
typedef unsigned char NAV_UBYTE;
typedef unsigned short NAV_USHORT;

typedef signed long NAV_LONG;
typedef unsigned long NAV_ULONG;


 /*! \brief  navigator boolean types */
 typedef enum nav_bool
 {
     NAV_FALSE,
     NAV_TRUE
 } NAV_BOOL;


typedef char NAV_WRAPPER_SID[44]; /*CQ1256712: UPNP Datatype requirement*/

#define NAV_INS_FILE_LINE __FILE__,__LINE__


#define NAV_IN
#define NAV_OUT
#define NAV_IN_OUT


#endif
