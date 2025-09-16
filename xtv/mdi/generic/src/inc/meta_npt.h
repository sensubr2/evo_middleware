/*===========================================================================*/
/** @mainpage  meta_npt.h -- Metadata Indexer NPT Monitor support include file
 *
 * This file contains public definitions for the Metadata Indexer module that
 * supports the NPT Monitor.  The module source code is platform-specific,
 * depending on the platform's definition of Time Code.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 2-05-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#include "npt_mon.h"	/* for NPT Monitor type definitions used below */

/******************** TYPE DEFINITIONS ****************************************/

/** @brief Define a buffer for the (null-terminated) name of a Variable for a set of
 * content.
 */
typedef char					META_NPT_CONT_NAME_BUF[32];

/** @brief Define a buffer for a Time Code.
 */
typedef XUCHAR					META_NPT_TIMECODE_BUF[20];

/** @brief Define a buffer for MetaNptTimeCodeString to store a time code as a printable
  string.  Its length must be consistent with the format string in the function.
 */
#define META_NPT_CODE_STRING_LEN	20
typedef char						META_NPT_CODE_STRING[META_NPT_CODE_STRING_LEN];

/** @defgroup structs Structs 
 *
 * @{
 */

/** @brief Define a Time Code structure 
 */
typedef struct _TIMECODE_STRUCT
{  
	XULONG						hours;              /*!< @brief The number of hours		*/             
	XULONG						minutes;	    	/*!< @brief The number of minutes	*/ 
	XULONG						seconds;			/*!< @brief The number of seconds	*/ 
	XULONG						pictures;			/*!< @brief The number of pictures	*/ 
} TIMECODE_STRUCT;

/** @brief Define a Time Code Assignment.
 */
typedef struct _META_NPT_TIMECODE_ASGN
{
	META_NPT_TIMECODE_BUF		timeCode;			/*!< @brief 	*/
	XUCHAR						active;	            /*!< @brief 	*/
	NPT_FRAME_RATE				frame_rate;	        /*!< @brief     */
} META_NPT_TIMECODE_ASGN;

/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 * This function is called by the NPT Monitor, as part of XTV Services
 * (Metadata) startup, to initialize the platform-specific portions of Time Code
 * support.  This involves initialization of static data within this module, and
 * returning platform-specific parameters to the NPT Monitor.
 *
 * @param[in]  pTimeCodeLength			-> buffer to contain Time Code length
 *
 * @param[in]  pContentIdLength		    -> buffer to contain Content ID length
 *
 * @param[out] pTimeCodeLength			-> buffer to contain Time Code length
 *
 * @param[out] pContentIdLength		    -> buffer to contain Content ID length
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNptInit	(unsigned int			   *pTimeCodeLength,
						 unsigned int			   *pContentIdLength);

/*===========================================================================*/
/** @brief Get Content Group name
 *
 * This function is called by the NPT Monitor, as part of XTV Services
 * (Metadata) startup, to initialize the platform-specific portions of Time Code
 * support.  This involves initialization of static data within this module, and
 * returning platform-specific parameters to the NPT Monitor.
 *
 * @param[in]   ppContGroupName			-> variable to be loaded with pointer to name
 *
 * @param[out]  ppContGroupName			-> name to be passed to MetaGetGroupHandle
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNptContentGroupName	(const char				  **ppContGroupName);

/*===========================================================================*/
/** @brief Get a Content's Variable name
 *
 * This function returns the name of a Metadata Variable corresponding to a
 * specified set of content.  It does this by calling a local function.
 *
 * @param[in]   pContentId				NPT Content being recorded or played
 *
 * @param[in]   contentName				-> buffer for storing pContentId Variable's name
 *
 * @param[out]  contentName				contains pContentId Variable's name
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNptContentVarName	(NPT_CONTENT_ID_PTR			pContentId,
									 META_NPT_CONT_NAME_BUF		contentName);

/*===========================================================================*/
/** @brief Convert Time Code Assignment Value to structure
 *
 * This function converts a Time Code Assignment Value to an
 * META_NPT_TIMECODE_ASGN structure.
 *
 * @param[in]   pValue					-> Time Code Assignment Value
 *
 * @param[in]   pStruct					-> structure to be loaded
 *
 * @param[out]  pStruct					has been loaded with the Assignment data
 *
 * @return META_SUCCESS if successful, failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNptValueToStruct	(const XUCHAR			   *pValue,
									 META_NPT_TIMECODE_ASGN	   *pStruct);

/*===========================================================================*/
/** @brief Compare two Time Codes
 *
 * This function compares two Time Codes, returning a result indicating their
 * chronological relationship.  A local function does the actual work.
 *
 * @param[in]   pTimeCode1				-> first Time Code
 *
 * @param[in]   pTimeCode2				-> second Time Code
 *
 * @param[out]  pResult					< 0 if pTimeCode1 is before pTimeCode2
 *										= 0 if pTimeCode1 and pTimeCode2 are identical
 *										> 0 if pTimeCode1 is after pTimeCode2
 *
 * @return META_SUCCESS if successful, failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNptCompareCodes	(NPT_TIMECODE_PTR			pTimeCode1,
								 NPT_TIMECODE_PTR			pTimeCode2,
								 int					   *pResult);

/*===========================================================================*/
/** @brief Convert Time Code to milliseconds
 *
 * This function converts a Time Code to an offset in milliseconds, using a base
 * Time Code for which the offset is known.
 *
 * @param[in]   pBaseStruct			    -> base assignment structure
 *
 * @param[in]   baseTimeMsec			base Time Code's offset in milliseconds
 *
 * @param[in]   pTimeCode				-> Time Code to be converted
 *
 * @param[in]   pTimeMsec				-> variable to contain converted pTimeCode
 *
 * @param[out]  pTimeMsec				pTimeCode converted to milliseconds
 *
 * @return META_SUCCESS if successful, failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNptCodeToMsec	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIMECODE_PTR			pTimeCode,
								 NPT_TIME_MSEC			   *pTimeMsec);

/*===========================================================================*/
/** @brief Convert milliseconds to Time Code
 *
 * This function converts a Time Code to an offset in milliseconds, using a base
 * Time Code for which the offset is known.
 *
 * @param[in]   pBaseStruct			    -> base assignment structure
 *
 * @param[in]   baseTimeMsec			base Time Code's offset in milliseconds
 *
 * @param[in]   timeMsec				-> offset in milliseconds to be converted
 *
 * @param[in]   pTimeCode				-> buffer to contain converted timeMsec
 *
 * @param[out]  pTimeCode				timeMsec converted to a Time Code
 *
 * @return META_SUCCESS if successful, failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNptMsecToCode	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIME_MSEC				timeMsec,
								 NPT_TIMECODE_PTR			pTimeCode);

/*===========================================================================*/
/** @brief Assign a new value for Time code if there's need
 *
 * This function receives a Time code data and check out if there is need 
 * to make a new assignment.
 *
 * @param[in]   contextHandle,
 *
 * @param[in]   pTimeCodeStruct
 *
 * @param[in]   pContentId
 *
 * @param[in]   pMetaRaspEvent
 *
 * @param[in]   frameRate
 *
 * @return META_SUCCESS if successful, failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNptProcessTimeCode (META_CONTEXT				contextHandle,
					                const TIMECODE_STRUCT	   *pTimeCodeStruct,
									NPT_CONTENT_ID_PTR			pContentId,
									const META_RASP_EVENT	   *pMetaRaspEvent,
									NPT_FRAME_RATE              frameRate);

/*===========================================================================*/
/** @brief Checks if the given Time Code is valid
 *
 * checks if the given Time Code is valid
 *
 * @param[in] pTimeCode			-> Time Code
 *
 * @return	  META_SUCCESS if successful,
 *			  META_FAIL_INVALID_TIME if the time code is not valid
 *			  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNptValidateCode	(NPT_TIMECODE_PTR			pTimeCode,
								 NPT_FRAME_RATE		frame_rate);

/*===========================================================================*/
/** @brief Convert Time Code to string
 *
 * This function converts a Time Code to a printable ASCII string suitable for
 * inclusion in a debug message.
 *
 * @param[in]   pTimeCode				-> Time Code to be converted
 *
 * @param[in]   timeCodeString			-> buffer in which to store the string
 *
 * @param[out]  timeCodeString			the string
 *
 */
/*===========================================================================*/
char *MetaNptTimeCodeString	(NPT_TIMECODE_PTR			pTimeCode,
							 META_NPT_CODE_STRING		timeCodeString);

/*===========================================================================*/
/** @brief Show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of a Metadata
 * Context's XConnection.
 *
 * @param[in]   playConHandle			Metadata Context for which to print status
 *
 * @param[in]   fullStat				indicates how much status info to print
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNptPrintStatus	(META_CONTEXT				contextHandle,
								 int						fullStat);

/*
  The following are implemented in the NPT Monitor source file.  They are
  defined here because they are not part of the NPT Monitor API.
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize the NPT Monitor.  This involves any required initialization of
 * static data within this module.
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
XSTATUS NptMonInit	(void);

/*===========================================================================*/
/** @brief Show status for a Metadata Context
 *
 * This This function is called, for test purposes, to show the status of a Metadata
 * Context's XConnection.
 *
 * @param[in]   contextHandle			Metadata Context for which to print status
 *
 * @param[in]   fullStat				indicates how much status info to print
 *
 * @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
XSTATUS NptMonPlayStatus	(META_CONTEXT				contextHandle,
							 int						fullStat);


/** @} 
    * End of group belonging
    */
