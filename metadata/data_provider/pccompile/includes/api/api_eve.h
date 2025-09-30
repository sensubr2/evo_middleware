/*****************************************************************************
*  Copyright (c) 2000 - 2005  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core Middleware
*  Task/Module Name    :  API AZ Event Listing
*  File Name           :  api_eve.h
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ramaraom  $$Date:   Aug 16 2006 13:56:00  $
*
******************************************************************************/

#ifndef API_AZ_EVE_INCLUDED
#define API_AZ_EVE_INCLUDED


/*! \file api_eve.h
 *  \brief API for AZ Event Listing
 *
 *  This gives a search for events from A to Z (in alphabetical order) using a specific search criteria
 *
 */
/**************
 *  Defines   *
 **************/

/*! \ingroup api_eve_defines
 * @{
 */
    
#define SUCCESS_AZ_SEARCH                             0 /*!< Return on AZ search success */
#define ERR_AZ_SEARCH                                 1 /*!< Return on AZ search error */
#define AZ_SEARCH_IN_PROGRESS                         2 /*!< Return on AZ search in progress*/
#define END_OF_SEARCH_LIST                            3 /*!< AZ end of search list  */
#define BEGINNING_OF_SEARCH_LIST                      4 /*!< Beginning of AZ search */

/*! @}  */

/**************
 *  structs  *
 **************/

/*! \ingroup api_eve_structure
 * @{
 */

/*!\brief  Criteria for searching the AZ list */
typedef struct az_list_search_criteria
{
  USHORT *search_string;
  USHORT no_of_chars;
  UBYTE event_genre;
  UBYTE service_genre;
  UBYTE event_genre_condition;
  UBYTE epg_info_bit;
}
AZ_LIST_SEARCH_CRITERIA;

/*! @}  */


/**************
 *  typedefs  *
 **************/

/*! \ingroup api_eve_typedefs
 * @{
 */

/*!\brief   Type of the event searched in AZ list */
typedef enum az_list_searched_event_type
{
	NORMAL_EVENT,
	COLLAPSED_EVENT,
	MAIN_COLLAPSED_EVENT
}
SEARCHED_EVENT_TYPE;

/*!\brief  Direction of navigation while performing AZ search*/
typedef enum az_navigation_direction
{
	NAVIGATE_BACKWARD,
	NAVIGATE_FORWARD
}
AZ_NAVIGATION_DIRECTION;

/*! @}  */

/**************
 *  Protos    *
 **************/

/*! \ingroup api_eve_functions
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APICommenceEventAZEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                   The application will initiate the search using search criteria. The return value 
 *                             specifies status of the API function.
 *
 *  \param[in]            *search_criteria              Pointer to the structure holding the search criteria
 *  \param[out]          *search_result_tag          This is the output parameter which holds a 
 *                                                                   reference to the search list. For navigating and 
 *                                                                   closing the search list, this tag should be used. 
 *                                                                   This helps to support multiple searches in future.
 *  
 *  \return                 STATUS                          AZ_SEARCH_IN_PROGRESS
 *                                                                  ERR_AZ_SEARCH
 *
 *  \sa                      api_eve_defines
 *    
 ******************************************************************************/
STATUS APICommenceEventAZEnquiry (AZ_LIST_SEARCH_CRITERIA *search_criteria, TAG *search_result_tag);

/****************************************************************************
 *
 *  Function Name : APIGetAZEvent 
 *
 ******************************************************************************/
/*!
 *  \brief                    This API is for getting the next/previous/present event details in the 
 *                              search list.
 *
 *  \param[in]            search_result_tag              Specifies the specific search result list for 
 *                                                                     navigation. This tag is the output parameter 
 *                                                                     of the APICommenceEventAZEnquiry ( ).
 *  \param[in]            navigation_direction            Specifies the direction of the movement:
 *                                                                     NAVIGATE_BACKWARD -> Move backward
 *                                                                     NAVIGATE_FORWARD -> Move forward
 *  \param[in]            number_of_events_to_skip            Specifies the number of events to 
 *                                                                                move ahead or backward. If this 
 *                                                                      value is 0 then current event is returned 
 *                                                                      and CORE ignores the navigation_direction 
 *                                                                      parameter as no movement is required.
 *  \param[in]            *event_type                      The Caller would fill this information with 
 *                                                                      types of events viz. NORMAL_EVENT and 
 *                                                                      COLLAPSED_EVENT
 *  \param[in,out]       *search_event                  This parameter acts as both input and 
 *                                                                     output parameter. If the type of event 
 *                                                                     searched is NORMAL_EVENT the application 
 *                                                                     passes a valid pointer. The core fills this 
 *                                                                     structure after finding the event.    
 *                                                                     In case application is requesting for the 
 *                                                                     COLLAPSED_EVENT, it needs to fill the 
 *                                                                     DVB_EVENT_REF with the main event 
 *                                                                     information so that CORE can pass on the 
 *                                                                     collapsed event related to the mentioned 
 *                                                                     main event.
 *
 *  
 *  \return                 STATUS                             SUCCESS_AZ_SEARCH
 *                                                                     ERR_AZ_SEARCH
 *
 *  \sa                      api_eve_defines
 *    
 ******************************************************************************/
STATUS APIGetAZEvent (TAG search_result_tag,AZ_NAVIGATION_DIRECTION navigation_direction,
					UBYTE number_of_events_to_skip, SEARCHED_EVENT_TYPE *event_type,
					DVB_EVENT_REF *search_event);

/****************************************************************************
 *
 *  Function Name : APIGetAZEventCount 
 *
 ******************************************************************************/
/*!
 *  \brief                    This API is for getting the total number of events according the event type
 *
 *  \param[in]             search_result_tag          Specifies the specific search result list for 
 *                                                                  counting. This tag is the output parameter of the 
 *                                                                  APICommenceEventAZEnquiry ( ).
 *  \param[in]             event_type                    The Caller would fill this information with types 
 *                                                                  of events viz. NORMAL_EVENT and 
 *                                                                  MAIN_COLLAPSED_EVENT
 *  \param[out]          *number_of_events        If the event_type said is MAIN_COLLAPSED_
 *                                                                  EVENT, the core will check whether the current 
 *                                                                  active event is of type MAIN_COLLAPSED_EVENT.
 *                                                                  And if it is true, CORE returns the number of 
 *                                                                  COLLAPSED_EVENT in belongs to that MAIN_
 *                                                                  COLLAPSED_EVENT. Otherwise, it returns 
 *                                                                  a ERROR value.
 *                                                                  If the event_type specified is NORMAL_EVENT or 
 *                                                                  MAIN_COLLAPSED_EVENT, the CORE returns the
 *                                                                  count of all the respective type of events.
 *  
 *  \return                  STATUS                         SUCCESS_AZ_SEARCH
 *                                                                   ERR_AZ_SEARCH
 *
 *  \sa                        api_eve_defines
 *    
 ******************************************************************************/
STATUS APIGetAZEventCount (TAG search_result_tag, SEARCHED_EVENT_TYPE event_type, USHORT *number_of_events);

/****************************************************************************
 *
 *  Function Name : APIFinishEventAZEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                 This API is for freeing the internal core data structures regarding the search 
 *                           commenced. The application should call this API for closing the previous 
 *                           search when the search-list is no more needed. 
 *
 *  \param[in]         search_result_tag            Specifies the specific search result list for freeing.
 *                                                                This tag is the output parameter of the 
 *                                                                APICommenceEventAZEnquiry ( ). 
 *  
 *  \return               STATUS                         SUCCESS_AZ_SEARCH
 *                                                                ERR_AZ_SEARCH
 *
 *  \sa                    api_eve_defines
 *    
 ******************************************************************************/
STATUS APIFinishEventAZEnquiry (TAG search_result_tag);

/*! @}  */

#endif /* API_AZ_EVE_INCLUDED */
