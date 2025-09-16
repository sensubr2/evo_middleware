/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: XUTILS part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_UTILS_H_
#define _X37_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */
/* XKEYWORDS error codes */
#define XKEYWORDS_ERR_NO_SUCH_KEYWORD		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_NO_SUCH_PROG,"") /*!< @brief Keywords function was called
																									with a non-existing keyword. */
#define XKEYWORDS_ERR_KEYWORD_EXISTS		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_PROGRAM_EXIST,"") /*!< @brief XKEYWORDS_AddKeyword()
																								was called with an existing keyword value. */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define     E_XUTIL_NOTIFY_DISK_CHECK_RESULT ((XNOTIFY_TYPE)395)     /*!< @brief Disk check request has returned.
											    @id byte 0: driveno as passed to XUTIL_DISK_ExecuteTest(), byte 1 - test_id.
											    @payload unsigned_char_val[0] : test ResultCode result,
												 unsigned_char_val[1] : test Interpretation result
											   	@group #F_XCLIENT_MSG_GROUP_XUTIL_EVENTS   */

/* @} */
/*****************************************************************************/
/* XKEYWORDS definitions section */
/** @addtogroup x37_util  */
/* @{ */

/* Version string */
#define X37_UTILS_VERSION "X37_UTILS (A) 1.0.0"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/
/* @} */

/** @addtogroup x37_keywords  */
/* @{ */

/** @brief Keyword view handle */
typedef void	*XKEYWORDS_HANDLE;

#define XKEYWORDS_HANDLE_ILLEGAL       ((XKEYWORDS_HANDLE) 0) /*!< @brief Illegal keywords handle value */

/*---------------------------------------------------------------------------*/
/* keyword tables */
/** @brief possible keywords tables in the system */
typedef enum _XKEYWORDS_TABLE {
	E_XKEYWORDS_TABLE_UNDEF = 0,
	E_XKEYWORDS_TABLE_CATEGORY,    /*!< @brief category names table */
	E_XKEYWORDS_TABLE_CREDIT,      /*!< @brief credit names table */
	E_XKEYWORDS_TABLE_LAST
} XKEYWORDS_TABLE;

#define XKEYWORDS_MAX_CATEGORY_RECORDS		(200)    /*!< @brief The maximum number of records available for the category names table. */
#define XKEYWORDS_MAX_CREDIT_RECORDS		(2000)  /*!< @brief The maximum number of records available for the credit names table. */

/*---------------------------------------------------------------------------*/
/* keyword table keys */

/**  @brief Data for key identifying to category names table */
typedef struct _XKEYWORDS_CATEGORY_KEY
{
	XUSHORT category_label_index;	/*!< @brief The index given by the viewer. */
}XKEYWORDS_CATEGORY_KEY;

/** @brief Data for key identifying to credit names table */
typedef struct _XKEYWORDS_CREDIT_KEY
{
	XUSHORT name_text_index;	/*!< @brief The unique index generated automatically by the database. */
}XKEYWORDS_CREDITS_KEY;

/** @brief Data for the key, per table type. */
typedef union XKEYWORDS_KEY_TYPE_ {
	XKEYWORDS_CATEGORY_KEY	category_key;    /*!< @brief  Data for key identifying an entry in the category names table. */
	XKEYWORDS_CREDITS_KEY	credit_key;   /*!< @brief Data for key identifying an entry in the credit names table. */
} XKEYWORDS_KEY_TYPE;

/** @brief The key identifying an entry for the keywords table. */
typedef struct _XKEYWORDS_KEY{
	XKEYWORDS_TABLE		table;  /*!< @brief Identifies the table this key data belongs to. */
	XKEYWORDS_KEY_TYPE key_type;  /*!< @brief Data for the key, per table type. */
}XKEYWORDS_KEY;



#define XKEYWORDS_KEY_IS_VALID(key)		((key).table != E_XKEYWORDS_TABLE_UNDEF)  /*!< @brief check whether #XKEYWORDS_KEY contains invalid value */

#define XKEYWORDS_KEY_INVALIDATE(key)	((key).table = E_XKEYWORDS_TABLE_UNDEF)  /*!< @brief Set #XKEYWORDS_KEY to invalid value */


/*---------------------------------------------------------------------------*/
/* keyword tables data */


#define XKEYWORDS_CATEGORY_LABEL_STRING_MAX	(255)  /*!< @brief The maximum value of text for the #XKEYWORDS_CATEGORY_DATA category_label_string parameter. */
/** @brief Data for an entry belonging to the credit names table. */
typedef struct _XKEYWORDS_CATEGORY_DATA
{
	XUSHORT category_label_index;     /*!< @brief The index of category label. */
	XCHAR	category_label_string[XKEYWORDS_CATEGORY_LABEL_STRING_MAX];    /*!< @brief The text for the category. */
}XKEYWORDS_CATEGORY_DATA;

/** @brief The maximum value of text for the #XKEYWORDS_CREDITS_DATA name_text parameter. */
#define XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX	(255)
/** @brief Data for the entry belonging to credit names table. */
typedef struct _XKEYWORDS_CREDIT_DATA
{
	XUSHORT name_label_index; /*!< @brief Type = actor, producer, etc. */
	XCHAR	name_text[XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX];    /*!< @brief The text describing the label. */
}XKEYWORDS_CREDITS_DATA;

/** @brief  Data for a keyword table entry. */
typedef union _XKEYWORDS_KEY_DATA {
	XKEYWORDS_CATEGORY_DATA	category_data;   /*!< @brief Data for the entry belonging to the category names table. */
	XKEYWORDS_CREDITS_DATA	credit_data;   /*!< @brief Data for the entry belonging to credit names table. */
} XKEYWORDS_KEY_DATA;

/** @brief Data for a specific entry in the keywords table */
typedef struct _XKEYWORDS_DATA {
	XKEYWORDS_TABLE		table;       /*!< @brief Identifies the table to which this data entry belongs.  */
	XKEYWORDS_KEY_DATA key_data;  /*!< @brief  Data for a keyword table entry. */
} XKEYWORDS_DATA;

#define XKEYWORDS_DATA_IS_VALID(data)		((data).table != E_XKEYWORDS_TABLE_UNDEF) /*!< @brief check whether #XKEYWORDS_DATA contains invalid value */

#define XKEYWORDS_DATA_INVALIDATE(data)		((data).table = E_XKEYWORDS_TABLE_UNDEF) /*!< @brief Set #XKEYWORDS_DATA to invalid value */

/** @brief The largest string of the two tables.*/
/*   NOTE: When the values change, this definition must be updated. */
#define XKEYWORDS_STRING_MAX	XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX


/*---------------------------------------------------------------------------*/
/* filter data */
/** @brief Possible type of filters */
typedef enum XKEYWORDS_FILTER_TYPE_ {
	E_XKEYWORDS_FILTER_TYPE_UNDEF = 0,

	E_XKEYWORDS_FILTER_STRING_STARTS_WITH,	/*!< @brief Filter all keywords whose text starts with the given string. */
	E_XKEYWORDS_FILTER_NUMBER_EQUALS,		/*!< @brief Filter all keywords whose number equals the given number. */

	/* TBD other filter types */

	E_XKEYWORDS_FILTER_TYPE_LAST

} XKEYWORDS_FILTER_TYPE;

/** @brief The extra data for the filter. */
typedef union XKEYWORDS_FILTER_EXTRA_DATA_ {

	XCHAR string[XKEYWORDS_STRING_MAX];	/*!< @brief The string to be used for text type filters. */
	XULONG number;						/*!< @brief The string to be used for numeric type filters. */
} XKEYWORDS_FILTER_EXTRA_DATA;

/** @brief Data defining how to filter the keywords data.  */
typedef struct XKEYWORDS_FILTER_DATA_ {

	XKEYWORDS_FILTER_TYPE type;     /*!< @brief The type of filter. */
	XKEYWORDS_FILTER_EXTRA_DATA data;   /*!< @brief The extra data for the filter. */

} XKEYWORDS_FILTER_DATA;


/*---------------------------------------------------------------------------*/
/* sort data */
/** @brief The sort types used for the keyword database. */
typedef enum XKEYWORDS_SORT_TYPE_ {
	E_XKEYWORDS_SORT_TYPE_UNDEF = 0,

	E_XKEYWORDS_SORT_TYPE_AB,		/*!< @brief Sort alphabetically first, and then numerically.*/
	E_XKEYWORDS_SORT_TYPE_NUMERICALLY,/*!< @brief Sort numerically first, and then alphabetically.*/

	/* TBD other sort types */

	E_XKEYWORDS_SORT_TYPE_LAST

} XKEYWORDS_SORT_TYPE;

/** @brief Extra data for the sorting type. */
typedef union XKEYWORDS_SORT_EXTRA_DATA_ {

	XBOOL do_reverse;	/*!< @brief XTRUE if the sort is reverse - from highest to lowest; XFALSE if the sort is from lowest to highest. */

} XKEYWORDS_SORT_EXTRA_DATA;

/** @brief Data defining how to sort the keyword data. */
typedef struct XKEYWORDS_SORT_DATA_ {

	XKEYWORDS_SORT_TYPE type;       /*!< @brief type of sorting */
	XKEYWORDS_SORT_EXTRA_DATA data; /*!< @brief Extra data for the sorting type. */

} XKEYWORDS_SORT_DATA;

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO

typedef enum XUTILS_DIAGNOSTIC_FEATURE_ID_ {
	 DIAGNOSTIC_FEATURE_DISK_INFO =0,
	 DIAGNOSTIC_FEATURE_BOOKING_INFO,
	 DIAGNOSTIC_FEATURE_SIGNUP_INFO,
	 DIAGNOSTIC_FEATURE_SUPPRESS_INFO,
	 DIAGNOSTIC_FEATURE_LAST
}XUTILS_DIAGNOSTIC_FEATURE_ID;

#endif

/* @} */
/*****************************************************************************/
/* XUTIL definitions section */
/** @addtogroup x37_util  */
/* @{ */

#define XUTIL_DISK_TEST_MAX_DATA_LEN    (64) /*!< @brief Maximum length of the data passed to the XUTIL_DISK_ExecuteTest() function. */

#define XUTIL_DRIVE_NAME_MAX_LEN	(2)  /*!< @brief Maximum length of disk name (drive_id) passed to the XUTIL_DISK_ExecuteTest() function.  */

#define XUTIL_MAX_FATAL_ERROR_STATUS 	(3)  /*!< @brief Maximum length of fatal error data passed from the XUTIL_GetFatalErrorStatus() function.  */

#define XUTIL_MAX_VERSION_STR_LEN 	(100)  /*!< @brief Maximum length of version string received from function XUTIL_GetVersionString(). */

/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************/
/* XKEYWORDS functions section */

/** @addtogroup x37_keywords  */
/* @{ */

/*===========================================================================*/
/** @brief Opens a new keyword table context.
  	@param[in] keywords_table      The keyword table on which to open the view.
    @param[in,out] p_keywords_handle		Pointer to the new view handle.
    @param[in] keywords_name	 The name for the new keyword view (for debug purposes only). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XKEYWORDS_Close()
*/
PUBFUNC XSTATUS XKEYWORDS_Open ( _in_		XKEYWORDS_TABLE		keywords_table,
 	                             _in_out_	XKEYWORDS_HANDLE	*p_keywords_handle                 /* \XRPC IN OUT */ ,
                                _in_		XCHAR			*keywords_name             /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a keyword view.
    @param[in] keywords_handle  The handle for the keyword view.   {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XKEYWORDS_Open()
*/
PUBFUNC XSTATUS XKEYWORDS_Close ( _in_ XKEYWORDS_HANDLE keywords_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Inserts keyword_data into the database.
    @param[in] keywords_handle    A handle to a previously opened keyword view. {HANDLE}
    @param[in] p_keyword_data	   The keyword data that should be added.
    @param[out] p_keyword_key	  A key uniquely identifying the data. In case
						  			of failure, the key is invalid.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XKEYWORDS_ERR_KEYWORD_EXISTS	If data already exists in the database.
    @return Other #XSTATUS value if another error occurred.
    @see  XKEYWORDS_DeleteKeyword()

	@note There is no need to check for duplicate values before
	inserting keyword_data with XKEYWORDS_AddKeyword() since
	this function does the check and returns an appropriate
	#XSTATUS if a duplicate exists.
*/
PUBFUNC XSTATUS XKEYWORDS_AddKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_DATA		*p_keyword_data                               /* \XRPC IN */ ,
			_out_	XKEYWORDS_KEY		*p_keyword_key                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes the record identified by a keyword key.
    @param[in] keywords_handle    A handle to a previously opened keyword view. {HANDLE}
    @param[in] p_keyword_key	   Pointer to key uniquely identifying the keyword.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XKEYWORDS_ERR_NO_SUCH_KEYWORD	If the key does not exist in database.
    @return other #XSTATUS value if another error occurred.
    @see  XKEYWORDS_AddKeyword()
*/
PUBFUNC XSTATUS XKEYWORDS_DeleteKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key                                /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data associated with a given keyword key.
    @param[in] keywords_handle    A handle to the keyword view  {HANDLE}
    @param[in] p_keyword_key	   A key uniquely identifying the requested data
    @param[out] p_keyword_data	  The data associated with the provided key. In case
						  of failure, the data is invalid.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XKEYWORDS_ERR_NO_SUCH_KEYWORD	If the key does not exist in the database.
	@return Other #XSTATUS value if another error occurred.
*/
PUBFUNC XSTATUS XKEYWORDS_GetKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key                                   /* \XRPC IN */ ,
			_out_	XKEYWORDS_DATA		*p_keyword_data                                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Filters and sorts the keyword view according to the criteria
	given in the filter and sort data.
    @param[in] keywords_handle		The handle for the view to be sorted. {HANDLE}
    @param[in] p_filter_data			Pointer to the filtering data.
	@param[in] p_sort_data			Pointer to the sorting data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note This function modifies the context of the view handle.
*/
PUBFUNC XSTATUS XKEYWORDS_SetFilterSortData(
			_in_ XKEYWORDS_HANDLE		keywords_handle,
			_in_ XKEYWORDS_FILTER_DATA	*p_filter_data                             /* \XRPC IN */ ,
			_in_ XKEYWORDS_SORT_DATA	*p_sort_data                               /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Iterates over a given keyword view.
    @param[in] keywords_handle	   The handle for the view to be iterated.  {HANDLE}
    @param[in] p_prev_keyword_key	   A key identifying where the iterator should start. For the first entry, use the invalid key.
    @param[out] p_next_keyword_key	  The key identifying the entry after the entry identified by pPrev_keyword_key in the view identified by
	                                     keywords_handle. In case of failure, the key is invalid.
	@param[out] p_next_keyword_data  The data of the entry identified by p_next_keyword_key in the view identified by
                                   keywords_handle. In case of failure, the data is invalid.

    @return #XSTATUS_OK             Upon successful completion.
    @return other #XSTATUS value if other error occurred
*/
PUBFUNC XSTATUS  XKEYWORDS_FindNextInView (
			_in_  XKEYWORDS_HANDLE	keywords_handle,
			_in_  XKEYWORDS_KEY	*p_prev_keyword_key                             /* \XRPC IN */ ,
			_out_ XKEYWORDS_KEY	*p_next_keyword_key                             /* \XRPC OUT */ ,
			_out_ XKEYWORDS_DATA	*p_next_keyword_data                            /* \XRPC OUT */ ) ;
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* General utility functions section */

/** @addtogroup x37_util  */
/* @{ */

/*===========================================================================*/
/** @brief Retrieves the disk size in seconds.
    @param[out] pDuration     The disk size in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION *pDuration                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk used size in seconds.
    @param[out] pDuration     The disk size used in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION *pDuration             /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk free size in seconds.
    @param[out] pDuration     The disk free size in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION *pDuration            /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk size.
    @param[out] pSize     The size of the disk (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *pSize                            /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the free disk size.
    @param[out] pSize     The amount of free disk (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *pSize                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the used disk size.
    @param[out] pSize   The amount of disk used (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG *pSize                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Executes a hard disk format.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	The STB automatically restarts after the disk format ends.
*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns a handle for the CA record handle that corresponds to the given CA Service ID.
    @param[in] caServiceId		   The CA Service ID received from the Verifier.
    @param[out] pCaHandle	      The handle to the CA record handle that matches the CA Service ID.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XUTIL_GetCaHandleByCaServiceId (_in_ XDATA caServiceId,
                                        _out_ XDATA *pCaHandle                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the XTV Services version string.
    @param[out] version_string		   The XTV Services version string. Caller is responsible
									for allocating a buffer of at least #XUTIL_MAX_VERSION_STR_LEN bytes.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XUTIL_GetVersionString (_out_ XSTRING version_string );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Executes the Clean Up Process.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function shuts down the XTV PVR
	Services and then restarts the STB. Once the box restarted, the XTV PVR
	Services cleans up any recorded file on the disk that have no corresponding entry in
	the @ref x37_catalog. The STB returns to normal functioning when the cleanup is finished.
*/
PUBFUNC XSTATUS XUTIL_DiskCleanUp(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Delays execution of the task from which this call has been made.
    @param[in] value  The duration of the delay (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function can be used by the application for performing a sleep() operation.
*/
PUBFUNC XSTATUS XUTIL_Delay(_in_ XULONG value);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Terminates the XTV modules.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  @note	MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
*/
PUBFUNC XSTATUS XUTIL_XTV_Term(void);
/*==========================================================================*/
                                                                                                                                                                /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Retrieves default drive ID in the system.
	 @param[out] pDrive_id  Default drive identifier, caller is responsible for allocating size of at lease
 							#XUTIL_DRIVE_NAME_MAX_LEN. {SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN)}
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
 	 @see 	XUTIL_DISK_GetInfo(), XUTIL_DISK_ExecuteTest()
*/
PUBFUNC XSTATUS XUTIL_DISK_GetDefaultDriveId(_out_ XUCHAR *pDrive_id /* \XRPC OUT SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves disk information.
	 @param[in] pDrive_id  Drive identifier for which information is being retrieved. {SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN)}
	 @param[in] info_id  ID of the type of information to be retrieved.
	 @param[in] pInParams  Data for the information request to be run (depends on the information request id), maximum data
 							size is #XUTIL_DISK_TEST_MAX_DATA_LEN, {SIZECONST(XUTIL_DISK_TEST_MAX_DATA_LEN)}
 							may be set to #XNULL if no data	is passed.
	 @param[in] pOutParams  Result of information request (depends on the information request id), maximum data size is
 							#XUTIL_DISK_TEST_MAX_DATA_LEN, 	{SIZECONST(XUTIL_DISK_TEST_MAX_DATA_LEN)}
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
 	 @see 	XUTIL_DISK_GetDefaultDriveId()

 	 Exact values for parameters are beyond the scope of this document.
*/
PUBFUNC XSTATUS XUTIL_DISK_GetInfo( _in_ XUCHAR* pDrive_id /* \XRPC IN SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN) */,
									_in_ XULONG info_id,
									_in_  XCDATA pInParams,
									_out_ XDATA* pOutParams /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a disk test.
	 @param[in] drive_id  A drive identifier, maximum size of #XUTIL_DRIVE_NAME_MAX_LEN. {SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN)}
	 @param[in] test_id  ID of the test to be run.
	 @param[in] pInParams  Data for the test to be run (depends on the test), maximum data size is #XUTIL_DISK_TEST_MAX_DATA_LEN, {SIZECONST(XUTIL_DISK_TEST_MAX_DATA_LEN)}
 						may be set to #XNULL if no data	is passed.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
 	 @see 	XUTIL_DISK_AbortTest(), #E_XUTIL_NOTIFY_DISK_CHECK_RESULT

 	 Exact values for parameters are beyond the scope of this document.
*/
PUBFUNC XSTATUS XUTIL_DISK_ExecuteTest(_in_ XUCHAR* drive_id, _in_ XULONG test_id, _in_ XCDATA *pInParams);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Aborts a previously started disk test initiated by a call to XUTIL_DISK_ExecuteTest().
  	@param[in] drive_id The same drive identifier as used in the call to XUTIL_DISK_ExecuteTest().
    @param[out] pResult Result of the abort request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see 	XUTIL_DISK_ExecuteTest()

	Exact values for parameters are beyond the scope of this document.
*/

PUBFUNC XSTATUS XUTIL_DISK_AbortTest(_in_ XUCHAR* drive_id, _out_ XULONG *pResult);

/*==========================================================================*/

/*===========================================================================*/
/** @brief  Initiates a warm boot sequence of the STB.
    @return Box is restarted, function not returning       Upon successful completion.
    @return #XSTATUS other than #XSTATUS_OK value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_WarmBoot(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns fatal error status data.
    @param[out] pFatal_error_status Fatal error status data, buffer should not exceed   {SIZECONST(XUTIL_MAX_FATAL_ERROR_STATUS)}
	#XUTIL_MAX_FATAL_ERROR_STATUS
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_GetFatalErrorStatus (_in_out_ XDATA* pFatal_error_status);
/*==========================================================================*/
																																                                /* \XRPC_ON */
/* @} */
/*****************************************************************************/
/* Deprecated functions section */
/* The functions below are kept in this h file for backwards compatibility */

/** @addtogroup x37_util_deprecated */
/* @{ */
/*===========================================================================*/
/** @brief Causes XTV Services to free all catalog handles and stop the current
 				playback and review buffer.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This function can be used as a recovery action if the application crashes.
	Replaced by XPVR_FindXconnByDest() that can be used by the application for doing its own cleanup actions.
*/
PUBFUNC XSTATUS XUTIL_Restart(void);
/*==========================================================================*/

/* @} */
#ifdef XTVSER_FEATURE_HDD_EXTENDER


PUBFUNC XSTATUS XUTIL_FormatLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle,_in_ XULONG Capability_Flag );

#endif

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
PUBFUNC XSTATUS XUTIL_DiagnosticInfo( _in_ XUTILS_DIAGNOSTIC_FEATURE_ID feature_id,_in_ _out_ XDATA diag_info);

#endif


#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_UTILS_H_ */

