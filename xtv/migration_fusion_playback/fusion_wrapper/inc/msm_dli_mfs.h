/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef MSM_DLI_MFS_H_
#define MSM_DLI_MFS_H_

/******************************************************************************\
\Include files
\******************************************************************************/
#include "nds/xstd.h"	   /* for xint64_t */
#include "msm_dli_common.h"
#include "mcm_mediaconn.h"
#include "xtvtypes.h"

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

									
/*===========================================================================*/
/**   @brief Returns the current position of the download in time and bytes

@param[in] directoryHandle  platform-specific handle, used to open all
of the DLI files
@param[in] bNeedAccuracy        set to XTRUE if future conversions on this
time/packet must return the exact value
returned now; set to XFALSE if the exact
accuracy isn't necessary in future
conversions

@param[out] pTime      the time of the current download position
@param[out] pBytes     the bytes number corresponds to the  shrec time

@return    MSM_DLI_STATUS_OK If successful
@return    MSM_DLI_STATUS_ERROR on error
*/
/*===========================================================================*/
SYSTEM_STATUS DliMfsGetCurrentDownloadPosition (const char*   directoryHandle,
                                             XBOOL           bNeedAccuracy,
                                             XI64           *pTime,
                                             XI64           *pBytes);

/*===========================================================================*/
/**   @brief Converts bytes in time (msec)

@param[in] directoryHandle  platform-specific handle, used to open all
of the Metadata files

@param[in] bytes      the offset in bytes to convert
@param[out] pTime  the result of the conversion in msec.


@return    MSM_DLI_STATUS_OK If successful
@return    MSM_DLI_STATUS_ERROR on error
*/
/*===========================================================================*/
SYSTEM_STATUS DliMfsConvertBytesToTime (const char*     directoryHandle,
                                       XI64              bytes,
                                       XI64             *pTime);


/*===========================================================================*/
/**   @brief Convert time (msec) in bytes

@param[in] directoryHandle  platform-specific handle, used to open all
of the Metadata files

@param[in]  Time  the time (msec) to convert.
@param[out] pBytes  the result of the conversion in bytes.


@return    MSM_DLI_STATUS_OK If successful
@return    MSM_DLI_STATUS_ERROR on error
*/
/*===========================================================================*/
SYSTEM_STATUS DliMfsConvertTimeToBytes (const char*     directoryHandle,
                                       XI64              Time,
                                       XI64             *pBytes);




/** @} defgroup MSM_DLI_METHODS */


#endif
