/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  apiprov.h
*  Author              :  Susant Rathod
*  Originated          :  04/12/07
*
*  Description         :  Header file for the API functions related to
*                      :  the provision manager
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef API_PROVISION_MANAGER_H
#define API_PROVISION_MANAGER_H

/*! \file apiprov.h
 *
 * \brief API for functions related to the provision manager.
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup apiprov_defines
 * @{
 */
#define URL_SIZE                (256)   /* URL length  */
#define MAX_PROTOCOL_STR_LEN    (8)     /* Length of the protocol str */
#define MAX_SERV_STR_LEN        (128)   /* Length of the server name str */
#define MAX_SERV_IP_STR_LEN     (50)    /* Length of the server ip addr str (To support IPv6 as well)*/
#define MAX_PORT_STR_LEN        (6)     /* Length of the port str */
#define MAX_PARAM_STR_LEN       (64)    /* Length of the param str */
#define MAX_INFO_STR_LEN        (256)   /* Length of the info str */
#define MAX_OPERATOR_ID         (20)    /* Length of the operator id */
#define MAX_RSRC_PKG_FILENAME   (64)    /* Maximum size of the resouce package file name*/


/* New status types for the provision manager */
#define STATUS_NO_PROV_INFO     (0x1F)
#define STATUS_PROV_OVERFLOW    (0x1E)
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apiprov_typedefs
 * @{
 */

/******************************************************************************/
/*!\brief    Different IP information type request which should be sent by the above
  *  application layer.
  *  A list of ranges are mentioned for different information type
  *  0xC0 - 0xFF - OCT acquired IP information type.
  *  0x10 - 0x40 - Server Name Information.
  * 0xA0 - 0xB0 - STB IP Information type.
*******************************************************************************/

/*
    CAUTION : for PROV_INFO_TYPE

        Please dont alter/change any of the below enum value as EPG Engiene uses this value as
        constant and give constant value to EPG.

        Any new enum addition must have new value.

*/

typedef enum prov_info_type
{
    /* 0x00 */ UNKNOWN_PROV_INFO       =   0x00,   /*!< an Unknown provision Info request type */
    /* 0x10 */ OIG_INFO                =   0x10,   /*!< OIG Server */
    /* 0x11 */ SRM_INFO,                           /*!< SRM Server */
    /* 0x12 */ CAMC_INFO,                          /*!< CAMC Server */
    /* 0x13 */ ICHANNEL_INFO,                      /*!< iChannel Server */
    /* 0x14 */ XTV_SERVER_INFO,                    /*!< XTV Server */
    /* 0x15 */ OQTP_INFO,                          /*!< OIG OQTP Server */
    /* 0x16 */ SW_DW_SERVER_INFO,                  /*!< This gives the FQDN of software download server Info, which is the part of server Name descriptor.*/
    /* 0x17 */ SW_DW_NAME_SOURCE_INFO,             /*!< This is for getting the source ip address of the software donload server.*/
    /* 0x18 */ SC_GW_INFO,                         /*!< Secure gateway details */
    /* 0x19 */ VGS_PRIMARY_SERVER_INFO,            /*!< VGS registration server */
    /* 0x1A */ VGS_BACKUP_SERVER_INFO,             /*!< VGS registration backup server*/
    /* 0x1B */ SNTP_SERVER_INFO,                   /*!< SNTP Server Info */
    /* 0x1C */ CMDC_SERVER_INFO,                   /*!< CQ1112522 . CMDC Server Info.For Both IP and FQDN*/
    /* 0x1D */ UPM_SERVER_INFO,                    /*!< UPM(User Profile Manager) server info*/
    /* 0x1E */ PPS_SERVER_INFO,                    /*!< Personal planner server info*/
    /* 0x1F */ PRM_SERVER_INFO,                    /*!< PRM server info */
    /* 0x20 */ RCMD_SERVER_INFO,                   /*!< Recommendation server info */

    /* 0x30 */ OIG_INFO_EX             = 0x30,     /*!< OIG Server. Ex for Both IP and FQDN, value = 0x30*/
    /* 0x31 */ SRM_INFO_EX,                        /*!< SRM Server. Ex for Both IP and FQDN*/
    /* 0x32 */ CAMC_INFO_EX,                       /*!< CAMC Server. Ex for Both IP and FQDN*/
    /* 0x33 */ ICHANNEL_INFO_EX,                   /*!< iChannel Server. Ex for Both IP and FQDN*/
    /* 0x34 */ XTV_SERVER_INFO_EX,                 /*!< XTV Server. Ex for Both IP and FQDN*/
    /* 0x35 */ OQTP_INFO_EX,                       /*!< OIG OQTP Server. Ex for Both IP and FQDN*/
    /* 0x36 */ SW_DW_SERVER_INFO_EX,               /*!< This gives the FQDN of software download server Info, which is the part of server Name descriptor.Ex for Both IP and FQDN*/
    /* 0x37 */ SW_DW_NAME_SOURCE_INFO_EX,          /*!< This is for getting the source ip address of the software donload server.Ex for Both IP and FQDN*/
    /* 0x38 */ SC_GW_INFO_EX,                      /*!< Secure gateway details. Ex for Both IP and FQDN*/
    /* 0x39 */ VGS_PRIMARY_SERVER_INFO_EX,         /*!< VGS registration server. Ex for Both IP and FQDN*/
    /* 0x3A */ VGS_BACKUP_SERVER_INFO_EX,          /*!< VGS registration backup server. Ex for Both IP and FQDN*/
    /* 0x3B */ SNTP_SERVER_INFO_EX,                /*!< SNTP Server Info. Ex for Both IP and FQDN*/
    /* 0x3C */ RESOURCE_SERVER_INFO_EX,            /*!< Resource Server Info. Ex for Both IP and FQDN*/
    /* 0x3D */ SAC_SGW_SERVER_INFO_EX,             /*!< DRM SGW Server Info for establishing SAC. Ex for Both IP and FQDN*/
    /* 0x3E */ ACS_SERVER_INFO_EX,                 /*!< Panorama ACS Server Info for registration of the client.*/
    /* 0x3F */ TMS_SERVER_INFO_EX,                 /*!< Notification Server Info to register for Notification*/
    /* 0x40 */ CONNECTION_MANAGER_INFO_EX,         /*!< XMPP Notification Server Info receive Notification from Headend.*/
    /* 0x41 */ VCPWS_SERVER_INFO_EX,               /*!< VCPWS Server Info to register for voice command parser */
    /* 0x42 */ CSDS_SERVER_INFO,                   /*!< CSDS Server Info for the IVP client */
    /* 0x43 */ CSR_SERVER_INFO_EX,                 /*!< Customer Support Representative server info. For Both IP and FQDN */

    /* 0x80 */ OCT_TABLE_ID_INFO       =   0x80,   /*!< indicates the specific private table(OCT)*/
    /* 0x81 */ CA_IP_GROUP_TAG_INFO,               /*!< tag for CA_IP_group_descriptor*/
    /* 0x82 */ SI_IP_GROUP_TAG_INFO,               /*!< tag for SI_IP_group_descriptor*/
    /* 0xC8 */ CA_DSG_GROUP_TAG_INFO   =   0xC8,   /*!< tag for CA_DSG_group_descriptor*/
    /* 0xC9 */ CA_DAVIC_GROUP_TAG_INFO,            /*!< tag for CA_DAVIC_group_descriptor*/
    /* 0xCA */ SI_DSG_GROUP_TAG_INFO,              /*!< tag for SI_DSG_group_descriptor*/
    /* 0xCB */ SI_DAVIC_GROUP_TAG_INFO,            /*!< tag for CA_DSVIC_group_descriptor*/
    /* 0xEA */ SW_DW_NAME_TAG_INFO     =   0xEA,   /*!< tag for SW_download_descriptor*/
    /* 0xEB */ SERVER_STATUS_INFO,                 /*!< server status */
    /* 0xEC */ OPERATOR_IDENTIFIER,                /*!< To identify the operator(telco)*/
    /* 0xED */ SI_REGION_IDENTIFIER,               /*!< Region Identifier*/
    /* 0xEE */ EPG_RESOURCE_PKG,                   /*!< EPG Resource Package */
    /* 0xEF */ SW_DLD_MCAST_ADDRESS,               /*!< To get the multicast address of the software download stream */
    /* 0xF0 */ SW_DLD_MCAST_SRC_ADDRESS,           /*!< To get the address of the server multicasting the software download stream*/
    /* 0xF1 */ RESOURCE_SERVER_INFO,               /*!< Resource Server Info */

    /* 0xF2 */ EPG_DISPATCH_INFO,                  /*!< HUWAEI EPG Dispatch URL info which is used to launch the VOD application */
    /* 0xF3 */ TSTV_DISPATCH_INFO                  /*!< Huawei TSTV dispatch URL info which is used to launch the TSTV application */

}PROV_INFO_TYPE;

typedef enum prov_server_status
{
    /* 0x00 */ NOT_CONNECTED,
    /* 0x01 */ BOOTING,
    /* 0x02 */ ISCONNECTED,
    /* 0x03 */ SHUTTING_DOWN

}PROV_SERVER_STATUS;
/*******************************************************************************
 End of different Provison Manager Enum information.
*******************************************************************************/

/*! \brief Struct for holding info for ip group
 * addr_list - pointer to array of structures holding ip addr
 * size - size of array allocated by caller
 * index - array index from which caller wants to retrieve
 *          the information
 */
typedef struct ip_multicast_group_info
{
    IPADDRESS_AND_PORT *addr_list;
    UBYTE           size;
    UBYTE           index;
}IP_MULTICAST_GROUP_INFO;

/*! \brief Struct for holding server_status
 * server - server name
 * request_id - Id to identify this request
 */
typedef struct prov_server_status_info
{
    UBYTE   server[MAX_SERV_STR_LEN];
    UBYTE   port[MAX_PORT_STR_LEN];
    USHORT  request_id;

}PROV_SERVER_STATUS_INFO;

/*! \brief  Struct for holding information for one server str */
typedef struct oct_server_information
{
    UBYTE   protocol[MAX_PROTOCOL_STR_LEN];
                            /*!< protocol to be used for server  */
    UBYTE   server[MAX_SERV_STR_LEN];
                            /*!<  Ip address of the server */
    UBYTE   port[MAX_PORT_STR_LEN];
                            /*!<  port on which the server will communicate */
    UBYTE   parameter[MAX_PARAM_STR_LEN];
                /*!< the additional parameter like package name /VOD ,/SI, etc */
    UBYTE   addInfo[MAX_INFO_STR_LEN];
                /*!<  Complete string that we get in OCT for a particular server */
    UBYTE   timeout; /*!< Unable to get response within a stipulated time */
    UBYTE   retries; /*!<Repeated trial on occurence of error */
}OCT_SERVER_INFORMATION;

/*! \brief  Struct for holding information for one server str */
typedef struct oct_server_information_ex
{
    UBYTE   protocol[MAX_PROTOCOL_STR_LEN];
                            /*!< protocol to be used for server  */
    UBYTE   server[MAX_SERV_STR_LEN];
                            /*!<  IP-address/FQDN of the server, whatever in OCT */
    UBYTE   server_ip_address[MAX_SERV_IP_STR_LEN];
                            /* IP address of the server(resolved or if OCT contains IP address itself), NULL if resolution fails. */
    UBYTE   port[MAX_PORT_STR_LEN];
                            /*!<  port on which the server will communicate */
    UBYTE   parameter[MAX_PARAM_STR_LEN];
                /*!< the additional parameter like package name /VOD ,/SI, etc */
    UBYTE   addInfo[MAX_INFO_STR_LEN];
                /*!<  Complete string that we get in OCT for a particular server */
    UBYTE   timeout; /*!< Unable to get response within a stipulated time */
    UBYTE   retries; /*!<Repeated trial on occurence of error */
}OCT_SERVER_INFORMATION_EX;



/*! \brief  Struct for giving a complete list of the server information */
typedef struct oct_server_info_list
{
    OCT_SERVER_INFORMATION  *oct_server_info; /*!< pointer to array of structures */
    UBYTE   size; /*!< size of array of oct_server_info allocated by caller */
    UBYTE   index; /*!<  array index from which caller wants to retrieve the information   */
}OCT_SERVER_INFO_LIST;

/*! \brief  Struct for giving a complete list of the server information */
typedef struct oct_server_info_list_ex
{
    OCT_SERVER_INFORMATION_EX  *oct_server_info_ex; /*!< pointer to array of structures */
    UBYTE   size; /*!< size of array of oct_server_info allocated by caller */
    UBYTE   index; /*!<  array index from which caller wants to retrieve the information   */
}OCT_SERVER_INFO_LIST_EX;

/*SGW server info uses the same struct of OCT server, so type casted*/
typedef OCT_SERVER_INFORMATION_EX SGW_SERVER_INFO;
typedef struct sac_sgw_server_info_list_ex
{
    SGW_SERVER_INFO  *sac_sgw_server_info; /*!< pointer to array of structures */
    UBYTE   size; /*!< size of array of oct_server_info allocated by caller */
    UBYTE   index; /*!<  array index from which caller wants to retrieve the information   */
}SAC_SGW_SERVER_INFO_LIST_EX;




/*! \brief This structure would hold the operator identifier and it’s length.
 * These parameters are retrieved from the configuration document.
 * operator_id - Operator Identifier(telco)
 * id_length - Length of the operator identifier
 */
typedef struct _operator_id
{
    UBYTE   operator_id[MAX_OPERATOR_ID];
    UBYTE   id_length;
}OPERATOR_ID;

/*! \brief This structure would hold the region identifier.
 * This parameters is retrieved from the configuration document.
 * si_region_id - Region Idenitifer
 */
typedef struct _si_region_id
{
    USHORT  si_region_id;
}SI_REGION_ID;
/*! \brief This structure would hold the region identifier.
 * This parameters is retrieved from the configuration document.
 * si_region_id - Region Idenitifer
 */
typedef struct epg_rsrc_pkg
{
    UBYTE   version;
    UBYTE   filename_len;
    UBYTE   filename[MAX_RSRC_PKG_FILENAME];
}EPG_RSRC_PKG;
/*! \brief Union for giving provision manager information
 * server_name_list - oct server info list
 *
 */
typedef union provision_information
{
    OCT_SERVER_INFO_LIST        server_name_list;
    IP_MULTICAST_GROUP_INFO     ip_info_list;
    PROV_SERVER_STATUS_INFO     server_status_info;
    OPERATOR_ID                 operator_id;
    SI_REGION_ID                si_region_id;
    EPG_RSRC_PKG                epg_rsrc_pkg;
    OCT_SERVER_INFO_LIST_EX     server_name_list_ex;
    SAC_SGW_SERVER_INFO_LIST_EX sac_sgw_server_info_list;
    /* add the new data structures here as required*/
}PROVISION_INFORMATION;
/*! @} */
/* PROVISION MANAGER PAYLOADS
 * PL_PROV_SERVER_STATUS - Payload for server status
 * server_status - status of the server
 * request_id    - requesd-id (request identifier) for EPGE
 */
typedef struct pl_prov_server_status
{
    PROV_SERVER_STATUS  server_status;
    USHORT              request_id;
}PL_PROV_SERVER_STATUS;

/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apiprov_functions
 * @{
 */
/******************************************************************************
 *  Function Name : APIGetProvisionInformation
 *
 ******************************************************************************/
/*!
 * \brief               This is the interface to obtain provisioning information from the Provision
 *                        Manager, which is acquired from the OCT packet. This function will initiate
 *                        Provision Manager to return the information depending on the type
 *                        of service tag requested.
 *
 * \param[in]       prov_info_type      Should contain the type of provisioning information required
 *                                                   by the client application from the Provision Manager.
 * \param[out]     *provision_info      Pointer filled with provisioning information
 *
 *  \return           STATUS
 *                       OK                                     Success
 *                       NOT_OK                             Error i.e. NULL address pointer or unknown desc_type
 *                       STATUS_ASYNCHRONOUS   Request for asynchronous information success
 *                       STATUS_PROV_NO_INFO     No info available
 *                       ILLEGAL_PARAMETER          Param Error or NULL
 *                       STATUS_PROV_OVERFLOW  The size of the URL_LIST array allocated by the
 *                                                                caller is less than the  size of array available
 *                                                                with the provision manager.
 *
 *****************************************************************************/
STATUS APIGetProvisionInformation(PROV_INFO_TYPE prov_info_type,
                                  PROVISION_INFORMATION* provision_info);
/*! @} */

/******************************************************************************
 *  Function Name : APISetProvisionInformation
 *
 ******************************************************************************/
/*!
 * \brief               This function is the interface exposed by core to set any
 *                  provision information which otherwise can be part of OCT or
 *                  Configuration document.
 *
 * \param[in]       prov_info_type      Should contain the type of provisioning
 *                                      information to be set by the client
 * \param[out]     *provision_info      Pointer filled with provisioning information
 *
 *  \return           STATUS
 *                       OK                                     Success
 *                       NOT_OK                                 Error
 *
 *****************************************************************************/

STATUS APISetProvisionInformation(PROV_INFO_TYPE prov_info_type,
                                  PROVISION_INFORMATION* provision_info);
/*! @} */

#endif /*API_IP_PROVISION_MANAGER_H */

