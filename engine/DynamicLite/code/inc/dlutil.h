/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Parser                                              *
*  File Name           :  dlutil.h                                            *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/

#ifndef _DL_UTIL_H_
#define _DL_UTIL_H_

#define DL_DEVICEINFO_DISK_STATE_FAILED (5)
#define DL_RESOLUTION_720X576P          (5)

/*--------------------------- Structures ---------------------------*/

typedef enum _DL_EPG_RESOLUTION_TYPE
{
    DL_SD_RESOLUTION,
    DL_HD_RESOLUTION
}DL_EPG_RESOLUTION_TYPE;

/*---------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DLUTIL_GetUnsignedIntFromByteArray                      */
/*                                                                   */
/* Description:Get unsigned int value from Byte array                */
/*                                                                   */
/* Parameters: IN - Pointer byte array                               */
/*             OUT - Pointer ULONG                                   */
/*                                                                   */
/* Returns: Void                                                     */
/*********************************************************************/
void DLUTIL_GetUnsignedIntFromByteArray(_in_ UBYTE *data, _out_ ULONG *value);


/*********************************************************************/
/* Function: DLUTIL_PutCampaignLengthToByteArray                     */
/*                                                                   */
/* Description: Put campaign length to Byte array                    */
/*                                                                   */
/* Parameters: IN - ULONG value                                      */
/*             OUT - Pointer byte array                              */
/*                                                                   */
/* Returns: Void                                                     */
/*********************************************************************/
void DLUTIL_PutCampaignLengthToByteArray(_out_ UBYTE *data, _in_ ULONG value);


/*********************************************************************/
/* Function: DLUTIL_GetShortFromByteArray                            */
/*                                                                   */
/* Description:Get Short value from Byte array                       */
/*                                                                   */
/* Parameters: IN - Pointer byte array                               */
/*             OUT - USHORT Value                                    */
/*                                                                   */
/* Returns: Void                                                     */
/*********************************************************************/
void DLUTIL_GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value);

/*********************************************************************/
/* Function: DLUTIL_Malloc                                           */
/*                                                                   */
/* Description:Function to allocate memory                           */
/*                                                                   */
/* Parameters: IN - Size of the memory to be allocated               */
/*             OUT - Double Pointer to allocated memory              */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_Malloc(_in_ ULONG size,_in_out_ void **ptr);

/*********************************************************************/
/* Function: DLUTIL_Realloc                                          */
/*                                                                   */
/* Description:Function to reallocate memory                         */
/*                                                                   */
/* Parameters: OUT - Double Pointer to allocated memory with new size*/
/*             IN - old_ptr                                          */
/*             IN - new size of the memory to be allocated           */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/

DL_STATUS DLUTIL_Realloc(void **new_ptr, void *old_ptr, ULONG new_size);

/*********************************************************************/
/* Function: DLUTIL_Free                                             */
/*                                                                   */
/* Description:Function to allocate memory                           */
/*                                                                   */
/* Parameters: IN - Double Pointer to memory                         */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_Free(_in_ void **ptr);

/*********************************************************************/
/* Function: DLUTIL_MemSet                                           */
/*                                                                   */
/* Description:Function to Memset                                    */
/*                                                                   */
/* Parameters: IN OUT - void pointer which need to be memset         */
/*             IN - ULONG Value                                      */
/*             IN - ULONG Size                                       */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_MemSet(_in_out_ void *ptr,_in_  ULONG value,_in_ ULONG size);

/*********************************************************************/
/* Function: DLUTIL_MemCpy                                           */
/*                                                                   */
/* Description:Function to Mem copy                                  */
/*                                                                   */
/* Parameters: IN - void *dest                                       */
/*             IN - void *src                                        */
/*             IN - ULONG Length                                     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_MemCpy(_in_out_ void *dest,_in_ const void *src,_in_ ULONG length);

/*********************************************************************/
/* Function: DLUTIL_HasDisk                                          */
/*                                                                   */
/* Description:Function to know whether box has Disk or not          */
/*                                                                   */
/* Parameters: Void                                                  */
/*                                                                   */
/* Returns: BOOLEAN - True if it has disk, else FALSE                */
/*********************************************************************/
BOOLEAN DLUTIL_HasDisk(void);

/*********************************************************************/
/* Function: DLUTIL_GetDiskSize                                      */
/*                                                                   */
/* Description:Function to get the Disk Size                         */
/*                                                                   */
/* Parameters: OUT - Disk Size                                       */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetDiskSizeInGB(_out_ USHORT *disk_size);

/*********************************************************************/
/* Function: DLUTIL_AddSecondsToNdsTime                              */
/*                                                                   */
/* Description:Function to add seconds to NDS time                   */
/*                                                                   */
/* Parameters:  IN OUT - NDS_TIME                                    */
/*              IN - seconds                                         */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_AddSecondsToNdsTime(_in_out_ NDS_TIME *nds_time, _in_ LONG seconds);

/*********************************************************************/
/* Function: DLUTIL_GetCurrentTime                                   */
/*                                                                   */
/* Description:Function to get current Time in NDS format            */
/*                                                                   */
/* Parameters: OUT - NDS_TIME                                        */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetCurrentTime(_out_ NDS_TIME *nds_time);

/*********************************************************************/
/* Function: DLUTIL_GetCurrentDecoderLocator                         */
/*                                                                   */
/* Description:Function to get current Decoder Locator               */
/*                                                                   */
/* Parameters: OUT - DL_LOCATOR                                      */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetCurrentDecoderLocator(_out_ DL_LOCATOR *locator);

/*********************************************************************/
/* Function: DLUTIL_GetCurrentEventLocator                           */
/*                                                                   */
/* Description: Function to get current event locator                */
/*                                                                   */
/* Parameters: OUT - DL_LOCATOR                                      */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetCurrentEventLocator(_out_ DL_LOCATOR *locator);

/*********************************************************************/
/* Function: DLUTIL_GetEventGenre                                    */
/*                                                                   */
/* Description: Function to get event genre                          */
/*                                                                   */
/* Parameters: IN - Locator, OUT - UBYTE                             */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetEventGenre(_in_ DL_LOCATOR *locator, _out_ UBYTE *genre);

/*********************************************************************/
/* Function: DLUTIL_GetServiceGenre                                  */
/*                                                                   */
/* Description: Function to get service genre                        */
/*                                                                   */
/* Parameters: IN - Locator, OUT - UBYTE count, UBYTE genre list     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetServiceGenre(_in_ DL_LOCATOR *locator, _out_ UBYTE *genre_count, _out_ UBYTE *genre_list);

/*********************************************************************/
/* Function: DLUTIL_GetCurrentDecoderInfo                            */
/*                                                                   */
/* Description:Function to get current Decoder Info                  */
/*                                                                   */
/* Parameters: OUT - Xconnection                                     */
/*             OUT - stream_type                                  */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetCurrentDecoderXconn(_out_ ULONG *xconnection);

/*********************************************************************/
/* Function: DLUTIL_GetBouquetID                                     */
/*                                                                   */
/* Description:Function to get Bouquet ID                            */
/*                                                                   */
/* Parameters: OUT - bouquet_id                                      */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_GetBouquetID(USHORT *bouquet_id);

DL_STATUS DLUTIL_GetZipCode(UBYTE *zip_code);

DL_STATUS DLUTIL_GetRegionBits(USHORT start_pos,UBYTE length, UBYTE* region_data,UBYTE *data);

OPERATING_MODES DLUTIL_GetSTBOperatingMode(void);

void DLUTIL_NotifyApplication(ULONG event, void* payload);

BOOLEAN DLUtil_CompareLanguage(_in_ ISO639 language1, _in_ ISO639 language2);

LONG DLUTIL_TimeDiff(_in_ NDS_TIME* time1, _in_ NDS_TIME* time2);

void DLUTIL_ConvertBCDTimetoMUTC(_in_out_ ULONG *date);

/*********************************************************************/
/* Function: DLUTIL_GetEPGResolutionType                             */
/*                                                                   */
/* Description: Function to get resolution type                      */
/*                                                                   */
/* Parameters: OUT - resolution type                                 */
/*                                                                   */
/* Returns: void                                                     */
/*********************************************************************/
void DLUTIL_GetEPGResolutionType(_out_ ULONG* resolution_type);

/*********************************************************************/
/* Function: DLUTIL_GetCurrentLanguage                               */
/*                                                                   */
/* Description: Function to get Box current language                 */
/*                                                                   */
/* Parameters: OUT - Box current language                            */
/*                                                                   */
/* Returns: void                                                     */
/*********************************************************************/
void DLUTIL_GetCurrentLanguage(_out_ ISO639* lang);

/*********************************************************************/
/* Function: DLUTIL_StartTimer                                       */
/*                                                                   */
/* Description:Function to start tiemr                               */
/*                                                                   */
/* Parameters: IN  - Time in seconds, Callback to notify             */
/*             OUT - Timer ID                                        */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLUTIL_StartTimer(_in_ ULONG delay, _out_ ULONG *timer_id, DL_TIMER_CALLBACK timer_callback, _in_ TAG user_data);

/*********************************************************************/
/* Function: DL_StopTimer                                            */
/*                                                                   */
/* Description:Function to stop timer                                */
/*                                                                   */
/* Parameters: IN - Timer ID                                         */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DL_StopTimer(_in_ ULONG timer_id);

/*********************************************************************/
/* Function: DLUTIL_GetAcquisitionNvramFlag                          */
/*                                                                   */
/* Description: TO Get the NVRAM flag whether the Acquisition is     */
/*      required on boot up or not                                   */
/*                                                                   */
/* Parameters: None                                                  */
/*                                                                   */
/*                                                                   */
/* Returns: BOOLEAN value of the nvram flag                          */
/*                                                                   */
/*********************************************************************/
BOOLEAN DLUTIL_GetAcquisitionNvramFlag();

/*********************************************************************/
/* Function: DLUTIL_SetAcquisitionNvramFlag                                    */
/*                                                                   */
/* Description: TO Set the NVRAM flag whether..*/
/*  the Acquisition required on boot up or not       */
/*                                                                   */
/* Parameters: _in_ BOOLEAN flag                    */
/*                                                                   */
/*                                                                   */
/* Returns: void                                                    */
/*                                                                   */
/*********************************************************************/
void DLUTIL_SetAcquisitionNvramFlag(_in_ BOOLEAN flag);

/*********************************************************************/
/* Function: DLUTIL_GetRemainingEntitlementExpirationDays            */
/*                                                                   */
/* Description:To retrieve remaining entitlement expiration days     */
/*                                                                   */
/* Parameters: None                                                  */
/*                                                                   */
/* Returns: USHORT - Entitlement Expiration Date                      */
/*********************************************************************/
USHORT DLUTIL_GetRemainingEntitlementExpirationDays(void);


/*********************************************************************/
/* Function: DLUTIL_GetAdDataSource                                    */
/*                                                                   */
/* Description: TO acquire type of data source used..*/
/*                                                                   */
/* Parameters: void                    */
/*                                                                   */
/*                                                                   */
/* Returns:DL_MEDIUM_MHC - Medium is MHC     */
/*             DL_MEDIUM_IP    - Medium is IP         */
/*********************************************************************/
DL_ACQUISITION_MEDIUM DLUTIL_GetAdDataSource(void);

/*********************************************************************/
/* Function: DLUTIL_GetSubscriberId                                  */
/*                                                                   */
/* Description:Function to retrieve the subscriber id from videoguard*/
/*                                                                   */
/* Parameters: None.                                                 */
/*                                                                   */
/* Returns: ULONG - Subscriber ID                                    */
/*********************************************************************/
ULONG DLUTIL_GetSubscriberId(void);

/*********************************************************************/
/* Function: DLUTIL_Init                                             */
/*                                                                   */
/* Description:Function to CMM RequestPartition                      */
/*                                                                   */
/* Parameters: None.                                                 */
/*                                                                   */
/* Returns: None                                                     */
/*********************************************************************/

void DLUTIL_Init (void);

/*********************************************************************/
/* Function : DLUTIL_GetEPGUILook                                    */
/*                                                                   */
/* Description: Function to get value of STB attribute UI look which */
/*              shall be used for downloading EPG ads targetted to   */
/*              boxes with specific UI type.                         */
/*                                                                   */
/* Parameters : void                                                 */
/*                                                                   */
/*                                                                   */
/* Returns  :   returns EPG UI look value as defined, else return 0  */
/*                                                                   */
/*********************************************************************/
UBYTE DLUTIL_GetEPGUILook (void);

#endif

