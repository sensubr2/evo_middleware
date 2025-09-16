/*****************************************************************************\
 Copyright (C) 2006-7  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: Internal API for the LOG module of XDAT

 ===========================================================================
\*****************************************************************************/


#ifndef _LOG_H_
#define _LOG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xdat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/



typedef enum XDAT_LOG_TYPE_
{
   XDAT_XTVFS_INIT_TESTS_LOG ,
   XDAT_REGULAR_TESTS_LOG ,
   XDAT_DISK_SCAN_TEST_LOG
} XDAT_LOG_TYPE ;

/*public, package and private functions*/
#define PUBFUNC
#define PRVFUNC static


/*****************************************************************************\
  \Global variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Init(void);
/*!<
  \Description: Initialize the XDAT LOG module
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetTestText (_in_ XDAT_TEST test, _out_ char * text);
/*!<
  \Description:
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/* NOT IMPLEMENTED */
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetByGlobalHandle (_in_ XLONG handle, _out_ XDAT_COMPONENT * component, _out_ XDAT_TEST * test, _out_ XDAT_LOG_LEVEL * level, _out_ char * format);
/*!<
  \Description: Retreive a debug log.
  \Parameters:
      \- handle : handle to this particular message
      \- component : Component that produced the debug
      \- test : Test that produced this debug
      \- level : level of severity of the message
      \- format : actual message.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/* NOT IMPLEMENTED */
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetByTestHandle (_in_ XLONG handle, _in_ XDAT_TEST test, _out_ XDAT_COMPONENT * component, _out_ XDAT_LOG_LEVEL * level, _out_ char * format);
/*!<
  \Description: Retreive a debug log.
  \Parameters:
      \- handle : handle to this particular message
      \- test : Test that produced this debug
      \- component : Component that produced the debug
      \- level : level of severity of the message
      \- format : actual message.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/* NOT IMPLEMENTED */
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetMaxHandle (_out_ XLONG * handle);
/*!<
  \Description: Retreive the number of entries stored in the debug log.
  \Parameters:
      \- handle : largest number stored (range is [0,handle], not [0,handle) )
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/* NOT IMPLEMENTED */
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetMaxTestHandle (_in_ XDAT_TEST test, _out_ XLONG * handle);
/*!<
  \Description: Retreive the number of entries stored in the debug log.
  \Parameters:
      \- test : Test to be queried
      \- handle : largest number stored (valid handles are thus in the range [0,handle], not [0,handle) )
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/



/*============================================================================*/
PUBFUNC void XDAT_Empty_Debug   (XDAT_LOG_TYPE log_type);
/*!<
  \Description: Empty the log buffer
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/



/*============================================================================*/
PUBFUNC void XDAT_Print_Debug    (XDAT_LOG_TYPE log_type);
/*!<
  \Description: Print the log buffer
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#endif      /* #ifndef _LOG_H_ */

