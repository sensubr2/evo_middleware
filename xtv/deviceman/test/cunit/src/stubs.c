/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "n3t008.h" 

#include "xdebug_ng.h"
#include "pdm_version.h"
#include "xtv_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XUTL)      /* xutils xdebug variable - defined here because
								only specific files of xutils are compiled */


#ifdef XTVSER_CONFIG_PDM_ON
	const char *PDM_VersionString  = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
	const char *PDM_VersionString  = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */

#ifdef __XDEV_HIGH_DBG_ON_
    FILE *hxdevLogFile;
    #define xdev_print(x,y) fprintf(hxdevLogFile,x,y)
    #define xdev_putc(x) fputc(x,hxdevLogFile)
#else
    #define xdev_print(x,y) printf(x,y);
    #define xdev_putc(x) putc(x,stdout);
#endif

#ifndef min
XUSHORT min(XULONG a,XULONG b) { return (XUSHORT)((a)>(b)?(b):(a));}
#endif

#ifndef max
#	define max(a,b)		((a)<(b)?(b):(a))
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
	*ird_serial_number = 1010101;
	return (0);
}

/*implemented for logging the pritns to file*/
PUBFUNC int XDEV_printf(const char* fmt, ...)
{
    int printed_count = 0;
    va_list         list;
    char            *p, *r;
    int             e;
    double          flval;
    long            longval;

    /* prepare list for va_arg */
    va_start( list, fmt );

    for ( p = fmt ; *p ; ++p )
    {
        /* check if we should later look for *
        * i (integer) or s (string) */
        if ( *p != '\n' )
        {
            /* do nothing*/
        } 

        if ( *p != '%' )
        {
            /* not a string or integer print *
            * the character to stdout */
            xdev_putc(*p);
            printed_count++;
        } 
        else 
        {
            /* character was % so check the *
            * letter after it and see if it's *
            * one of s or i */
            switch ( *++p )
            {
                /* string */
                case 's':
                    {
                        /* set r as the next char *
                        * in list (string) */
                        r = va_arg( list, char * );
                        /* print results to stdout */
                        printed_count += xdev_print("%s", r);
                        continue;
                    }
                case 'c':
                    {
                        /* set r as the next char *
                        * in list (string) */
                        *r = va_arg( list, char);
                        /* print results to stdout */
                        xdev_putc(*r);
                        printed_count++;
                        continue;
                    }
                               
                /* integer */
                case 'i':
                case 'd':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        e = va_arg( list, int );

                        /* print results to stdout */
                        printed_count += xdev_print("%d", e);
                        continue;
                    }
                case 'l':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        longval = va_arg( list, long );
                        /* print results to stdout */
                        printed_count += xdev_print("%l", longval);
                        continue;
                    }
                    
                /* float*/
                case 'f':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        flval = va_arg( list, double );

                        /* print results to stdout */
                        printed_count += xdev_print("%f", flval);
                        continue;
                    }
                default: 
                    xdev_putc(*p);
                    printed_count++;
                    break;
            }
        }
    }
    va_end( list );
#ifndef __XDEV_HIGH_DBG_ON_    
    fflush(stdout);
#endif

	return printed_count;
}


