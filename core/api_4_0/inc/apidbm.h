/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV - API 4
*  Task/Module Name    :  API DB MANAGER
*  File Name           :  apidbm.h
*  Author              :  J L Cunningham
*  Originated          :  25/01/96 09:22:05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   rameshbabup  $$Date:   Jun 22 2007 17:24:32  $
*
******************************************************************************/

#ifndef API_DBM_INCLUDED
#define API_DBM_INCLUDED

/*! \file apidbm.h
 *  \brief API for database manager(DBM).
 *
 *  The Database Manager is responsible for the servicing of acquisition requests for DVB tables from the Transport Stream.
 *   The DB Manager stores tables in its section memory.
 *
 */



 /**************
 *  typedefs  *
 **************/


 /*! \ingroup apidbm_general_types
 * @{
 */


 /*! \brief EIT SC number of days.
 */
typedef enum {DAYS_0_3, DAYS_4_7} EIT_SCHED_DAYS;

 /*! @} */


 /**************
 *  structs   *
 **************/

 /*! \ingroup apidbm_general_types
 * @{
 */
  /*! \brief external event payloads .
  */

/*! \brief  payload for new event information table(EIT)-present/future(pf) subtable. */
typedef struct pl_new_eit_pf_sub_table
{
    SERVICE_REF service;
} PL_NEW_EIT_PF_SUB_TABLE;

 /*! \brief  payload structure for new EIT-ref subtable. */
typedef struct pl_new_eit_ref_sub_table
{
    SERVICE_REF service;
} PL_NEW_EIT_REF_SUB_TABLE;

 /*! \brief  payload structure for new EIT-schedule subtable. */
typedef struct pl_new_eit_sch_sub_table
{
    SERVICE_REF service;
    EIT_SCHED_DAYS days;
} PL_NEW_EIT_SCH_SUB_TABLE;

 /*! \brief  payload structure for EIT Fast Load Complete structure. */
 typedef struct pl_eit_fast_load_complete
 {
     EIT_SCHED_DAYS days;
 } PL_EIT_FAST_LOAD_COMPLETE;

 /*! \brief  payload structure for new Bouquet Association (BAT) subtable. */
typedef struct pl_new_bat_sub_table
{
    USHORT  bouquet_id;
    UBYTE   version_number;
} PL_NEW_BAT_SUB_TABLE;

 /*! \brief  payload structure for new Network Information (NIT) subtable. */
typedef struct pl_new_nit_sub_table
{
    USHORT network_id;
} PL_NEW_NIT_SUB_TABLE;

 /*! \brief  payload structure for new Service Description(SDT) subtable. */
typedef struct new_sdt_sub_table
{
    USHORT transport_stream_id;
    USHORT original_network_id;
    BOOLEAN is_sdta;
} PL_NEW_SDT_SUB_TABLE;

 /*! \brief  payload structure for new Program Assocation Table(SDT) subtable. */
typedef struct _PL_NEW_PAT_SUB_TABLE_
{
    USHORT transport_stream_id;
    UBYTE  version;
} PL_NEW_PAT_SUB_TABLE;

 /*! \brief  payload structure for all Service Description(SDT) subtable collection status. */
typedef struct pl_all_sdt_collection_status
{
    SDT_COLLECTION_STATUS status;
} PL_ALL_SDT_COLLECTION_STATUS;

typedef struct _PDT_SUB_TABLE_DATA_
{
    TABLE_ID_COMBINATIONS sub_table_id_mask;
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
}PDT_SUB_TABLE_DATA;

typedef struct _AUX_SUB_TABLE_DATA
{
    /* AUX_DATA_COMP_TYPE Auxillary private Data component type */
    AUX_DATA_COMP_TYPE Aux_Comp_Type;

    /* Reserved for future use */
    ULONG Reserved;
}AUX_SUB_TABLE_DATA;

/*! \brief  payload structure for new pdt subtable. */
typedef struct _new_pdt_sub_table
{
    UBYTE table_id;

    /* PDT_DATA_TYPE */
    PDT_DATA_TYPE PDT_SubTableTypeTag;
    union
    {
        PDT_SUB_TABLE_DATA PDT_SubTableData;

        /* Auxillary private data type info */
        AUX_SUB_TABLE_DATA Aux_SubTableData;
    }PDT_Data;
}PL_NEW_PDT_SUB_TABLE;

 /*! \brief  payload structure for az data availibility. */
typedef struct pl_az_data_available
{
    USHORT no_of_events;
}PL_AZ_DATA_AVAILABLE;

 /*! \brief  payload structure for new PUSH CRID(Content Reference ID). */
typedef struct PL_NEW_PUSH_CRID
{
    DVB_EVENT_REF event_ref;
    ULONG     push_id;
    ULONG exp_date;
}PL_NEW_PUSH_CRID;


#define GMT_TIME 0x01
#define LOCAL_TIME 0x02

#ifdef ENABLE_EMD_SUPPORT
typedef enum
{
    SOURCE_INVALID      = 0x00,
    SOURCE_IP           = 0x01,
    SOURCE_BROADCAST    = 0x02,
    SOURCE_LAST
}METADATA_SOURCE;
#endif


typedef enum
{
    IP_NW_SOURCE, /*Time details are received from CMCD server / SNTP */
    SATELLITE_SOURCE /*Time details are received from TDT and TOT*/
}TIME_SOURCE;



typedef struct pl_time_retrieved
{
    USHORT TimeFlag; /*Flags or/and of GMT_TIME and LOCAL_TIME*/
    struct
    {
          ULONG local_time; /*gmt_time +- offset*/
          ULONG gmt_time;
    }time_type;
    TIME_SOURCE time_source;
}PL_TIME_RETRIEVED;


 /*! @} */


/*! \ingroup apidbm_general_types
 * @{
 *
 * \brief  PPV_MULTIOFFER_SUPPORT */


/*! \brief  structure of multioffer extension information requirements */
typedef struct multioffer_ext_info_req
{
   USHORT offer_id;
   USHORT reserved;
}MULTIOFFER_EXT_INFO_REQ;

  /*! \brief  structure of multioffer extension information res */
typedef struct multioffer_ext_info_res
{
   USHORT offer_id;
   USHORT ext_info_length;
   UBYTE *offer_ext_info;
} MULTIOFFER_EXT_INFO_RES;
 /*! @} */


 /**************
 *  typedefs  *
 **************/

 /*!  \ingroup apidbm_general_types
 *  @{
 */

 /*! \brief  event information requirement type  */
typedef enum
{
   REQ_SCH_EVENT_INFO_BY_TIME = 0,
   REQ_SCH_EVENT_SYNOPSIS,
   REQ_SCH_EVENT_INFO_BY_EVENTID,
   REQ_SCH_EXT_EVENT_INFO,
   REQ_SCH_EVENT_EPG_INFO,
   REQ_SCH_EVENT_CONTENT_IDENTIFIER,
   REQ_MULTIOFFER_EXT_INFO
} EVENT_INFO_REQ_TYPE;

 /*! \brief  event information res type  */
typedef enum
{
   RES_SCH_EVENT_INFO_BY_TIME = 0,
   RES_SCH_EVENT_SYNOPSIS,
   RES_SCH_EVENT_INFO_BY_EVENTID,
   RES_SCH_EXT_EVENT_INFO,
   RES_SCH_EVENT_EPG_INFO,
   RES_SCH_EVENT_CONTENT_IDENTIFIER,
   RES_MULTIOFFER_EXT_INFO
}EVENT_INFO_RES_TYPE;

  /*  @}  */

 /**************
 *  structs   *
 **************/
 /*! \ingroup apidbm_general_types
 * @{
 */


 /*! \brief  event information requirement structure  */
typedef struct event_info_req
{
    EVENT_INFO_REQ_TYPE req_type;
    union
    {
        MULTIOFFER_EXT_INFO_REQ multioffer_ext_info_req;
    } event_info_req_query;
} EVENT_INFO_REQ;

 /*! \brief  event information res structure  */
typedef struct event_info_res
{
    EVENT_INFO_RES_TYPE res_type;
    union
    {
        MULTIOFFER_EXT_INFO_RES multioffer_ext_info_res;
    }event_info_res_data;
}EVENT_INFO_RES;

 /*! \brief  payload for event information requirement status */
typedef struct pl_event_req_status
{
   TAG    tag;
   ULONG  error_code;
   ULONG  data;
} PL_EVENT_REQ_STATUS;


/*! \brief  payload for new time and date(TDT) sub-table*/
typedef struct pl_new_tdt_sub_table
{
    NDS_TIME nds_time;
} PL_NEW_TDT_SUB_TABLE;

 /*! \brief  payload for new offset(TOT) sub-table*/
typedef struct pl_new_tot_sub_table
{
    COUNTRY_CODE country;
    UBYTE region;
    LONG offset;
} PL_NEW_TOT_SUB_TABLE;

 /*ULive01119273-[VIASAT OTT] [Port to main]
 New event posting required after acquiring NIT */
 /*! \brief  cmdc service list acquisition status */
 typedef enum _service_list_acq_status_
 {
    SERVICE_LIST_ACQ_STATUS_ACQUIRED,
    SERVICE_LIST_ACQ_STATUS_TIMEOUT,
    SERVICE_LIST_ACQ_STATUS_SAC_TIMEOUT_ERROR
 } SERVICE_LIST_ACQ_STATUS;
  /*ULive01119273-[VIASAT OTT] [Port to main]
 New event posting required after acquiring NIT */
 /*! \brief  payload cmdc service list acquisition status*/
 typedef struct pl_ip_service_list_acquired
 {
    USHORT bouquet_id;
    SERVICE_LIST_ACQ_STATUS serv_list_acq_status;
    UBYTE frontend_delivery_tag; /*mainly used for hybrid services*/
    UBYTE ip_delivery_stream_type;
 }PL_SERVICE_LIST_ACQUIRED;

/* !@} */

/* external functional interface */

/*!  \ingroup apidbm_return_types
 *  @{
 */
#define BAT_BOUQUET_ENABLED         OK   /* status return */    /*!< Bouquet association table wit bouquet enabled   */
#define BAT_MAX_BOUQUETS_ENABLED    0xDB00          /*!< Bouquet association table wit maximum bouquet enabled    */

#define BAT_BOUQUET_DISABLED        OK   /* status return */    /*!< Bouquet association table wit bouquet disabled    */
#define BAT_BOUQUET_NOT_ENABLED     0xDB01          /*!< Bouquet association table wit bouquet not enabled    */

#define EIT_SERVICE_ENABLED         OK   /* status returns */   /*!< Event information table service enabled   */
#define EIT_MAX_SERVICES_ENABLED    0xDB02          /*!< Event information table maximum services disabled   */

#define EIT_SERVICE_DISABLED        OK   /* status returns */   /*!< Event information table service disabled  */
#define EIT_SERVICE_NOT_ENABLED     0xDB03          /*!< Event information table service not enabled   */

#define PDT_SUB_TABLE_ENABLED       OK   /* status return */    /*!< Program Description (PDT) sub-table enabled   */
#define PDT_MAX_SUB_TABLES_ENABLED  0xDB04          /*!< Program Description (PDT) maximum sub-tables enabled   */

#define PDT_SUB_TABLE_DISABLED      OK   /* status return */    /*!< Program Description (PDT) sub-table disabled    */
#define PDT_SUB_TABLE_NOT_ENABLED   0xDB05          /*!< Program Description (PDT) sub-table not enabled    */

#define LMT_SUB_TABLE_ENABLED       OK   /* status return *//*!< lmt sub-table enabled  */
#define LMT_MAX_SUB_TABLES_ENABLED  0xDB06          /*!< lmt maximum sub-tables enabled    */

#define LMT_SUB_TABLE_DISABLED      OK   /* status return */    /*!< lmt sub-table disabled   */
#define LMT_SUB_TABLE_NOT_ENABLED   0xDB07          /*!< lmt sub-table not enabled    */

#define SMT_SUB_TABLE_ENABLED       OK   /* status return *//*!< service monitor sub-table enabled   */
#define SMT_MAX_SUB_TABLES_ENABLED  0xDB08          /*!< service monitor maximum sub-tables enabled    */

#define SMT_SUB_TABLE_DISABLED      OK   /* status return */    /*!< service monitor sub-table disabled   */
#define SMT_SUB_TABLE_NOT_ENABLED   0xDB09          /*!< service monitor sub-table not enabled   */

#define EMT_SUB_TABLE_ENABLED       OK   /* status return *//*!< emt sub-table enabled    */
#define EMT_MAX_SUB_TABLES_ENABLED  0xDB0A          /*!< emt maximum sub-tables disabled   */

#define EMT_SUB_TABLE_DISABLED      OK   /* status return */    /*!< emt sub-table disabled    */
#define EMT_SUB_TABLE_NOT_ENABLED   0xDB0B          /*!< emt sub-table not enabled    */

#define BAT_SUBTABLE_EXISTS         0xDB0C  /*!< Bouquet association table: A subtable with same bouquet_id already exists */

#define RESERVED_BOUQUET_ID     (0x0000)  /*!< As specified in ETR 101162v010201 */
 /* @} */

 /**************
 *  Protos    *
 **************/

 /*! \ingroup apidbm_functions
 * @{
 */


 /****************************************************************************
 *
 *  Function Name : APIEnableBouquet
 *
 ******************************************************************************/
 /*!
 *  \brief                      Enables the DB manager to acquire specific BAT sub-table and to update wtith the information in the sub-table
 *
 *  \param[in]              bouquet_id                                   specifies the BAT sub-table to acquire
 *  \return                   STATUS                                        Value returned by the "Action" function
 *                               OK,  BAT_MAX_BOUQUETS_ENABLED,  ERROR
 * \sa                apidbm_return_types
 ******************************************************************************/
STATUS APIEnableBouquet(USHORT bouquet_id);
 /****************************************************************************
 *
 *  Function Name : APIDisableBouquet
 *
 ******************************************************************************/
 /*!
 *  \brief                   This function disables the acquisition of the current BAT sub-table.
 *
 *  \param[]              none
 *  \return                 STATUS                                         Value returned by the "Action" function
 *                             OK,  BAT_BOUQUET_NOT_ENABLED,  ERROR
 * \sa              apidbm_return_types
 ******************************************************************************/
STATUS APIDisableBouquet(void);

 /****************************************************************************
 *
 *  Function Name : APIEnableEitService
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function enables the DB Manager to acquire an EIT sub-table for a specific
 *                            service and to update the database with the information in the sub-table.
 *                            EIT-SCH and EIT-REF are being acquired as global tables
 *                            (no xconnecion necessary). The EIT-PF can be acquired in
 *                            several xconnections internally but from the application point of
 *                            view, it is a common table.
 *
 *  \param[in]          *service_ref                                  Pointer to the service reference (service, transport stream and original network
 *                                                                              identifications) of the service  for which the EIT sub-table is to be acquired.
 *  \param[in]           table                                           The type of EIT sub-table to acquire (present/following, reference or schedule).
 *
 *  \todo                   database table structures, scheduler strutures, etc.
 *  \return                STATUS                                        OK,   EIT_MAX_SERVICES_ENABLED,  ERROR
 * \sa             apidbm_return_types
 *
 ******************************************************************************/
STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table);
 /****************************************************************************
 *
 *  Function Name : APIDisableEitService
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function disables the acquisition of an EIT sub-table for a specific service.
 *                            EIT-SCH and EIT-REF are being acquired as global tables
 *                            (no xconnecion necessary). The EIT-PF can be acquired in
 *                            several xconnections internally but from the application point of
 *                            view, it is a common table.
 *
 *  \param[in]          *service_ref                           Pointer to the service reference (service, transport stream and original
 *                                                                        network identifications) of the service for which the EIT sub-table is to be disabled.
 *  \param[in]           table                                    The type of EIT sub-table to disable (present/following, reference or schedule).
 *  \todo                   database table structures, scheduler strutures, etc.
 *  \return                STATUS                                OK,  EIT_SERVICE_NOT_ENABLED, ERROR
 * \sa             apidbm_return_types
 *
 ******************************************************************************/
STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table);
 /****************************************************************************
 *
 *  Function Name : APIDisableAllEitServices
 *
 ******************************************************************************/
 /*!
 *  \brief                    This function disables the acquisition of all the EIT sub-tables of a specific table type.
 *
 *  \param[in]             table                                                The type of EIT sub-table to disable (present/following,
 *                                                                                     reference or schedule).
 *  \todo                     database table structures, scheduler strutures, etc.
 *  \return                  STATUS                                           OK,  ERROR
 *
 ******************************************************************************/
STATUS APIDisableAllEitServices(TABLE_TYPE table);

 /****************************************************************************
 *
 *  Function Name : APICommenceScheduleOrder
 ******************************************************************************/
 /*!
 *  \brief                  This function enables schedule ordering. When enabled, the DB Manager
                               builds up a list of EIT schedule sub-tables to be acquired rather than acquiring
                               them immediately. The function APIFinishScheduleOrder (see Section 3.3.5)
                               can then be called to sort the list and set up the hardware to acquire the subtables
                               in the minimum time possible.
 *
 *  \param[]              none
 *  \todo                   internal variables in ProcessSchedulerOrder.
 *  \return                STATUS                                              Ok
 *
 ******************************************************************************/
STATUS APICommenceScheduleOrder(void);
 /****************************************************************************
 *
 *  Function Name : APIFinishScheduleOrder
 ******************************************************************************/
 /*!
 *  \brief                      Sort the services in the list that has been built up since
 *                                APICommenceScheduleOrder was last called according to the
 *                                original_network_id and service_id elements of their SERVICE_REF
 *                                data structures.
 *                                This function disables schedule ordering and sets up the Database Manager
 *                                 to acquire the EIT schedule sub-table
 *                                for each service in turn. If resources are available to acquire
 *                                all the sub-tables then return with a STATUS of OK. If resources
 *                                are not available to acquire all the sub-tables then set up the
 *                                Database Manager to acquire as many of the sub-tables as
 *                                possible and return with a non-zero error code STATUS.
 *                                If the request cannot be processed internally within a reasonable
 *                                timescale then return with a non-zero error code STATUS.
 *
 *  \param[]                 none
 *  \todo                      database and scheduler
 *  \return                    STATUS                                    OK,  EIT_MAX_SERVICES_ENABLED, ERROR
 * \sa                    apidbm_return_types
 *
 ******************************************************************************/
STATUS APIFinishScheduleOrder(void);

 /****************************************************************************
 *
 *  Function Name : APISetNetworkId
 ******************************************************************************/
 /*!
 *  \brief                      This function specifies the Network ID to be used by Core, validate the ID received from NIT table collection.
 *
 *  \param[in]              network id                                  broadcaster's network id
 *
 *  \return                   OK if succesful
 *                               NOT_OK
 *
 ******************************************************************************/
STATUS APISetNetworkId(USHORT network_id);
 /****************************************************************************
 *
 *  Function Name : APISetTablePID
 ******************************************************************************/
 /*!
 *  \brief                            To set the non standard PID values for the SI/PSI tables.
 *  \param[in]                    table_type                           Table Type.
 *  \param[in]                    pid                                      Table PID value

 *  \return                         STATUS                               OK, INVALID_PARAMETER
 *
 ******************************************************************************/
STATUS APISetTablePID(TABLE_TYPE table_type, USHORT pid);
/****************************************************************************
 *
 *  Function Name : APISetTableTimeOut
 ******************************************************************************/
 /*!
 *  \brief                              To set time-out values for SI/PSI tables
 *  \param[in]                      table_type                       table type
 *  \param[in]                      timeout                           Table Timeout value in units of 10msec E.g. 200 means 2 sec
 *  \param[in]                      other                               FALSE if Table is Actual and TRUE if Table is Other
 *
 *  \return                           STATUS                            FEATURE_NOT_SUPPORTED, INVALID_PARAMETER,  OK
 *
 ******************************************************************************/
STATUS APISetTableTimeOut(TABLE_TYPE table_type,BOOLEAN Other, USHORT timeout);

/****************************************************************************
 *
 *  Function Name : APIRegisterNITPassphrase
 ******************************************************************************/
/*!
 *  \brief            This API is used to register NIT passphrase to support
 *                        Signed NIT feature in Core.
 *  \param[in]        num_nit_passphrases            Number of NIT passphrases
 *                                                that are to be registered with this call.
 *  \param[in]        *nit_passphrase                pointer to filled NIT
 *                                                               passphrase structure.
 *
 *  \return           OK                             Success
 *                    INVALID_PARAMETER                         If the passphrase_length
 *                                                   of any one passphrase is greater
 *                                                   than MAX_NIT_PASSPHRASE_LENGTH.
 *                     NOT_OK                        If the number of nit passphrases
 *                                                   is greater than
 *                                                   MAX_NUM_NIT_PASSPHRASES.
 ******************************************************************************/
STATUS APIRegisterNITPassphrase(UBYTE num_nit_passphrases, NIT_PASSPHRASE *nit_passphrase);

/****************************************************************************
 *
 *  Function Name : APIRegisterBATPassphrase
 ******************************************************************************/
 /*!
 *  \brief          This API is used to register BAT passphrase to support
 *                  Signed BAT feature in Core.
 *
 *  \param[in]      num_bat_passphrases                number of BAT passphrase to be registered
 *  \param[in]      bat_passphrase                     pointer to the array of BAT passphrase structure
 *
 *  \return         STATUS                             INVALID_PARAMETER,  OK, NOT_OK
 *
 ******************************************************************************/
STATUS APIRegisterBATPassphrase(UBYTE num_bat_passphrases, BAT_PASSPHRASE *bat_passphrase);


/* PPV_MULTIOFFER_SUPPORT */
/****************************************************************************
 *
 *  Function Name : APIRequestEventInfo
 ******************************************************************************/
 /*!
 *  \brief                              The API gives offer extended information for the given offer ID
 *
 *  \param[in,out]                 *tag                                Offer reference tag, application shall give this tag as NULL for
 *                                                                               the first call and in the second call, application can pass the tag value extracted
 *                                                                               from the payload of EV_EVENT_REQ_STATUS
 *  \param[in]                     *event_info_req                 Holds the offer extended information (At present, this structure has only offer_id) to be retrieved
 *  \param[in,out]               *event_info_res                  In the second call, application fills offer extend info length and offer_id and allocates memory
 *                                                                               to copy the extended information for the given length
 *
 *  \return                          STATUS                             STATUS_AYSNC - for first call
 *                                                                               STATUS_SYNC - for second call
 *
 ******************************************************************************/
STATUS APIRequestEventInfo (TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res);
 /****************************************************************************
 *
 *  Function Name : APICancelEventRequest
 ******************************************************************************/
 /*!
 *  \brief                          This API can be used to cancel an ongoing asynchronous request or all the ongoing asynchronous requests
 *
 *  \param[in]                  tag                                     Tag returned by APIRequestEventInfo()
 *  \param[in]                  flag                                    The values shall beQUERY_ SPECIFIED, QUERY_ALL
 *  \return                       STATUS                              OK - Success
 *                                                                             NOT_OK - Failure
 *                                                                             PARAMETER_ERROR - Failure
 *
 ******************************************************************************/
STATUS APICancelEventRequest( ULONG flag, TAG tag );
 /****************************************************************************
 *
 *  Function Name : APIGetTableTimeOut
 ******************************************************************************/
 /*!
 *  \brief                          To get time-out values for SI/PSI tables
 *  \param[in]                      table_type  table type
 *  \param[out]                     timeout     Table Timeout value in units of 10msec E.g. 200 means 2 sec
 *  \param[in]                      other       FALSE if Table is Actual and TRUE if Table is Other
 *
 *  \return                         STATUS      FEATURE_NOT_SUPPORTED, INVALID_PARAMETER,  OK
 *
 ******************************************************************************/
 STATUS APIGetTableTimeOut(TABLE_TYPE table_type,BOOLEAN Other, USHORT *timeout);

 /*******************************************************************************
 *
 *  Function Name : APITOTOffsetReceivedFromGatway
 *  Description   : Receive updated TOT offset from Gateway .
 *  Parameters    : [in] new tot offset value,
 *
 *  Returns       : Value returned by the "Action" function.
 *  Comments      : Asynchronous
 *******************************************************************************/
 STATUS APISetTOTOffsetReceivedFromGatway(COUNTRY_CODE country, UBYTE region,LONG totOffset);

/*! @}  */

 /****************************************************************************
 *
 *  Function Name : APIEnableSKEVTBTableAcquisition
 *
 ******************************************************************************/
 /*!
 *  \brief  This function enables the DB Manager to acquire an SKEVTB sub-table for a specific
 *  \service and to update the database with the information in the sub-table.
 *  \SKEVTB-SCH is being acquired as global tables.
 *
 *  \param[in] table The type of SKEVTB sub-table to acquire.
 *
 *  \todo database table structures, scheduler strutures, etc.
 *  \return  STATUS  OK, ERROR
 *  \sa apidbm_return_types
 *
 ******************************************************************************/
STATUS APIEnableSKEVTBTableAcquisition(TABLE_TYPE table);
 /****************************************************************************
 *
 *  Function Name : APIDisableSKEVTBTableAcquisition
 *
 ******************************************************************************/
 /*!
 *  \brief This function disables the acquisition of an SKEVT sub-table for a specific service.
 *  \SKEVTB-SCH is being acquired as global tables (no xconnecion necessary).
 *
 *  \param[in] table The type of SKEVTB sub-table to disable.
 *  \todo  database table structures, scheduler strutures, etc.
 *  \return STATUS OK,  SKEVTB_SERVICE_NOT_ENABLED, ERROR
 *  \sa apidbm_return_types
 *
 ******************************************************************************/
STATUS APIDisableSKEVTBTableAcquisition(TABLE_TYPE table);

 /****************************************************************************
 *
 *  Function Name : APISetBDLServicesForSKEVTBAcquisition
 *
 ******************************************************************************/
 /*!
 *  \brief This function send BDL service references to skevtb section parsing.
 *
 *  \param[in] SERVICE_REF of type BDL service reference type pointer.
 *  \param[in] num_bdl_services of type Number of BDL services in bouquet.
 *  \return STATUS OK,  after posting BDL service reference in queue.
 *  \sa apidbm_return_types
 *
 ******************************************************************************/
STATUS APISetBDLServicesForSKEVTBAcquisition(const SERVICE_REF *service_ref,
                                                     USHORT num_bdl_services);

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
typedef void (*NotifySIAvailableCallback)(USHORT table_type,
                                              XCONNECTION_HANDLE xconnection);

/****************************************************************************
*
*  Function Name : APIRegisterSIUpdateNotification
*
******************************************************************************/
/*!
*  \brief This function register the new SI (NIT or PMT or SDT or SDTA update
*          notification via NotifyNewNitAvailableCallback function.
*
*  \param[in] TABLE_TYPE si_table_type
*  \param[in] TID_EXTENSIONS tid_extensions
*  \param[in] XCONNECTION_HANDLE xconnection
*  \param[in] NotifySIAvailableCallback notifySIAvailableCallback
*
******************************************************************************/
STATUS APIRegisterSIUpdateNotification(TABLE_TYPE si_table_type,
               TID_EXTENSIONS tid_extensions, XCONNECTION_HANDLE xconnection,
               NotifySIAvailableCallback notifySIAvailableCallback);

/****************************************************************************
*
*  Function Name : APIUnRegisterSIUpdateNotification
*
******************************************************************************/
/*!
*  \brief This function un register the all SI callbacks (NIT or PMT or SDT
*         or SDTA).
*
*  \param[in] TABLE_TYPE table_type.
*
******************************************************************************/
STATUS APIUnRegisterSIUpdateNotification(TABLE_TYPE table_type);
/* END_IRIS_DATA_SER_DISCOVERY */

#endif

