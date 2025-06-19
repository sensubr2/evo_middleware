/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Folder Data Collection                              *
*  File Name           :  xtvtag.h                                            *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Folder Feature                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef XTV_TAG_H
#define XTV_TAG_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* Instead of adding in each place where xtvtag.h is included,
   LPS Header file is added here. */
#ifdef FEATURE_FOLDER_SUPPORT
#include "lpsapi_tag.h"
#endif


/**************************************** Typedef ************************/

/****************************************Function prototypes*************/
 /******************************************************************************
Function    :   XTVTAG_Initialise

Description :   Initialise the views and defualt folders
                if a hard disk is present

Parameters  :   None

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/

/*********************************************************************/
STATUS XTVTAG_Initialise();

/******************************************************************************
Function    :   XTVTAG_Terminate

Description :   Terminates the views on disabling the hard disk

Parameters  :   None

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS XTVTAG_Terminate();

/******************************************************************************
Function    :   ENGAPIXtvTagCreateContentCollection

Description :   Create the folder with the given properties

Parameters  :   folder_info - the stucture containing the folder properties

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagCreateContentCollection( _in_out_ FOLDER_CONTENT_INFO* folder_info);

/******************************************************************************
Function    :   ENGAPIXtvTagUpdateFolderProperty

Description :   Update the property of the folder indicated by the mask

Parameters  :   folder_property - the stucture containing the folder properties
                mask - the property to be updated

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagUpdateFolderProperty( _in_out_ FOLDER_CONTENT_INFO* folder_property,
    _in_ XTVTAG_PROPERTY_MASK mask);

/******************************************************************************
Function    :   ENGAPIXtvTagGetSizeOfFolder

Description :   Gets the size of the folder

Parameters  :   tag_id - the tag of the folder
                size - the size of the folder

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagGetSizeOfFolder( _in_ USHORT tag_id, _out_ ULONG* size);

/******************************************************************************
Function    :   ENGAPIXtvTagGetElementAtIndex

Description :   Get the event locator of element present at the given index

Parameters  :   indx - the index of the element in the folder
                event_locator - the event locator of the element

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagGetElementAtIndex ( _in_ USHORT tag, _in_ ULONG indx, _in_out_ LOCATOR *event_locator);

/******************************************************************************
Function    :   ENGAPIXtvTagGetNumberOfFolders

Description :   Retrieves the number of folders as per the given criteria

Parameters  :   filter_type - the type of filter
                sort_type - the type of the property
                sort_order - the order of filtering
                size - the number of folders

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagGetNumberOfFolders( _in_ XTVTAG_FILTER_TYPE filter_type, _in_ XTVTAG_SORT_TYPE sort_type , _in_ XTVTAG_SORT_ORDER sort_order, _out_ ULONG* size);

/******************************************************************************
Function    :   ENGAPIXtvTagGetFolderPropertiesAtIndex

Description :   Retrieves the property of the folder at the index as per the given criteria

Parameters  :   indx - index of the folder
                filter_type - the type of filter
                sort_type - the type of the property
                sort_order - the order of filtering
                folder_info - the property of the folder

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagGetFolderPropertiesAtIndex(_in_ ULONG indx, _in_ XTVTAG_FILTER_TYPE filter_type, _in_ XTVTAG_SORT_TYPE sort_type , _in_ XTVTAG_SORT_ORDER sort_order,_in_out_ FOLDER_CONTENT_INFO* folder_info);

/******************************************************************************
Function    :   ENGAPIXtvTagAddEventToCollection

Description :   Add the chosen event to the folder specified by the tag

Parameters  :   tag - the folder id
                event_locator - the locator of the event to be added to the folder

Returns     :   STATUS_OK on success, ERROR if an error occurred .
******************************************************************************/
STATUS ENGAPIXtvTagAddEventToCollection(_in_ USHORT tag,_in_ LOCATOR event_locator);

/******************************************************************************
Function    :   ENGAPIXtvTagIsEventInFolder

Description :   Retrieves the element in the folder specified

Parameters  :   id - the folder id
                event_locator - the locator of the event to be retrieved

Returns     :   TRUE on success, FALSE if event is not tagged.
******************************************************************************/
BOOLEAN ENGAPIXtvTagIsEventInFolder(_in_ USHORT id,_in_ LOCATOR* event_locator);

/******************************************************************************
Function    :   ENGAPIXtvTagRemoveEventFromCollection

Description :   Removes the element in the specified folder

Parameters  :   id - the folder id
                event_locator - the locator of the event to be retrieved

Returns     :   TRUE on success, FALSE if event is not tagged.
******************************************************************************/
BOOLEAN ENGAPIXtvTagRemoveEventFromCollection(_in_ USHORT id,_in_ LOCATOR* event_locator);

/******************************************************************************
Function    :   ENGAPIXtvTagRemoveAllElements

Description :   Removes all the contains in the folder specified

Parameters  :   id - the folder id

Returns     :   TRUE on success, FALSE if event is not tagged.
******************************************************************************/
BOOLEAN ENGAPIXtvTagRemoveAllElements(_in_ USHORT id);
#endif

