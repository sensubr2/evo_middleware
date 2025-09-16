/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: <TBD>.

    CODE STANDARDS - for developer to do:
    1. Add "purpose" above
    2. Fill in function headers
    3. Write comments for lines with "????"
  
\*****************************************************************************/

#ifndef _XWCHAR_H_
#define _XWCHAR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xutils_common.h"

#ifdef XTVSER_CONFIG_HAVE_WCHAR_H
#include <wchar.h>
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef XTVSER_CONFIG_HAVE_WCHAR_H
typedef wchar_t XWCHAR_T;
#else
typedef unsigned short XWCHAR_T;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef XTVSER_CONFIG_HAVE_WCHAR_H
/* system support wchar functions */
#define XWCHAR_wcslen	wcslen
#define XWCHAR_wcscpy	wcscpy
#define XWCHAR_wcscmp	wcscmp
#define XWCHAR_wcsncmp	wscncmp

#else 
/* if system doesn't support wchar, implement alternative functions */
/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcslen (_in_ XWCHAR_T *str);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_wcscpy (_out_ XWCHAR_T *target, _in_ XWCHAR_T *source);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcscmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcsncmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcsicmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

#endif /* XTVSER_CONFIG_HAVE_WCHAR_H */

/* Functions that are not standard */
/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcsnlen (_in_ XWCHAR_T *str, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcslen_bytes (_in_ XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcsnlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/




/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_slen (_in_ XUCHAR *str);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_DVB8859EXT_scpy (_out_ XUCHAR *target, _in_ XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_DVB8859EXT_scmp (_in_ XUCHAR *source1, _in_ XUCHAR *source2);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/
   

/*===========================================================================*/
PUBFUNC XLONG  XWCHAR_DVB8859EXT_sncmp (_in_ XUCHAR *source1, _in_ XUCHAR *source2, _in_ XUCHAR maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_snlen (_in_ XUCHAR *str, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_slen_bytes (_in_ XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_snlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/


#endif /* #ifndef _XWCHAR_H_ */
