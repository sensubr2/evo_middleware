/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvrtag.h
 *  \brief DVR Tag
 *
 *
 *
 *  \author pranayj
 *  $Revision:   1.0  $$Date:   Sep 11 2012 17:33:00  $
 *
 */

#ifndef _DVR_TAG_H_
#define _DVR_TAG_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
/*****************************************************************************/
/* XTAG functions section */
/** @addtogroup x37_xtag_operations  */
/* @{ */

/*===========================================================================*/
/** @brief Opens a new XTAG view.
    @param[out] xtag_view_handle  The handle for the new tag view.
    @param[in] app_name  The name for the new xtag (used for debug purposes only). {SIZENULL SIZECONST(256)}
    @param[in] filter_type  Filter type for the view XTAG_FILTER_FUNC_TYPE
    @param[in] sort_type  sort type of the view XTAG_SORT_FUNC_TYPE
    @return #XSTATUS_OK             Upon successful completion.
    @return #XTAG_ERR_NOT_READY_YET error value if xtag is not initialised.
    @return #XTAG_ERR_MAX_VIEWS error value if maximum nuber of views is reached.
    @see XTAG_Close()
*/

XSTATUS DVR_TAG_Open( _out_ XTAG_VIEW_HANDLE *tag_view_handle, _in_ XSTRING app_name,
                                           _in_ XTAG_FILTER_FUNC_TYPE filter_type,
                                           _in_ XTAG_SORT_FUNC_TYPE sort_type);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a SHORT property for the specified program handle.
@param[in] tag_view_handle    The handle for the xtag.   {HANDLE}
@param[in] tag_handle   The handle for the item to be updated.
@param[in] prop      The property to set.
@param[in] propval           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_SetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XUSHORT propval);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a short property for the specified program.
@param[in] tag_handle    The handle for the xtag. {HANDLE}
@param[in] tag_handle   The handle for the tag.
@param[in] prop      The property to get.
@param[out] propval         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XUSHORT *propval _out_);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a LONG property for the specified program handle.
@param[in] tag_view_handle    The handle for the xtag.   {HANDLE}
@param[in] tag_handle   The handle for the item to be updated.
@param[in] prop      The property to set.
@param[in] propval           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_SetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XULONG propval);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a LONG property for the specified program.
@param[in] tag_handle    The handle for the xtag. {HANDLE}
@param[in] tag_handle   The handle for the tag.
@param[in] prop      The property to get.
@param[out] propval         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XULONG *propval _out_);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a Boolean property for the tag handle specified.
    @param[in] tag_view_handle    The handle for the xtag.  {HANDLE}
    @param[in] tag_handle   The handle for the item to be updated.
    @param[in] prop      The property to set.
    @param[in] propval           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

*/
XSTATUS DVR_TAG_SetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XBOOL propval);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a Boolean property for the specified xtag.
    @param[in] tag_view_handle    The handle for the xtag  {HANDLE}
    @param[in] tag_handle   The handle for the tag
    @param[in] prop            The property to get.
    @param[out] propval         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XBOOL *propval _out_);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a null-terminated string property for the specified tag handle.
    @param[in] tag_view_handle    The handle for the xtag.  {HANDLE}
    @param[in] tag_handle   The handle for the item to be updated.
    @param[in] prop      The property to set.
    @param[in] str           The new data for that property (the maximum length  depends on the property). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_SetPropString (_in_ XTAG_VIEW_HANDLE     tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XSTRING str);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a null-terminated string property for the specified tag.
    @param[in] tag_view_handle    The handle for the xtag  {HANDLE}
    @param[in] tag_handle   The handle for the tag
    @param[in] prop      The property to get.
    @param[in] str           The string contained in the property (max length depends on the property) {SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetPropString (_in_ XTAG_VIEW_HANDLE     tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XSTRING str);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a data property for the specified tag handle.
    @param[in] tag_view_handle    The handle for the xtag.   {HANDLE}
    @param[in] tag_handle   The handle for the item to be updated.
    @param[in] prop      The property to set.
    @param[in,out] pVal     The new data for that property.
                         The length field of the XDATA* parameter that is passed in is the length of pData -> data,
                         it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_SetPropData (_in_  XTAG_VIEW_HANDLE    tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _in_ XDATA *pVal);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the specified tag.
    @param[in] tag_view_handle    The handle for the xtag   {HANDLE}
    @param[in] tag_handle   The handle for the tag
    @param[in] prop      The property to get.
    @param[in,out] pVal     The current data for that property.
                          The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
                         allocated by the caller and should not exceed the maximum length of the property.
                          The value returned is the maximum length of the property and not the length of the actual content.
                        XTAG is responsible for not using more than the available
                        space as specified by that field.
   @return #XSTATUS_OK             Upon successful completion.
   @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetPropData (_in_  XTAG_VIEW_HANDLE    tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _out_ XDATA *pVal);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of entries in the given XTAG view.
    @param[in] tag_view_handle       The handle for the xtag  {HANDLE}
    @param[out] pNum     The number of entries in the given xtag.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_GetNumItems (_in_  XTAG_VIEW_HANDLE    tag_view_handle,_out_ XUSHORT *pNum);

/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an item at a given index in the xtag handle.
    @param[in] tag_view_handle        The handle for the xtag. {HANDLE}
    @param[in] indx             The index of the item in this xtag handle.
    @param[out] tag_handle     The handle for the item at the given 'index'.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/

XSTATUS DVR_TAG_GetItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XUSHORT indx,_out_ XTAG_TAG_HANDLE *tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a xtag view .
    @param[in] tag_view_handle       The handle for the xtag. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_Close(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief To create a new tag. returns tag handle
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @param[out] tag_handle            Handle to Xtag new tag created
    @return #XSTATUS_OK             Upon successful completion.
    @return #XTAG_ERR_DB_FULL  error value if maximum tags are created. MAX value is 64
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_AddItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _out_ XTAG_TAG_HANDLE *tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This API checks wether the particular event is associated
            with the folder specified
    @param[in] cat_handle : The handle for the catalog view. {HANDLE}
    @param[in] prog_handle : The program handle to check event is associated
    @param[in] tag_handle : Handle to tag, to check event is associated with it
    @param[out] has_locked_event : returns XTRUE if event is associated with the tag
                                   or XFALSE if th event is not associated.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.
*/

XSTATUS DVR_TAG_IsEventAssociated(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *is_associated);
/*===========================================================================*/

/*===========================================================================*/
/** @brief This associates particular event with the tag specified
    @param[in] tag_handle        The taghandle to which event to be associated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle    The handle to the event which needs to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_TagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This associates group of events to a particular tag
    @param[in] tag_handle        The taghandle to which event to be associated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle    Pointer to array of program handle which needs to be associated
    @param[in] NoOfEntries number of programs (events) to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_TagSelectedEvents(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE *prog_handle,_in_  XULONG NoOfEntries);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This locks the TAG view.
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_Lock(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This unloks the TAG view.
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_Unlock(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This API returns wether Tag has locked events inside it
      @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
      @param[in] tag_handle            Handle to tag in which number of events to be checked
      @param[out] has_locked_event  returns XTRUE if locked events are present or XFALSE if there are no locked events
      @return #XSTATUS_OK             Upon successful completion.
      @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_HasLockEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *has_locked_event);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This API delets the TAG and events inside it with the criteria specified
      @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
      @param[in] tag_handle            Handle to tag which needs to be deleted
      @param[in] delete_strategy  enum with strategy specified XTAG_DELETION_STRATEGY.
                     E_XTAG_DELETION_STRATEGY_ALL deletes all the events and tag
                     E_XTAG_DELETION_STRATEGY_UNLOCKED delaetes only ulocked events inside the tag not the tag
      @return #XSTATUS_OK             Upon successful completion.
      @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_DeleteItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ XTAG_DELETION_STRATEGY delete_strategy);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This disassociates particular event with the tag specified
    @param[in] tag_handle        The taghandle to which event to be disassociated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle    The handle to the event which needs to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_UntagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This disassociates all events belonging to tag specified
    @param[in] tag_view_handle        The taghandle to which event to be associated
    @param[in] tag_view_handle          The handle for the xtag view. {HANDLE}
    @param[in] tag_handle             Handle to tag, where all events associated with it is removed
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_UnTagAllEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This sets filter and sort type for particular tag view specied
    @param[in] tag_view_handle          The handle for the xtag view. {HANDLE}
    @param[in] filter_type    fileter type XTAG_FILTER_FUNC_TYPE
    @param[in] sort_type   sort type XTAG_SORT_FUNC_TYPE
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_TAG_FilterSortType(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_FILTER_FUNC_TYPE filter_type, _in_ XTAG_SORT_FUNC_TYPE sort_type);
/*==========================================================================*/

/* @} */

#endif /* _DVR_TAG_H_ */

