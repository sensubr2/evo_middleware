/* 
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _H_META_MFS
#define _H_META_MFS


/******************************************************************************\
\Include files
\******************************************************************************/
#include "nds/xstd.h"	   /* for xint64_t */
#include "meta_def.h"
#include "systemtime.h"


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/											
/**   @brief Returns the UTC time that corresponds to the given shrec time

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files
@param[in] shrecTime			shrec time in milliseconds 

@param[out] pUtcTime		UTC time corresponds to the given shrec time

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS MetaMfsGetUtcByShrecTime(
									 META_FILE_DIR			directoryHandle, 
									 xint64_t				shrecTime,
									 SYSTEMTIME_TIMEDATE    *pUtcTime);

/*===========================================================================*/											
/**   @brief Returns the shrec time that corresponds to the given UTC time

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files
@param[in] utcTime		    UTC time

@param[out] pShrecTime	shrec offset in milliseconds that 
corresponds to the given shrec time

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_WARN_BEFORE_BEGIN If UTC time is before start time of
shrec.  Note that begin shrec time (0) is returned in 
pShrecTime.
@return    META_WARN_AFTER_END If UTC time is after end time of
shrec.  Note that the end shrec time is returned in 
pShrecTime.
@return	 META_WARN_IN_APPEND_GAP if UTC time is after end time of 
one recording and before the start of the following recording
(append point). Note that the end time of the first recording
is returned in pShrecTime.
@return    META_FAILURE on error
*/
/*===========================================================================*/
META_STATUS MetaMfsGetShrecTimeByUtc(
									 META_FILE_DIR			directoryHandle, 
									 SYSTEMTIME_TIMEDATE		utcTime,
									 xint64_t			   *pShrecTime);

/*===========================================================================*/											
/**   @brief Returns the current position of the record in time and bytes

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files
@param[in] bNeedAccuracy		set to XTRUE if future conversions on this
time/packet must return the exact value
returned now; set to XFALSE if the exact
accuracy isn't necessary in future
conversions

@param[out] pShrecTime	the shrec time of the current record position
@param[out] pBytes		the bytes number corresponds to the  shrec time

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS MetaMfsGetCurrentRecordPosition (META_FILE_DIR	 directoryHandle,
											 XBOOL			 bNeedAccuracy,
											 XI64		    *pShrecTime,
											 XI64           *pBytes);

/*===========================================================================*/											
/**   @brief Converts bytes in time (msec)

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files

@param[in] bytes	the offset in bytes to convert
@param[out] pAbsTime  the result of the conversion in msec.

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS MetaMfsConvertBytesToTime (META_FILE_DIR	 directoryHandle,
									   XI64              bytes,
									   XI64             *pAbsTime);


/*===========================================================================*/											
/**   @brief Convert time (msec) in bytes

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files

@param[in] absTime	the time (msec) to convert.
@param[out] pBytes	the result of the conversion in bytes.

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS MetaMfsConvertTimeToBytes (META_FILE_DIR	 directoryHandle,
									   XI64              absTime,
									   XI64             *pBytes);

/*===========================================================================*/											
/**   @brief Return Start and end in time and bytes 

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files

@param[out] pAbsTimeStart	the start time of the shrec
@param[out] pAbsTimeEnd		the end time of the shrec.
@param[out] pBytesStart		the start of the shrec in bytes
@param[out] pBytesEnd		the start of the shrec in bytes

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_READ on disk read error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS MetaMfsGetByteAndTimeStartEnd (META_FILE_DIR      directoryHandle,
										   XI64             *pAbsTimeStart,
										   XI64             *pAbsTimeEnd,
										   XI64             *pBytesStart,
										   XI64             *pBytesEnd);

/*===========================================================================*/											
/**   @brief Deletes the MDI files in the given directory

@param[in] directoryHandle	platform-specific handle, used to open all
of the Metadata files

@return    META_SUCCESS If successful
@return    META_FAIL_DISK_WRITE on disk write error
@return    META_FAILURE on errore
*/
/*===========================================================================*/
META_STATUS	MetaMfsDeleteMDIPFiles (META_FILE_DIR directoryHandle);

#endif
