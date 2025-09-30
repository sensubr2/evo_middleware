/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : Network Wrapper
*  File Name           :  Nwtype.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : Network Wrapper internal datatypes
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/


#ifndef NW_TYPE_H
#define NW_TYPE_H

typedef    unsigned short int   NW_UINT16_T;    /* unsigned 16 bit integer */
typedef    short  int           NW_INT16_T;     /*signed 16 bit integer */
typedef    unsigned int         NW_UINT32_T;    /*unsigned 32 bit integer */
typedef    int                  NW_INT32_T;     /*signed 32 bit integer */
typedef    char                 NW_CHAR_T;      /*plain 8 bit character */
typedef    unsigned char        NW_UINT8_T;     /*unsigned 8 bit integer */
typedef    signed char          NW_INT8_T;      /*signed 8 bit integer */
typedef    unsigned long        NW_ULONG_T;     /*unsigned long */
typedef    long                 NW_LONG_T;      /*signed long */
typedef    void                 NW_VOID_T;      /*void type */

typedef enum _bool
{
    NW_FALSE = 0,
    NW_TRUE
}NW_BOOLEAN;

#ifndef NULL
#define     NULL         ((void *)0)
#endif


#define NW_BUFSIZE 1024

#endif /*NW_TYPE_H*/








