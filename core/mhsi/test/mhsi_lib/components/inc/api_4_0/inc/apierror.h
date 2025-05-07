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
*  Project Name        :  GET
*  Task/Module Name    :  CORE System
*  File Name           :  apierror.h
*  Author              :  Susant Rathod
*  Originated          :  06/11/08
*
*  Description         :  Diagnostic Error Code Interfaces Implementation.
*                         Two API's are provided, one for getting error code
*                         information and other for setting error code
*                         information.
*
******************************************************************************/

#ifndef APIERROR_H
#define APIERROR_H

/*! \file apierror.h
 *  \brief API for Diagnostic Error Codes
 *
 *  This provides the interfaces for setting and getting the error code
 *  information.
 *
 */

/********************************************************************************
 *                                            MACROS                            *
 *******************************************************************************/

/*! \ingroup apierror_error_defines
 * @{
 */

#define DIAG_NO_ERROR                            0x0000    /*!< Error code in case of no error */

#define DIAG_ERROR_TYPE_MASK                     0x0F00
                                        /*!< Type masking error code used to get the error type */
#define OCT_ACQUISITION_BASE                     0x0100
                                        /*!< Base for OCT acquisition error codes */
#define OCT_ACQUISITION_UNSPECIFIED             (OCT_ACQUISITION_BASE + 1)
                                        /*!< Error Code for Unspecified OCT acquisition */
#define OCT_NOT_RECEIVED                        (OCT_ACQUISITION_BASE + 2)
                                        /*!< Error code for Unreceived OCT */
#define DEFAULT_REGION_MISSING                  (OCT_ACQUISITION_BASE + 3)
                                        /*!< Error code for unavailable default region */
#define OCT_MAX_ERROR                           (OCT_ACQUISITION_BASE + 4)
                                        /*!< Maximum Error Code for OCT */

#define CONF_DOC_ACQUISITION_BASE                0x0200
                                    /*!< Base for configuration document acquisition error codes*/
#define CONF_DOC_UNSPECIFIED                    (CONF_DOC_ACQUISITION_BASE + 1)
                                    /*!< Error code for configuration document not specified */
#define CONF_DOC_UNKNOWN                        (CONF_DOC_ACQUISITION_BASE + 2)
                                    /*!< Error code for unknown configuration document */
#define CONF_DOC_MAX_ERROR                      (CONF_DOC_ACQUISITION_BASE + 5)
                                    /*!< configuration document maximum error code */
/* Following are additional enums implemented for IP ZAPPER */
#define CONF_DOC_SERVER_UNREACHABLE             (CONF_DOC_ACQUISITION_BASE + 3)
                                    /*!< Error Code for unreachable configuration document server */
#define CONF_DOC_ACQUISITION_IN_PROGRESS        (CONF_DOC_ACQUISITION_BASE + 4)
                                    /*!< Error Code for acquisition of configuration document in progress */

#define LOCALISE_BASE                            0x0300
                        /*!< Base for Localisation error codes */
#define LOCALISE_UNSPECIFIED                    (LOCALISE_BASE + 1)
                        /*!< Error code for unspecified Localisation */
#define LOCALISE_OIG_NOT_DEFINED                (LOCALISE_BASE + 3)
                        /*!< Localisation error code for OIG server info not defined */
#define LOCALISE_SGW_NOT_DEFINED                (LOCALISE_BASE + 4)
                        /*!< Localisation error code for SGW server info not defined */
#define LOCALISE_SRM_NOT_DEFINED                (LOCALISE_BASE + 5)
                        /*!< Localisation error code for SRM server info not defined */
#define LOCALISE_XTVS_NOT_DEFINED               (LOCALISE_BASE + 6)
                        /*!< Localisation error code for XTVS server info not defined */
#define LOCALISE_SWDWLD_NOT_DEFINED             (LOCALISE_BASE + 7)
                        /*!< Localisation error code for software download server info not defined */
#define LOCALISE_SWDWLD_MCAST_NOT_DEFINED       (LOCALISE_BASE + 8)
                        /*!< Localisation error code for software download multicast server info not defined */

/* Following are additional enums implemented for IP ZAPPER */
#define LOCALISE_SI_GROUP_NOT_DEFINED           (LOCALISE_BASE + 9)
                        /*!< Localisation error code for SI group not defined */
#define LOCALISE_EMM_GROUP_NOT_DEFINED          (LOCALISE_BASE + 0xa)
                        /*!< Localisation error code for EMM group not defined */
#define LOCALISE_MAX_ERROR                      (LOCALISE_BASE + 0xB)
                        /*!< Localisation Maximum error code */

#define OIG_BASE                                 0x0400           /*!< Base for OIG server error codes */
#define OIG_UNSPECIFIED                         (OIG_BASE + 1)    /*!< Error code for unspecified OIG */
#define OIG_SERVER_UNREACHEABLE                 (OIG_BASE + 2)    /*!< Error code for unreachable OIG server */
#define OIG_OQTP_ERRORS                         (OIG_BASE + 3)    /*!< Error code for OIG OQTP errors */
#define OIG_CATALOGUE_RESPONSE_ERROR            (OIG_BASE + 4)    /*!< Error code for OIG Catalogue response error */
#define OIG_CLASSIFICATION_LIST_ERROR           (OIG_BASE + 5)
                                        /*!< Error code for OIG Classification list error */
#define OIG_ASSET_LIST_ERROR                    (OIG_BASE + 6)    /*!< Error code for OIG Asset list error */
#define OIG_ASSET_INFO_ERROR                    (OIG_BASE + 7)
                                        /*!< Error code for OIG Asset info (Media/URI/Synopsis) error */
#define OIG_SCHEDULE_ERROR                      (OIG_BASE + 8)    /*!< Error code for OIG Schedule error */
#define OIG_SERIES_ERROR                        (OIG_BASE + 9)    /*!< Error code for OIG Series error */
#define OIG_EVENT_EXTENDED_INFO_ERROR           (OIG_BASE + 10)
                                        /*!< Error code for OIG Extended event info error */
#define OIG_VOD_OFFER_ERROR                     (OIG_BASE + 11)   /*!< Error code for OIG VOD offer error */
#define OIG_FECM_QUERY_ERROR                    (OIG_BASE + 12)   /*!< Error code for OIG FECM query error */
#define OIG_MAX_ERROR                           (OIG_BASE + 13)   /*!< OIG Maximum Error Code */

#define VOD_SERVICE_GROUP_ID_ACQUISITION_BASE    0x0600
                                        /*!< Base for VOD service group ID acquisition error codes */
#define VOD_SERVICE_GROUP_ID_UNSPECIFIED        (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 1)
                                        /*!< Error code for unspecified VOD service group ID */
#define VOD_SERVICE_GROUP_ID_NIT_ABSENT         (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 2)
                                        /*!< VOD service group ID acquisitionerror code in absence of NIT */
#define VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 3)
                                        /*!< VOD service group ID acquisition error code in absence of Barker descriptor */
#define VOD_SERVICE_GROUP_BARKER_TUNE_FAIL      (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 4)
                                        /*!< VOD service group error code for tuning failure of Barker channel */
#define VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 5)
                                        /*!< VOD service group error code for failure due to insufficient resources */
#define VOD_SERVICE_GROUP_ID_MAX_ERROR          (VOD_SERVICE_GROUP_ID_ACQUISITION_BASE + 0xFFFF)
                                        /*!< VOD service group Maximum Error Code */
#define SGW_BASE                                 0x0700           /*!< Base for SGW server error codes */
#define SGW_UNSPECIFIED                         (SGW_BASE + 1)    /*!< Error code for unspecified SGW */
#define SGW_UNREACHEABLE                        (SGW_BASE + 2)    /*!< Error code for unreachable SGW server */
#define SGW_AUTHORISATION_ERROR                 (SGW_BASE + 3)    /*!< Error code for SGW authorisation error */
#define SGW_MAX_ERROR                           (SGW_BASE + 4)    /*!< SGW Maximum Error Code */

#define XTVS_BASE                                0x0800           /*!< Base for XTV server error codes */
#define XTVS_GET_METADATA_FAILED                (XTVS_BASE + 1)   /*!< Error code for metadata fetching failure, ULive01725143 */
#define XTVS_PAS_INFO_UNAVAILABLE               (XTVS_BASE + 2)   /*!< Error code for PAS info unavailable */
#define XTVS_PAS_NAME_RESOLUTION_FAILED         (XTVS_BASE + 3)   /*!< Error code for PAS name resolution failure */
                                        /*!< Error code for XTV retrieval of Asset key error */
#define XTVS_MAX_ERROR                          (XTVS_BASE + 4)
                                        /*!< XTV retrieval Maximum Error Code */

#define SRM_BASE                                 0X0900           /*!< Base for SRM server error codes */
#define SRM_UNSPECIFIED                         (SRM_BASE + 1)    /*!< Error code for unspecified SRM server */
#define SRM_UNREACHABLE                         (SRM_BASE + 2)    /*!< Error code for unspecified SRM server */
#define SRM_AUTHENTICATION_FAILURE              (SRM_BASE + 3)    /*!< Error code for SRM authorisation failure */
#define SRM_SESSION_FAILURE                     (SRM_BASE + 4)    /*!< Error code for SRM session failure */
#define SRM_SESSION_TERMINATED                  (SRM_BASE + 5)    /*!< Error code for SRM session termination */
#define SRM_INVALID_TUNING_PARAMS               (SRM_BASE + 6)
                                        /*!< Error code for SRM invalid tuning parameters */
#define SRM_INVALID_GRP_ID                      (SRM_BASE + 7)    /*!< Error code for SRM invalid Group id */
#define SRM_INVALID_ASSET_ID                    (SRM_BASE + 8)    /*!< Error code for SRM invalid Aroup id */
#define SRM_NOT_SUPPORTED                       (SRM_BASE + 9)    /*!< SRM Error code for request not supported */
#define SRM_INVALID_REQUEST                     (SRM_BASE + 0x0A)    /*!< SRM Error code for invalid request */
#define SRM_SERVER_ERROR                        (SRM_BASE + 0x0B)    /*!< SRM Error code for SRM server error */
#define SRM_SERVER_INTERNAL_ERROR               (SRM_BASE + 0x0C)    /*!< SRM Error code for SRM internal error */
#define SRM_BANDWIDTH_LIMIT_EXCEEDED            (SRM_BASE + 0x0D)    /*!< SRM Error code for bandwidth limit exceeded */
#define SRM_SESSION_IN_PROGRESS                 (SRM_BASE + 0x0E)    /*!< SRM Error code for session in progress */
#define SRM_PARAM_ERROR                         (SRM_BASE + 0x0F)    /*!< SRM Error code for param error  */
#define SRM_PRECONDITION_FAILURE                (SRM_BASE + 0x10)    /*!< SRM Error code for precondition failure  */
#define SRM_PAYMENT_REQUIRED                    (SRM_BASE + 0x11)    /*!< SRM Error code for payment required  */
#define SRM_DOWNSTREAM_FAILURE                  (SRM_BASE + 0x12)    /*!< SRM Error code for DOWNSTREAM FAILURE */
#define SRM_STREAM_MARKER_MISMATCH              (SRM_BASE + 0x13)    /*!< SRM Error code for STREAM MARKER MISMATCH  */
#define SRM_ENCRYPTION_ENGINE_FAILURE           (SRM_BASE + 0x14)    /*!< SRM Error code for ENCRYPTION ENGINE FAILURE  */
#define SRM_STREAM_BANDWIDTH_EXCEEDS            (SRM_BASE + 0x15)    /*!< SRM Error code for STREAM BANDWIDTH EXCEEDS  */
#define SRM_DOWNSTREAM_DESTINATION_UNREACHABLE  (SRM_BASE + 0x16)    /*!< SRM Error code for DOWNSTREAM DESTINATION UNREACHABLE  */
#define SRM_COMPONENT_ENCRYPTION_FAILURE        (SRM_BASE + 0x17)    /*!< SRM Error code for COMPONENT ENCRYPTION FAILURE  */
#define SRM_ECMG_SESSION_FAILURE                (SRM_BASE + 0x18)    /*!< SRM Error code for ECMG SESSION FAILURE  */
#define SRM_SESSION_TICKET_EXPIRED              (SRM_BASE + 0x19)    /*!< SRM Error code for TICKET EXPIRED  */
#define SRM_SESSION_PLAYOUT_RESUMED             (SRM_BASE + 0x1A)    /*!< SRM Error code for PLAYOUT RESUMED  */
#define SRM_SESSION_TERMINATED_HEART_BEAT_MISSED (SRM_BASE + 0x1B)    /*!< SRM Error code for HEART_BEAT_MISSED  */
#define SRM_SESSION_TERMINATED_ASSET_DELETED     (SRM_BASE + 0x1C)    /*!< SRM Error code for ASSET_DELETED   */
#define SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE (SRM_BASE + 0x1D) /*!< SRM Error code for RESOURCE_UNAVAILABLE  */
#define SRM_CLIENT_SESSION_TERMINATED               (SRM_BASE + 0x1E) /*!< SRM Error code for CLIENT SESSION TERMINATED  */
#define SRM_DATA_READ_ERROR                         (SRM_BASE + 0x1F) /*!< SRM Error code for DATA READ ERROR  */

/* ULive01712034 */
#define SRM_ASSET_NOT_FOUND                     (SRM_BASE + 0x20)
#define SRM_PARAM_NOT_UNDERSTOOD                (SRM_BASE + 0x21)
#define SRM_INVALID_CLIENT_SESSION              (SRM_BASE + 0x22)
#define SRM_INVALID_METHOD                      (SRM_BASE + 0x23)
#define SRM_UNSUPPORTED_TRANSPORT               (SRM_BASE + 0x24)
#define SRM_VERSION_NOT_SUPPORTED               (SRM_BASE + 0x25)
#define SRM_SERVICE_UNAVAILABLE                 (SRM_BASE + 0x26)

#define SRM_MAX_ERROR                           (SRM_BASE + 0xff)    /*!< SRM Maximum Error Code */

#define VOD_SERVER_COMM_BASE                     0X0a00
                                        /*!< Base for VOD server error codes */
#define VOD_SERVER_UNSPECIFIED                  (VOD_SERVER_COMM_BASE + 1)
                                        /*!< Error code for unspecified VOD server */
#define VOD_SERVER_UNREACHABLE                  (VOD_SERVER_COMM_BASE + 2)
                                        /*!< Error code for unspecified VOD server */
#define VOD_SERVER_SESSION_FAILURE              (VOD_SERVER_COMM_BASE + 3)
                                        /*!< Error code for VOD server session failure */
#define VOD_SERVER_SESSION_TERMINATED           (VOD_SERVER_COMM_BASE + 4)
                                        /*!< Error code for VOD server session termination */
#define VOD_SERVER_QAM_ABSENT                   (VOD_SERVER_COMM_BASE + 5)
                                        /*!< Error code for VOD server in absence of QAM */
#define VOD_SERVER_VOD_STREAM_ERROR             (VOD_SERVER_COMM_BASE + 6)
                                        /*!< VOD server error code for VOD stream error */
#define VOD_SERVER_NO_IP_VOD_STREAM             (VOD_SERVER_COMM_BASE + 7)
                                        /*!< Error code for VOD server in absence of IP VOD stream */
#define VOD_SERVER_PARAM_ERROR               (VOD_SERVER_COMM_BASE + 8)
                                        /*!< Error code for VOD server param error */
#define VOD_SERVER_INVALID_REQUEST           (VOD_SERVER_COMM_BASE + 9)
                                        /*!< Error code for VOD server invalid request */
#define VOD_SERVER_INVALID_RANGE             (VOD_SERVER_COMM_BASE + 0x0A)
                                        /*!< Error code for VOD server invalid range */
#define VOD_SERVER_NOT_SUPPORTED             (VOD_SERVER_COMM_BASE + 0x0B)
                                        /*!< Error code for VOD server not supported */
#define VOD_SERVER_PLAYOUT_STALLED           (VOD_SERVER_COMM_BASE + 0x0C)
                                        /*!< Error code for VOD server playout stalled */
#define VOD_SERVER_PRECONDITION_FAILURE      (VOD_SERVER_COMM_BASE + 0x0D)
                                        /*!< Error code for VOD server precondition failed */
#define VOD_SERVER_PLAYOUT_CANCELLED            (VOD_SERVER_COMM_BASE + 0x0E)
                                        /*!< Error code for VOD server playout cancelled  */
#define VOD_SERVER_PLAYOUT_STARTED              (VOD_SERVER_COMM_BASE + 0x0F)
                                        /*!< Error code for VOD server playout started  */
#define VOD_SERVER_COMPULSARY_QUIT              (VOD_SERVER_COMM_BASE + 0x10)
                                        /*!< Error code for VOD server compulsory quit  */
#define VOD_SERVER_LOCATE_AT_CURRENT_LIVE       (VOD_SERVER_COMM_BASE + 0x11)
                                        /*!< Error code for VOD server locate at current live  */
#define VOD_SERVER_SERVICE_NOT_SUBSCRIBED       (VOD_SERVER_COMM_BASE + 0x12)
                                        /*!< Error code for VOD server service not subscribed */
#define VOD_SERVER_SESSION_EXPIRED              (VOD_SERVER_COMM_BASE + 0x13)
                                        /*!< Error code for VOD server session expired  */
#define VOD_SERVER_BAD_FILE                     (VOD_SERVER_COMM_BASE + 0x14)
                                        /*!< Error code for VOD server bad file  */
#define VOD_SERVER_MISSING_FILE                 (VOD_SERVER_COMM_BASE + 0x15)
                                        /*!< Error code for VOD server missing file  */
#define VOD_SERVER_INSUFFICIENT_MDS_BANDWIDTH   (VOD_SERVER_COMM_BASE + 0x16)
                                        /*!< Error code for VOD server insufficient bandwidth  */
#define VOD_SERVER_RESOURCE_NOT_AVAILABLE       (VOD_SERVER_COMM_BASE + 0x17)
                                        /*!< Error code for VOD server resource not available  */
#define VOD_SERVER_UNKNOWN_ERROR                (VOD_SERVER_COMM_BASE + 0x18)
                                        /*!< Error code for VOD server error  */
#define VOD_SERVER_UNAUTHORIZED                 (VOD_SERVER_COMM_BASE + 0x19)
                                        /*!< Error code for VOD server unauthorized  */
#define VOD_SERVER_PLAYOUT_RESUMED              (VOD_SERVER_COMM_BASE + 0x1A)
                                        /*!< Error code for VOD server playout resumed  */
#define VOD_SERVER_TICKET_EXPIRED               (VOD_SERVER_COMM_BASE + 0x1B)
                                        /*!< Error code for VOD server ticket expired  */
#define VOD_SERVER_DOWNSTREAM_FAILURE           (VOD_SERVER_COMM_BASE + 0x1C)
                                        /*!< Error code for VOD server downstream failure  */
#define VOD_SERVER_CLIENT_SESSION_TERMINATED    (VOD_SERVER_COMM_BASE + 0x1D)
                                        /*!< Error code for VOD server finds client session terminated */
#define VOD_SERVER_ISSUE                        (VOD_SERVER_COMM_BASE + 0x1E)
                                        /*!< Error code for VOD server issue  */
#define VOD_SERVER_INTERNAL_ERROR               (VOD_SERVER_COMM_BASE + 0x1F)
                                        /*!< Error code for VOD server internal error  */                                        
#define VOD_SERVER_NO_BANDWIDTH_ERROR           (VOD_SERVER_COMM_BASE + 0x20)
                                        /*!< Error code for VOD server no bandwidth error  */                                        
#define VOD_SERVER_INVALID_ASSET_ERROR          (VOD_SERVER_COMM_BASE + 0x21)
                                        /*!< Error code for VOD server invalid asset error  */                                        
#define VOD_SERVER_PROXY_UNKNOWN_ERROR          (VOD_SERVER_COMM_BASE + 0x22)
                                        /*!< Error code for VOD server proxy unknown error  */                                        
#define VOD_SERVER_NAME_RESOLUTION_FAILED       (VOD_SERVER_COMM_BASE + 0x23)
                                        /*!< Error code for VOD server name resolution failed  */                                        
#define VOD_SERVER_PAYMENT_REQUIRED             (VOD_SERVER_COMM_BASE + 0x24)
                                        /*!< Error code for VOD server payment required error  */                                        
/* ULive01712034 */
#define VOD_SERVER_PARAM_NOT_UNDERSTOOD         (VOD_SERVER_COMM_BASE + 0x25)
#define VOD_SERVER_INVALID_CLIENT_SESSION       (VOD_SERVER_COMM_BASE + 0x26)
#define VOD_SERVER_INVALID_METHOD               (VOD_SERVER_COMM_BASE + 0x27)
#define VOD_SERVER_HEADER_INVALID_RANGE         (VOD_SERVER_COMM_BASE + 0x28)
#define VOD_SERVER_VERSION_NOT_SUPPORTED        (VOD_SERVER_COMM_BASE + 0x29)
#define VOD_SERVER_SERVICE_UNAVAILABLE          (VOD_SERVER_COMM_BASE + 0x2A)

#define VOD_SERVER_MAX_ERROR                    (VOD_SERVER_COMM_BASE + 0xff)
                                        /*!< VOD server Maximum Error Code */
#define VOD_GEN_BASE                             0X0b00
                                        /*!< Base for general VOD error codes */
#define VOD_GEN_UNSPECIFIED                     (VOD_GEN_BASE + 1)
                                        /*!< Unspecified general VOD error code */
#define VOD_GEN_CA_TICKET_ERROR                 (VOD_GEN_BASE + 2)
                                        /*!< Error code for general VOD CA ticket error */
#define VOD_GEN_CA_AUTHORISATION_ERROR          (VOD_GEN_BASE + 3)
                                        /*!< Error code for general VOD CA authorisation error */
#define VOD_GEN_SERVICE_REF_INVALID             (VOD_GEN_BASE + 4)
                                        /*!< General VOD error code for invalid service reference */
#define VOD_GEN_PLAY_ISSUE                      (VOD_GEN_BASE + 5)
                                        /*!< General VOD error code for play issue */
#define VOD_GEN_MAX_ERROR                       (VOD_GEN_BASE + 6)
                                        /*!< General VOD Maximum error code */

#define NETWORK_COMM_ERROR                       0X0c00
                                        /*!< Base for Network communication error codes */
#define NETWORK_COMM_UNSPECIFIED                (NETWORK_COMM_ERROR + 1)
                                        /*!< Unspecified Network communication error code */
#define NETWORK_COMM_SERVER_DOWN                (NETWORK_COMM_ERROR + 2)
                                        /*!< Network communication error code for server down */
#define NETWORK_COMM_NETWORK_LINK_DOWN          (NETWORK_COMM_ERROR + 3)
                                        /*!< Network communication error code for network link down */
#define NETWORK_COMM_DNS_ERROR                  (NETWORK_COMM_ERROR + 4)
                                        /*!< Network communication error code for DNS error */
#define NETWORK_COMM_CABLE_MODEM_ERROR          (NETWORK_COMM_ERROR + 5)
                                        /*!< Network communication error code for Cable modem error */
#define NETWORK_COMM_DHCP_NO_RESPONSE           (NETWORK_COMM_ERROR + 6)
                                        /*!< Network communication error code for no DHCP response */
#define NETWORK_COMM_DHCP_PARAM_MISSING         (NETWORK_COMM_ERROR + 7)
                                        /*!< Network communication error code for missing DHCP parameters */
#define NETWORK_COMM_MAX_ERROR                  (NETWORK_COMM_ERROR + 8)
                                        /*!< Network communication Maximum error code  */




#define HTTP_GENERAL_ERROR           (0x0D00)                  /* HTTP Player related Error */
#define HTTP_OK                      (HTTP_GENERAL_ERROR+0x01) /* HTTP Player no Error */
#define HTTP_ERROR_UNKNOWN           (HTTP_GENERAL_ERROR+0x02) /* Unknown error */
#define HTTP_REQUEST_TIMED_OUT       (HTTP_GENERAL_ERROR+0x03) /* We are not able to read data from server faster enough to continue playback. */
#define HTTP_BAD_SYNTAX              (HTTP_GENERAL_ERROR+0x04) /* The server doesn't understand the HTTP request sent by STB and responds with HTTP error code 400*/
#define HTTP_PROTOCOL_NOT_SUPPORTED  (HTTP_GENERAL_ERROR+0x05) /* HTTP Protocol is not supported by the STB */
#define HTTP_CONNECTION_FAILED       (HTTP_GENERAL_ERROR+0x06) /* The connection to specified URI has failed during Start of playback; */
#define HTTP_CONTENT_NOT_FOUND       (HTTP_GENERAL_ERROR+0x07) /* The requested content is not found in the server. In this case server responds with status code 404.*/
#define HTTP_INVALID_URL             (HTTP_GENERAL_ERROR+0x08) /* URL provided is not correct */
#define HTTP_OBJECT_REDIRECTED       (HTTP_GENERAL_ERROR+0x09) /* Redirection response(3xx) has come from server */
#define HTTP_INTERNAL_ERROR          (HTTP_GENERAL_ERROR+0x0A) /* HTTP Player internal Error */
#define HTTP_SERVER_ERROR            (HTTP_GENERAL_ERROR+0x0B) /* HTTP Player server related Error(5XX) */
#define HTTP_NETWORK_DOWN            (HTTP_GENERAL_ERROR+0x0C) /* Network is down */
#define HTTP_CONNECTION_REFUSED      (HTTP_GENERAL_ERROR+0x0D) /* connection refused by the server */
#define HTTP_ACCESS_FORBIDDEN        (HTTP_GENERAL_ERROR+0x0E) /* Server refuse to serve */
#define HTTP_NAME_LOOKUP_FAILED      (HTTP_GENERAL_ERROR+0x0F) /* Name Resolution failed */
#define HTTP_CONTENT_GONE            (HTTP_GENERAL_ERROR+0x10) /* The requested resource is no longer available or removed from server */

/*! @} */

/*******************************************************
 *    Data structure/type definitions                       *
 *******************************************************/

/*! \ingroup apierror_typedefs
 * @{
 */

/*! \brief Enum to specify the error code types
 * Errors are grouped into different categories
 * Each enum identifies which error category you are interested in
 */
typedef enum _diag_error_type
{
    UNKNOWN_ERROR_TYPE = -1,
    OCT_ACQUISITION = 0,
    CONF_DOC_ACQUISITION,
    LOCALISATION,
    OIG,
    SERVICE_GROUP_ID_ACQUISITION,
    SGW_COMM,
    XTVS_COMM,
    SRM_COMM,
    VOD_SERVER_COMM,
    VOD_GENERAL,
    NETWORK_COMM,
    LAST_ERROR_CODE,    /* To be used to Get last error that occured in the system */
    HTTP_GENERAL,       /* To be used to Get HTTP Specific error code */
    RTSP_GENERAL,		/* ULive01712034: To be used to get raw RTSP error code returned by SRM/VOD server */

    /* New error types should be added before the MAX_NUM_OF_DIAG_ERROR_TYPE only */
    MAX_NUM_OF_DIAG_ERROR_TYPE
}DIAG_ERROR_TYPE;

/*! \brief Place holder structure for the error information
 * Consists of Error Code value and the time when error occured
 */
typedef struct _diag_error_info
{
    ULONG      error_code;
    NDS_TIME   error_time;
}DIAG_ERROR_INFO;

/*! @} */

/*! \ingroup apierror_functions
 * @{
 */

/******************************************************************************
 * Function: APIGetDiagErrorInfo

 ******************************************************************************/
 /*!
 * \brief       This function retrieve the Error information for the specified
 *              error type.
 *
 * \param[in]   error_type     Specific error type
 * \param[out]  *error_info    Pointer to structure for getting the required error.
 *                             code, date and time when the error has occured.
 * \param[out]   *size         Pointer to size of error_info structure and returns
 *                             number of structures filled.
 *
 * \return      OK                  on success.
 *              NOT_OK              on failure
 *              ILLEGAL_PARAMETER   On passing Invalid parameter
 *
 ******************************************************************************/
STATUS APIGetDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                           DIAG_ERROR_INFO * error_info,
                           UBYTE * size);

/******************************************************************************
 * Function: APIStoreDiagErrorInfo

 ******************************************************************************/
 /*!
 * \brief       This function stores the error information for the specifed
 *              error type. This function is also used for resetting the error
 *              information.
 *
 * \param[in]   error_type     Specific error type
 * \param[in]   *error_info    Pointer to structure for store the required error
 *                             code, date and time when the error has occured.
 * \param[in]   size           Size of number of error_info structures to be stored
 *
 * \return      OK                  on success.
 *              NOT_OK              on failure
 *              ILLEGAL_PARAMETER   On passing Invalid parameter
 *
 ******************************************************************************/
STATUS APIStoreDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                             DIAG_ERROR_INFO *error_info,
                             UBYTE size);

/*! @} */

#endif /* APIERROR_H */

