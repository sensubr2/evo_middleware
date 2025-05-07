/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name            : XTV
 *  Task/Module Name        :
 *  File Name               : CRparser.h
 *  Author                  : NDS
 *  Creation Date           :
 *
 *  Description             : Defines API's for parsing the metadata string
 *                          : of a CRID.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.0  $$Author:   pramodm  $$Date:   Oct 25 2005 16:16:14  $
 *
 ******************************************************************************/

#ifndef _CRID_PARSER_API_H
#define _CRID_PARSER_API_H

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _cr_parser_status {
     CR_OK,             /* Field okay and present */
     CR_FORMAT_ERROR,   /* Format not known */
     CR_PTR_ERROR,      /* Invalid pointer passed */
     CR_SIZE_ERROR      /* Buffer size too small for string */
} CR_PARSER_STATUS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
CR_PARSER_STATUS  CridParserCheckCrid( const XCHAR * cridString );
/*!<
  \Description: Extract field MaxContent
  \Parameters:
      \- cridString :  crid string to search
   \Returns: CR_PARSER_STATUS
\*===========================================================================*/

/*===========================================================================*/
CR_SEARCH_TYPE  CridParserGetCridType( const XCHAR * cridString );
/*!<
  \Description: Extract field MaxContent
  \Parameters:
      \- cridString :  crid string to search
   \Returns: CR_PARSER_STATUS
\*===========================================================================*/

/*===========================================================================*/
XUSHORT CridParserGetUniqueStringSz( const XCHAR * cridString );
/*!<
  \Description: Works out the size of the primaryID or unique string
  \Parameters:
      \- cridString :  crid string to search
   \Returns: offset to start of unique ID.
\*===========================================================================*/

/*===========================================================================*/
XUSHORT CridParserGetUniqueStringOffset( const XCHAR * cridString );
/*!<
  \Description: Works out the offset to the primaryID or unique string
  \Parameters:
      \- cridString :  crid string to search
   \Returns: 0 if an error of ID does not exist
\*===========================================================================*/

/*===========================================================================*/
CR_PARSER_STATUS  CridParserGetUniqueString(  const XCHAR * cridString,
                                                    XCHAR * outBuffer,
                                              const XUSHORT bufferLen,
                                              const BOOLEAN cridPreamble );
/*!<
  \Description: Extract the unique string
  \Parameters:
      \- metaData : metadata search string
      \- outBuffer: to store the search result
      \- bufferLen: then size of the input buffer
      \- cridPreamble: indcates if the preamble "CRID:///"
   \Returns: CR_PARSER_STATUS
\*===========================================================================*/

/*===========================================================================*/
void CridStringReformat(XUCHAR * p_str );
/*!<
  \Description: Converts a string to lowercase and removes all URI escape
                sequences "%20".
  \Parameters:
      \- p_str : string to be converted to lower case.
\*===========================================================================*/

/*===========================================================================*/
CR_PARSER_STATUS CridParserGetCridid(const XCHAR * cridString, XULONG *crid_id);
/*!<
  \Description: Retrieves series_id as unsigned long from crid string
  \Parameters:
      \- cridString : Actual crid string request.
      \- series_id : Pointer to series_id variable.
\*===========================================================================*/

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*===========================================================================*/
CR_PARSER_STATUS CridParserGetCeCridInfo(const XCHAR * cridString, CRI_PL_ADD_CRID* crid_info);
/*!<
  \Description: Retrieves consecutive event from crid string
  \Parameters:
      \- cridString : Actual crid string request.
      \- crid_info : Pointer to CRI_PL_ADD_CRID variable.
\*===========================================================================*/

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#endif
