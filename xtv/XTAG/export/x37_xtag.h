/*****************************************************************************\
Copyright (c) NDS Limited 2012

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
 \Purpose: Xtag part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_XTAG_H_
#define _X37_XTAG_H_

/******************************************************************************\
  Include files
\******************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/******************************************************************************\
  Definitions
\******************************************************************************/
typedef void    *XTAG_VIEW_HANDLE;
typedef XUSHORT XTAG_TAG_HANDLE;

#define XTAG_VIEW_HANDLE_ILLEGAL       ((XTAG_VIEW_HANDLE) 0) /*!< @brief illegal tag handle value */
#define XTAG_TAG_HANDLE_ILLEGAL   ((XTAG_TAG_HANDLE) 0xFFFFFFFF)  /*!< @brief illegal program handle value */
#define XTAG_MAX_TAGS 64		/*!< @brief Maximum tags supported*/
#define XTAG_MAX_TAG_NAME_LENGTH 64		/*!< @brief MAximum number of characters supported	*/
#define XTAG_TAG_ILLEGAL_ID (0)

/* XTAG error codes */
#define XTAG_ERR_MAX_VIEWS X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_LIST_FULL,"exceeding maximum views")	/*!< @brief error code exceeding maximum views */
#define XTAG_ERR_INVALID_VIEW_HANDLE X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_INVALID_HANDLE,"invalid view handle")		/*!< @brief error code invalid view handle */
#define XTAG_ERR_TAG_NOT_FOUND X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_NO_SUCH_INDEX,"view doesnt have tag item ")			/*!<  @brief error code view doesnt have tag item */
#define XTAG_ERR_DB_FULL X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_OUT_OF_RANGE,"DB is full")			/*!< @brief error code DB is full*/
#define XTAG_ERR_PROP_WRITE_PROTECTED X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_CANT_SET_PROP,"write protected property")	/*!<  @brief error code write protected property*/
#define XTAG_ERR_INVALID_TAG_HANDLE X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_NO_SUCH_PROG,"Invalid tag handle")	/*!< @brief error code Invalid tag handle */
#define XTAG_ERR_NOT_READY_YET X_ERR_CREATE(_COMP_ID_XTAG,XSTATUS_IN_TRANSITION,"DB is not ready yet")	/*!< @brief error code DB is not ready yet */

/*****************************************************************************/
/** @addtogroup x37_Xtag_props  */
/* @{ */
/**@brief xtag properties */
typedef int E_XTAG_PROP;

#define 	E_XTAG_PROP_AUTO_ID ((E_XTAG_PROP)0)			/*!< @brief generic program unique identifier produced by DB size XULONG*/
#define 	E_XTAG_PROP_TAGNAME	((E_XTAG_PROP)1)		/*!< @brief Name of the TAG  String with Max XTAG_MAX_NAME*/
#define 	E_XTAG_PROP_AUTOTAG_ENABLED ((E_XTAG_PROP)2) /*!< @brief Sets enabling or disabling auto tagging XBOOL*/
#define		E_XTAG_PROP_AUTOTAG_CRITERIA ((E_XTAG_PROP)3)	/*!< @brief Sets auto tagging criteria bitmask F_AUTOCRITERIA_TYPE */
#define		E_XTAG_PROP_AUTOTAG_GENRE ((E_XTAG_PROP)4)		/*!< @brief If autotagging criteria is genre need to set the genre value XULONG */
#define		E_XTAG_PROP_PROPOGATE_LOCK ((E_XTAG_PROP)5)		/*!< @brief This property is set if TAG is locked KEEP type XBOOL */
#define		E_XTAG_PROP_CREATION_TIME ((E_XTAG_PROP)6)		/*!< @brief Time of cration of TAG type XULONG*/
#define		E_XTAG_PROP_IS_DELETED ((E_XTAG_PROP)7)			/*!< @brief TAG is marked for deletion type XBOOL*/

#define XTAG_PROP_INTERNAL_START 50 /*!< @brief start of range for internal properties */

/* @} */

/*****************************************************************************/
/* xtag filter and sort functions */
/** @addtogroup x37_xtag_filter_sort  */
/* @{ */
/** @brief Possible filtering options for a xtag. This type should contain one of the values for filtering.  */

typedef int XTAG_SORT_FUNC_TYPE;

#define	E_XTAG_SORT_NONE ((XTAG_SORT_FUNC_TYPE)0)		/*!< @brief Sort type is none*/
#define	E_XTAG_SORT_NAME_ASCENDING ((XTAG_SORT_FUNC_TYPE)1)	/*!< @brief Sorttype in alphabetical order*/		
#define	E_XTAG_SORT_NAME_DECENDING ((XTAG_SORT_FUNC_TYPE)2)	/*!< @brief Sorttype in reverse alphabetical order*/
#define	E_XTAG_SORT_CREATION_TIME ((XTAG_SORT_FUNC_TYPE)3)		/*!< @brief Sorttype in chronological order*/
#define	E_XTAG_SORT_TIME_REVERSE ((XTAG_SORT_FUNC_TYPE)4)		/*!< @brief Sorttype in reverse chronological order*/

#define XTAG_SORT_FUNC_TYPE_INTERNAL_RANGE_START 50   /*!< @brief  begining of range for internal filter types */


/*****************************************************************************/
/* xtag sort functions */

/** @brief Possible sorting options for a xtag. This type should contain one of the values for sorting.  */
typedef int XTAG_FILTER_FUNC_TYPE;

#define E_XTAG_FILTER_NONE  ((XTAG_FILTER_FUNC_TYPE)0)	/*!< @brief Filter type include all the tags including marked for deletion*/
#define	E_XTAG_FILTER_DEFAULT ((XTAG_FILTER_FUNC_TYPE)1)	/*!< @brief Filter type include all the tags except the tags marked for deletion*/	
#define	E_XTAG_FILTER_MARKED_DELETED ((XTAG_FILTER_FUNC_TYPE)2)	/*!< @brief Filter type include only the tags which are marked for deletion*/
#define E_XTAG_FILTER_AUTOTAG_ENABLED ((XTAG_FILTER_FUNC_TYPE)3) /*!< @brief Filter type include all the tags for which auto tagging is enabled*/

#define XTAG_FILTER_FUNC_TYPE_INTERNAL_RANGE_START 50   /*!< @brief  begining of range for internal filter types */

/* @} */

typedef enum F_AUTOCRITERIA_TYPE_ {
	E_AUTOTAG_CRITERIA_UNDEF = 0x00,
 	E_AUTOTAG_CRITERIA_REMINDER = 0x01,	/*!< Auto tagging criter is set for reminder*/
	E_AUTOTAG_CRITERIA_TO_RECORD = 0x02,	/*!< Auto tagging criter is set for booked events*/
	E_AUTOTAG_CRITERIA_RECORDING = 0x04,	/*!< Auto tagging criter is set for recording events*/
	E_AUTOTAG_CRITERIA_PDL = 0x08,		/*!< Auto tagging criter is set for PDL events*/
 	E_AUTOTAG_CRITERIA_PUSH = 0x10,		/*!< Auto tagging criter is set for PUSH events*/
 	E_AUTOTAG_CRITERIA_GENRE = 0x20,		/*!< Auto tagging criter is set for Genre events*/
 	E_AUTOTAG_CRITERIA_SERIES = 0x40,		/*!< Auto tagging criter is set for Series events*/
 	E_AUTOTAG_CRITERIA_TBR	= 0x80,		/*!< Auto tagging criter is set for TBR events*/
 	E_AUTOTAG_CRITERIA_REMOTEBOOKING = 0x100,	/*!< Auto tagging criter is set for Remot booked events*/
 	E_AUTOTAG_CRITERIA_PPV = 0x200,	/*!< Auto tagging criter is set for PPV events*/
 	E_AUTOTAG_CRITERIA_TBR_RECURRING = 0x400	/*!< Auto tagging criter is set for Recurring TBR events*/
}F_AUTOCRITERIA_TYPE;

typedef enum _XTAG_DELETION_STRATEGY{
	E_XTAG_DELETION_STRATEGY_NONE =0,	/*!< deletion strategy default - do not delete the events */
	E_XTAG_DELETION_STRATEGY_ALL,		/*!< deletion strategy delete all the events*/
	E_XTAG_DELETION_STRATEGY_UNLOCKED,	/*!< deletion strategy delete only unlocked events*/
	E_XTAG_DELETION_STRATEGY_LAST
}XTAG_DELETION_STRATEGY;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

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

PUBFUNC XSTATUS XTAG_Open( _out_ XTAG_VIEW_HANDLE *tag_view_handle, _in_ XSTRING app_name,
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
PUBFUNC XSTATUS XTAG_SetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XUSHORT propval);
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
PUBFUNC XSTATUS XTAG_GetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XUSHORT *propval _out_);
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
PUBFUNC XSTATUS XTAG_SetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XULONG propval);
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
PUBFUNC XSTATUS XTAG_GetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XULONG *propval _out_);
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
PUBFUNC XSTATUS XTAG_SetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XBOOL propval);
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
PUBFUNC XSTATUS XTAG_GetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XBOOL *propval _out_);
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
PUBFUNC XSTATUS XTAG_SetPropString (_in_ XTAG_VIEW_HANDLE	 tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XSTRING str);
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
PUBFUNC XSTATUS XTAG_GetPropString (_in_ XTAG_VIEW_HANDLE	 tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XSTRING str);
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
PUBFUNC XSTATUS XTAG_SetPropData (_in_  XTAG_VIEW_HANDLE	tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _in_ XDATA *pVal);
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
   @return #XSTATUS_OK 			Upon successful completion.
   @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_GetPropData (_in_  XTAG_VIEW_HANDLE	tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _out_ XDATA *pVal);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of entries in the given XTAG view.
    @param[in] tag_view_handle       The handle for the xtag  {HANDLE}
    @param[out] pNum     The number of entries in the given xtag.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_GetNumItems (_in_  XTAG_VIEW_HANDLE	tag_view_handle,_out_ XUSHORT *pNum);

/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an item at a given index in the xtag handle.
    @param[in] tag_view_handle        The handle for the xtag. {HANDLE}
    @param[in] indx             The index of the item in this xtag handle.
    @param[out] tag_handle     The handle for the item at the given 'index'.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS XTAG_GetItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XUSHORT indx,_out_ XTAG_TAG_HANDLE *tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a xtag view .
    @param[in] tag_view_handle       The handle for the xtag. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_Close(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief To create a new tag. returns tag handle
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @param[out] tag_handle            Handle to Xtag new tag created
    @return #XSTATUS_OK             Upon successful completion.
    @return #XTAG_ERR_DB_FULL  error value if maximum tags are created. MAX value is 64
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_AddItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _out_ XTAG_TAG_HANDLE *tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This associates particular event with the tag specified
    @param[in] tag_handle        The taghandle to which event to be associated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle	The handle to the event which needs to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_TagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This associates group of events to a particular tag
    @param[in] tag_handle        The taghandle to which event to be associated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle	Pointer to array of program handle which needs to be associated
    @param[in] NoOfEntries number of programs (events) to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_TagSelectedEvents(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE *prog_handle,_in_  XULONG NoOfEntries);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This locks the TAG view.
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_Lock(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This unloks the TAG view.
    @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_UnLock(_in_ XTAG_VIEW_HANDLE tag_view_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This API returns wether Tag has locked events inside it
      @param[in] tag_view_handle        The handle for the xtag view. {HANDLE}
      @param[in] tag_handle            Handle to tag in which number of events to be checked
      @param[out] has_locked_event  returns XTRUE if locked events are present or XFALSE if there are no locked events
      @return #XSTATUS_OK             Upon successful completion.
      @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_HasLockEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *has_locked_event);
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
PUBFUNC XSTATUS XTAG_DeleteItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ XTAG_DELETION_STRATEGY delete_strategy);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This disassociates particular event with the tag specified
    @param[in] tag_handle        The taghandle to which event to be disassociated
    @param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle	The handle to the event which needs to be associated
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_UntagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This disassociates all events belonging to tag specified
    @param[in] tag_view_handle        The taghandle to which event to be associated
	@param[in] tag_view_handle		  The handle for the xtag view. {HANDLE}
	@param[in] tag_handle			 Handle to tag, where all events associated with it is removed
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_UnTagAllEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This sets filter and sort type for particular tag view specied
	@param[in] tag_view_handle		  The handle for the xtag view. {HANDLE}
	@param[in] filter_type	fileter type XTAG_FILTER_FUNC_TYPE
	@param[in] sort_type   sort type XTAG_SORT_FUNC_TYPE
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_FilterSortType(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_FILTER_FUNC_TYPE filter_type, _in_ XTAG_SORT_FUNC_TYPE sort_type);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This API checks wether the particular event is associated with the folder specified
	@param[in] cat_handle     The handle for the catalog view. {HANDLE}
    @param[in] prog_handle	program handle to check event is associated
	@param[in] tag_handle	Handle to tag, to check event is associated with it
	@param[out] has_locked_event  returns XTRUE if events is associated with the tag or XFALSE if th eevent is not associated.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XTAG_IsEventAssociated(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *is_associated);
/*==========================================================================*/
PUBFUNC XSTATUS XTAG_IsExists (_in_ XTAG_TAG_HANDLE tag_handle,_out_ XBOOL *is_exists);

/* @} */

#endif //_X37_XTAG_H_
