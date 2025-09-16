/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: MDI configuration H file 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef META_CFG_H
#define META_CFG_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "meta_def.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define META_CFG_VERSION_LENGTH 25

#define MDI_CONFIGURATION_SECTION_NAME			"MDI_CONFIGURATION"
#define MBLOCK_TIME_MINUTES_VAR_NAME			"MDI_MBLOCK_TIME_MINUTES"
#define ENABLE_MPEG2_IFRAME_INDEXING_VAR_NAME 	"ENABLE_MPEG2_IFRAME_INDEXING"
#define ENABLE_PTS_INDEXING_VAR_NAME 			"ENABLE_PTS_INDEXING"
#define MAX_BDL_SESSION							"MAX_BDL_SESSION"
#define MAX_IMPORT_SESSION						"MAX_IMPORT_SESSION"
#define MAX_GC_SESSION							"MAX_GC_SESSION"
#define MAX_CONVERSION_SESSION					"MAX_CONVERSION_SESSION"

#define SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME	"MAX_MEDIA_CONNECTIONS"
#define MAX_LIVE_TO_NETWORK					"MAX_LIVE_TO_NETWORK"
#define MAX_LOCAL_PLAYBACKS					"MAX_LOCAL_PLAYBACKS"
#define MAX_PLAYBACKS_TO_NETWORK			"MAX_PLAYBACKS_TO_NETWORK"
#define MAX_LOCAL_RECORDINGS				"MAX_LOCAL_RECORDINGS"
#define MAX_SUBSTITUTED_PLAYBACKS			"MAX_SUBSTITUTED_PLAYBACKS"
#define EXTRA_PLAYBACK_VALUE_BUFFER_SIZE	"EXTRA_PLAYBACK_VALUE_BUFFER_SIZE"

#define SYSTEM_COMMON_IP_CLIENTS_SECTION_NAME	"IP_CLIENTS"
#define MAXIMUM_IP_CLIENT						"MAXIMUM_IP_CLIENT"
#define MAX_CONCURRENT_CONNECTIONS				"MAX_CONCURRENT_CONNECTIONS"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
META_STATUS MetaCfgInit(void);
/*!<
  \Description: Reading variable values from file (if has disk) or from memory
  \Parameters:
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void MetaCfgTerm(void);
/*!<
  \Description: Terminating the configuration manager module
  \Temporal Properties: Synchronous, Long
\*===========================================================================*/

/*===========================================================================*/
META_STATUS MetaCfgGetValueStr(
    _in_  const char *pSectionName,
    _in_  const char *pVariableName,
    _out_ char       *pVariableValue,
    _in_  XULONG      bufferStrLen);
/*!<
  \Description: Returns string with required variable value. The string is
  copied into the array p_variable_value. Make sure it has enough room!
  \Parameters:
  \- variable_name : requested variable name
  \- variable_value : array for holding the  string of requested variable value
  \- buffer_str_len : max string buffer length
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
META_STATUS MetaCfgGetValueSignedInt32(
    _in_  const char *pSectionName,
    _in_  const char *pVariableName,
    _out_ XLONG      *pVariableValue);

/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned integer of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/

META_STATUS MetaCfgGetValueUnsignedInt32(
    _in_  const char *pSectionName,
    _in_ const char *pVariableName,
    _out_ XULONG    *pVariableValue);

/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned integer of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/



/*===========================================================================*/
META_STATUS MetaCfgGetValueBool(
    _in_  const char	*pSectionName,
    _in_  const char	*pVariableName,
    _out_ XBOOL			*pVariableValue);

/*!<
  \Description: Returns string with required variable value
  \Parameters:
    \- variable_name : requested variable name
    \- variable_value : returned boolean of requested variable value
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
\*===========================================================================*/


#endif  /* META_CFG_H */
