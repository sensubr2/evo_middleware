/*****************************************************************************
*  Copyright (c) 1996-2012  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : Core
*  Task/Module Name     : GPRSM Manager
*  File Name                   : apigprsm.c
*  Author                        : Siyu CHEN
*  Originated                  : July, 2012
*  Description                 : GPRSM API implementation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Siyu  $$Date:   July 2012  $
*  $Revision:   2.00  $$Author:   Siyu  $$Date:   Sept 2012  $
******************************************************************************/

#ifndef API_GPRSMM_H
#define API_GPRSMM_H

/**************
 *  Defines   *
 **************/
/*! \ingroup apigprsmm_defines
 * @{
 */
/*! \brief GPRSMM Event to Engine: GPRS scan for station list is finished. EV_GPRS_SCAN_FINISHED event with success status in payload. If the scan is failed due to unavailability of the device EV_GPRS_SCAN_FINISHED event with failure status in payload is sent. */
#define EV_GPRS_SCAN_FINISHED   (0x00070206UL)

/*! \brief GPRSMM Event to Engine: GPRS status obtained from GPRSM/Verifier. GPRS module status can be checked in the payload : PL_GPRS_STATUS. */
#define EV_GPRS_STATUS  (0x00070207UL)

#ifndef MAX_IP_DELIVERY_NAME_LENGTH
#define MAX_IP_DELIVERY_NAME_LENGTH (48)
#endif

#ifndef IPV6_ADDRESS_LENGTH
#define IPV6_ADDRESS_LENGTH (16)   /*!< IP address length in case of  IPV6 */
#endif

/*! @} */

/*************
 * Datatypes *
 ************/
/*! \ingroup apiupnp_structs
 * @{
 */
/*! \brief  GPRSM properties type: like GPRSM imei, GPRSM SW version. */
typedef enum _GPRS_PROPERTIES_TYPE_
{
    GPRS_PROPERTIES_TYPE_IMEI = 0,
    GPRS_PROPERTIES_TYPE_VERSION = 1
} GPRS_PROPERTIES_TYPE;


/*! \brief  enum for ENUM_GPRS_SCAN_STATUS. */
typedef enum _ENUM_GPRS_SCAN_STATUS_
{
    GPRS_SCAN_SUCCESS = 0,
    GPRS_SCAN_FAILED_DEVICE_UNAVAILABLE = 1
} ENUM_GPRS_SCAN_STATUS;

/*! \brief  Payload for EV_GPRS_SCAN_FINISHED. */
typedef struct _PL_GPRS_SCAN_STATUS_
{
    ENUM_GPRS_SCAN_STATUS gprs_scan_status;
} PL_GPRS_SCAN_STATUS;


/*! \brief enum for ENUM_GPRS_STATUS. */
/* 
GPRS_STATUS_INACTIVE    11  GPRS device is not responsive; EPGE can treat this as not alive.
GPRS_STATUS_ACTIVE  12  GPRS device is active; EPGE should wait for this event to start scanning or any other GPRS related activities.
GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS     13 Nothing is returned in K seconds after trying to get the location lock information.
GPRS_STATUS_NO_SYNC_WORD_RSP 14 SYNC_WORD_RSP is not returned.
GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY  15  Location lock information (Committed Station List) is sent successfully( the location lock module returns OK)
GPRS_STATUS_STATION_LIST_SENT_FAILED 16 Location lock information (Committed Station List) is failed to send ( the location lock module returns ERROR)
*/
typedef enum _ENUM_GPRS_STATUS_
{
    GPRS_STATUS_INACTIVE = 11,
    GPRS_STATUS_ACTIVE = 12,
    GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS = 13,
    GPRS_STATUS_NO_SYNC_WORD_RSP = 14,
    GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY = 15,
    GPRS_STATUS_STATION_LIST_SENT_FAILED = 16
} ENUM_GPRS_STATUS;

/*! \brief  Payload for EV_GPRS_STATUS. */
typedef struct _PL_GPRS_STATUS_
{
    ENUM_GPRS_STATUS gprs_status;
} PL_GPRS_STATUS;


/*! \brief  GPRSM properties like GPRSM imei, GPRSM SW version. */
typedef union _gprs_propeties
{
    ULONG   imei;
    ULONG   version;
} GPRS_PROPERTIES;

/*! \brief  GPRSM position server IP setting. */

/*! \brief IP(Internet Protocol) address for IPV4 and IPV6 */
#if !defined(APITYPE_H)
typedef struct cIpAddress
{
    UBYTE   type;
    union
    {
        ULONG   IPv4_Address;
        UBYTE   IPv6_Address [IPV6_ADDRESS_LENGTH];
    }address;

}IPADDRESS;
#endif

typedef struct _ip_setting_params
{
    USHORT port;
    UBYTE address_type;
    union
    {
        UBYTE host_name[MAX_IP_DELIVERY_NAME_LENGTH];
        IPADDRESS ip_address;
    } address;
} IP_SETTING_PARAMS;

/*! \brief  GPRSM station list properties. */
typedef struct _gprs_station_properties
{
    USHORT  mcc;
    USHORT  mnc;
    USHORT  lac;
    USHORT  ci;
    ULONG   bsic;
    UBYTE   signal_strength;
} GPRS_STATION_PROPERTIES;
/*! @} */


/*************
 * Fonctions *
 ************/
/*! \ingroup apiupnp_fonctions
 * @{
 */
/*******************************************************************************
 *
 *  Function Name : APIGPRSSetIPSettings
 *
 ******************************************************************************/
/*!
 *  \brief              This function sets below mentioned IP setting information.
 *                        Before calling this API GPRSM is expected to be embedded in STB and it is active.
 *
 *  \param[in]       IP_SETTING_PARAMS *params - IP setting parameters
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        INVALID_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSSetIPSettings(IP_SETTING_PARAMS *params);

/*******************************************************************************
 *
 *  Function Name : APIGPRSStartScan
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: GPRSM is active, GPRS_STATUS_ACTIVE is sent.
 *                        This function starts/restarts GPRS scan for station list.
 *
 *  \param[in]         void - void
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed
 *
 ******************************************************************************/
STATUS APIGPRSStartScan (void);

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetStationList
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition:This should get called once after APIGPRSStartScan() is called and its successful event is received
 *                        This function gets GPRS station list
 *
 *  \param[in]         UBYTE  gprs_station_cnt  - Then number of stations in the list expected at the maximum
 *  \param[out]         UBYTE *result_cnt  - The actual number of stations stored into the properties
 *  \param[out]         GPRS_STATION_PROPERTIES *properties  - GPRS station properties will be stored into this output buffer
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        INVALID_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSGetStationList (UBYTE gprs_station_cnt, UBYTE *result_cnt, GPRS_STATION_PROPERTIES *properties);

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetProperties
 *
 ******************************************************************************/
/*!
 *  \brief              This function gets GPRS properties
 *
 *  \param[in]         GPRS_PROPERTIES_TYPE  type  - Type of the property requested
 *  \param[out]         GPRS_PROPERTIES*  properties  - Property of the requested type's
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        INVALID_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSGetProperties(GPRS_PROPERTIES_TYPE type, GPRS_PROPERTIES *properties);

/*******************************************************************************
 *
 *  Function Name : APIGPRSCommitStationList
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: This should get called once after APIGPRSStartScan() is called and its successful event is received
 *                        This function commits the GPRS station list received
 *
 *  \param[in]      void - void
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        INVALID_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSCommitStationList (void);

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetBaseStationCount
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: This should get called once after APIGPRSStartScan() is called and its successful event is received
 *
 *  \param[out]         UBYTE *gprs_base_station_cnt  - The count number of base station received during the Scan.
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed, gprs_base_station_cnt == NULL
 *
 ******************************************************************************/
STATUS APIGPRSGetBaseStationCount (UBYTE *gprs_base_station_cnt);

/*! @} */
#endif


