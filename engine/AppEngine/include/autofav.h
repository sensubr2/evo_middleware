/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :
*
*  File Name           :  autofav.h
*  Author              :  Vijay Prakash
*  Originated          :  23/06/09
*
*  Description         :  Infrastructure for Statistic Engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Jun 22 2009  03:38:20  $
*
******************************************************************************/

#ifndef _AUTOFAV_H_
#define _AUTOFAV_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Constant Definitions */
#ifdef SE_MAX_CHANNELS_PER_WEEK
    #define MAX_AUTO_FAV_SERVICES (SE_MAX_CHANNELS_PER_WEEK)
#else
    #define MAX_AUTO_FAV_SERVICES (20)
#endif

typedef struct _AUTO_FAVOURITE_LIST
{
    SERVICE_REF *fav_svc_list;
    USHORT          num_fav_svc;
} AUTO_FAVOURITE_LIST;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct _FILTERED_AUTO_FAVOURITE_LIST
{
    UBYTE  in_use;
    UBYTE  list_type;
    UBYTE  list_sub_type;
    UBYTE  filter_count;
    USHORT num_services;
    USHORT channel_num[MAX_AUTO_FAV_SERVICES];
    EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT];
} FILTERED_AUTO_FAVOURITE_LIST;

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/************************************************************************/
/* Function Name: AUTOFAVOURITES_Init                                   */
/*                                                                      */
/* Description  : Function to Initialize AutoFavourites module.         */
/*                Called at the time of applicaiton initilization.      */
/*                Configures StatisticsEngine, with Client specific     */
/*                configuration values.                                 */
/*                                                                      */
/* Parameters   : None                                                  */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_Init(void);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_HandleChannelChange                    */
/*                                                                      */
/* Description  : Function to make a Log request to Statistics Engine   */
/*                on channel change.                                    */
/*                Called on every channel change.                       */
/*                                                                      */
/* Parameters   : _in_ svc_ref      DVB Service Reference of the        */
/*                                  currently tuned chanel.             */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_HandleChannelChange(_in_ SERVICE_REF *svc_ref);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_HandleStandby                          */
/*                                                                      */
/* Description  : Function to make a Log request to Statistics Engine   */
/*                when STB's operating mode is changed.                 */
/*                                                                      */
/* Parameters   : _in_ operating_mode   Current STB Operating Mode.     */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_HandleStandby(OPERATING_MODES operating_mode);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/************************************************************************/
/* Function Name: AUTOFAVOURITES_HandleProfileChange                    */
/*                                                                      */
/* Description  : Function to handle profile transition                 */
/*                                                                      */
/* Parameters   : _in_ user_id:                                          */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_HandleProfileChange(_in_ USHORT user_id);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_HandleViewingStateChange               */
/*                                                                      */
/* Description  : Function to handling viewing state changes            */
/*                                                                      */
/* Parameters   : _in_ BOOLEAN is_allowed                               */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_HandleViewingStateChange(_in_ BOOLEAN is_allowed);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_GetFilteredServiceList                 */
/*                                                                      */
/* Description  : Function to create Auto Favorite List for Master List.*/
/*                                                                      */
/* Parameters   : _in_ srv_filter: Service Filter                       */
/*                _in_ filter_count: Number of service filters          */
/*                _in_ sort_field: Sort field.                          */
/*                _in_ sort_order: Sort Order.                          */
/*                _out_ auto_fav_serv_list: Filtered Service List       */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS AUTOFAVOURITES_GetFilteredServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
            _in_ UBYTE filter_count, _in_ ULONG sort_field, _in_ ULONG sort_order,
            _out_ FILTERED_AUTO_FAVOURITE_LIST **auto_fav_serv_list);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/************************************************************************/
/* Function Name: AUTOFAVOURITES_UpdateTDTLoadStatus                    */
/*                                                                      */
/* Description  : Function to update the TDT load status with Auto      */
/*                Favourites module. Pending log request can be made to */
/*                to SE, when TDT is loaded.                            */
/*                                                                      */
/* Parameters   : _in_ is_tdt_loaded TDT Load status.                   */
/*                                                                      */
/* Returns      : void                                                  */
/*                                                                      */
/************************************************************************/
void AUTOFAVOURITES_UpdateTDTLoadStatus(_in_ BOOLEAN is_tdt_loaded);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_ProcessEMM                             */
/*                                                                      */
/* Description  : Function is used to process new EMM whenever          */
/*                getting EMM notification                              */
/*                                                                      */
/* Parameters   : _in_ UBYTE *payload                                   */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/
STATUS AUTOFAVOURITES_ProcessEMM(_in_ UBYTE *payload);

/************************************************************************/
/* Function Name: AUTOFAVOURITES_HandleDeleteNotification               */
/*                                                                      */
/* Description  : Function is used to handle event                      */
/*                                                                      */
/* Parameters   : _in_ UBYTE *payload                                   */
/*                _in_ void* payload                                    */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/
STATUS AUTOFAVOURITES_HandleDeleteNotification(_in_ ULONG event, _in_ void* payload);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesGetSuppressedServiceListSize      */
/*                                                                      */
/* Description  : Function to fetch suppressed service list size.       */
/*                                                                      */
/* Parameters   : _out_ list_size                                       */
/*                       Number of services stored in NVRAM, which are  */
/*                       not considered by SE for Auto Favorites.       */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesGetSuppressedServiceListSize(_out_ USHORT *list_size);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesGetSuppressedServiceList          */
/*                                                                      */
/* Description  : Function to fetch suppressed service list from        */
/*                persistent store.                                     */
/*                                                                      */
/* Parameters   : _out_ se_svc_suppression_list                         */
/*                          List of services stored in NVRAM, which are */
/*                          not considered by SE for Auto Favorites.    */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesGetSuppressedServiceList(
            _out_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *se_svc_suppression_list);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesSetSuppressedServiceList          */
/*                                                                      */
/* Description  : Function to set suppressed service list to            */
/*                persistent store.                                     */
/*                                                                      */
/* Parameters   : _in_ se_svc_suppression_list                          */
/*                          List of services to be stored in NVRAM, not */
/*                          to be considered by SE for Auto Favorites.  */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesSetSuppressedServiceList(
            _in_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *se_svc_suppression_list);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesGetSuppressedGenreList            */
/*                                                                      */
/* Description  : Function to fetch suppressed service genre list from  */
/*                persistent store.                                     */
/*                                                                      */
/* Parameters   : _out_ se_genre_suppression_list                       */
/*                          List of service genres stored in NVRAM,     */
/*                          not considered by SE for Auto Favorites.    */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesGetSuppressedGenreList(
            _out_ AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesSetSuppressedGenreList            */
/*                                                                      */
/* Description  : Function to set suppressed service genre list to      */
/*                persistent store.                                     */
/*                                                                      */
/* Parameters   : _in_ se_genre_suppression_list                        */
/*                        List of service genres to be stored in NVRAM, */
/*                        not to be considered by SE for Auto Favorites.*/
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesSetSuppressedGenreList(
            _in_ AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesEnableStatEngine                  */
/*                                                                      */
/* Description  : Function to enable Statistics Engine.                 */
/*                                                                      */
/* Parameters   : _in_ enable    Denotes if SE has to be enabled /      */
/*                                  disabled.                           */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesEnableStatEngine(_in_ BOOLEAN enable);

/************************************************************************/
/* Function Name: ENGAPIAutoFavouritesIsStatEngineEnabled               */
/*                                                                      */
/* Description  : Function to know whether Statistics Engine is         */
/*                currently enabled or disabled.                        */
/*                                                                      */
/* Parameters   : _out_ is_enabled  Denotes if SE is enabled / disabled.*/
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS ENGAPIAutoFavouritesIsStatEngineEnabled(_out_ BOOLEAN *is_enabled);

#endif /* _AUTOFAV_H_ */

