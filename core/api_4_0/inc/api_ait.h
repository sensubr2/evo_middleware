/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : SI Enquiry
*  File Name           : API_ait.h
*  Author              : Tuttu Sunny
*  Originated          : 18 Mar 11
*
*  Description         : Header file for the API of the AIT SI Enquiry functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.01  $$Author:   tuttus  $$Date:   Mar 18 2011 11:48:12  $
*
******************************************************************************/
#ifndef APIAITSIENQ_H_INCLUDED
#define APIAITSIENQ_H_INCLUDED /*!< API for AIT related SI enquiries is included  */
/*! \file api_ait.h
 *  \brief API for AIT sub_table Information Enquiries
 *
 *  The AIT sub_table Information Enquiries are used to extract specific data from the DVB
 *  tables residing in the DB Manager’s section memory
 *
 */

 /**************
 *  Defines   *
 **************/

/*! \ingroup apiait_defines
 * @{
 */

/* AIT descriptor Tags */
#define DT_AIT_APPLICATION                0x00 /*!< AIT Application Descriptor Tag  */
#define DT_AIT_APP_NAME                   0x01 /*!< AIT Application Name Descriptor Tag  */
#define DT_AIT_TRANSPORT_PROTOCOL         0x02 /*!< AIT Transport Protocol Descriptor Tag  */
#define DT_AIT_NGB_J_APP                  0x03 /*!< AIT NGB-J Application Descriptor Tag  */
#define DT_AIT_NGB_J_APP_LOC              0x04 /*!< AIT NGB-J Application Location Descriptor Tag  */
#define DT_AIT_EXT_APP_AUTH               0x05 /*!< AIT External Application Authorization Descriptor Tag  */
#define DT_AIT_APP_REC                    0x06 /*!< AIT Application Recording Descriptor Tag  */
#define DT_AIT_APP_ICONS                  0x0B /*!< AIT Application Icons Descriptor Tag  */
#define DT_AIT_APP_STORAGE                0x10 /*!< AIT Application Storage Descriptor Tag  */
#define DT_AIT_GRAPHICS_CONSTRAINTS       0x14 /*!< AIT Graphics Constraints Descriptor Tag  */
#define DT_AIT_SIMPLE_APP_LOC             0x15 /*!< AIT Simple Application Location Descriptor Tag  */
#define DT_AIT_APP_USAGE                  0x16 /*!< AIT Application Usage Descriptor Tag  */
#define DT_AIT_SIMPLE_APP_BOUNDARY        0x17 /*!< AIT Simple Application Boundary Descriptor Tag  */

/* Transport Protocol's Defines */
#define AIT_MAX_TRANSPORT_PROTOCOLS       2 /*!< AIT Maximum No of Transport Protocols in a Transport Protocol Descriptor */
#define AIT_PROTOCOL_ID_OC                0x0001 /*!< AIT Object Corosal Transport Protocol ID */
#define AIT_PROTOCOL_ID_INT               0x0003 /*!< AIT Intraction Channel Transport Protocol ID */
#define MAX_BYTE_STRING_LENGTH            255 /*!< Maximum byte string length */

/* API return values */
#define AIT_DESC_NOT_PRESENT              0xA100 /*!< AIT Descriptor not Present */
#define AIT_APP_ID_NOT_FOUND              0xA101 /*!< Application Identifier not found in the sub_table sections */
#define AIT_VALIDATION_FAILED             0xA102 /*!< Application identifier validation failed, any/all of the mandatory descriptors are missing */
#define AIT_SERVICE_ENABLED               OK     /*!< Enabling AIT Application Type success */
#define AIT_SERVICE_NOT_ENABLED           0xA103 /*!< Enabling AIT Application Type failed */
#define AIT_MAX_SERVICES_ENABLED          0xA104 /*!< Enabling AIT Application Type failed, coz max no of sub_tables reached */
#define AIT_SERVICE_DISABLED              OK     /*!< Disabling AIT Application Type success */
#define AIT_SERVICE_NOT_DISABLED          0xA105 /*!< Disabling AIT Application Type failed */

/* AIT values */
#define AIT_INVALID_APP_PID               0xFFFF /*!< Invalid AIT PID value */
#define AIT_INVALID_APP_VERSION           0xFF /*!< Invalid AIT version value */
#define AIT_MAX_APP_TYPES                 (9) /*!< Maximum no of Application Types which can be enabled */
#define APPLICATION_VERSION_MASK          0x1F /*!< Application Version Mask */

#define  MAX_ISO_639_LANGUAGE_CODE      3

/*! @} */
/**************
 *  typedefs  *
 **************/

/*! \ingroup apisienq_general_types
 * @{
 */

/* @} */

/**************
 *  structs   *
 **************/

/*! \ingroup apisienq_general_types
 * @{
 */

/*! \brief  Application Identifier which uniquely identifies an Application */
typedef struct ait_application_identifier
{
    ULONG   organization_id;
    USHORT  application_id;
} AIT_APPLICATION_IDENTIFIER;

/*! \brief  structure which holds the application specific information. */
typedef struct ait_app_specific_info
{
    AIT_APPLICATION_IDENTIFIER      app_id;
    UBYTE                           app_ctrl_code;
    USHORT                          app_loop_len;
    USHORT                          end_of_app_info;
}AIT_APP_SPECIFIC_INFO;

/*! \brief  structure which holds the Application Descriptor Parameters. */
typedef struct ait_application_descriptor
{
    USHORT      application_profile ;           /* Store only the first set of values*/
    UBYTE       version_major;                  /* Store only the first set of values*/
    UBYTE       version_minor;                  /* Store only the first set of values*/
    UBYTE       version_micro;                  /* Store only the first set of values*/
    BOOLEAN     service_bound_flag;
    UBYTE       visibility;
    UBYTE       application_priority;
    UBYTE       application_profile_count;      /* Total number of profiles */
    UBYTE       transport_protocol_label_len;
    UBYTE       transport_protocol_label[MAX_BYTE_STRING_LENGTH];
} AIT_APPLICATION_DESCRIPTOR;

/*! \brief  structure which holds the Additional Profiles in the Application Descriptor. */
typedef struct ait_app_supported_profile
{
    USHORT  application_profile;
    UBYTE   version_major;
    UBYTE   version_minor;
    UBYTE   version_micro;
    UBYTE   transport_protocol_label;
} AIT_APP_SUPPORTED_PROFILE;

/*! \brief  structure which holds the Application Name Descriptor Parameters. */
typedef struct ait_app_name
{
    UBYTE   iso_lang_code [MAX_ISO_639_LANGUAGE_CODE + 1];
    UBYTE   app_name [MAX_BYTE_STRING_LENGTH];
    UBYTE   app_name_text_len;
}AIT_APP_NAME;

/*! \brief  structure which holds the Application Icons Descriptor Parameters. */
typedef struct ait_app_icon_desc
{
    UBYTE   icon_locator_length;
    UBYTE   icon_locator [MAX_BYTE_STRING_LENGTH];
    USHORT  icon_flags;
    UBYTE   reserved_length;
    UBYTE   reserved [MAX_BYTE_STRING_LENGTH];
} AIT_APP_ICON_DESC;

/*! \brief  structure which holds the Application Storage Descriptor Parameters. */
typedef struct ait_app_storage_desc
{
    UBYTE   storage_property;
    UBYTE   storage_flags;
    ULONG   storage_version;
    UBYTE   storage_priority;
} AIT_APP_STORAGE_DESC;

/*! \brief  structure which holds the External Application Authorization Descriptor Parameters. */
typedef  struct ait_auth_ext_application
{
    AIT_APPLICATION_IDENTIFIER  ext_application_identifier;
    UBYTE                       application_priority;
} AIT_AUTH_EXT_APPLICATION;

/*! \brief  structure which holds the Transport Protocol Descriptor Parameters. */
typedef struct ait_app_transport_param
{
    UBYTE	no_of_tp;
    USHORT  protocol_id[AIT_MAX_TRANSPORT_PROTOCOLS];
    UBYTE   transport_protocol_label[AIT_MAX_TRANSPORT_PROTOCOLS];
    UBYTE   selector_byte_length[AIT_MAX_TRANSPORT_PROTOCOLS];
    UBYTE   url_ext_count[AIT_MAX_TRANSPORT_PROTOCOLS]; /*Only used if protocol_id is  0x0003*/
} AIT_APP_TRANSPORT_PARAM;

/*! \brief  structure which holds the Transport Protocol Descriptor Object Caurosal Selector Byte. */
typedef struct ait_transport_info_oc
{
    BOOLEAN     remote_connection;
    USHORT      original_network_id;
    USHORT      transport_stream_id;
    USHORT      service_id;
    UBYTE       component_tag;
}AIT_TRANSPORT_INFO_OC;

/*! \brief  structure which holds the url extension's for the Interaction Channel Transport Selector Byte. */
typedef  struct ait_ext_byte
{
    UBYTE   url_ext_length;
    UBYTE   url_ext_byte[MAX_BYTE_STRING_LENGTH];
}AIT_EXT_BYTE;

/*! \brief  structure which holds the Transport Protocol Descriptor Interaction Channel Transport Selector Byte. */
typedef struct ait_transport_info_interaction
{
    UBYTE   url_base_byte_length;
    UBYTE   url_base_byte[MAX_BYTE_STRING_LENGTH];
    UBYTE   url_ext_count;
    AIT_EXT_BYTE *url_ext;
} AIT_TRANSPORT_INFO_INTERACTION;

/*! \brief  Union which holds the Transport Protocol Descriptor Selector Byte. */
typedef union ait_app_transport_selectorbyte
{
    AIT_TRANSPORT_INFO_INTERACTION  int_selector_byte;
    AIT_TRANSPORT_INFO_OC       oc_selector_byte;
}AIT_APP_TRANSPORT_SELECTORBYTE;

/*! \brief  structure which holds the Simple Application Location Descriptor Parameters. */
typedef struct ait_simple_app_location
{
    UBYTE   simple_app_loc_length;
    UBYTE   initial_path_bytes[MAX_BYTE_STRING_LENGTH];
}AIT_SIMPLE_APP_LOCATION;

#ifdef ENABLE_SARFT_SUPPORT
/*! \brief  structure which holds the NGB-J Application Descriptor Parameters. */
typedef struct ait_ngb_j_application
{
    UBYTE   param_length;
    UBYTE   param_byte[MAX_BYTE_STRING_LENGTH];
}AIT_NGB_J_APPLICATION;

/*! \brief  structure which holds the NGB-J Application Location Descriptor Parameters. */
typedef struct ait_ngb_j_app_location
{
    UBYTE   base_dir_length;
    UBYTE   base_dir_byte[MAX_BYTE_STRING_LENGTH];
    UBYTE   classpath_extn_length;
    UBYTE   classpath_extn_byte[MAX_BYTE_STRING_LENGTH];
    UBYTE   initial_class_byte[MAX_BYTE_STRING_LENGTH];
}AIT_NGB_J_APP_LOCATION;
#endif /* ENABLE_SARFT_SUPPORT */

/*! \brief  structure which holds the Simple Application Boundary Descriptor Parameters. */
typedef struct ait_simple_app_boundary_ext
{
    UBYTE   boundary_extension_length;
    UBYTE   boundary_extension_byte[MAX_BYTE_STRING_LENGTH];
}AIT_SIMPLE_APP_BOUNDARY_EXT;

/*! \brief  structure which holds the Graphics Constraints Descriptor Parameters. */
typedef struct ait_graphics_constraints_desc
{
    UBYTE   graphics_flags;
    UBYTE   graphics_config[MAX_BYTE_STRING_LENGTH];
    UBYTE   graphics_config_length;
} AIT_GRAPHICS_CONSTRAINTS_DESC;

/*! \brief  structure which holds the Application Recording Descriptor Flags. */
typedef struct ait_app_recording_flag
{
    UBYTE   app_rec_flags;
    UBYTE   label_count;
    UBYTE   component_tag_list_length;
    UBYTE   private_length;
    UBYTE   reserved_length;
} AIT_APP_RECORDING_FLAG;

/*! \brief  structure which holds the Application Recording Label. */
typedef struct ait_app_rec_label
{
    UBYTE   label[MAX_BYTE_STRING_LENGTH];
    UBYTE   label_length;
    UBYTE   storage_properties;
} AIT_APP_REC_LABEL;

/*! \brief  structure which holds the Recording Descriptor Parameters. */
typedef struct ait_app_rec_desc
{
    AIT_APP_REC_LABEL   *rec_label;
    UBYTE               *component_tag;
    UBYTE               *private_byte;
    UBYTE               *reserved;
} AIT_APP_REC_DESC;

/*! \brief  structure which holds the Basic information, including the mandatory descriptor details of an Application. */
typedef struct ait_app_basic_info
{
    UBYTE                       control_code;
    AIT_APPLICATION_DESCRIPTOR  app_desc;
    AIT_APP_NAME                app_name;
    AIT_APP_TRANSPORT_PARAM     transport_params;
} AIT_APP_BASIC_INFO;

/*! \brief  structure which holds the AIT information contained in the PMT, from Application Signalling Descriptor. */
typedef struct pmt_ait_info
{
    USHORT                  pid;
    AIT_APPLICATION_TYPE    app_type;
    UBYTE                   app_version;
}PMT_AIT_INFO;

/*! \brief Application Interface Struct's and Enum's */

/*! \brief Enum which gives the sub_table status */
typedef enum ait_sub_table_status
{
    AIT_SUB_TABLE_NOT_PRESENT = 0,
    AIT_SUB_TABLE_PRESENT,
    AIT_SUB_TABLE_UPDATING
}AIT_SUB_TABLE_STATUS;

/*! \brief AIT STATUS EVENT send from DBMANAGER to Application */
#define EV_AIT_STATUS 0x00040021UL

/*! \brief Payload of the EV_AIT_STATUS Event */
typedef struct pl_ait_status
{
    AIT_SUB_TABLE_STATUS    status;
    AIT_APPLICATION_TYPE	application_type;
    SERVICE_REF             serv_ref;
}PL_AIT_STATUS;

/*! \brief AIT EVENT send from DBMANAGER to Application , on reception of an AIT sub_table */
#define EV_NEW_AIT_SUB_TABLE 0x00040022UL

/*! \brief Payload of the EV_NEW_AIT_SUB_TABLE Event */
typedef struct pl_new_ait_sub_table
{
    AIT_APPLICATION_TYPE  	application_type;
    UBYTE           		ait_version_number;
    SERVICE_REF				serv_ref;
}PL_NEW_AIT_SUB_TABLE;

/*! \brief Enum which describes the type of table acquisition error occured */
typedef enum ait_acquisition_error
{
    AIT_SUB_TABLE_TIMED_OUT = 0,
    AIT_PMT_TIMED_OUT
}AIT_ACQUISITION_ERROR;

/*! \brief AIT EVENT send from DBMANAGER to Application , on any PMT/AIT table acquisition error */
#define EV_AIT_ACQUISITION_ERROR 0x00040023UL

/*! \brief Payload of the EV_AIT_ACQUISITION_ERROR Event */
typedef struct pl_ait_acquisition_error
{
    AIT_APPLICATION_TYPE	application_type;
    UBYTE                   ait_version_number;
    AIT_ACQUISITION_ERROR   ait_table_error;
    SERVICE_REF             serv_ref;
}PL_AIT_ACQUISITION_ERROR;

/* @} */
/**************
 *  Protos    *
 **************/

/*! \ingroup apiait_functions
 * @{
 */

/*! \brief   Function Prototypes */

/*ait_nq.c */
/****************************************************************************
 *
 *  Function Name : APIAITEnableApplicationType
 *
 ******************************************************************************/
/*!
 *  \brief         This function creates AIT sub_table corresponding to the
 *                 application_type, and schedules for the collection,
 *                 if the pmt is already collected.
 *
 *  \param[in]     application_type   Application type which should be enabled.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITEnableApplicationType(AIT_APPLICATION_TYPE application_type,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITDisableApplicationType
 *
 ******************************************************************************/
/*!
 *  \brief         This function deletes AIT sub_table corresponding to the
 *                 application_type, and deschedules and drop all the collected
 *                 sections of the sub_table.
 *
 *  \param[in]     application_type   Application type which should be disabled.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITDisableApplicationType(AIT_APPLICATION_TYPE application_type,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofApplications
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the total number of applications described
 *                 in the AIT sub_table corresponding to the application_type.
 *
 *  \param[in]     application_type   Application type of the applications.
 *
 *  \param[out]    count              The total number of applications present
 *                                    in the described in the AIT sub_table.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNumberofApplications(AIT_APPLICATION_TYPE application_type,
                                            USHORT *count,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationIdentifier
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Application Identifier which uniquely
 *                 identifies an application.
 *
 *  \param[in]     application_type   Application type of the application.
 *
 *  \param[in]     application_index  0 to N-1 th application listed in the
 *                                    AIT sub table.
 *
 *  \param[out]     application_id    Contains retrieved Application identifier
 *                                    information.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/

STATUS APIAITGetApplicationIdentifier(AIT_APPLICATION_TYPE application_type,
                                            USHORT application_index,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetControlCode
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the control code for an Application.
 *
 *  \param[in]     application_type   Application type of the application.
 *
 *  \param[in]     application_id     Application identifier which,
 *                                    uniquely identifies an Application.
 *
 *  \param[out]    control_code       Retrieves the control code of the Application.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetControlCode(AIT_APPLICATION_TYPE application_type,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *control_code,
                                    XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationBasicInfo
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets all the Basic information related to an
 *                 application. This will get the control code, and information
 *                 in all the mandatory descriptor's, for an application.
 *
 *  \param[in]     application_type   Application type of the application.
 *
 *  \param[in]     application_id     Application identifier which,
 *                                    uniquely identifies an Application.
 *
 *  \param[out]    basic_info         Retrieves the basic information related to
 *                                    an Application.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationBasicInfo(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            AIT_APP_BASIC_INFO *basic_info,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationDesc
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the information in the Application Descriptor.
 *                 If the descriptor is having more than one set of
 *                 application profiles, then the output parameter app_desc_values
 *                 will be having only the first set of profile values.
 *
 *  \param[in]     application_type   Application type of the application.
 *
 *  \param[in]     application_id     Application identifier which,
 *                                    uniquely identifies an Application.
 *
 *  \param[out]    app_desc_values    Retrieves the Application Descriptor parameters
 *                                    for an Application.
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationDesc(AIT_APPLICATION_TYPE application_type,
                                     AIT_APPLICATION_IDENTIFIER  *application_id,
                                     AIT_APPLICATION_DESCRIPTOR *app_desc_values,
                                     XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationProfiles
 *
 ******************************************************************************/
/*!
 *  \brief         This function is useful in case the Application Descriptor is
 *                 having more than one application profiles. Give the no of
 *                 application profiles as application_profile_count, allocate
 *                 the memory for storing all the profiles and pass the pointer
 *                 as profile_list.
 *
 *  \param[in]     application_type          Application type of the application.
 *
 *  \param[in]     application_id            Application identifier which,
 *                                           uniquely identifies an Application.
 *
 *  \param[in,out] application_profile_count Total number of supported profiles.
 *
 *  \param[out]    profile_list              Retrieves the additional Application
 *                                           profiles in the Application Descriptor.
 *
 *  \param[in]     xconnection               The xconnection to which the current
 *                                           request corresponds to.
 *
 *  \return        STATUS                    OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationProfiles(AIT_APPLICATION_TYPE application_type,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *application_profile_count,
                                        AIT_APP_SUPPORTED_PROFILE *profile_list,
                                        XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationUsageType
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Application Usage descriptor value.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    usage_type           The Usage Type of the Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationUsageType(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            UBYTE *usage_type,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofAppNameLanguages
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the number of languages in which the
 *                 application name is available in the Application Name Descriptor.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    lang_count           Number of languages in which the
 *                                      Application name is present in the
 *                                      Application Name Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNumberofAppNameLanguages(AIT_APPLICATION_TYPE application_type,
                                                     AIT_APPLICATION_IDENTIFIER  *application_id,
                                                     USHORT *lang_count,
                                                     XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationName
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets Application Name text and corresponding
 *                 iso language code, for all the languages present in the
 *                 Application Name Descriptor.
 *                 The parameter lang_count gives the num of languages, memory
 *                 should be allocated corresponding to the lang_count and pointer
 *                 should be passed as application_name.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[in,out] lang_count           Number of languages in which the
 *                                      Application name is present in the
 *                                      Application Name Descriptor.
 *
 *  \param[out]    application_name     Output list with Iso Language code and
 *                                      the Application Name in that language.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationName(AIT_APPLICATION_TYPE application_type,
                                      AIT_APPLICATION_IDENTIFIER  *application_id,
                                      USHORT *lang_count,
                                      AIT_APP_NAME *application_name,
                                      XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationIconDesc
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the parameters of the Application Icons Descriptor
 *                 corresponding to an application identified by the
 *                 application identifier.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    icon_desc            Retrieves the Application Icons Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationIconDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_ICON_DESC *icon_desc,
                                          XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationStorageDesc
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the parameters of the Application Storage Descriptor
 *                 corresponding to an application identified by the
 *                 application identifier.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    storage_desc         Retrieves the Application Storage Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationStorageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_STORAGE_DESC *storage_desc,
                                          XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofAuthorizedExtApp
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the number of applications listed in the
 *                 External Application Authorisation Descriptor
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[out]    ext_app_count        Retrieves the number of Application's which
 *                                      are authorized to run along with the
 *                                      Applications described in the AIT sub_table.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNumberofAuthorizedExtApp(AIT_APPLICATION_TYPE application_type,
                                                  USHORT *ext_app_count,
                                                  XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetAuthorizedExtAppList
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the complete list of application identifiers
 *                 listed in the External Application Authorisation Descriptor
 *                 The ext_app_count will give the number of external applications
 *                 memory should be allocated corresponding to the count and passed
 *                 as ext_app_list.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in,out] ext_app_count        Number of Application's which
 *                                      are authorized to run along with the
 *                                      Applications described in the AIT sub_table.
 *
 *  \param[out]    ext_app_list         List of External Application's which
 *                                      are authorized to run along with the
 *                                      Applications described in the AIT sub_table.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetAuthorizedExtAppList(AIT_APPLICATION_TYPE application_type,
                                           USHORT *ext_app_count,
                                           AIT_AUTH_EXT_APPLICATION *ext_app_list,
                                           XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetTransportProtocolParams
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Transport Protocol parameters from the
 *                 Transport Protocol Descriptor of the application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    transport_params     Retrieves the Transport Protocol Parameters
 *                                      of the Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetTransportProtocolParams(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_TRANSPORT_PARAM *transport_params,
                                                XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetTransportProtocolSelectorbyte
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Transport Protocol Selector byte from
 *                 the Transport Protocol Descriptor of the application.
 *                 Caller should allocate memory for selector byte, and pass the pointer.
 *
 *  \param[in]     application_type           Application type of the application.
 *
 *  \param[in]     application_id             Application identifier which,
 *                                            uniquely identifies an Application.
 *
 *  \param[in,out] url_ext_count              Used only in case of AIT Interaction Channel
 *                                            Transport Protocol ID(0x3).
 *
 *  \param[in]     tp_index                   Transport Protocol index. Refers to nth
 *                                            Transport Protocol descriptor of the Application.
 *
 *  \param[in,out] app_transport_selectorbyte Transport Protocol Selector Byte
 *                                            corresponding to the tp_index.
 *
 *  \param[in]     xconnection                The xconnection to which the current
 *                                            request corresponds to.
 *
 *  \return        STATUS               	  OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetTransportProtocolSelectorbyte(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *url_ext_count,
                                                    UBYTE   tp_index,
                                                    AIT_APP_TRANSPORT_SELECTORBYTE *app_transport_selectorbyte,
                                                    XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetSimpleApplicationLocation
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the parameters of the Simple Application
 *                 Location Descriptor.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    app_location         Retrieve the Application location from
 *                                      Application Location Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetSimpleApplicationLocation(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_SIMPLE_APP_LOCATION *app_location,
                                                XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetNumofSimpleAppBoundaryExt
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the number of boundary extensions present
 *                 in the Simple Application Boundary Descriptor of the application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    boundary_ext_count   Gives the number of boundary extensions
 *                                      described in the Simple Application Boundary
 *                                      Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNumofSimpleAppBoundaryExt(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *boundary_ext_count,
                                                    XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetSimpleAppBoundaryExt
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the boundary extensions in the Simple Application
 *                 Boundary Descriptor. Caller should allocate the required memory
 *                 to hold all the boundary extensions.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[in,out] boundary_ext_count   Number of boundary extensions.
 *
 *  \param[out]    boundary_ext         list of boundary extensions described in the
 *                                      Simple Application Boundary Descriptor.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetSimpleAppBoundaryExt(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            UBYTE *boundary_ext_count,
                                            AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofApplicationTypes
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the number of application types present in the
 *                 Application Signalling Descriptor present in the PMT.
 *
 *  \param[out]    no_of_app_types      Number of application types described in the
 *                                      Application Signalling Descriptor, present
 *                                      in the PMT.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNumberofApplicationTypes(USHORT *no_of_app_types,
                                                    XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationTypeList
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the list of application types and its version
 *                 present in the Application Signalling Descriptor. Caller should
 *                 allocate memory required for the list.
 *
 *  \param[in,out] no_of_app_types      Number of application types described in the
 *                                      Application Signalling Descriptor, present
 *                                      in the PMT.
 *
 *  \param[out]    ait_info             Complete List of application types described
 *                                      in the Application Signalling Descriptor,
 *                                      present in the PMT.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationTypeList(USHORT *no_of_app_types,
                                            PMT_AIT_INFO *ait_info,
                                            XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetGraphicsConstraintsDesc
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Graphics Constraints Descriptor parameters
 *                 for an application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    graphics_desc        Retrieves the Graphics Constraints Descriptor
 *                                      corresponding to the Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetGraphicsConstraintsDesc(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc,
                                                XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationRecordingFlags
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the recording flags present in the
 *                 Application Recording Descriptor of the application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[out]    recording_flags      Recording flags corresponding to the Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationRecordingFlags(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                AIT_APP_RECORDING_FLAG *recording_flags,
                                                XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationRecordingDesc
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the Application Recording Descriptor for an
 *                 application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[in,out] recording_flags      Recording flags corresponding to the
 *                                      Application.
 *
 *  \param[out]    rec_desc             Recording Descriptor corresponding to
 *                                      the Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetApplicationRecordingDesc(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_RECORDING_FLAG *recording_flags,
                                                AIT_APP_REC_DESC *rec_desc,
                                                XCONNECTION xconnection);


#ifdef ENABLE_SARFT_SUPPORT
/****************************************************************************
 *
 *  Function Name : APIAITGetNGBJavaApplication
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the NGB Java Application Descriptor for an
 *                 application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \param[out]    ngb_j_application    Retrieve the Application from
 *                                      NGB-J Application Descriptor.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNGBJavaApplication(AIT_APPLICATION_TYPE application_type,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    XCONNECTION xconnection,
                                    AIT_NGB_J_APPLICATION   *ngb_j_application);

/****************************************************************************
 *
 *  Function Name : APIAITGetNGBJavaApplicationLocation
 *
 ******************************************************************************/
/*!
 *  \brief         This function gets the NGB Java Application Location Descriptor
 *                 for an application.
 *
 *  \param[in]     application_type     Application type of the application.
 *
 *  \param[in]     application_id       Application identifier which,
 *                                      uniquely identifies an Application.
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \param[out]    ngb_j_app_location   Retrieve the Application Location from
 *                                      NGB-J Application Location Descriptor.
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITGetNGBJavaApplicationLocation(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            XCONNECTION xconnection,
                                            AIT_NGB_J_APP_LOCATION  *ngb_j_app_location);


/****************************************************************************
 *
 *  Function Name : APIAITStartApplication
 *
 ******************************************************************************/
/*!
 *  \brief         This function is used to start the DSMCC signaling from
 *                  application manager for the input and component tag.
 *
 *
 *  \param[in]     xconnection          The xconnection to which the current
 *                                      request corresponds to.
 *
 *  \param[in]     component_tag        The component tag present in selector byte
 *                                      of transport protocol descriptor which matches the input
 *                                      application type and application id.
 *
 *
 *  \return        STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIAITStartApplication(XCONNECTION xconnection,UBYTE component_tag);
#endif /* ENABLE_SARFT_SUPPORT */

/*! @} */
#endif


