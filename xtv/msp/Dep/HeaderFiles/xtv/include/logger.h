/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for the logger

  ===========================================================================
  VSS file:    $Workfile: logger.h $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 4/11/2008 17:43 $   
  
\*****************************************************************************/

#ifndef _LOGGER_H_
#define _LOGGER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvfsapi.h"

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS logger_init(unsigned long start_lba, unsigned long end_lba) ;
/*
  \Description: This method is NOT thread safe. 
				Initializes the logger. Must be called before start logging. 
				Cleans the log from old information and set the new range. 
				Only the range specified is logged. Will fail if not enough
				buffer memory was allocated in xtvfs_config.h for that platform. 
				can be called several times, but not while logging is in progress.
				Also not while flushing is in progress. 
  \Parameters: 
      \- start_lba : the start of the logging range.
	  \- end_lba : the end of the logging range. Must be greater than start_lba.
  \Returns:  XTVFS_SUCCEED if succeeded, XTVFS_ERROR if not enough memeory was
			 allocated for the buffer in xtvfs_config.h, of end_lba is not greater
			 than start_lba. 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS logger_start_logging(void) ;
/*
  \Description: This method is NOT thread safe.
				After this method is called, each disk access will be logged. 
				logger_init must be called prior to this method, otherwise it 
				fails. Can not be called while flushing is in progress. 
  \Returns:  XTVFS_SUCCEED if succeeded, XTVFS_ERROR if logger_init was not 
			 successfully terminated prior to this method.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS logger_stop_logging(void);
/*
  \Description: This method is NOT thread safe.
				After this method is called, each disk access will cease to be logged. 
				logger_start_logging must be called before this method. 
  \Returns:  XTVFS_SUCCEED if succeeded, XTVFS_ERROR if logger_start_logging was not 
			 successfully terminated prior to this method.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS logger_flush_log_to_disk(char * filename);
/*
  \Description: This method is NOT thread safe.
				This method will write the log to the disk, into a .csv file.
				logger_init must be called prior to this method, and no logging
				should be in process. file name must be of the format (prefix).(suffix),
				where (prefix) must not be longer than 8 and (suffix) must not be longer than 3.
  \Parameters: 
		\- filename : The name of the file to write the log into. 
  \Returns:  XTVFS_SUCCEED if succeeded, XTVFS_ERROR if logger_init was not successfully
			terminated prior to the call, or logging is still in progress 
			(i.e. logger_stop_logging was not called). Other error codes may be
			returned due to disk access failures. 
\*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /*_LOGGER_H_*/

