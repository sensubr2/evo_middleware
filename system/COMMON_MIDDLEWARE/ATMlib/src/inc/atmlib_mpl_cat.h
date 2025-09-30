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
 \Purpose: 
\*****************************************************************************/

#ifndef _ATMLIB_MPL_CAT_H_
#define _ATMLIB_MPL_CAT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atmlib_common.h"
#include "atmlib_mpl_properties.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief The API status defines */
#define ATMLIB_MPL_CAT_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_NONE, 0) 
												/*!< @brief Success status for ATMLIB_MPL_CAT_API */
#define ATMLIB_MPL_CAT_STATUS_END_OF_LIST		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_NONE, 1)
												/*!< @brief No more result */
#define ATMLIB_MPL_CAT_STATUS_NOT_FOUND			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_NONE, 2)
												/*!< @brief Record not found */
#define ATMLIB_MPL_CAT_STATUS_ERROR				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 3)
												/*!< @brief General error status for ATMLIB_MPL_CAT_API */
#define ATMLIB_MPL_CAT_STATUS_NOT_SUPPORTED		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 4)
												/*!< @brief The API is not supported */
#define ATMLIB_MPL_CAT_STATUS_NOT_INIT			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 5)
												/*!< @brief The ATMLIB_MPL_CAT is not initialized */
#define ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 6)
												/*!< @brief The supplied parameters are invalid */
#define ATMLIB_MPL_CAT_STATUS_MISSING_DATA		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 7)
												/*!< @brief The supplied parameters are invalid */
												
#define ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CAT_API, SEVERITY_SEVERE, 8)
												/*!< @brief The db is corrupted */
												
/** @brief The API Types*/
#define ATMLIB_MPL_CAT_OBJECT_TYPE		uint32_t
#define ATMLIB_MPL_CAT_FILTER_TYPE		uint32_t
#define ATMLIB_MPL_CAT_SORT_TYPE		uint32_t
#define ATMLIB_MPL_CAT_SELECT_TYPE		uint32_t
#define ATMLIB_MPL_CAT_PROP				uint32_t
#define ATMLIB_MPL_CAT_CLIENT_ID		uint32_t	/* Identify from with client the action executed */

/** @brief Handles Types */
#define ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		uint32_t	/**<	@brief Handle to the ATM MPL view specification */
#define ATMLIB_MPL_CAT_VIEW_HANDLE			uint32_t	/**<	@brief Handle to the ATM MPL view */
#define ATMLIB_MPL_CAT_VIEW_VALUE_LIST		uint32_t	/**<	@brief Handle to the ValueList  */
#define ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	uint32_t	/**<	@brief Handle to the select spec  */
#define ATMLIB_MPL_CAT_SELECT_RESULTS		uint32_t	/**<	@brief Handle to the select results  */

/** @brief General Illegal handle value */
#define ATMLIB_MPL_CAT_HANDLE_INVALID		((uint32_t)0xFFFFFFFFU)

#define E_ATMLIB_MPL_CAT_CLIENT_ID_INIT						0U	/* campman thread */
#define E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK		0U	/* campman thread */
#define E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER			0U	/* campman thread */
#define E_ATMLIB_MPL_CAT_CLIENT_ID_REPORT					0U	/* campman thread */
#define E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE			0U	/* atmlib thread */
#define E_ATMLIB_MPL_CAT_CLIENT_ID_LAST						1U


typedef enum _ATMLIB_MPL_CAT_COMPARISON
{
	E_ATMLIB_MPL_CAT_COMPARISON_NONE,
	E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
    E_ATMLIB_MPL_CAT_COMPARISON_DIFFERENT,	
	E_ATMLIB_MPL_CAT_COMPARISON_GREATER,
	E_ATMLIB_MPL_CAT_COMPARISON_LESS,
	E_ATMLIB_MPL_CAT_COMPARISON_LAST
}ATMLIB_MPL_CAT_COMPARISON;

typedef enum _ATMLIB_MPL_CAT_OPERAND
{
	E_ATMLIB_MPL_CAT_OPERAND_NONE,
	E_ATMLIB_MPL_CAT_OPERAND_INCREMENT,
	E_ATMLIB_MPL_CAT_OPERAND_DECREMENT,
	E_ATMLIB_MPL_CAT_OPERAND_LAST
}ATMLIB_MPL_CAT_OPERAND;


typedef bool(*ATMLIB_MPL_CAT_SELECT_USER_FUNC)(ATMLIB_MPL_CAT_VIEW_VALUE_LIST hValues, uint32_t user_data);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Open the DB file
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_OpenDbFile(void);

/*===========================================================================*/
/** @brief  Open the DB file from new location path
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_ReOpenDbFile(bool isAdsmartPartition, bool *isDiskRequestRequired);

/*===========================================================================*/

/*===========================================================================*/
/** @brief  Close the DB file
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CloseDbFile(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Delete the DB file
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
	@note: the DB file should be closed before deleting it.
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteDbFile(void);

/*===========================================================================*/
/** @brief  Delete the DB file from new location path
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
	@note: the DB file should be closed before deleting it.
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteRamDbFile(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Create a new view specification(empty).
    @brief [out] view_spec 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateEmptyViewspec (ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE *view_spec);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Free a  view specification
    @brief [in] view_spec	The view spec handle
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeViewspec(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Set the filter type for a view specification.
    @brief [in] view_spec	The view spec handle
    @brief [in] filter		The filter type
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewFilterType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec ,
											   ATMLIB_MPL_CAT_FILTER_TYPE		filter );
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set the sort type for a view specification.
    @brief [in] view_spec	The view spec handle
    @brief [in] sort		The sort type
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewSortType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec ,
											 ATMLIB_MPL_CAT_SORT_TYPE			sort );
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Create a new view.
    @brief [in] view_spec	The view specification ( filter type, sort type)
    @brief [out] view		The view handle  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_NewView(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec ,
									 ATMLIB_MPL_CAT_VIEW_HANDLE		 *view);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Free a new view.
    @brief [in] view		The view handle  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeView(ATMLIB_MPL_CAT_VIEW_HANDLE	view);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Create a new select specification(empty).
    @brief [out] select_spec 
	@brief [in] select_type		The predefined select type
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateSelectSpec (ATMLIB_MPL_CAT_SELECT_TYPE	  select_type,
											   ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE *select_spec);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Free a select specification
    @brief [in] select_spec	The select spec handle
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeSelectSpec(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Adss a parameter to the select specification
    @brief [in] hSelectSpec	The select spec handle
    @brief [in] eProperty	The property, which aplies a specific selection rule
    @brief [in] eComparison	The compare operation type
    @brief [in] nValue		The value, to compare the property
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectParam(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
											ATMLIB_MPL_CAT_PROP				  prop,
											ATMLIB_MPL_CAT_COMPARISON		  comparison,
											uint32_t						  value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Adss a callback function, which can be applied to allow additional 
				filtering for any record in the DB
    @brief [in] hSelectSpec	The select spec handle
    @brief [in] pSelectCallBack	The select callback, which will apply additional 
				filtering to every specific row in the view
    @brief [in] value_list	The value list, containing set of the properties, 
				which should be supplied to the user function
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectUserFunction(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
												   ATMLIB_MPL_CAT_SELECT_USER_FUNC	 select_user_func,
												   uint32_t							 user_data,
												   ATMLIB_MPL_CAT_VIEW_VALUE_LIST	 value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @brief [out] num_of_instances_in_db		number of instances entries in DB 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbInstanceEntries(int *num_of_instances_in_db);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbIntegrity(bool *is_valid);
/*===========================================================================*/
 
/*===========================================================================*/
/** @brief   Begin a Transaction of a certain object
    @brief [in] client_id		Identify from with client the action executed 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_BeginTransaction(ATMLIB_MPL_CAT_CLIENT_ID	 client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Commit an open transaction.
    @brief [in] client_id		Identify from with client the action executed 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Commit(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Roll Back all the changes from the current transaction.
    @brief [in] client_id		Identify from with client the action executed 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_RollBack(ATMLIB_MPL_CAT_CLIENT_ID	  client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Adds a new row to an object(table).
    @brief [in] client_id		Identify from with client the action executed 
    @brief [in] object_type		The type of the object to be inserted  
    @brief [in] value_list		The values to be inserted.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Insert(ATMLIB_MPL_CAT_CLIENT_ID		client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE		object_type,
									 ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Updates an individual row in an object(table).
    @brief [in] client_id		Identify from with client the action executed 
    @brief [in] object_type			The type of the object to be updated  
	@brief [in] select_handle				The update criteria.
    @brief [in, out] value_list		The values to be updated.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
			ATMLIB_MPL_CAT_STATUS_NOT_FOUND if no row whas update
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Update(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle,
									 ATMLIB_MPL_CAT_VIEW_VALUE_LIST		value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Delete an individual row from an object(table).
    @brief [in] client_id		Identify from with client the action executed 
    @brief [in] object_type		The type of the object to be updated  
    @brief [in] hSelect			Deletion criteria.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Delete(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Delete an individual row from an object(table).
    @brief [in] client_id		Identify from with client the action executed 
    @brief [in] object_type		The type of the object to be updated  
    @brief [out] number_of_rows	Number of records in the table.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Count(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 uint32_t                           *number_of_rows);
/*===========================================================================*/

/*===========================================================================*/
/** @brief    Retrieves all the properties for the items in the view.
    @brief [in] client_id		Identify from with client the action executed 
    @brief [in] view				The view on the catalogue.
    @brief [in] hSelect				The select criteria.
    @brief [out] select_results		Storage for the values retrieved. 
										The storage is internally allocated, 
										where the responsibility to release it when no longer needed is upon the client.
										The client should release the storage by calling ATMLIB_MPL_CAT_SResultsFree()
										if and only if the function returns status error ok.
										For emphasis, freeing the storage is required even if the returns status
										is ATMLIB_MPL_CAT_STATUS_NOT_FOUND.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
			ATMLIB_MPL_CAT_STATUS_NOT_FOUND there no results
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Select(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									ATMLIB_MPL_CAT_VIEW_HANDLE			view,
									ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle,
									ATMLIB_MPL_CAT_SELECT_RESULTS		*select_results);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Free a select results.
    @brief [in] value_list			The value List.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsFree(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get the next row.
    @brief [in] value_list			The value List.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
		ATMLIB_MPL_CAT_STATUS_END_OF_LIST - if there is no more rows
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsNextRow(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get a numeric (unsigned long) property from a select results.
    @brief [in] select_results		The select results.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [out] value				The pointer to the value to return.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetLong(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  uint32_t						*value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get a numeric (signed long) property from a select results.
    @brief [in] select_results		The select results.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [out] value				The pointer to the value to return.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetSignedLong(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  int32_t						*value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get a numeric (unsigned short) property from a select results.
    @brief [in] select_results		The select results.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [out] value				The pointer to the value to return.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetShort(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  uint16_t						*value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get a numeric (char) property from a select results.
    @brief [in] select_results		The select results.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [out] value				The pointer to the value to return.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetChar(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											 ATMLIB_MPL_CAT_PROP			prop,
											 uint8_t						*value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Get a boolean property from a select results.
    @brief [in] select_results		The select results.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [out] value				The pointer to the value to return.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetBool(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											 ATMLIB_MPL_CAT_PROP			prop,
											 bool							*value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Create a new Value List for an object.
    @brief [in] object_type				The object type.
    @brief [out] value_list			A pointer to a valueList.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE		object_type ,
									   ATMLIB_MPL_CAT_VIEW_VALUE_LIST	*value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Free a ValueList.
    @brief [in] value_list			The value List.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistFree(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set a numeric (unsigned long) property in a value List.
    @brief [in] value_list			The value List.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [in] value				The long value to set.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetLong(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  uint32_t							value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set a numeric (unsigned short) property in a value List.
    @brief [in] value_list			The value List.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [in] value				The short value to set.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetShort(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										   ATMLIB_MPL_CAT_PROP				prop,
										   uint16_t							value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set a numeric (char) property in a value List.
    @brief [in] value_list			The value List.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [in] value				The char value to set.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetChar(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  uint8_t							value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set a boolean property in a value List.
    @brief [in] value_list			The value List.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [in] value				The bool value to set.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetBool(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  bool								value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Set a operand on a property in a value List. Work only for update
    @brief [in] value_list			The value List.
    @brief [in] prop				The Property (#ATMLIB_MPL_CAT_PROP) to return.
    @brief [in] operand			The operand to set.
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetOperand(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
											 ATMLIB_MPL_CAT_PROP			prop,
											 ATMLIB_MPL_CAT_OPERAND			operand);
/*===========================================================================*/


#endif      /* _ATMLIB_MPL_CAT_H_ */

