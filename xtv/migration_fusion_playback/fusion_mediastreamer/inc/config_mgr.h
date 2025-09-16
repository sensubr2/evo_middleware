/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Configuration Manager H file

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef CONFIG_MGR_H
#define CONFIG_MGR_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CONFIG_MGR_VERSION_LENGTH 25

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_Init(void);
/*!<
  \Description: Reading variable values from file (if has disk) or from memory
  \Parameters:
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CONFIG_MGR_Term(void);
/*!<
  \Description: Terminating the configuration manager module
  \Temporal Properties: Synchronous, Long
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueStr(
    _in_  const char *p_variable_name,
    _in_  XULONG      buffer_str_len,
    _out_ char       *p_variable_value,
    _out_ XULONG     *p_str_length);
/*!<
  \Description: Returns string with required variable value. The string is
  copied into the array p_variable_value. Make sure it has enough room!
  \Parameters:
  \- variable_name  : requested variable name
  \- buffer_str_len : max string buffer length
  \- variable_value : array for holding the  string of requested variable value
  \- p_str_length   : the actual length of the read string value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueSignedInt32(
    _in_  const char *p_variable_name,
    _out_ XLONG      *p_variable_value);
/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned integer of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

PUBFUNC MS_STATUS CONFIG_MGR_GetValueUnsignedInt32(
    _in_ const char *p_variable_name,
    _out_ XULONG *p_variable_value );
/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned integer of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueBool(
    _in_  const char *p_variable_name,
    _out_ XBOOL      *p_variable_value);
/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned boolean of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/


#endif  /* CONFIG_MGR_H */
