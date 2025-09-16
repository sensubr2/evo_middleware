/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

    CODE STANDARDS - for developer to do:
    1. Add "Purpose" above
    2. Fill in function headers

  ===========================================================================
  VSS file:    $Workfile: xstring.h $    $Revision: 6 $
  VSS last change:    $Author: Dkharito $    $Date: 4/01/03 9:19p $    $Modtime: 4/01/03 9:18p $
  
\*****************************************************************************/

#ifndef _XSTRING_H_
#define _XSTRING_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* unicode DVB control character */
#define X_DVB_UNICODE_CONTROL_CHAR 0x11

/* DVB 8859 Extension control character */
#define X_DVB_8859_EXT_CONTROL_CHAR 	0x10

#define _XSTRING_MODULE 43

#define PARSED_STRING_SIZE 64

typedef enum _XBASE {
    E_BASE_OCTAL = 8,
    E_BASE_DECIMAL = 10,
    E_BASE_HEXA = 16
}XBASE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XSTRING_sprintfMany (_out_ XUCHAR *str,
                             _in_  XBASE  base,
                             _in_  XULONG val);
/*!<
  \Description: Builds a string by appending "_" and val to the current value of str.
  \Parameters: 
      \- str : 
      \- base : 
      \- val : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XSTRING_sscanfMany (_in_out_ XUCHAR **str,
                            _in_     XBASE  base,
                            _out_    XULONG *pVal);
/*!<
  \Description: Removes a val from the start of string until "_" or NULL terminator and returns it
  \Parameters: 
      \- str : 
      \- base : 
      \- pVal : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XSTRING_sprintfOne (_out_ XUCHAR *str,
                            _in_  XBASE  base,
                            _in_  XULONG val);
/*!<
  \Description: Builds a string by appending "_" and val to the current value of str.
  \Parameters: 
      \- str : 
      \- base : 
      \- val : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XSTRING_sscanfOne (_in_  XUCHAR *str,
                           _in_  XBASE  base,
                           _out_ XULONG *pVal);
/*!<
  \Description: Removes a val from the start of string until "_" or NULL terminator and returns it
  \Parameters: 
      \- str : 
      \- base : 
      \- pVal : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUCHAR* XSTRING_strcpy (_out_       XUCHAR *target,
                        _in_  const XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
      \- target : 
      \- source : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUCHAR* XSTRING_strcat (_out_      XUCHAR *target,
                        _in_ const XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
      \- target : 
      \- source : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XLONG XSTRING_strcmp (_in_ const XUCHAR *source1, 
                      _in_ const XUCHAR *source2);
/*!<
  \Description: 
  \Parameters: 
      \- source1 : 
      \- source2 : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUSHORT XSTRING_strlen (_in_ const XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
      \- source : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XSTRING_StringParser (_in_  XUCHAR  *str,
                              _in_  XUCHAR  separator,
                              _out_ XUCHAR  list_str [] [PARSED_STRING_SIZE],
                              _out_ XUSHORT *pNumWords);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUCHAR* XSTRING_strncpy (_out_       XUCHAR *target,
						 _in_  const XUCHAR *source,
						 _in_ XUSHORT num);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUCHAR* XSTRING_stnrcat (_out_      XUCHAR *target,
						 _in_ const XUCHAR *source,
						 _in_ XUSHORT num);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUSHORT XSTRING_strnlen (_in_ const XUCHAR *source, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUSHORT XSTRING_StrLenInBytes (_in_ const XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUSHORT XSTRING_StrNLenInBytes (_in_ const XUCHAR *source, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XLONG XSTRING_strncmp (_in_ const XUCHAR *source1, _in_ const XUCHAR *source2, _in_ XUSHORT maxlen);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XLONG XSTRING_stricmp (_in_ const XUCHAR *source1, _in_ const XUCHAR *source2);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XUSHORT XSTRING_SizeofNull(_in_ const XUCHAR *source);
/*!<
  \Description: 
  \Parameters: 
      \- str : 
      \- separator : 
      \- [PARSED_STRING_SIZE] : 
      \- pNumWords : 
  \Returns: 
\*===========================================================================*/

#endif  /* _XSTRING_H_ */
