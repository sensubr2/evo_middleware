/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_signup.h
 *  \brief LPS Signup module.
 *
 *  Internal interfaces to LPS signup module
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_SIGNUP_H_
#define _LPS_SIGNUP_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
/*
 * Maximum number of possible sign-up
 */

/* A name for the new sign up list - for debug purposes only as */
#define SIGNUP_LIST_HANDLE_NAME "ENGINE_SIGNUP_LIST_SERIES_HANDLE"

#define SIGNUP_LIST_PUSH_HANDLE_NAME "ENGINE_SIGNUP_LIST_PUSH_HANDLE"

#define XSIGNUP_READY (0)

#define XSIGNUP_READY_ACTION_PENDING (W_XSIGNUP_NOT_READY_YET)

#ifdef FEATURE_XPUSH
#define EPGE_MAX_NUM_SIGNUP ((EPGE_MAX_NUM_COLLECTION_SIGNUP > EPGE_MAX_NUM_PUSH_SIGNUP) ? EPGE_MAX_NUM_COLLECTION_SIGNUP : EPGE_MAX_NUM_PUSH_SIGNUP)
#else
#define EPGE_MAX_NUM_SIGNUP (EPGE_MAX_NUM_COLLECTION_SIGNUP)
#endif

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
/*************************************************************************/
/* Function:     LPSSIGNUP_ExtractGroupName                              */
/*                                                                       */
/* Description:  extract the series name from the given string           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                _in_ XSTRING event_name_string,                        */
/*              _in_ XSTRING copy_default_group_name                     */
/*              _out_ XSTRING signup_name                                */

/*************************************************************************/

XSTATUS LPSSIGNUP_ExtractGroupName(_in_ XSTRING event_name_string,
                                   _in_ XBOOL copy_default_group_name,
                                   _out_ XSTRING signup_name);

/*************************************************************************/
/* Function:     LPSSIGNUP_ExtractEventName                              */
/*                                                                       */
/* Description:  extract the event name from the given string           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                _in_ XSTRING event_name_string,                        */
/*              _out_ XSTRING event_name                                 */
/*************************************************************************/

XSTATUS LPSSIGNUP_ExtractEventName(XUCHAR* event_name_string,
                                   XUCHAR* event_name);

/*************************************************************************/
/* Function:     LPSSIGNUP_ExtractEventChapterNumber                    */
/*                                                                       */
/* Description:  extract the chapter number from the given string           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                _in_ XSTRING event_name_string,                        */
/*              _out_ XSTRING chapter_number                             */
/*************************************************************************/

XSTATUS LPSSIGNUP_ExtractEventChapterNumber(XUCHAR* event_name_string,
                                            XUCHAR* chapter_number);

/*************************************************************************/
/* Function:     LPSSIGNUP_GetFilterSignupListHandle                     */
/*                                                                       */
/* Description:  Get the filtered sign up list handle according to the   */
/*               collection type                                         */
/*                                                                       */
/* Returns:                                                              */
/*              XSIGNUP_LIST_HANDLE - On successful get,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XTV_COLLECTION_TYPE collection_type,                */
/*              _out_ XSIGNUP_ID *signup_id                              */
/*                                                                       */
/*************************************************************************/
XSIGNUP_LIST_HANDLE
    LPSSIGNUP_GetFilterSignupListHandle(_in_ XTV_COLLECTION_TYPE collection_type);


/*************************************************************************/
/* Function:     LPSSIGNUP_ExtractCollectionType                         */
/*                                                                       */
/* Description:  Extracts the CollectionType                             */
/*                                                                       */
/* Returns:                                                              */
/*              XTV_COLLECTION_TYPE returns the collection type          */
/*                                                                       */
/* Parameters:                                                           */
/*             _in_ XULONG  *signup_prop_type                            */
/*                                                                       */
/*************************************************************************/

XTV_COLLECTION_TYPE
    LPSSIGNUP_ExtractCollectionType( _in_ XULONG* signup_prop_type);


/*************************************************************************/
/* Function:     LPSSIGNUP_GetCleanPrioritizerSignupListHandle           */
/*                                                                       */
/* Description:  Delete all temporarily items from signup list           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSIGNUP_LIST_HANDLE - On successful get,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                                                                       */
/*************************************************************************/
XSIGNUP_LIST_HANDLE
    LPSSIGNUP_GetCleanPrioritizerSignupListHandle(void);


/*************************************************************************/
/* Function:     LPSSIGNUP_Init                                          */
/*                                                                       */
/* Description:  Initialize the sign up process and opens a sign up list */
/*               handle                                                  */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful init,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                                                                       */
/*************************************************************************/
XSTATUS
    LPSSIGNUP_Init(void);

/*************************************************************************/
/* Function:     LPSSIGNUP_DeInit                                        */
/*                                                                       */
/* Description:  Close the sign up handle list                           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful closing,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*                                                                       */
/*************************************************************************/
XSTATUS
    LPSSIGNUP_DeInit(void);
/*************************************************************************/
/* Function:     LPSSIGNUP_Handler                                       */
/*                                                                       */
/* Description:  Once application task gets the notification from XSIGNUP*/
/*               that signup DB is ready, we internally post an event to */
/*               us to handle this event. This is to avoid process       */
/*               appengine code in XTV task context                      */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XULONG event,                                       */
/*              _out_ void *payload                                      */
/*                                                                       */
/*************************************************************************/
STATUS LPSSIGNUP_Handler(_in_ void *payload, _in_ BOOLEAN is_propagate);

/* Basic catalog view operations */
/*********************************************************************/
/* Function: LPSSIGNUP_LockXSignupDB                                 */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    LPSSIGNUP_LockXSignupDB(_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*********************************************************************/
/* Function: LPSSIGNUP_UNLockXSignupDB                               */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    LPSSIGNUP_UNLockXSignupDB(_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*************************************************************************/
/* Function:     LPSSIGNUP_GetCrid                                       */
/*                                                                       */
/* Description:  Get the collection crid                                 */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_    XSIGNUP_HANDLE          *signup_handle,          */
/*              _in_    XTV_COLLECTION_TYPE     collection_type          */
/*              _out_   XSTRING                 crid                     */
/*                                                                       */
/*************************************************************************/
XSTATUS
    LPSSIGNUP_GetCrid(XSIGNUP_HANDLE *signup_handle, _in_ XTV_COLLECTION_TYPE   collection_type, _out_ XSTRING crid);

/*************************************************************************/
/* Function:     LPSSIGNUP_Delete                                    */
/*                                                                       */
/* Description:   deletes the sigup                                      */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful delete,               */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_    XTV_COLLECTION_TYPE         collection_type,     */
/*              _in_    XSIGNUP_HANDLE                  signup_handle    */
/*              _in_    XTV_EVENT_CANCEL_OPTION     cancel_option        */
/*                                                                       */
/*************************************************************************/

XSTATUS
    LPSSIGNUP_Delete(_in_ XTV_COLLECTION_TYPE collection_type , _in_ XSIGNUP_HANDLE signup_handle, _in_ XTV_EVENT_CANCEL_OPTION cancel_option);


/*************************************************************************/
/* Function:     LPSSIGNUP_GetSignupHandleFromGroupId                    */
/*                                                                       */
/* Description:   get the signup handle from the group ID                */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful delete,               */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_    XTV_COLLECTION_TYPE         collection_type,     */
/*              _in_    group_id        group id for which signup is     */
/*                          required                                     */
/*              _out_   XSIGNUP_HANDLE                  signup_handle    */
/*                                                                       */
/*************************************************************************/

XSTATUS
    LPSSIGNUP_GetSignupHandleFromGroupId(_in_ XTV_COLLECTION_TYPE collection_type,
        _in_ ULONG group_id, _out_ XSIGNUP_HANDLE *signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_IsSignupFound                                     */
/*                                                                       */
/* Description: Check if the given signup id already in Signup DBs of    */
/*              XPUSH & Remaining All                                    */
/*                                                                       */
/* Returns: XTRUE if found else XFALSE                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_ID signup_id                                     */
/*              _out_ XTV_COLLECTION_TYPE *collection_type               */
/*                                                                       */
/*************************************************************************/
XBOOL LPSSIGNUP_IsSignupFound(_in_ XSIGNUP_ID signup_id,
                              _out_ XTV_COLLECTION_TYPE *collection_type);

#ifdef FEATURE_PPVR_SUPPORT
/*************************************************************************/
/* Function: LPSSIGNUP_GetNumItems                                       */
/*                                                                       */
/* Description: getting signup list from Signup DB                       */
/*                                                                       */
/* Returns: XSATAUS                                                      */
/*                                                                       */
/* Parameters:                                                           */
/*              _out_ ULONG *num_of_signup                               */
/*                                                                       */
/*************************************************************************/
XSTATUS  LPSSIGNUP_GetNumItems(_in_ XTV_COLLECTION_TYPE coll_type,
                                _out_ ULONG *num_of_signup);
#else
/*************************************************************************/
/* Function: LPSSIGNUP_GetNumItems                                       */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_GetNumItems                 */
/*                                                                       */
/* Returns: XTRUE if found else XFALSE                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _out_ ULONG *num_of_signup                               */
/*                                                                       */
/*************************************************************************/
XSTATUS  LPSSIGNUP_GetNumItems(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                               _out_ ULONG *num_of_signup);
#endif
/*************************************************************************/
/* Function: LPSSIGNUP_GetPropString                                     */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_GetPropString               */
/*                                                                       */
/* Returns:                                                              */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   XSTRING                     series_name          */
/*                                                                       */
/*************************************************************************/
XSTATUS  LPSSIGNUP_GetPropString(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                 _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ E_EXT_XSIGNUP_PROP signup_property,
                                 _out_ XSTRING series_name);

/*************************************************************************/
/* Function: LPSSIGNUP_SetPropString                                     */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_SetPropString               */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful retrieval                         */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   XSTRING                     series_name          */
/*                                                                       */
/*************************************************************************/
XSTATUS  LPSSIGNUP_SetPropString(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                 _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ E_EXT_XSIGNUP_PROP signup_property,
                                 _in_ XSTRING series_name);

/*************************************************************************/
/* Function: LPSSIGNUP_GetPropNumber                                     */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_GetPropNumber               */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful retrieval                         */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   XULONG                      *value               */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_GetPropNumber(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                _in_ E_EXT_XSIGNUP_PROP signup_property,
                                _out_ XULONG *value);

/*************************************************************************/
/* Function: LPSSIGNUP_SetPropNumber                                     */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_SetPropNumber               */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   XULONG                      value                */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_SetPropNumber(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                _in_ E_EXT_XSIGNUP_PROP signup_property,
                                _in_ XULONG value);

/*************************************************************************/
/* Function: LPSSIGNUP_SetPropBool                                       */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_SetPropBool                 */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   XBOOL                       value                */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_SetPropBool(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                              _in_ XSIGNUP_HANDLE signup_handle,
                              _in_ E_EXT_XSIGNUP_PROP signup_property,
                              _in_ XBOOL value);

/*************************************************************************/
/* Function: LPSSIGNUP_GetPropBool                                       */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_GetPropBool                 */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    E_EXT_XSIGNUP_PROP          signup_property      */
/*              _out_   &XBOOL                       value               */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_GetPropBool(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                              _in_ XSIGNUP_HANDLE signup_handle,
                              _in_ E_EXT_XSIGNUP_PROP signup_property,
                              _out_ XBOOL* value);
/*************************************************************************/
/* Function: LPSSIGNUP_FilterSortType                                    */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FilterSortType              */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    ULONG                         filter_type        */
/*              _in_    XSIGNUP_SORT_FUNC_TYPE        sort_type          */
/*************************************************************************/
XSTATUS LPSSIGNUP_FilterSortType(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                 _in_ ULONG filter_type,
                                 _in_ XSIGNUP_SORT_FUNC_TYPE sort_type);

/*************************************************************************/
/* Function: LPSSIGNUP_FindById                                          */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FindById                    */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_ID              signup_id                */
/*              _out_   XSIGNUP_HANDLE          *signup_handle           */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_FindById(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                           _in_ XSIGNUP_ID signup_id,
                           _out_ XSIGNUP_HANDLE *signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_FindByCrid                                        */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FindByCrid                  */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _out_   XSIGNUP_HANDLE              *signup_handle       */
/*              _out_   XPUSH_CRID                  *xpush_crid          */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_FindByCrid(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                             _out_ XSIGNUP_HANDLE *signup_handle,
                             _out_ XPUSH_CRID *xpush_crid);

/*************************************************************************/
/* Function: LPSSIGNUP_FindNext                                          */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FindNext                    */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE  signup_handle                    */
/*              _out_   XSIGNUP_HANDLE  *new_signup_handle               */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_FindNext(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                           _in_ XSIGNUP_HANDLE signup_handle,
                           _out_ XSIGNUP_HANDLE *new_signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_FindFirst                                         */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FindFirst                   */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _out_   XSIGNUP_HANDLE *signup_handle                    */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_FindFirst(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                            _out_ XSIGNUP_HANDLE *signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_CommitDeleteItem                                  */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_CommitDeleteItem            */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE         xsignup_list_handle          */
/*              _in_    XSIGNUP_HANDLE      signup_handle                */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_CommitDeleteItem(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_CommitDeleteItemEx                                */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_CommitDeleteItemEx          */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE         xsignup_list_handle          */
/*              _in_    XSIGNUP_HANDLE      signup_handle                */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_CommitDeleteItemEx(_in_ LOCATOR *event_locator,
                                    _in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                    _in_ XCHAR * xbuffer_str,
                                    _in_ E_XSIGNUP_DELETION_ACTION signup_del_type,
                                    _in_ XBOOL is_explicit);

/*************************************************************************/
/* Function: LPSSIGNUP_Add                                               */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_Add                         */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_out_    XPUSH_CRID              *crid                */
/*              _out_       XSIGNUP_HANDLE          *signup_handle       */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_Add(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                      _in_out_ XPUSH_CRID *crid,
                      _out_ XSIGNUP_HANDLE *signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_StartProcess                                      */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_StartProcess                */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_StartProcess(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                               _in_ XSIGNUP_HANDLE signup_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_FinishProcess                                     */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_FinishProcess               */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XSIGNUP_HANDLE              signup_handle        */
/*              _in_    XBOOL                       val                  */
/*************************************************************************/
XSTATUS LPSSIGNUP_FinishProcess(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                _in_ XBOOL val);

/*************************************************************************/
/* Function: LPSSIGNUP_OverrideBooking                                   */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_OverrideBooking             */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XCATHANDLE              cat_handle               */
/*              _in_    XSIGNUP_HANDLE          signup_handle            */
/*              _in_    XPROGHANDLE             prog_handle              */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_OverrideBooking(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                  _in_ XCATHANDLE cat_handle,
                                  _in_ XSIGNUP_HANDLE signup_handle,
                                  _in_ XPROGHANDLE prog_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_PropagateProperty                                 */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_PropagateProperty           */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_    XCATHANDLE              cat_handle               */
/*              _in_    XSIGNUP_HANDLE          signup_handle            */
/*              _in_    E_EXT_XSIGNUP_PROP      prop_num                 */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_PropagateProperty(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                    _in_ XCATHANDLE cat_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle,
                                    _in_ E_EXT_XSIGNUP_PROP  prop_num);

/*************************************************************************/
/* Function: LPSSIGNUP_PropagatePropertyEx                                 */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_PropagatePropertyEx           */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_LIST_HANDLE xsignup_list_handle                  */
/*              _in_ XCHAR *handle_buffer               				 */
/*              _in_  XCHAR *prop_name_value            				 */
/*              _in_ XBOOL consider_explicit_bookings               	 */
/*              _in_ XUSHORT typeof_events                               */
/*                                                                       */
/*************************************************************************/

XSTATUS LPSSIGNUP_PropagatePropertyEx(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
									  _in_ XCHAR *handle_buffer,
				                      _in_  XCHAR *prop_name_value,
				                      _in_ XBOOL consider_explicit_bookings,
						      		  _in_ XUSHORT typeof_events);

/*************************************************************************/
/* Function: LPSSIGNUP_Open                                              */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_Open                        */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_    XSTRING             list_handle_name             */
/*              _out_   XSIGNUP_LIST_HANDLE         *xsignup_list_handle */
/*************************************************************************/
XSTATUS LPSSIGNUP_Open(_in_ XSTRING list_handle_name,
                       _out_ XSIGNUP_LIST_HANDLE *xsignup_list_handle);

/*************************************************************************/
/* Function: LPSSIGNUP_Close                                             */
/*                                                                       */
/* Description: Wrapper function for XSIGNUP_Close                       */
/*                                                                       */
/* Returns: XSTATUS_OK - On successful                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_LIST_HANDL     xsignup_list_handle          */
/*                                                                       */
/*************************************************************************/
XSTATUS LPSSIGNUP_Close(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle);

XSTATUS LPSSIGNUP_GetXEventLoc(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                     _in_ XSIGNUP_HANDLE signup_handle, _out_ XLOCATOR_EVENT * service_ref);
/*************************************************************************/
/* Function: LPSSIGNUP_InitGlobals                                       */
/*                                                                       */
/* Description: Function to initialize the delimiters                    */
/*                                                                       */
/* Returns: OK                                                           */
/*                                                                       */
/* Parameters:  void                                                     */
/*                                              ,                        */
/*************************************************************************/
STATUS LPSSIGNUP_InitGlobals(void);

#ifdef FEATURE_SYNC_AND_GO
/****************************************************************************/
/* Function: LPSSIGNUP_AddTranscode                                         */
/*                                                                          */
/* Description:                                                             */
/*  Add the given profiles to the transcode signup.Also signup itself       */
/*  marked as transcode, if it is already not marked as transcode signup.   */
/*                                                                          */
/* Returns:                                                                 */
/*  XSTATUS_OK                : If successful completion                    */
/*  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid              */
/*  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid                   */
/*  W_XSIGNUP_ALREADY_DELETED : sign up is already deleted                  */
/*  E_XSIGNUP_ILLEGAL_PROFILE : Illegal profile ID is received.             */
/*  W_XSIGNUP_SIGNUP_EXIST    : Given profile is already added              */
/*  W_XSIGNUP_OVER_SIZE       : Max number profiles are already added.      */
/*  XSTATUS_ERROR             : If other error occured                      */
/*                                                                          */
/* Parameters :                                                             */
/*  signup_list_handle  :_in_ Signup list handle of client                  */
/*  signup_handle       :_in_ Handle of the signup to mark as transcode     */
/*  transcode_profileIDs:_in_ Array of profileIds to book for transcode     */
/*  no_of_profiles      :_in_ Number of profiles                            */
/*  action              :_in_ Future use:                                   */
/*                            1) Book only future events for transcode      */
/*                            2) Book future and past recorded events       */
/*                                     also for transcode                   */
/****************************************************************************/
XSTATUS LPSSIGNUP_AddTranscode ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                 _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ XULONG* transcode_profileIDs,
                                 _in_ XUSHORT no_of_profiles,
                                 _in_ E_XSIGNUP_ADD_ACTION action);

/****************************************************************************/
/* Function: LPSSIGNUP_DeleteTranscode                                      */
/*                                                                          */
/* Description:                                                             */
/*  Delete the given profies from the transcode signup and transcode signup.*/
/*                                                                          */
/*                                                                          */
/* Returns:                                                                 */
/*  XSTATUS_OK                : If successful completion                    */
/*  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid              */
/*  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid                   */
/*  W_XSIGNUP_ALREADY_DELETED : sign up is already deleted                  */
/*  E_XSIGNUP_ILLEGAL_PROFILE : Illegal profile ID is received.             */
/*  W_XSIGNUP_NO_ITEM         : Given Profile does not exist in signup      */
/*  XSTATUS_ERROR             : If other error occured                      */
/*                                                                          */
/* Parameters :                                                             */
/*  signup_list_handle  :_in_ Signup list handle of client                  */
/*  signup_handle       :_in_ Handle of the signup                          */
/*  transcode_profileIDs:_in_ Array of profileIds to delete                 */
/*  no_of_profiles      :_in_ Number of profiles                            */
/*                                                                          */
/****************************************************************************/
XSTATUS LPSSIGNUP_DeleteTranscode ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle,
                                    _in_ XULONG* transcode_profileIDs,
                                    _in_ XUSHORT no_of_profiles);

/****************************************************************************/
/* Function: LPSSIGNUP_GetTranscodeProfiles                                 */
/*                                                                          */
/* Description:                                                             */
/*             Get the transcode profiles booked for given signup.          */
/*                                                                          */
/*                                                                          */
/* Returns:                                                                 */
/*  XSTATUS_OK                : If successful completion                    */
/*  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid              */
/*  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid                   */
/*  XSTATUS_ERROR             : If other error occured                      */
/*                                                                          */
/* Parameters :                                                             */
/*  signup_list_handle  :_in_ Signup list handle of client                  */
/*  signup_handle       :_in_ Handle of the signup                          */
/*  transcode_profileIDs:_out_ The transcode profileIds of signup           */
/*  no_of_profiles      :_out_ Number of profiles                           */
/*                                                                          */
/****************************************************************************/
XSTATUS LPSSIGNUP_GetTranscodeProfiles (_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle,
                                        _out_ XULONG* transcode_profileIDs,
                                        _out_ XUSHORT* no_of_profiles);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

/****************************************************************************/
/* Function: LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags                   */
/*                                                                          */
/* Description:                                                             */
/*             Verifies if series transcode exists and set delete flag      */
/*                                                                          */
/*                                                                          */
/* Returns:                                                                 */
/*  XSTATUS_OK                     : If successful completion               */
/*  XCATALOG_WARN_DIDNT_FIND_BY_ID : If trans_signup_id doesnt exists       */
/*  XSTATUS_ERROR                  : If other error occured                 */
/*                                                                          */
/* Parameters :                                                             */
/*  trans_signup_id  :_in_ Series Transcode.signup id                       */
/*  cancel_option    :_out_ Delete policy for series transcode deletion     */
/*                                                                          */
/****************************************************************************/
XSTATUS LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags(
                        _in_ ULONG trans_signup_id,
                        _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option);

#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#endif /* FEATURE_SYNC_AND_GO */

/* Get the total active signups in the Series/Manual(User Quota) signup list handle. */
XSTATUS LPSSIGNUP_GetNumberOfActiveSignups(_out_ XULONG *total_active_signups);
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
XSTATUS LPSSIGNUP_GetNumberOfCSRActiveSignups(_out_ XULONG *total_active_signups);
#endif
XSTATUS LPSSIGNUP_GetSignUpDBState(void);

XSTATUS LPSSIGNUP_GetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
                    _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle);

/************************************************************************************/
/* Function:    LPSSIGNUP_IsPushService                                             */
/*                                                                                  */
/* Description: Is event part of XPUSH service.                                     */
/*                                                                                  */
/* Returns:     XBOOL   - XTRUE, if event belongs to XPUSH service                  */
/*                      - XFALSE, if event does not belong to XPUSH service.        */
/*                                                                                  */
/* Parameters:  event_locator   - DVB event locator                                 */
/************************************************************************************/
XBOOL LPSSIGNUP_IsPushService(LOCATOR* event_locator);

#endif /* _LPS_SIGNUP_H_ */

