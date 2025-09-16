/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
	Set of functions for converting of variable different types to string.
  ===========================================================================
  \File       : type2str.h
  \Created    : March 09, 2005 14:57:57
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

#ifndef _TYPE_2_STR_H_
#define _TYPE_2_STR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define PSCTYPE_MAX_LOCATOR_STRING_LEN	120
#else
#define PSCTYPE_MAX_LOCATOR_STRING_LEN	60
#endif
#define XCONNID_PREFIX_LEN				(sizeof("E_XCONNID_")-1)
#define XBOOL_PREFIX_LEN				(0)
#define XCONN_EVENT_STATUS_PREFIX_LEN	(sizeof("XCONN_EVENT_STATUS_")-1)
#define XCATALOG_PROP_PREFIX_LEN		(sizeof("E_XCATALOG_PROP_")-1)
#define XSTATUS_PREFIX_LEN				(sizeof("XSTATUS_")-1)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef TYPE_TO_STRING_ON

PUBFUNC char *TYPE2STR_XConnID( _in_ /*XCONNID*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XBOOL( _in_ /*XBOOL*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XConnEventStatus( _in_ /*XCONN_EVENT_STATUS*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xtime( _in_ XTIME xtime, _out_ XSTRING str );
/*!<
  \Description: convert the time to string. Note: str must be bigger then 20
  \Parameters:
      \- time : The paramater to convert
	  \- str : The string ( time format "16/03/2005 16:26:51" )
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xlocator(	_in_ const XLOCATOR *xlocator,
								  _out_ XSTRING str );
/*!<
\Description: generate debug string representing event (or decoder) reference.
\Parameters:
\- xlocator : Pointer to the paramater to convert
\- str : The string
\Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XlocatorEvent(	_in_ const XLOCATOR_EVENT *xlocatorEvent,
										_out_ XSTRING str );
/*!<
\Description: generate debug string representing event reference.
\Parameters:
\- xlocatorEvent : Pointer to the paramater to convert
\- str : The string
\Returns: X_OK
\*---------------------------------------------------------------------------*/

/* to remove when xcatalog call is updated from vod to program */
#define TYPE2STR_XlocatorIpProgram TYPE2STR_XlocatorIpVod

#ifndef XTVSER_CONFIG_PROJECT_MOR
PUBFUNC XSTATUS TYPE2STR_XlocatorIpProgram(	_in_ const XLOCATOR_IP_PROGRAM *xlocatorIpProgram,
										_out_ XSTRING str );
/*!<
	\Description: generate debug string representing IP-VOD reference.
	\Parameters:
		\- xlocatorIpProgram : Pointer to the paramater to convert
		\- str : The output string
	\Returns: X_OK
\*---------------------------------------------------------------------------*/
#endif

PUBFUNC XSTATUS TYPE2STR_XtimeTime(XTIME xtime, XSTRING str);
/*!<
  \Description: convert the time to time string.
				Note: str must be bigger then 9
  \Parameters:
      \- time : The paramater to convert
	  \- str : The string ( time format "16:26:51" )
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XtimeDate (XTIME xtime, XSTRING str);
/*!<
  \Description: convert the time to date string.
				Note: str must be bigger then 11
  \Parameters:
      \- time : The paramater to convert
	  \- str : The string ( time format "16/03/2005" )
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XStatus( _in_ const XSTATUS stat );
/*!<
\Description: convert the value to string
\Parameters:
\- event_stat : The paramater to convert
\Returns: The string
\*---------------------------------------------------------------------------*/

/* hmm...
PKGFUNC XSTATUS CRID_ToString( _in_ XCRID_ID value, _out_ XCHAR *str );
*/

#else /* TYPE_TO_STRING_ON */

/* functions that return char * , in of one param */


#define TYPE2STR_XConnID(value)   ("\0")
#define TYPE2STR_XBOOL(value)   ("\0")
#define TYPE2STR_XConnEventStatus(value)   ("\0")
#define TYPE2STR_XStatus(stat)   ("\0")

/* functions that return XSTATUS, the second param is XSTRING */
#define TYPE2STR_Xtime(xtime,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_XlocatorEvent(xlocatorEvent,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_XlocatorIpVod(xlocatorIpVod,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_Xlocator(xlocator,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_XtimeTime(xtime,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_XtimeDate(xtime,str)   (strcpy ((char*)str,"\0"),0);

#endif /* TYPE_TO_STRING_ON */

#endif /* _TYPE_2_STR_H_ */
/* EOF */

