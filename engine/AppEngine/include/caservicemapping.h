/******************************************************************************
*           Copyright (c) Synamedia Limited 2019                                                       *
*                                                                             *
*           P R O P R I E T A R Y & C O N F I D E N T I A L                   *
*******************************************************************************
* The copyright of this code and related documentation together with          * 
*  any other associated intellectual property rights are vested in            * 
*  Synamedia Limited and may not be used except in accordance with the terms  * 
*  of the licence that you have entered into with Synamedia Limited.          * 
*  Use of this material without an express license from Synamedia Limited     *
*  shall be an infringement of copyright and any other intellectual           *
*  property rights that may be incorporated with this material.               *
*
*******************************************************************************
*
*  Product Name         : AppEngine
*  Task/Module Name     :
*  File Name            : caservicemapping.h
*  Author               : Satish
*  Originated           : 29/01/2019
*
*  Description          :
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */

#ifndef _CASERVICE_SQLITE_H_
#define _CASERVICE_SQLITE_H_

/*!
 * \file caservice_sqlite.h
 *
 * @brief   Interface API's for doing subscrbed or unsubscribed channel operations
 *
 *  Consists of various structures and function prototypes
 */

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define CA_FFS_SCHEMA       "ffs://"

#define CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH  (255)

/* Different possible States of Ca service mapping component.
CA_SERVICE_MAPPING_STATE_INIT --> System will be in this state during bootup. During this stage ca service mapping database is created
                        with the latest availabe ca service mapping modules (modules are fetched from network if new version
                        avilable else persisted modules are used to create DB).  After the persistence is complete, App is
                        notified about completion of ca service mapping init. Only After this notification applicaiton should
                        proceed further. From this state System should move to CA_SERVICE_MAPPING_STATE_READY.

CA_SERVICE_MAPPING_STATE_BUSY --> System will be in this state during ca service mapping database creation. If the DB creation is success,
                             swimlane(if any) is fetched form network. In this state no querries from application for
                            ca service mapping data are processed as the ca service mapping Db is in inconsistent state. From this state System
                            should move to CA_SERVICE_MAPPING_STATE_READY.

CA_SERVICE_MAPPING_STATE_READY--> System will be in this state after ca service mapping database creation and peristence of ca service mapping modules.
                            During this state application can querry for swimlane data. In the current state ca service mapping
                            system will initiate swimlane fetch. If there is new version of swimlane data available on
                            the network, the swimlane module fetch is initiated and on successful fecth system should
                            move to CA_SERVICE_MAPPING_STATE_BUSY during ca service mapping DB creation.
*/
typedef enum _CA_SERVICE_MAPPING_STATE
{
    CA_SERVICE_MAPPING_STATE_INIT,
    CA_SERVICE_MAPPING_STATE_BUSY,
    CA_SERVICE_MAPPING_STATE_READY
}CA_SERVICE_MAPPING_STATE;

typedef enum _SERVICE_SUBSCRIPTION_STATUS
{
   SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED = 0,
   SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED = 1,
   SERVICE_SUBSCRIPTION_STATUS_UNKNOWN = 2,
   SERVICE_SUBSCRIPTION_STATUS_FREE = 3
 } SERVICE_SUBSCRIPTION_STATUS;

typedef enum _SERVICE_SUBSCRIPTION_FLAG
{
   SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED = 0x1,
   SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED   = 0x2,
   SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE = 0x4
} SERVICE_SUBSCRIPTION_FLAG;

typedef enum _CA_SERVICE_MAPPER_STATUS
 {
    CA_SERVICE_MAPPER_STATUS_INVALID,
    CA_SERVICE_MAPPER_STATUS_SUCCESS,
    CA_SERVICE_MAPPER_STATUS_FAILURE,
    CA_SERVICE_MAPPER_STATUS_UPDATE
 } CA_SERVICE_MAPPER_STATUS;

typedef enum  _STORAGE_FILE_SYSTEM_TYPE
{
    STORAGE_FILE_SYSTEM_FFS,
    STORAGE_FILE_SYSTEM_RAM
} STORAGE_FILE_SYSTEM_TYPE;

typedef void (*CaServiceMapperStatusHandler)(CA_SERVICE_MAPPER_STATUS status);

/* Structure for ca service mapping .
module_version --> Version of the module acquired
module_name --> Name of the the module
module_size --> Module data size
module_data --> Pointer to the module data
*/
typedef struct _CA_SERVICE_MAPPING_MODULE
{
    ULONG module_handle;
    ULONG module_size;    
    UBYTE module_name[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH];
    UBYTE module_data[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH]; 
}CA_SERVICE_MAPPING_MODULE;

typedef struct _CA_SERVICE_MAPPING_INFO
{
    CA_SERVICE_MAPPING_STATE ca_service_mapping_state;
    CA_SERVICE_MAPPING_MODULE current_module;
    ULONG bootup_download_time;
    ULONG last_bitmap_update_time; 
}CA_SERVICE_MAPPING_INFO;

typedef enum _CA_SERVICE_PREP_STMT_INDEX
{
    CA_SERVICE_PREP_STMT_INDEX_GET_CA_SERVICE_IDS_COUNT  = 0,
    CA_SERVICE_PREP_STMT_INDEX_GET_CA_SERVICE_IDS_VALUES  = 1,
    CA_SERVICE_PREP_STMT_INDEX_UNKNOWN_CA_SERVICE_QUERY
} CA_SERVICE_PREP_STMT_INDEX;


/****************Function External to APPEngine******************************/

/****************************************************************************/
/* Function:     ENGAPICaServiceMappingGetServiceCAStatus                   */
/*                                                                          */
/* Description:  App engine API to check the service CA subscrption status  */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ service_locator                                        */
/*              _out_ is_subscribed                                         */
/****************************************************************************/
STATUS ENGAPICaServiceMappingGetServiceCAStatus(_in_ LOCATOR *service_locator,  
                                                _out_ SERVICE_SUBSCRIPTION_STATUS *srv_status);

/****************************************************************************/
/* Function:     ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler                   */
/*                                                                          */
/* Description:  Function to register with ca service status handler  */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ handler                                      */
/*              _out_ void                                      */
/****************************************************************************/
void ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler(CaServiceMapperStatusHandler handler);

/****************************************************************************/
/* Function:     ENGAPICaServiceMappingGetCaServiceMapperStatus                   */
/*                                                                          */
/* Description:  App engine API to get the CA service mapper status  */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ void                                       */
/*              _out_ CA_SERVICE_MAPPER_STATUS                                         */
/****************************************************************************/
CA_SERVICE_MAPPER_STATUS ENGAPICaServiceMappingGetCaServiceMapperStatus(void);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_GetServiceCAStatusMask                    */
/*                                                                          */
/* Description:  Function to get the CA service mask value                  */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ service_locator                                        */
/* Returns:     srv_sbr_mask................................................*/
/****************************************************************************/
LONG CASERVICEMAPPING_GetServiceCAStatusMask(_in_ LOCATOR *service_locator);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_GetServiceCAStatus                        */
/*                                                                          */
/* Description:  Function to check the service CA subscrption status        */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ service_locator                                        */
/*              _out_ is_subscribed                                         */
/****************************************************************************/
STATUS CASERVICEMAPPING_GetServiceCAStatus(_in_ LOCATOR *service_locator, 
                                           _out_ SERVICE_SUBSCRIPTION_STATUS *srv_status);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_PrepareCAServiceBitmap                    */
/*                                                                          */
/* Description:  Function to prepare the bit map block                      */
/*                                                                          */
/* Parameters:                                                              */
/****************************************************************************/
STATUS CASERVICEMAPPING_PrepareCAServiceBitmap(void);

/*********************************************************************/
/* Function: CASERVICEMAPPING_Init                               */
/*                                                                   */
/* Description:Initialize Ca service mapping                     */
/*                                                                   */
/* Parameters: STATUS                                                  */
/*       Return    :STATUS                                            */
/*********************************************************************/
STATUS CASERVICEMAPPING_Init(void);


/*********************************************************************/
/* Function: CASERVICEMAPPING_GetDiagnosticInfo                    */
/*                                                                   */
/* Description:Displaying Ca service mapping  DB info on diagnostics */
/*                                                                   */
/* Parameters: diaginfo_buffer,buffer_size                           */
/*       Return    :STATUS                                           */
/*********************************************************************/
STATUS CASERVICEMAPPING_GetDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size);


/*********************************************************************/
/* Function: CASERVICEMAPPING_HandleNewNIT                      */
/*                                                                   */
/* Description:compare service mapping DB version from NIT and DB in FFS*/
/*                                                                   */
/* Parameters: diaginfo_buffer,buffer_size                           */
/*       Return    :STATUS                                           */
/*********************************************************************/
void CASERVICEMAPPING_HandleNewNIT(void);

/*********************************************************************/
/* Function: CASERVICEMAPPING_CopyCompressFileToFFS                      */
/*                                                                   */
/* Description:Copying new servicemapping DB file to FFS*/
/*                                                                   */
/* Parameters: void                          */
/*       Return    :STATUS                                           */
/*********************************************************************/
STATUS CASERVICEMAPPING_CopyCompressFileToFFS(void);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_HandleUpdate                    */
/*                                                                          */
/* Description:  Process updates to the ca service mapping data             */
/*                                                                          */
/* Parameters:                                                              */
/****************************************************************************/
STATUS CASERVICEMAPPING_HandleUpdate(void);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_HandleAllSDTAquistion                    */
/*                                                                          */
/* Description:  Invoke to prepare the bit map block             */
/*                                                                          */
/* Parameters:                                                              */
/****************************************************************************/

void CASERVICEMAPPING_HandleAllSDTAquistion(void);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_HandleBitMapBlockVersionChange            */
/*                                                                          */
/* Description:  Invoked to prepare the bit map block if bitmap block version*/
/*               is changed in verifier                                     */
/*                                                                          */
/* Parameters:   version_number of the changed bitmap block                 */
/****************************************************************************/
void CASERVICEMAPPING_HandleBitMapBlockVersionChange(UBYTE version_number);

/****************************************************************************/
/* Function:     CASERVICEMAPPING_IsCAServiceIdAutorized                    */
/*                                                                          */
/* Description:  Function to check the CA service authorization status      */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ ca_service                                             */
/* Return       status                                                      */
/****************************************************************************/
BOOLEAN CASERVICEMAPPING_IsCAServiceIdAutorized(_in_ USHORT ca_service_id);
#endif
