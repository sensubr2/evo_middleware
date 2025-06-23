/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_tag.h
 *  \brief LPS API TAG.
 *
 *  Interfaces to Folder feature
 *
 *  \author
 *
 */
#ifndef _LPSAPI_TAG_H_
#define _LPSAPI_TAG_H_

/*******************************************************************************
 *                               Includes                                      *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define MAX_FOLDER_NAME_LENGTH 64

/* These values are in keeping with the exceptions in Java*/
#define XTAG_FULL 1
#define DUPLICATE_NAME 2

/*******************************************************************************
 *                            Typedefs                                         *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedef enumerations                             *
 *******************************************************************************/
/*! \brief The property masks corresponding to the properties to be updated*/
typedef enum _PROPERTY_MASK
{
    PROPERTY_MASK_NONE  = 0x0000,
    PROPERTY_MASK_NAME  = 0x0001,
    PROPERTY_MASK_TIME  = 0x0002,
    PROPERTY_MASK_LOCK  = 0x0004,
    PROPERTY_MASK_GROUP = 0x0008
} XTVTAG_PROPERTY_MASK;

/*! \brief The filters supported */
typedef enum _FILTER_TYPE
{
    FILTER_TYPE_NONE      = 0,
    FILTER_TYPE_DEFAULT   = 1,
    FILTER_TYPE_AUTOGROUP = 2
} XTVTAG_FILTER_TYPE;

/*! \brief The types of filters supported based on order of sorting*/
typedef enum _FILTER_SORT_ORDER
{
    SORT_ORDER_NONE       = 0,
    SORT_ORDER_ASCENDING  = 1,
    SORT_ORDER_DESCENDING = 2
} XTVTAG_SORT_ORDER;

/*! \brief  The types of filters supported based on type of sorting*/
typedef enum _FILTER_SORT_TYPE
{
    SORT_TYPE_NONE = 0,
    SORT_TYPE_DATE = 1,
    SORT_TYPE_NAME = 2
} XTVTAG_SORT_TYPE;
/*******************************************************************************
 *                            Typedef Structures                               *
 *******************************************************************************/

/*! \brief The properties of a folder*/
typedef struct _FOLDER_CONTENT_INFO
{
    USHORT tag_id;
    ULONG creation_time;
    BOOLEAN  is_locked;
    UBYTE folder_name[MAX_FOLDER_NAME_LENGTH];
    ULONG tag_view_handle;
} FOLDER_CONTENT_INFO;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 *******************************************************************************/
 
/*! \brief Creates the folder with the given properties
 *
 *  \param[in_out] *folder_info - the stucture containing the folder properties as input
 *							user will get the tag id from this structure once folder created
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagCreateContentCollection( _in_out_ FOLDER_CONTENT_INFO* folder_info);

/*! \brief Updates the property of the folder indicated by the mask
 *
 *  \param[in] *folder_property - the stucture containing the folder properties
 *  \param[in] mask - the property to be updated
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagUpdateFolderProperty( _in_ FOLDER_CONTENT_INFO* folder_property,
                                           _in_ XTVTAG_PROPERTY_MASK mask);

/*! \brief Gets the size of the folder
 *
 *  \param[in] tag_id - the tag of the folder
 *  \param[out] *size - number of events in the folder
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagGetSizeOfFolder( _in_ USHORT tag_id, _out_ ULONG* size);

/*! \brief Get the xtv event locator of element present at the given index
 *
 *  \param[in] tag_id
 *  \param[in] indx
 *  \param[out] *event_locator
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagGetElementAtIndex ( _in_ USHORT tag_id, _in_ ULONG indx,
                                         _in_out_ LOCATOR *event_locator);

/*! \brief Gets number of folders present based on filter & sort type
 *
 *  \param[in] filter_type
 *  \param[in] sort_type
 *  \param[in] sort_order
 *  \param[out] *size - number of folders returned
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagGetNumberOfFolders( _in_ XTVTAG_FILTER_TYPE filter_type,
	_in_ XTVTAG_SORT_TYPE sort_type, _in_ XTVTAG_SORT_ORDER sort_order,
                                         _out_ ULONG* size);

/*! \brief API will return the Frequency of manual Record
 *
 *  \param[in] *crid
 *  \param[out] *manual_record_frequency
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagGetFolderPropertiesAtIndex(_in_ ULONG indx,
	_in_ XTVTAG_FILTER_TYPE filter_type, _in_ XTVTAG_SORT_TYPE sort_type,
	_in_ XTVTAG_SORT_ORDER sort_order, _in_out_ FOLDER_CONTENT_INFO* folder_info);

/*! \brief API adds given event into given folder
 *
 *  \param[in] tag - folder id
 *  \param[in] event_locator
 *
 *  \retval STATUS - OK On success, ERROR On failure.
 */
STATUS LPS_API_XtvTagAddEventToCollection(_in_ USHORT tag,_in_ LOCATOR event_locator);

/*! \brief Checks the given event tagged with given folder id
 *
 *  \param[in] id - folder id
 *  \param[in] *event_locator
 *
 *  \retval BOOLEAN - TRUE if event in folder, FALSE Otherwise.
 */
BOOLEAN LPS_API_XtvTagIsEventInFolder(_in_ USHORT id,_in_ LOCATOR* event_locator);

/*! \brief Untags the given event from given folder id
 *
 *  \param[in] id - folder id
 *  \param[in] *event_locator
 *
 *  \retval BOOLEAN - TRUE if event untagged from folder, FALSE Otherwise.
 */
BOOLEAN LPS_API_XtvTagRemoveEventFromCollection(_in_ USHORT id, _in_ LOCATOR* event_locator);

/*! \brief API Untagging all the events from given folder id
 *
 *  \param[in] id - folder id
 *
 *  \retval BOOLEAN - TRUE if all events in folders are untagged, FALSE Otherwise.
 */
BOOLEAN LPS_API_XtvTagRemoveAllElements(_in_ USHORT id);
#endif /* _LPSAPI_TAG_H_ */


