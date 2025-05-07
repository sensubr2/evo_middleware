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
*  File Name           :  provmgr.h
*  Author              :  Alex J
*  Originated          :  30/5/08
*
*  Description         :  This file has all the fucntions used to parse the
                          configuration document
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef PROVMGR_H_
#define PROVMGR_H_

#include "ip_types.h"
#include "apiprov.h"


#define SW_DLD_GROUP_FILE_NAME_LENGTH   64

typedef enum priv_prov_info_type
{
    PRIV_UNKNOWN_PROV_INFO = 0x00,    /* an Unknown provision Info request type */
    PRIV_OIG_INFO          = 0x10,                  /* OIG Server */
    PRIV_SRM_INFO,                  /* SRM Server */
    PRIV_CAMC_INFO,                 /* CAMC Server */
    PRIV_ICHANNEL_INFO,             /* iChannel Server */
    PRIV_XTV_SERVER_INFO,           /* XTV Server */
    PRIV_OQTP_INFO,                 /* OIG OQTP Server */
    PRIV_SW_DW_SERVER_INFO,         /* This gives the FQDN of software download server Info, which is the part of server Name descriptor.*/
    PRIV_SW_DW_NAME_SOURCE_INFO,    /* This is for getting the source ip address of the software donload server.*/
    PRIV_SGW_INFO,                  /* Secure gateway details */
    PRIV_VGS_PRIMARY_SERVER_INFO,   /* VGS registration server */
    PRIV_VGS_BACKUP_SERVER_INFO,    /* VGS registration backup server*/
    PRIV_SNTP_SERVER_INFO,              /* SNTP Server information */
    PRIV_CMDC_SERVER_INFO,              /* CQ1112522 . CMDC Server information.*/
    PRIV_UPM_SERVER_INFO,               /*UPM Server Info*/
    PRIV_PPS_SERVER_INFO,               /*PPS Server Info*/
    PRIV_PRM_SERVER_INFO,               /* PRM Server Info */
    PRIV_SAC_SGW_SERVER_INFO_EX,        /* SAC SGW server Info */
    PRIV_RESOURCE_SERVER_INFO,          /* Resource Server Info */
    PRIV_RCMD_SERVER_INFO,              /* RCMD Server information.*/
    PRIV_OIG_INFO_EX        = 0x30,     /* OIG Server */
    PRIV_SRM_INFO_EX,                   /* SRM Server */
    PRIV_CAMC_INFO_EX,                  /* CAMC Server */
    PRIV_ICHANNEL_INFO_EX,              /* iChannel Server */
    PRIV_XTV_SERVER_INFO_EX,            /* XTV Server */
    PRIV_OQTP_INFO_EX,                  /* OIG OQTP Server */
    PRIV_SW_DW_SERVER_INFO_EX,          /* This gives the FQDN of software download server Info, which is the part of server Name descriptor.*/
    PRIV_SW_DW_NAME_SOURCE_INFO_EX,     /* This is for getting the source ip address of the software donload server.*/
    PRIV_SGW_INFO_EX,                   /* Secure gateway details */
    PRIV_VGS_PRIMARY_SERVER_INFO_EX,    /* VGS registration server */
    PRIV_VGS_BACKUP_SERVER_INFO_EX,     /* VGS registration backup server*/
    PRIV_SNTP_SERVER_INFO_EX,           /* SNTP Server information */
    PRIV_RESOURCE_SERVER_INFO_EX,       /* Resource Server Info */
    PRIV_ACS_SERVER_INFO_EX,            /* Acs Server info*/
    PRIV_TMS_SERVER_INFO_EX,            /* TMS Server info*/
    PRIV_CONNECTION_MANAGER_INFO_EX,    /* Connection Manager Server info*/
    PRIV_VCPWS_SERVER_INFO_EX,          /* VCPWS Server info */
    PRIV_CSR_SERVER_INFO_EX,            /* Customer Support Representative server info */
    PRIV_OCT_TABLE_ID_INFO   = 0x80,         /* indicates the specific private table(OCT)*/
    PRIV_CA_IP_GROUP_TAG_INFO,      /* tag for CA_IP_group_descriptor*/
    PRIV_SI_IP_GROUP_TAG_INFO,      /* tag for SI_IP_group_descriptor*/
    PRIV_CA_DSG_GROUP_TAG_INFO = 0xC8,     /* tag for CA_DSG_group_descriptor*/
    PRIV_CA_DAVIC_GROUP_TAG_INFO,   /* tag for CA_DAVIC_group_descriptor*/
    PRIV_SI_DSG_GROUP_TAG_INFO,     /* tag for SI_DSG_group_descriptor*/
    PRIV_SI_DAVIC_GROUP_TAG_INFO,   /* tag for CA_DSVIC_group_descriptor*/
    PRIV_SW_DW_NAME_TAG_INFO    = 0xEA,       /* tag for SW_download_descriptor*/
    PRIV_SERVER_STATUS_INFO,        /* server status */
    PRIV_OPERATOR_IDENTIFIER,       /*To identify the operator(telco)*/
    PRIV_SI_REGION_IDENTIFIER,      /*Region Identifier*/
    PRIV_EPG_RESOURCE_PKG,          /* EPG Resource Package */
    PRIV_SW_DLD_MCAST_ADDRESS_EX,
    PRIV_PROV_INFO_SRC_VERSION ,
    PRIV_EPG_DISPATCH_INFO,          /* HUWAEI EPG  Dispatch URL info */
    PRIV_TSTV_DISPATCH_INFO          /* HUWAEI TSTV Dispatch URL info */
}PRIV_PROV_INFO_TYPE;

typedef enum prov_info_src
{
    SRC_OCT_ = 1,
    SRC_CONFIG_DOC
}PROV_INFO_SRC;

typedef OCT_SERVER_INFO_LIST PRIV_PROV_SERVER_INFO_LIST;

typedef OCT_SERVER_INFO_LIST_EX PRIV_PROV_SERVER_INFO_LIST_EX;

typedef OCT_SERVER_INFORMATION PRIV_PROV_SERVER_INFO;

typedef OCT_SERVER_INFORMATION_EX PRIV_PROV_SERVER_INFO_EX;

typedef struct priv_prov_emm_stream_info
{
    IP_ADDRESS_INFO *emm_group_info;
    unsigned short cas_id;      /* This is input & should be fileld with the CAS_ID information*/
    UBYTE           size;
    UBYTE           index;
}PRIV_PROV_EMM_STREAM_INFO;

typedef struct si_stream_info
{
    IP_ADDRESS_INFO si_group_info;
    USHORT          table_pid;
    UBYTE           table_id;
}SI_STREAM_INFO;

typedef struct priv_ip_multicast_group_info
{
    IP_ADDRESS_INFO *addr_list;
    UBYTE           size;
    UBYTE           index;
}PRIV_IP_MULTICAST_GROUP_INFO;

typedef struct priv_prov_si_stream_info
{
    SI_STREAM_INFO *si_stream_info;
    UBYTE           size;
    UBYTE           index;
}PRIV_PROV_SI_STREAM_INFO;

typedef struct priv_prov_sw_dld_group
{
    /* The below 3 are the input parameter which needs to be filled */
    UBYTE manufacturer_id; /* Contains Manufcature ID */
    UBYTE model_id;/* Contains the model ID */
    UBYTE hardware_id;/* Thsi contains the hardware ID infromation. */
    UBYTE source_address_included;/* If source address is included. */
    UBYTE group_download_timeout;/* This will be filled with the Timeout information */
    IP_ADDRESS_INFO source_ip_address; /* This contains source address information */
    IP_ADDRESS_INFO group_ip_address;/* This contains Multicast address information */
    UBYTE filename_len;/* This will be filled with fielname information. */
    UBYTE filename[SW_DLD_GROUP_FILE_NAME_LENGTH];/* This will be filled with file name information. */
}PRIV_PROV_SW_DLD_STREAM_INFO;

typedef OPERATOR_ID PRIV_PROV_OPERATOR_ID;

typedef SI_REGION_ID PRIV_PROV_SI_REGION_ID;

typedef EPG_RSRC_PKG PRIV_PROV_EPG_RSRC_PKG;

typedef struct config_doc_version
{
   UBYTE config_doc_ver;
   UBYTE *raw_config_doc;       /*Input - Pass the config doc for which you want to find the version*/
   USHORT raw_config_doc_len;    /*Input - Lenght of the config doc passed*/
}CONFIG_DOC_VERSION;

typedef struct priv_prov_info_version
{
    PROV_INFO_SRC prov_info_src;
    union
    {
        CONFIG_DOC_VERSION config_doc;
    }prov_info_ver;
}PRIV_PROV_INFO_VERSION;

/* This function has to be called by APIGetProvisionInformation() to get provision info from OCT or CONFIG DOC*/
STATUS GetProvisionInformation(PRIV_PROV_INFO_TYPE priv_prov_info_type, void * priv_prov_info, BOOLEAN prov_ex_req);

#ifdef IP_CMDC_SI_CLIENT
void ProcessNewIPAddress(void);
#endif

#ifdef CAL_CONFIG_DOC_SUPPORT
/*This function is used internally in core to set the provisional info on acquiring config doc*/
STATUS SetProvInfo(PRIV_PROV_INFO_TYPE prov_type, PROVISION_INFORMATION *provisional_info);
/*This function is used internally in core to set the software download information on acquiring COnfig DOC*/
void  SetSwdlInfo(PRIV_PROV_INFO_TYPE prov_type, PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_info);
#endif
#endif /*PROVMGR_H_*/
