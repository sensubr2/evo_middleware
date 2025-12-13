/*
 * Stub xtvtypes.h for L1 Tests
 * This file provides minimal type definitions required for building L1 tests
 * Original file: xtv/msp/Dep/HeaderFiles/xtv/include/xtvtypes.h
 */

#ifndef _INC_XTVTYPES
#define _INC_XTVTYPES

/* Basic type definitions */
typedef unsigned char    XUCHAR;     /* Unsigned  8 bit quantity  */
typedef   signed short   XSHORT;     /* Signed   16 bit quantity  */
typedef unsigned short   XUSHORT;    /* Unsigned 16 bit quantity  */
typedef   signed long    XLONG;      /* Signed   32 bit quantity  */
typedef unsigned long    XULONG;     /* Unsigned 32 bit quantity  */

/* Time structure */
typedef struct XTIME_
{
    XULONG time;    /* The standard ANSI time in seconds (from Jan 1970) */
    XULONG milli;   /* The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} XTIME;

/* Duration type */
typedef XLONG       XDURATION;

/* Boolean type */
typedef enum xbool
{
    XFALSE = 0,    /* FALSE */
    XTRUE  = 1     /* TRUE */
} XBOOL;

/* Other common types */
typedef XUCHAR*     XSTRING;
typedef XULONG      XHANDLE;
typedef XUSHORT     XSTATUS;
typedef XULONG      XLSTATUS;
typedef XULONG      XCONNECTION;
typedef XULONG      XRESOURCE_TYPE_BITMASK;

/* Constants */
#define XDURATION_NULL  (0)
#define XDURATION_MAX   (0x7FFFFFFF)
#define XSTATUS_OK      ((XSTATUS)(0))
#define X_OK            XSTATUS_OK

/* Macro definitions */
#define PUBFUNC

#endif /* _INC_XTVTYPES */
