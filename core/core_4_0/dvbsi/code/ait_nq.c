/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: AIT API and processing functions
*  File Name           : AIT_NQ.c
*  Author              : Tuttu Sunny
*  Originated          : 02/03/11
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.01  $$Author:   tuttus  $$Date:   Mar 02 2011 19:35:30  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#ifdef ENABLE_SARFT_SUPPORT
#include "device.h"
#endif /* ENABLE_SARFT_SUPPORT */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#ifdef ENABLE_SARFT_SUPPORT
#include "apisvm.h"
#endif /* ENABLE_SARFT_SUPPORT */
#include "apisienq.h"
#include "apixdbg.h"
#include "api_ait.h"

/* External includes */
#include "xt_t048.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "ait_nq.h"
#ifdef ENABLE_SARFT_SUPPORT
#include "svmevent.h"

/* Intramodule includes */
#include "coretask.h"
#endif /* ENABLE_SARFT_SUPPORT */

/*******************************************************************************
    EXTERN FUNCTIONS
*******************************************************************************/
#ifdef EITSC_FLASH_STORAGE
extern ULONG GetPreferredStorageLanguage( void );
#endif /* EITSC_FLASH_STORAGE */
/*******************************************************************************
    PRIVATE FUNCTION PROTOTYPES
*******************************************************************************/
static STATUS RetrieveNumberofApplications(AIT_APPLICATION_TYPE application_type,
                                                USHORT *app_count,
                                                XCONNECTION xconnection);

static STATUS GetNumberofApplications(UBYTE *section, USHORT *apps_count);

static STATUS RetrieveApplicationidentifier(AIT_APPLICATION_TYPE application_type,
                                                USHORT app_index,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                XCONNECTION xconnection);

static STATUS GetApplicationIdentifier(UBYTE *section,
                                        USHORT *app_index,
                                        AIT_APPLICATION_IDENTIFIER *application_id);

static STATUS RetrieveApplicationControlCode(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER *application_id,
                                                    UBYTE *control_code,
                                                    XCONNECTION xconnection);

static STATUS GetApplicationControlCode(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                UBYTE *control_code);

static STATUS RetrieveApplicationBasicInfo(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER *application_id,
                                                    AIT_APP_BASIC_INFO *basic_info,
                                                    UBYTE * iso_lang,
                                                    XCONNECTION xconnection);

static STATUS GetApplicationBasicInfo(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                AIT_APP_BASIC_INFO *basic_info,
                                                UBYTE *iso_lang);

static STATUS RetrieveApplicationDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            AIT_APPLICATION_DESCRIPTOR *app_desc_values,
                                            XCONNECTION xconnection);

static STATUS ProcessApplicationDescriptor(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APPLICATION_DESCRIPTOR *app_desc_values);

static STATUS RetrieveApplicationProfiles(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            UBYTE *application_profile_count,
                                            AIT_APP_SUPPORTED_PROFILE *profile_list,
                                            XCONNECTION xconnection);

static STATUS GetApplicationProfiles(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *application_profile_count,
                                        AIT_APP_SUPPORTED_PROFILE *profile_list);

static STATUS RetrieveApplicationNameDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            USHORT *lang_count,
                                            AIT_APP_NAME *application_name,
                                            XCONNECTION xconnection);

static STATUS ProcessApplicationNameDesc(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_NAME *app_name,
                                                USHORT *lang_count);

static STATUS RetrieveNumberofLangs(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            USHORT *lang_count,
                                            XCONNECTION xconnection);

static STATUS GetApplicationNumberofLangs(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                USHORT *lang_count);

static STATUS RetrieveTransportProtocolDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            AIT_APP_TRANSPORT_PARAM *transport_params,
                                            XCONNECTION xconnection);

static STATUS ProcessTransportProtocolDesc(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_TRANSPORT_PARAM *transport_params);

static STATUS RetrieveTransportProtocolSelectorByte(AIT_APPLICATION_TYPE application_type,
                                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                                            UBYTE *url_ext_count,
                                                            UBYTE   tp_index,
                                                            AIT_APP_TRANSPORT_SELECTORBYTE *selectorbyte,
                                                            XCONNECTION xconnection);

static STATUS GetTPSelecorByte(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *url_ext_count,
                                    UBYTE   tp_index,
                                    AIT_APP_TRANSPORT_SELECTORBYTE *selectorbyte);

static STATUS RetrieveNumberofAuthExtApps(AIT_APPLICATION_TYPE application_type,
                                            USHORT *ext_app_count,
                                            XCONNECTION xconnection);

static STATUS GetNumberofExtAuthApplications(UBYTE *section,  USHORT *count);

static STATUS RetrieveExtApplicationAuthDesc(AIT_APPLICATION_TYPE application_type,
                                                 USHORT *ext_app_count,
                                                 AIT_AUTH_EXT_APPLICATION *ext_app_list,
                                                 XCONNECTION xconnection);

static STATUS ProcessExternalApplicationAuthDesc(UBYTE *section,
                                                        USHORT *start_index,
                                                        USHORT *end_index,
                                                        AIT_AUTH_EXT_APPLICATION *ext_app_list);

static STATUS RetrieveRecordingFlags(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_RECORDING_FLAG *rec_flags,
                                          XCONNECTION xconnection);

static STATUS GetAppRecordingFlags(UBYTE *section,
                                         AIT_APPLICATION_IDENTIFIER  *application_id,
                                         AIT_APP_RECORDING_FLAG *rec_flags);

static STATUS RetrieveRecordingDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_RECORDING_FLAG *rec_flags,
                                          AIT_APP_REC_DESC *rec_desc,
                                          XCONNECTION xconnection);

static STATUS ProcessAppRecordingDesc(UBYTE *section,
                                              AIT_APPLICATION_IDENTIFIER  *application_id,
                                              AIT_APP_RECORDING_FLAG *rec_flags,
                                              AIT_APP_REC_DESC *rec_desc);

static STATUS RetrieveUsageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *usage_type,
                                          XCONNECTION xconnection);

static STATUS ProcessUsageDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *usage_type);

static STATUS RetrieveSimpleAppLocDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_SIMPLE_APP_LOCATION *app_location,
                                          XCONNECTION xconnection);

static STATUS ProcessSimpleAppLocDesc(UBYTE *section,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            AIT_SIMPLE_APP_LOCATION *app_location);

#ifdef ENABLE_SARFT_SUPPORT
static UBYTE ValidateInputParamCopySize(UBYTE param_length);
static STATUS RetrieveNGBJavaAppDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          XCONNECTION xconnection,
                                          AIT_NGB_J_APPLICATION *ngb_j_application);

static STATUS ProcessNGBJavaAppDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    AIT_NGB_J_APPLICATION *ngb_j_application);

static STATUS RetrieveNGBJavaAppLocDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER    *application_id,
                                          XCONNECTION xconnection,
                                          AIT_NGB_J_APP_LOCATION    *ngb_j_app_location);

static STATUS ProcessNGBJavaAppLocDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    AIT_NGB_J_APP_LOCATION  *ngb_j_app_location);
#endif /* ENABLE_SARFT_SUPPORT */

static STATUS RetrieveAppIconsDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_ICON_DESC *icon_desc,
                                          XCONNECTION xconnection);

static STATUS ProcessAppIconsDesc(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        AIT_APP_ICON_DESC *icon_desc);

static STATUS RetrieveAppStorageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_STORAGE_DESC *storage_desc,
                                          XCONNECTION xconnection);

static STATUS ProcessAppStorageDesc(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        AIT_APP_STORAGE_DESC *storage_desc);

static STATUS RetrieveNumberofBoundaryExts(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *boundary_ext_count,
                                          XCONNECTION xconnection);

static STATUS GetNumofBoundaryExt(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *boundary_ext_count);

static STATUS RetrieveAppBoundaryExtensions(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *boundary_ext_count,
                                          AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext,
                                          XCONNECTION xconnection);

static STATUS ProcessSimpleAppBoundaryDesc(UBYTE *section,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *boundary_ext_count,
                                                    AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext);

static STATUS RetrieveGraphicsConsDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc,
                                          XCONNECTION xconnection);

static STATUS ProcessGraphicsConsDesc(UBYTE *section,
                                              AIT_APPLICATION_IDENTIFIER  *application_id,
                                              AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc);

static STATUS ExtractPureAitHeader(UBYTE *section,USHORT *bits_processed, AIT_HEADER *aithead);

static STATUS ValidateAitSection(UBYTE *section,
                            USHORT *bits_processed,
                            AIT_HEADER *aithead,
                            AIT_APPLICATION_IDENTIFIER  *application_id);

static STATUS ExtractApplicationInfo(UBYTE *section,
                                        USHORT *bits_processed,
                                        AIT_APP_SPECIFIC_INFO *app_info);

static BOOLEAN ValidateApplicationIdAndType(AIT_APPLICATION_IDENTIFIER *application_id,
                                                    AIT_APPLICATION_TYPE application_type);

/****************************************************************************
 *
 *  Function Name : APIAITEnableApplicationType
 *  Description   : This function creates AIT sub_table corresponding to the
 *                  application_type, and schedules for the collection,
 *                  if the pmt is already collected.
 *
 *  Parameters    : application_type[IN]   Application type which should be enabled.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITEnableApplicationType(AIT_APPLICATION_TYPE application_type,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        status = AitEnableApplicationType(application_type, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITDisableApplicationType
 *  Description   : This function deletes AIT sub_table corresponding to the
 *                  application_type, and deschedules and drop all the collected
 *                  sections of the sub_table.
 *
 *  Parameters    : application_type[IN]   Application type which should be enabled.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITDisableApplicationType(AIT_APPLICATION_TYPE application_type,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        status = AitDisableApplicationType(application_type, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofApplications
 *  Description   : This function gets the total number of applications described
 *                  in the AIT sub_table corresponding to the application_type.
 *
 *  Parameters    : application_type[IN]   Application type which should be enabled.
 *
 *                  count [OUT]            Number of applications.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                         request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNumberofApplications(AIT_APPLICATION_TYPE application_type,
                                            USHORT *count,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((count != NULL) &&
        (application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        *count = 0;
        status = RetrieveNumberofApplications(application_type, count, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationIdentifier
 *  Description   : This function gets the Application Identifier which uniquely
 *                  identifies an application.
 *
 *  Parameters    : application_type[IN]   Application type which should be enabled.
 *
 *                  application_index[IN]  index value varying from 0 to N-1.
 *
 *                  application_id[OUT]    Application identifier corresponding to
 *                                         the index.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                         request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationIdentifier(AIT_APPLICATION_TYPE application_type,
                                            USHORT application_index,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        application_id->application_id = 0;
        application_id->organization_id = 0;

        status = RetrieveApplicationidentifier(application_type,
                                                application_index,
                                                application_id,
                                                xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetControlCode
 *  Description   : This function gets the control code for an Application.
 *
 *  Parameters    : application_type[IN]   Application type of the application.
 *
 *                  application_id[IN]     Application identifier which,
 *                                         uniquely identifies an Application.
 *
 *                  control_code[OUT]      Retrieves the control code of the Application.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                         request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetControlCode(AIT_APPLICATION_TYPE application_type,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *control_code,
                                    XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (control_code != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveApplicationControlCode(application_type, application_id,
                                                control_code, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationBasicInfo
 *  Description   : This function gets all the Basic information related to an
 *                  application. This will get the control code, and information
 *                  in all the mandatory descriptor's, for an application.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  basic_info[OUT]       Retrieves the basic information related to
 *                                        an Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationBasicInfo(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            AIT_APP_BASIC_INFO *basic_info,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    UBYTE iso_lang[3] = {'0', '0', '0'};
#ifdef EITSC_FLASH_STORAGE
    ULONG iso_code;
    UBYTE *temp_iso_code;
#endif /* EITSC_FLASH_STORAGE */

    if((application_id != NULL) &&
        (basic_info != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
#ifdef EITSC_FLASH_STORAGE
        iso_code = GetPreferredStorageLanguage();
        temp_iso_code = (UBYTE *)&iso_code;
        iso_lang[0] = temp_iso_code[0];
        iso_lang[1] = temp_iso_code[1];
        iso_lang[2] = temp_iso_code[2];
#endif /* EITSC_FLASH_STORAGE */
        status = RetrieveApplicationBasicInfo(application_type, application_id,
                                                basic_info, iso_lang, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}
/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationDesc
 *  Description   : This function gets the information in the Application Descriptor.
 *                 If the descriptor is having more than one set of
 *                 application profiles, then the output parameter app_desc_values
 *                 will be having only the first set of profile values.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  app_desc_values[OUT]  Retrieves the Application Descriptor parameters
 *                                        for an Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationDesc(AIT_APPLICATION_TYPE application_type,
                                     AIT_APPLICATION_IDENTIFIER  *application_id,
                                     AIT_APPLICATION_DESCRIPTOR *app_desc_values,
                                     XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (app_desc_values != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {

        status = RetrieveApplicationDesc(application_type, application_id,
                                         app_desc_values, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}
/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationProfiles
 *  Description   : This function is useful in case the Application Descriptor is
 *                 having more than one application profiles. Give the no of
 *                 application profiles as application_profile_count, allocate
 *                 the memory for storing all the profiles and pass the pointer
 *                 as profile_list.
 *
 *  Parameters    : application_type[IN]                Application type of the application.
 *
 *                  application_id[IN]                  Application identifier which,
 *                                                      uniquely identifies an Application.
 *
 *                  application_profile_count[IN, OUT] Total number of supported profiles.
 *
 *                  profile_list[OUT]                   Retrieves the additional Application
 *                                                      profiles in the Application Descriptor.
 *
 *                  xconnection[IN]                    The xconnection to which the current
 *                                                      request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationProfiles(AIT_APPLICATION_TYPE application_type,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *application_profile_count,
                                        AIT_APP_SUPPORTED_PROFILE *profile_list,
                                        XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (application_profile_count != NULL) &&
        (profile_list != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveApplicationProfiles(application_type, application_id,
                                             application_profile_count, profile_list,
                                             xconnection);

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationUsageType
 *  Description   : This function gets the Application Usage descriptor value.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  usage_type[OUT]       The Usage Type of the Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationUsageType(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            UBYTE *usage_type,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (usage_type != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveUsageDesc(application_type, application_id, usage_type, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofAppNameLanguages
 *  Description   : This function gets the number of languages in which the
 *                 application name is available in the Application Name Descriptor.
 *
 *  Parameters    : application_type[IN] Application type of the application.
 *
 *                  application_id[IN]   Application identifier which,
 *                                       uniquely identifies an Application.
 *
 *                  lang_count[OUT]      Number of languages in which the
 *                                       Application name is present in the
 *                                       Application Name Descriptor.
 *
 *                  xconnection[IN]      The xconnection to which the current
 *                                       request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNumberofAppNameLanguages(AIT_APPLICATION_TYPE application_type,
                                                     AIT_APPLICATION_IDENTIFIER  *application_id,
                                                     USHORT *lang_count,
                                                     XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((application_id != NULL) &&
        (lang_count!= NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        *lang_count = 0;
        status = RetrieveNumberofLangs(application_type, application_id, lang_count, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationName
 *  Description   : This function gets Application Name text and corresponding
 *                 iso language code, for all the languages present in the
 *                 Application Name Descriptor.
 *                 The parameter lang_count gives the num of languages, memory
 *                 should be allocated corresponding to the lang_count and pointer
 *                 should be passed as application_name.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  lang_count[IN, OUT]   Number of languages in which the
 *                                        Application name is present in the
 *                                        Application Name Descriptor.
 *
 *                  application_name[OUT] Output list with Iso Language code and
 *                                        the Application Name in that language.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                         request corresponds to.
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationName (AIT_APPLICATION_TYPE application_type,
                                      AIT_APPLICATION_IDENTIFIER  *application_id,
                                      USHORT *lang_count,
                                      AIT_APP_NAME *application_name,
                                      XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (lang_count!= NULL) &&
        (application_name != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {

        status = RetrieveApplicationNameDesc(application_type, application_id,
                                             lang_count, application_name, xconnection);

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationIconDesc
 *  Description   : This function gets the parameters of the Application Icons Descriptor
 *                 corresponding to an application identified by the
 *                 application identifier.
 *
 *  Parameters    : application_type[IN] Application type of the application.
 *
 *                  application_id[IN]   Application identifier which,
 *                                       uniquely identifies an Application.
 *
 *                  icon_desc[OUT]       Retrieves the Application Icond Descriptor.
 *
 *                  xconnection[IN]      The xconnection to which the current
 *                                       request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationIconDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_ICON_DESC *icon_desc,
                                          XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (icon_desc != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveAppIconsDesc(application_type, application_id, icon_desc, xconnection);

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationStorageDesc
 *  Description   : This function gets the parameters of the Application Storage Descriptor
 *                 corresponding to an application identified by the
 *                 application identifier.
 *
 *  Parameters    : application_type[IN] Application type of the application.
 *
 *                  application_id[IN]   Application identifier which,
 *                                       uniquely identifies an Application.
 *
 *                  icon_desc[OUT]       Retrieves the Application Icond Descriptor.
 *
 *                  xconnection[IN]      The xconnection to which the current
 *                                       request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationStorageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_STORAGE_DESC *storage_desc,
                                          XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (storage_desc != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveAppStorageDesc(application_type, application_id, storage_desc, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofAuthorizedExtApp
 *  Description   : This function gets the number of applications listed in the
 *                 External Application Authorisation Descriptor
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  ext_app_count[OUT]    Retrieves the number of Application's which
 *                                        are authorized to run along with the
 *                                        Applications described in the AIT sub_table.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNumberofAuthorizedExtApp(AIT_APPLICATION_TYPE application_type,
                                                  USHORT *ext_app_count,
                                                  XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((ext_app_count != NULL) &&
        (application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        status = RetrieveNumberofAuthExtApps(application_type, ext_app_count, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetAuthorizedExtAppList
 *  Description   : This function gets the complete list of application identifiers
 *                  listed in the External Application Authorisation Descriptor
 *                  The ext_app_count will give the number of external applications
 *                  memory should be allocated corresponding to the count and passed
 *                  as ext_app_list.
 *
 *  Parameters    : application_type[IN]    Application type of the application.
 *
 *                  ext_app_count[IN, OUT]  Number of Application's which
 *                                          are authorized to run along with the
 *                                          Applications described in the AIT sub_table.
 *
 *                  ext_app_list[OUT]       List of External Application's which
 *                                         are authorized to run along with the
 *                                         Applications described in the AIT sub_table.
 *
 *                  xconnection[IN]        The xconnection to which the current
 *                                         request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetAuthorizedExtAppList(AIT_APPLICATION_TYPE application_type,
                                           USHORT *ext_app_count,
                                           AIT_AUTH_EXT_APPLICATION *ext_app_list,
                                           XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((ext_app_list != NULL) &&
        (ext_app_count != NULL) &&
        (application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS))
    {
        status = RetrieveExtApplicationAuthDesc(application_type, ext_app_count,
                                            ext_app_list, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetTransportProtocolParams
 *  Description   : This function gets the Transport Protocol parameters from the
 *                 Transport Protocol Descriptor of the application.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  transport_params[OUT] Retrieves the Transport Protocol Parameters
 *                                        of the Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                         request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetTransportProtocolParams(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_TRANSPORT_PARAM *transport_params,
                                                XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    UBYTE   tp_index = 0;

    /* validate input parameters */
    if((application_id != NULL) &&
        (transport_params != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        /* reset all the transport_protocol_params */
        transport_params->no_of_tp = 0;
        for(tp_index = 0; tp_index < AIT_MAX_TRANSPORT_PROTOCOLS; tp_index++)
        {
            transport_params->protocol_id[tp_index] = 0x0000;
            transport_params->transport_protocol_label[tp_index] = 0x0;
            transport_params->selector_byte_length[tp_index] = 0;
            transport_params->url_ext_count[tp_index] = 0;
        }
        status = RetrieveTransportProtocolDesc(application_type, application_id,
                                            transport_params, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetTransportProtocolSelectorbyte
 *  Description   : This function gets the Transport Protocol Selector byte from
 *                  the Transport Protocol Descriptor of the application.
 *                  Caller should allocate memory for selector byte, and pass the pointer.
 *
 *  Parameters    : application_type[IN]            Application type of the application.
 *
 *                  application_id[IN]              Application identifier which,
 *                                                  uniquely identifies an Application.
 *
 *                  url_ext_count[IN, OUT]   		Used only in case of AIT Interaction Channel
 *                                                  Transport Protocol ID(0x3).
 *
 *                  tp_index[IN]                    Transport Protocol index. Refers to nth
 *                                                  Transport Protocol descriptor of the Application.
 *
 *                  app_transport_selectorbyte[IN, OUT] Transport Protocol Selector Byte
 *                                                      corresponding to the tp_index.
 *
 *                  xconnection[IN]                 The xconnection to which the current
 *                                                  request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetTransportProtocolSelectorbyte (AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *url_ext_count,
                                                    UBYTE   tp_index,
                                                    AIT_APP_TRANSPORT_SELECTORBYTE *app_transport_selectorbyte,
                                                    XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (app_transport_selectorbyte != NULL) &&
        (url_ext_count != NULL) &&
        (tp_index <= AIT_MAX_TRANSPORT_PROTOCOLS) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveTransportProtocolSelectorByte(application_type,
                                                    application_id,
                                                    url_ext_count,
                                                    tp_index,
                                                    app_transport_selectorbyte,
                                                    xconnection);

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetSimpleApplicationLocation
 *  Description   : This function gets the parameters of the Simple Application
 *                 Location Descriptor.
 *
 *  Parameters    : application_type[IN]    Application type of the application.
 *
 *                  application_id[IN]      Application identifier which,
 *                                          uniquely identifies an Application.
 *
 *                  app_location[OUT]       Retrieve the Application location from
 *                                          Application Location Descriptor.
 *
 *                  xconnection[IN]         The xconnection to which the current
 *                                          request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetSimpleApplicationLocation(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_SIMPLE_APP_LOCATION *app_location,
                                                XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (app_location != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveSimpleAppLocDesc(application_type, application_id,
                                            app_location, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNumofSimpleAppBoundaryExt
 *  Description   : This function gets the number of boundary extensions present
 *                 in the Simple Application Boundary Descriptor of the application.
 *
 *  Parameters    : application_type[IN]     Application type of the application.
 *
 *                  application_id[IN]        Application identifier which,
 *                                            uniquely identifies an Application.
 *
 *                  boundary_ext_count[OUT]   Gives the number of boundary extensions
 *                                            described in the Simple Application Boundary
 *                                            Descriptor.
 *
 *                  xconnection[IN]           The xconnection to which the current
 *                                            request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNumofSimpleAppBoundaryExt(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *boundary_ext_count,
                                                    XCONNECTION xconnection)
{
    STATUS status = ILLEGAL_PARAMETER;

    /* validate input parameters */
    if((application_id != NULL) &&
        (boundary_ext_count != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveNumberofBoundaryExts(application_type, application_id,
                                            boundary_ext_count, xconnection);
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetSimpleAppBoundaryExt
 *  Description   : This function gets the boundary extensions in the Simple Application
 *                  Boundary Descriptor. Caller should allocate the required memory
 *                  to hold all the boundary extensions.
 *
 *  Parameters    : application_type[IN]     Application type of the application.
 *
 *                  application_id[IN]       Application identifier which,
 *                                           uniquely identifies an Application.
 *
 *                  boundary_ext_count[IN, OUT]   Number of boundary extensions.
 *
 *                  boundary_ext[OUT]        list of boundary extensions described in the
 *                                           Simple Application Boundary Descriptor.
 *
 *                  xconnection[IN]          The xconnection to which the current
 *                                           request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetSimpleAppBoundaryExt(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            UBYTE *boundary_ext_count,
                                            AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext,
                                            XCONNECTION xconnection)
{
    STATUS status = ILLEGAL_PARAMETER;

    /* validate input parameters */
    if((application_id != NULL) &&
        (boundary_ext != NULL) &&
        (boundary_ext_count != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveAppBoundaryExtensions(application_type, application_id,
                                            boundary_ext_count, boundary_ext, xconnection);
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNumberofApplicationTypes
 *  Description   : This function gets the number of application types present in the
 *                 Application Signalling Descriptor present in the PMT.
 *
 *  Parameters    : no_of_app_types[OUT]  Number of application types described in the
 *                                        Application Signalling Descriptor, present
 *                                        in the PMT.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNumberofApplicationTypes(USHORT *no_of_app_types,
                                                    XCONNECTION xconnection)
{
    STATUS status = ILLEGAL_PARAMETER;

    if(no_of_app_types != NULL)
    {
        *no_of_app_types = 0;
        status = AitGetNumberofAppTypes(no_of_app_types, xconnection);
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationTypeList
 *  Description   : This function gets the list of application types and its version
 *                 present in the Application Signalling Descriptor. Caller should
 *                 allocate memory required for the list.
 *
 *  Parameters    : no_of_app_types[IN, OUT]   Number of application types described in the
 *                                             Application Signalling Descriptor, present
 *                                             in the PMT.
 *
 *                  ait_info[OUT]             Complete List of application types described
 *                                           in the Application Signalling Descriptor,
 *                                           present in the PMT.
 *
 *                  xconnection[IN]           The xconnection to which the current
 *                                           request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationTypeList(USHORT *no_of_app_types,
                                            PMT_AIT_INFO *ait_info,
                                            XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if((no_of_app_types != NULL) &&
        (ait_info != NULL) &&
        (*no_of_app_types > 0))
    {
        status = AitGetAppTypeList(no_of_app_types, ait_info, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetGraphicsConstraintsDesc
 *  Description   : This function gets the Graphics Constraints Descriptor parameters
 *                 for an application.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  graphics_desc[OUT]    Retrieves the Graphics Constraints Descriptor
 *                                        corresponding to the Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetGraphicsConstraintsDesc(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc,
                                                XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (graphics_desc != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveGraphicsConsDesc(application_type, application_id,
                                            graphics_desc, xconnection);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationRecordingFlags
 *  Description   : This function gets the recording flags present in the
 *                 Application Recording Descriptor of the application.
 *
 *  Parameters    : application_type[IN]  Application type of the application.
 *
 *                  application_id[IN]    Application identifier which,
 *                                        uniquely identifies an Application.
 *
 *                  recording_flags[OUT]  Recording flags corresponding to the Application.
 *
 *                  xconnection[IN]       The xconnection to which the current
 *                                        request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationRecordingFlags(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                AIT_APP_RECORDING_FLAG *recording_flags,
                                                XCONNECTION xconnection)
{
    STATUS status = ILLEGAL_PARAMETER;

    /* validate input parameters */
    if((application_id != NULL) &&
        (recording_flags != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {

        status = RetrieveRecordingFlags(application_type, application_id, recording_flags, xconnection);
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetApplicationRecordingDesc
 *  Description   : This function gets the Application Recording Descriptor for an
 *                  application.
 *
 *  Parameters    : application_type[IN]    Application type of the application.
 *
 *                  application_id[IN]       Application identifier which,
 *                                          uniquely identifies an Application.
 *
 *                  recording_flags[IN,OUT]  Recording flags corresponding to the
 *                                          Application.
 *
 *                  rec_desc[OUT]            Recording Descriptor corresponding to
 *                                          the Application.
 *
 *                  xconnection[IN]          The xconnection to which the current
 *                                          request corresponds to.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetApplicationRecordingDesc(AIT_APPLICATION_TYPE application_type,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_RECORDING_FLAG *recording_flags,
                                                AIT_APP_REC_DESC *rec_desc,
                                                XCONNECTION xconnection)
{
    STATUS status = ILLEGAL_PARAMETER;

    /* validate input parameters */
    if((application_id != NULL) &&
        (recording_flags != NULL) &&
        (rec_desc != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {

        status = RetrieveRecordingDesc(application_type, application_id, recording_flags,
                                        rec_desc,xconnection);

    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveNumberofApplications
 *  Description   : Get the totaol number of applications described in this
 *                  AIT sub_table.
 *
 *  Parameters    : application_type    [IN]
 *                  *app_count          [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveNumberofApplications(AIT_APPLICATION_TYPE application_type,
                                                USHORT *app_count,
                                                XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    USHORT temp_app_count = 0;
    UBYTE *section;

    *app_count = 0;
    /* Open the AIT table. */
    if((status = OpenTable(&access,AIT,AIT_TIMEOUT,xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    temp_app_count = 0;
                    GetNumberofApplications(section, &temp_app_count);
                    *app_count += temp_app_count;
                }while(LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE);
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetNumberofApplications
 *  Description   : Count the total number of applications described through
 *                  this section of the AIT sub_table.
 *
 *  Parameters    : *section        [IN]
 *                  *apps_count     [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetNumberofApplications(UBYTE *section, USHORT *apps_count)
{
    AIT_HEADER  aithead = {0};
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;

    /* Extract the Ait Header */
    ExtractPureAitHeader(section, &bits_processed, &aithead);
    bits_processed = aithead.end_of_common_desc + (USHORT)(BITS_RESERVED_4 + BITS_IN_THREE_NIBBLES);
    while (bits_processed < aithead.end_of_application_loop)
    {
    /* Extract Application Specific Informations */
        ExtractApplicationInfo(section, &bits_processed, &app_info);
        bits_processed = app_info.end_of_app_info;
        (*apps_count)++;
    }
    return(OK);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationidentifier
 *  Description   : This function gets the application identifier
 *                  corresponding to an app_index.
 *
 *  Parameters    : application_type    [IN]
 *                  app_index          [IN]
 *                  *application_id     [OUT]
 *                  xconnection         [DONT CARE]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveApplicationidentifier(AIT_APPLICATION_TYPE application_type,
                                                USHORT app_index,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    USHORT temp_app_index = 0;
    STATUS status = NOT_OK;
    UBYTE *section;

    temp_app_index = app_index;
    /* Open the AIT table. */
    if((status = OpenTable(&access,AIT,AIT_TIMEOUT,xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetApplicationIdentifier(section, &temp_app_index, application_id);
                    app_index -= temp_app_index;
                    temp_app_index = app_index;
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetApplicationIdentifier
 *  Description   : This function gets the nth application id in this section.
 *                  If section contains only 5 application id's (ie 0 to 4),
 *                  and if app_index value is 7( ie 8th app id), then this
 *                  function will return AIT_APP_ID_NOT_FOUND with app_index: 4
 *
 *  Parameters    : *section        [IN]
 *                  *app_index      [IN/OUT]
 *                  *application_id [OUT]
 *  Changes       : *app_index
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetApplicationIdentifier(UBYTE *section,
                                        USHORT *app_index,
                                        AIT_APPLICATION_IDENTIFIER *application_id)
{
    AIT_HEADER  aithead;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT appln_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Extract Ait Header */
    ExtractPureAitHeader(section, &bits_processed, &aithead);
    bits_processed = aithead.end_of_common_desc + (USHORT)(BITS_RESERVED_4 + BITS_IN_THREE_NIBBLES);
    while (bits_processed < aithead.end_of_application_loop)
    {
        /* Extract Application Specific Informations */
        ExtractApplicationInfo(section, &bits_processed, &app_info);
        if(appln_index == *app_index)
        {
            application_id->organization_id = app_info.app_id.organization_id ;
            application_id->application_id = app_info.app_id.application_id;
            status = OK;
            break;
        }
        bits_processed = app_info.end_of_app_info;
        appln_index++;
    }
    /*
     * Return the count which is being already scanned to get the application id
     */
    *app_index = appln_index;
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationControlCode
 *  Description   : This function gets the control code for a
 *                  particular application.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *control_code       [OUT]
 *                  xconnection         [DONT CARE]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveApplicationControlCode(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER *application_id,
                                                    UBYTE *control_code,
                                                    XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetApplicationControlCode(section, application_id, control_code);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationBasicInfo
 *  Description   : This function gets the all the basic information regarding a
 *                  particular application.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *basic_info         [OUT]
 *                  xconnection         [DONT CARE]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveApplicationBasicInfo(AIT_APPLICATION_TYPE application_type,
                                                    AIT_APPLICATION_IDENTIFIER *application_id,
                                                    AIT_APP_BASIC_INFO *basic_info,
                                                    UBYTE * iso_lang,
                                                    XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetApplicationBasicInfo(section, application_id, basic_info, iso_lang);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetApplicationControlCode
 *  Description   : This function gets the control code for a
 *                  particular application, provided the application identifier
 *                  is described in this AIT section.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *control_code   [OUT]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetApplicationControlCode(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                UBYTE *control_code)
{
    AIT_HEADER  aithead;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if (bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            *control_code = app_info.app_ctrl_code;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetApplicationBasicInfo
 *  Description   : This function gets the basic informations regarding a
 *                  particular application, provided the application identifier
 *                  is described in this AIT section.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *basic_info   [OUT]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetApplicationBasicInfo(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER *application_id,
                                                AIT_APP_BASIC_INFO *basic_info,
                                                UBYTE *iso_lang)
{
    AIT_HEADER  aithead;
    AIT_APP_SPECIFIC_INFO app_info;
    DESCRIPTOR_HEAD desc;
    USHORT bits_processed = 0;
    USHORT bak_bits_processed = 0;
    USHORT label_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE temp_iso_code[3] = {0};
    UBYTE temp_app_name_text_len = 0;
    UBYTE text_index = 0;
    UBYTE url_base_len = 0;
    UBYTE appln_profiles_len = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        basic_info->transport_params.no_of_tp = 0;
        if (bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            basic_info->control_code =  app_info.app_ctrl_code;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APPLICATION)
                {
                    appln_profiles_len = RetrieveByteFromSection(section,&bits_processed);
                    basic_info->app_desc.application_profile_count = appln_profiles_len / 4 ;
                    bak_bits_processed = bits_processed;
                    basic_info->app_desc.application_profile = RetrieveShortFromSection(section,&bits_processed);
                    basic_info->app_desc.version_major = RetrieveByteFromSection(section,&bits_processed);
                    basic_info->app_desc.version_minor = RetrieveByteFromSection(section,&bits_processed);
                    basic_info->app_desc.version_micro = RetrieveByteFromSection(section,&bits_processed);
                    bits_processed = bak_bits_processed + (USHORT)(appln_profiles_len * BITS_IN_BYTE);
                    basic_info->app_desc.service_bound_flag = (BOOLEAN)RetrieveByteBitsFromSection(section, &bits_processed, 1);
                    basic_info->app_desc.visibility = (UBYTE)RetrieveByteBitsFromSection(section, &bits_processed, 2);
                    bits_processed += BITS_RESERVED_5;
                    basic_info->app_desc.application_priority = RetrieveByteFromSection(section,&bits_processed);
                    basic_info->app_desc.transport_protocol_label_len = (UBYTE)((desc.end_of_descriptor - bits_processed ) / BITS_IN_BYTE);
                    for(label_index = 0; label_index < basic_info->app_desc.transport_protocol_label_len; label_index++)
                    {
                        basic_info->app_desc.transport_protocol_label[label_index] = RetrieveByteFromSection(section,&bits_processed);
                    }
                }
                else if(desc.tag == (UBYTE)DT_AIT_APP_NAME)
                {
                    /* Search if the requested language code is present in the
                     * Name descriptor loop, if it is present fill in the language text
                     * to the output, else return not found status
                     */
                    basic_info->app_name.iso_lang_code[0] = 0x0;
                    basic_info->app_name.iso_lang_code[1] = 0x0;
                    basic_info->app_name.iso_lang_code[2] = 0x0;
                    basic_info->app_name.iso_lang_code[3] = 0x0;
                    basic_info->app_name.app_name_text_len = 0x0;
                    while(bits_processed < desc.end_of_descriptor)
                    {
                        temp_iso_code[0] = RetrieveByteFromSection(section,&bits_processed);
                        temp_iso_code[1] = RetrieveByteFromSection(section,&bits_processed);
                        temp_iso_code[2] = RetrieveByteFromSection(section,&bits_processed);
                        temp_app_name_text_len = RetrieveByteFromSection(section,&bits_processed);
                        if((temp_iso_code[0] == iso_lang[0]) &&
                            (temp_iso_code[1] == iso_lang[1]) &&
                            (temp_iso_code[2] == iso_lang[2]))
                        {
                            basic_info->app_name.iso_lang_code[0] = temp_iso_code[0];
                            basic_info->app_name.iso_lang_code[1] = temp_iso_code[1];
                            basic_info->app_name.iso_lang_code[2] = temp_iso_code[2];
                            basic_info->app_name.iso_lang_code[3] = '\0';
                            basic_info->app_name.app_name_text_len = temp_app_name_text_len;
                            for(text_index = 0; text_index < basic_info->app_name.app_name_text_len; text_index++)
                            {
                                basic_info->app_name.app_name[text_index] = RetrieveByteFromSection(section,&bits_processed);
                            }
                            break;
                        }
                        else
                        {
                            bits_processed += (USHORT)(temp_app_name_text_len * BITS_IN_BYTE);
                        }
                    }
                }
                else if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
                {
                    if(basic_info->transport_params.no_of_tp < AIT_MAX_TRANSPORT_PROTOCOLS)
                    {
                        basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] = RetrieveShortFromSection(section,&bits_processed);
                        basic_info->transport_params.transport_protocol_label[basic_info->transport_params.no_of_tp] = RetrieveByteFromSection(section,&bits_processed);
                        basic_info->transport_params.selector_byte_length[basic_info->transport_params.no_of_tp] = desc.length - 3;
                        if(basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] == (USHORT)AIT_PROTOCOL_ID_OC)
                        {
                            basic_info->transport_params.url_ext_count[basic_info->transport_params.no_of_tp] = 0;
                        }
                        else if (basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] == (USHORT)AIT_PROTOCOL_ID_INT)
                        {
                            url_base_len = RetrieveByteFromSection(section,&bits_processed);
                            bits_processed += (USHORT)url_base_len * BITS_IN_BYTE;
                            basic_info->transport_params.url_ext_count[basic_info->transport_params.no_of_tp] = RetrieveByteFromSection(section, &bits_processed);
                        }
                        basic_info->transport_params.no_of_tp++;
                    }
                }
                bits_processed = desc.end_of_descriptor;
            }
        }

        /*
         * Check and Collect the Transport Protocol Descriptor
         * if present in the Common Loop
         */
        bits_processed = 0;
        ExtractPureAitHeader(section, &bits_processed, &aithead);
        while(bits_processed < aithead.end_of_common_desc)
        {
            /* Extract the Descriptor Header */
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
            {
                if(basic_info->transport_params.no_of_tp < AIT_MAX_TRANSPORT_PROTOCOLS)
                {
                    basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] = RetrieveShortFromSection(section,&bits_processed);
                    basic_info->transport_params.transport_protocol_label[basic_info->transport_params.no_of_tp] = RetrieveByteFromSection(section,&bits_processed);
                    basic_info->transport_params.selector_byte_length[basic_info->transport_params.no_of_tp] = desc.length - 3;
                    if(basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] == (USHORT)AIT_PROTOCOL_ID_OC)
                    {
                        basic_info->transport_params.url_ext_count[basic_info->transport_params.no_of_tp] = 0;
                    }
                    else if (basic_info->transport_params.protocol_id[basic_info->transport_params.no_of_tp] == (USHORT)AIT_PROTOCOL_ID_INT)
                    {
                        url_base_len = RetrieveByteFromSection(section,&bits_processed);
                        bits_processed += (USHORT)url_base_len * BITS_IN_BYTE;
                        basic_info->transport_params.url_ext_count[basic_info->transport_params.no_of_tp] = RetrieveByteFromSection(section, &bits_processed);
                    }
                    basic_info->transport_params.no_of_tp++;
                    break;
                }
            }
            bits_processed = desc.end_of_descriptor;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationDesc
 *  Description   : This function gets the Application Descriptor for a
 *                  particular application, defined by the application_id.
 *
 *  Parameters    : application_type    [IN]
 *                  application_id      [IN]
 *                  app_desc_values     [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveApplicationDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            AIT_APPLICATION_DESCRIPTOR *app_desc_values,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessApplicationDescriptor(section, application_id, app_desc_values);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessApplicationDescriptor
 *  Description   : If the application identifier is present in the section,
 *                  Process the Applciation Descriptor and fill in the
 *                  Application descriptor values to the Output.
 *
 *  Parameters    : *section            [IN]
 *                  *application_id     [IN]
 *                  *app_desc_values    [OUT]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessApplicationDescriptor(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APPLICATION_DESCRIPTOR *app_desc_values)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT bak_bits_processed = 0;
    USHORT label_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE appln_profiles_len = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APPLICATION)
                {
                    appln_profiles_len = RetrieveByteFromSection(section,&bits_processed);
                    app_desc_values->application_profile_count = appln_profiles_len / 4 ;
                    bak_bits_processed = bits_processed;
                    app_desc_values->application_profile = RetrieveShortFromSection(section,&bits_processed);
                    app_desc_values->version_major = RetrieveByteFromSection(section,&bits_processed);
                    app_desc_values->version_minor = RetrieveByteFromSection(section,&bits_processed);
                    app_desc_values->version_micro = RetrieveByteFromSection(section,&bits_processed);
                    bits_processed = bak_bits_processed + (USHORT)(appln_profiles_len * BITS_IN_BYTE);
                    app_desc_values->service_bound_flag = (BOOLEAN)RetrieveByteBitsFromSection(section, &bits_processed, 1);
                    app_desc_values->visibility = (UBYTE)RetrieveByteBitsFromSection(section, &bits_processed, 2);
                    bits_processed += BITS_RESERVED_5;
                    app_desc_values->application_priority = RetrieveByteFromSection(section,&bits_processed);
                    app_desc_values->transport_protocol_label_len = (UBYTE)((desc.end_of_descriptor - bits_processed ) / BITS_IN_BYTE);
                    for(label_index = 0; label_index < app_desc_values->transport_protocol_label_len; label_index++)
                    {
                        app_desc_values->transport_protocol_label[label_index] = RetrieveByteFromSection(section,&bits_processed);
                    }
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationProfiles
 *  Description   : This function gets all the Application Profiles listed
 *                  in the Application Descriptor, for a particular application.
 *
 *  Parameters    : application_type            [IN]
 *                  *applicatio_id              [IN]
 *                  *application_profile_count  [IN/OUT]
 *                  *profile_list               [OUT]
 *                  xconnection                 [DONT CARE]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveApplicationProfiles(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            UBYTE *application_profile_count,
                                            AIT_APP_SUPPORTED_PROFILE *profile_list,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetApplicationProfiles(section, application_id, application_profile_count, profile_list);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetApplicationProfiles
 *  Description   : This function gets all the Application Profiles listed
 *                  in the Application Descriptor.
 *                  Provided the application identifier is listed in this
 *                  section.
 *
 *  Parameters    : *section                    [IN]
 *                  *application_id             [IN]
 *                  *application_profile_count  [IN/OUT]
 *                  *profile_list               [OUT]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetApplicationProfiles(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *application_profile_count,
                                        AIT_APP_SUPPORTED_PROFILE *profile_list)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE profile_index = 0;
    UBYTE   appln_profiles_len = 0;
    UBYTE   appln_profiles_count = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APPLICATION)
                {
                    appln_profiles_len = RetrieveByteFromSection(section,&bits_processed);
                    appln_profiles_count = appln_profiles_len / 4 ;
                    profile_index = 0;
                    while((profile_index < appln_profiles_count) &&
                            (profile_index < *application_profile_count))
                    {
                        profile_list[profile_index].application_profile = RetrieveShortFromSection(section,&bits_processed);
                        profile_list[profile_index].version_major = RetrieveByteFromSection(section,&bits_processed);
                        profile_list[profile_index].version_minor = RetrieveByteFromSection(section,&bits_processed);
                        profile_list[profile_index].version_micro = RetrieveByteFromSection(section,&bits_processed);
                        profile_index++;
                    }
                    *application_profile_count = profile_index;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveApplicationNameDesc
 *  Description   : This function retrieves the Name of the Application in
 *                  different languages.
 *                  This will output a list with iso code of languages and
 *                  Application Name text in those languages.
 *
 *  Parameters    : application_type        [IN]
 *                  *application_id         [IN]
 *                  *lang_count             [IN/OUT]
 *                  *application_name       [OUT]
 *                  xconnection             [DONT CARE]
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS RetrieveApplicationNameDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            USHORT *lang_count,
                                            AIT_APP_NAME *application_name,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessApplicationNameDesc(section, application_id, application_name, lang_count);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessApplicationNameDesc
 *  Description   : Process the Application Name Desc, and fills in the
 *                  Application Name's to the output list.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *app_name       [OUT]
 *                  *lang_count     [IN/OUT]
 *                  *iso_code       [IN]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessApplicationNameDesc(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_NAME *app_name,
                                                USHORT *lang_count)
{
    AIT_HEADER  aithead;
    AIT_APP_SPECIFIC_INFO app_info;
    DESCRIPTOR_HEAD desc;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    USHORT lang_index = 0;
    USHORT text_index = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_NAME)
                {
                    /*
                     * Fill in all the available languages and the Name text
                     * in the corresponding languages to the output list
                     */
                    lang_index = 0;
                    while((lang_index < *lang_count) &&
                          (bits_processed < desc.end_of_descriptor))
                    {
                        app_name[lang_index].iso_lang_code[0] = RetrieveByteFromSection(section,&bits_processed);
                        app_name[lang_index].iso_lang_code[1] = RetrieveByteFromSection(section,&bits_processed);
                        app_name[lang_index].iso_lang_code[2] = RetrieveByteFromSection(section,&bits_processed);
                        app_name[lang_index].iso_lang_code[3] = '\0';
                        app_name[lang_index].app_name_text_len = RetrieveByteFromSection(section,&bits_processed);
                        for(text_index = 0; text_index < app_name[lang_index].app_name_text_len; text_index++)
                        {
                            app_name[lang_index].app_name[text_index] = RetrieveByteFromSection(section,&bits_processed);
                        }
                        lang_index++;
                    }
                    *lang_count = lang_index;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveNumberofLangs
 *  Description   : This function gets the number of languages in which the
 *                  Application Name is being placed inside the
 *                  Application Name Desc.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *lang_count         [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveNumberofLangs(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            USHORT *lang_count,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetApplicationNumberofLangs(section, application_id, lang_count);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetApplicationNumberofLangs
 *  Description   : This function gets the number of languages in which the
 *                  Application Name is being placed in the
 *                  Application Name Desc.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *lang_count     [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetApplicationNumberofLangs(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                USHORT *lang_count)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE app_name_len = 0;

    *lang_count = 0;
    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_NAME)
                {
                    while(bits_processed < desc.end_of_descriptor)
                    {
                        bits_processed += 24;
                        app_name_len = RetrieveByteFromSection(section,&bits_processed);
                        bits_processed += (USHORT)app_name_len * BITS_IN_BYTE;
                        (*lang_count)++;
                    }
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveTransportProtocolDesc
 *  Description   : Gets the Transport Protocol Parameters of an Application.
 *
 *  Parameters    : application_type    [IN]
 *                  *applciation_id     [IN]
 *                  *transport_params   [OUT]
 *                  xconnection         [DONTCARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveTransportProtocolDesc(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                            AIT_APP_TRANSPORT_PARAM *transport_params,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessTransportProtocolDesc(section, application_id, transport_params);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessTransportProtocolDesc
 *  Description   : Gets the Transport Parameters of the Application, from the
 *                  Transport Protocol Descriptor's.
 *                  This desc can be present in Common Loop, Application Loop or
 *                  Both. So a maximum of two sets of transport params (one from
 *                  common loop and other from application loop) can be there.
 *
 *  Parameters    : *section            [IN]
 *                  *application_id     [IN]
 *                  *transport_params   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessTransportProtocolDesc(UBYTE *section,
                                                AIT_APPLICATION_IDENTIFIER  *application_id,
                                                AIT_APP_TRANSPORT_PARAM *transport_params)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc = {0};
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE url_base_len = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        transport_params->no_of_tp = 0;
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
                {
                    transport_params->protocol_id[transport_params->no_of_tp] = RetrieveShortFromSection(section,&bits_processed);
                    transport_params->transport_protocol_label[transport_params->no_of_tp] = RetrieveByteFromSection(section,&bits_processed);
                    transport_params->selector_byte_length[transport_params->no_of_tp] = desc.length - 3;
                    if(transport_params->protocol_id[transport_params->no_of_tp] == (USHORT)AIT_PROTOCOL_ID_OC)
                    {
                        transport_params->url_ext_count[transport_params->no_of_tp] = 0;
                    }
                    else if (transport_params->protocol_id[transport_params->no_of_tp] == (USHORT)AIT_PROTOCOL_ID_INT)
                    {
                        url_base_len = RetrieveByteFromSection(section,&bits_processed);
                        bits_processed += (USHORT)url_base_len * BITS_IN_BYTE;
                        transport_params->url_ext_count[transport_params->no_of_tp] = RetrieveByteFromSection(section, &bits_processed);
                    }
                    transport_params->no_of_tp++;
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }

        /*
         * Check and Collect the Transport Protocol Descriptor
         * if present in the Common Loop
         */
        bits_processed = 0;
        ExtractPureAitHeader(section, &bits_processed, &aithead);
        while(bits_processed < aithead.end_of_common_desc)
        {
            /* Extract the Descriptor Header */
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
            {
                transport_params->protocol_id[transport_params->no_of_tp] = RetrieveShortFromSection(section,&bits_processed);
                transport_params->transport_protocol_label[transport_params->no_of_tp] = RetrieveByteFromSection(section,&bits_processed);
                transport_params->selector_byte_length[transport_params->no_of_tp] = desc.length - 3;
                if(transport_params->protocol_id[transport_params->no_of_tp] == (USHORT)AIT_PROTOCOL_ID_OC)
                {
                    transport_params->url_ext_count[transport_params->no_of_tp] = 0;
                }
                else if (transport_params->protocol_id[transport_params->no_of_tp] == (USHORT)AIT_PROTOCOL_ID_INT)
                {
                    url_base_len = RetrieveByteFromSection(section,&bits_processed);
                    bits_processed += (USHORT)url_base_len * BITS_IN_BYTE;
                    transport_params->url_ext_count[transport_params->no_of_tp] = RetrieveByteFromSection(section, &bits_processed);
                }
                transport_params->no_of_tp++;
                break;
            }
            bits_processed = desc.end_of_descriptor;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveTransportProtocolSelectorByte
 *  Description   : Gets the Transport Protocol Selector Byte of an application
 *                  corresponding to the transport index.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *url_ext_count      [IN/OUT] - used only in case of selector
 *                                                  byte for intraction channel.
 *                                                  else dont care.
 *                  tp_index            [IN]
 *                  *selectorbyte       [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveTransportProtocolSelectorByte(AIT_APPLICATION_TYPE application_type,
                                                            AIT_APPLICATION_IDENTIFIER *application_id,
                                                            UBYTE *url_ext_count,
                                                            UBYTE   tp_index,
                                                            AIT_APP_TRANSPORT_SELECTORBYTE *selectorbyte,
                                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetTPSelecorByte(section, application_id, url_ext_count, tp_index, selectorbyte);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetTPSelecorByteCommonLoop
 *  Description   : Gets the Transport Protocol Selector Byte.
 *                  The Transport Protocol Descriptors can be present in
 *                  Common Loop, Application Loop or Both.
 *                  The APIAITGetTransportParams will give the total no of
 *                  transport protocols for the Application.
 *                  The input param tp_index indicates which transport protocol
 *                  should be extracted.
 *                  If the desc is present in common loop, tp_index = 0 , will be
 *                  that of common loop desc.
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *url_ext_count  [IN/OUT]
 *                  tp_index        [IN]
 *                  *selectorbyte   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetTPSelecorByte(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *url_ext_count,
                                    UBYTE   tp_index,
                                    AIT_APP_TRANSPORT_SELECTORBYTE *selectorbyte)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_DESC_NOT_PRESENT;
    USHORT byte_index = 0;
    USHORT ext_index = 0;
    USHORT protocol_id = 0;
    UBYTE temp_tp_index = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        /* Scan through Application Loop for the Transport Protocol Descriptor */
        status = AIT_DESC_NOT_PRESENT;
        if(bits_processed < aithead.end_of_application_loop)
        {
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
                {
                    if(tp_index == temp_tp_index) /* If this is the requested transport protocol index */
                    {
                        protocol_id = RetrieveShortFromSection(section,&bits_processed);
                        /* next byte is transport_protocol_label no need to parse it */
                        bits_processed += BITS_IN_BYTE;
                        if(protocol_id == (USHORT)AIT_PROTOCOL_ID_OC)
                        {
                            /* Selector Bytes for Object Carousal Transport */
                            selectorbyte->oc_selector_byte.remote_connection = (BOOLEAN)RetrieveByteBitsFromSection(section,&bits_processed,1);
                            bits_processed += BITS_RESERVED_7;
                            if(selectorbyte->oc_selector_byte.remote_connection)
                            {
                                selectorbyte->oc_selector_byte.original_network_id = RetrieveShortFromSection(section,&bits_processed);
                                selectorbyte->oc_selector_byte.transport_stream_id = RetrieveShortFromSection(section,&bits_processed);
                                selectorbyte->oc_selector_byte.service_id = RetrieveShortFromSection(section,&bits_processed);
                            }
                            selectorbyte->oc_selector_byte.component_tag = RetrieveByteFromSection(section,&bits_processed);
                        }
                        else if (protocol_id == (USHORT)AIT_PROTOCOL_ID_INT)
                        {
                            /* Selector Bytes for Transport via HTTP over Intraction Channel */
                            /* Extract url base */
                            selectorbyte->int_selector_byte.url_base_byte_length = RetrieveByteFromSection(section,&bits_processed);
                            for(byte_index = 0; byte_index < selectorbyte->int_selector_byte.url_base_byte_length; byte_index++)
                            {
                                selectorbyte->int_selector_byte.url_base_byte[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                            }
                            /* Extract url extensions */
                            selectorbyte->int_selector_byte.url_ext_count = RetrieveByteFromSection(section, &bits_processed);
                            ext_index = 0;
                            while((ext_index < selectorbyte->int_selector_byte.url_ext_count) &&
                                    (ext_index < *url_ext_count))
                            {
                                selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_length = RetrieveByteFromSection(section, &bits_processed);
                                for(byte_index = 0; byte_index < selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_length; byte_index++)
                                {
                                    selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_byte[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                                }
                                ext_index++;
                            }
                        }
                        status = OK;
                    }
                    temp_tp_index++;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }

        if(status != OK)
        {
            /*
             * tp_index not matched in the Inner Loop
             * Scan through Common Loop for a match
             */
            bits_processed = 0;
            ExtractPureAitHeader(section, &bits_processed, &aithead);
            while(bits_processed < aithead.end_of_common_desc)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
                {
                    if(tp_index == temp_tp_index) /* If this is the requested transport protocol index */
                    {
                        protocol_id = RetrieveShortFromSection(section,&bits_processed);
                        /* next byte is transport_protocol_label no need to parse it */
                        bits_processed += BITS_IN_BYTE;
                        if(protocol_id == (USHORT)AIT_PROTOCOL_ID_OC)
                        {
                            /* Selector Bytes for Object Carousal Transport */
                            selectorbyte->oc_selector_byte.remote_connection = (BOOLEAN)RetrieveByteBitsFromSection(section,&bits_processed,1);
                            bits_processed += BITS_RESERVED_7;
                            if(selectorbyte->oc_selector_byte.remote_connection)
                            {
                                selectorbyte->oc_selector_byte.original_network_id = RetrieveShortFromSection(section,&bits_processed);
                                selectorbyte->oc_selector_byte.transport_stream_id = RetrieveShortFromSection(section,&bits_processed);
                                selectorbyte->oc_selector_byte.service_id = RetrieveShortFromSection(section,&bits_processed);
                            }
                            selectorbyte->oc_selector_byte.component_tag = RetrieveByteFromSection(section,&bits_processed);
                        }
                        else if (protocol_id == (USHORT)AIT_PROTOCOL_ID_INT)
                        {
                            /* Selector Bytes for Transport via HTTP over Intraction Channel */
                            /* Extract url base */
                            selectorbyte->int_selector_byte.url_base_byte_length = RetrieveByteFromSection(section,&bits_processed);
                            for(byte_index = 0; byte_index < selectorbyte->int_selector_byte.url_base_byte_length; byte_index++)
                            {
                                selectorbyte->int_selector_byte.url_base_byte[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                            }
                            /* Extract url extensions */
                            selectorbyte->int_selector_byte.url_ext_count = RetrieveByteFromSection(section, &bits_processed);
                            ext_index = 0;
                            while((ext_index < selectorbyte->int_selector_byte.url_ext_count) &&
                                    (ext_index < *url_ext_count))
                            {
                                selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_length = RetrieveByteFromSection(section, &bits_processed);
                                for(byte_index = 0; byte_index < selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_length; byte_index++)
                                {
                                    selectorbyte->int_selector_byte.url_ext[ext_index].url_ext_byte[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                                }
                                ext_index++;
                            }
                        }
                        status = OK;
                    }
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveNumberofAuthExtApps
 *  Description   : Retrieves the total number of applications listed in the
 *                  External Application Authorization Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *ext_app_type       [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveNumberofAuthExtApps(AIT_APPLICATION_TYPE application_type,
                                            USHORT *ext_app_count,
                                            XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    USHORT temp_ext_app_count = 0;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    temp_ext_app_count = 0;
                    status = GetNumberofExtAuthApplications(section, &temp_ext_app_count);
                    *ext_app_count += temp_ext_app_count;
                }while(LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE);
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetNumberofExtAuthApplications
 *  Description   : Gets the total number of application id's listed in the
 *                  External Application Authorization Descriptor.
 *
 *  Parameters    : *section    [IN]
 *                  *count      [OUT]
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS GetNumberofExtAuthApplications(UBYTE *section,  USHORT *count)
{
    DESCRIPTOR_HEAD desc;
    AIT_HEADER  aithead;
    USHORT bits_processed = 0;
    STATUS status = AIT_DESC_NOT_PRESENT;

    ExtractPureAitHeader(section, &bits_processed, &aithead);
    while(bits_processed < aithead.end_of_common_desc)
    {
        /* Extract the Descriptor Header */
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if(desc.tag == (UBYTE)DT_AIT_EXT_APP_AUTH)
        {
            *count = desc.length / 6;
            status = OK;
            break;
        }
        bits_processed = desc.end_of_descriptor;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveExtApplicationAuthDesc
 *  Description   : Gets the list of external Applications that can be alive
 *                  along with applications described in this AIT.
 *
 *  Parameters    : application_type    [IN]
 *                  ext_app_count       [IN/OUT]
 *                  ext_app_list        [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveExtApplicationAuthDesc(AIT_APPLICATION_TYPE application_type,
                                                 USHORT *ext_app_count,
                                                 AIT_AUTH_EXT_APPLICATION *ext_app_list,
                                                 XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    USHORT temp_ext_app_count = 0;
    USHORT start_index =0;
    USHORT end_index = 0;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                end_index = (*ext_app_count) - 1;
                do
                {
                    status = ProcessExternalApplicationAuthDesc(section, &start_index, &end_index, ext_app_list);
                    start_index = end_index + 1;
                    temp_ext_app_count = end_index + 1;
                    end_index = (*ext_app_count) - 1;
                }while((LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE) &&
                        (start_index < end_index));

            }
        }
        CloseTable(&access);
    }
    *ext_app_count = temp_ext_app_count;
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessExternalApplicationAuthDesc
 *  Description   : Processes the External Application Authorization Desc and
 *                  fills in the ext_app_list with the application id's
 *
 *  Parameters    : *section        [IN]
 *                  *start_index    [IN]
 *                  *end_index      [IN/OUT]
 *                  *ext_app_list   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessExternalApplicationAuthDesc(UBYTE *section,
                                                        USHORT *start_index,
                                                        USHORT *end_index,
                                                        AIT_AUTH_EXT_APPLICATION *ext_app_list)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    USHORT bits_processed = 0;
    USHORT ext_app_index = 0;
    USHORT ext_app_count = 0;
    STATUS status = AIT_DESC_NOT_PRESENT;

    ExtractPureAitHeader(section, &bits_processed, &aithead);
    while(bits_processed < aithead.end_of_common_desc)
    {
        /* Extract the Descriptor Header */
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if(desc.tag == (UBYTE)DT_AIT_EXT_APP_AUTH)
        {
            ext_app_count = desc.length / 6;
            if(ext_app_count <= ((*end_index - *start_index) + 1 ))
            {
                *end_index = *start_index + ext_app_count - 1;
            }
            for(ext_app_index = *start_index; ext_app_index <= *end_index; ext_app_index++)
            {
                ext_app_list[ext_app_index].ext_application_identifier.organization_id = RetrieveLongFromSection(section, &bits_processed);
                ext_app_list[ext_app_index].ext_application_identifier.application_id = RetrieveShortFromSection(section, &bits_processed);
                ext_app_list[ext_app_index].application_priority = RetrieveByteFromSection(section, &bits_processed);
            }
            status = OK;
            break;
        }
        bits_processed = desc.end_of_descriptor;
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveRecordingFlags
 *  Description   : This function retrieves the Application Recording Flags for
 *                  a particular Application.
 *
 *  Parameters    : application_type        [IN]
 *                  *application_id         [IN]
 *                  *rec_flags              [OUT]
 *                  xconnection             [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveRecordingFlags(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_RECORDING_FLAG *rec_flags,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetAppRecordingFlags(section, application_id, rec_flags);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetAppRecordingFlags
 *  Description   : This function Parse the Application Recording Descriptor and
 *                  gets the Application Recording flags.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *rec_flags      [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetAppRecordingFlags(UBYTE *section,
                                         AIT_APPLICATION_IDENTIFIER  *application_id,
                                         AIT_APP_RECORDING_FLAG *rec_flags)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT count = 0;
    USHORT label_len = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_REC)
                {
                    rec_flags->app_rec_flags = RetrieveByteBitsFromSection(section,&bits_processed,6);
                    bits_processed += BITS_RESERVED_2;
                    rec_flags->label_count = RetrieveByteFromSection(section,&bits_processed);
                    for(count= 0; count < rec_flags->label_count; count++)
                    {
                        label_len = RetrieveByteFromSection(section,&bits_processed);
                        bits_processed += (USHORT)(label_len * BITS_IN_BYTE) + BITS_RESERVED_2 + BITS_RESERVED_6;
                    }
                    rec_flags->component_tag_list_length = RetrieveByteFromSection(section,&bits_processed);
                    bits_processed += (USHORT)(rec_flags->component_tag_list_length * BITS_IN_BYTE);
                    rec_flags->private_length = RetrieveByteFromSection(section,&bits_processed);
                    bits_processed += (USHORT)(rec_flags->private_length * BITS_IN_BYTE);
                    rec_flags->reserved_length = (UBYTE)((desc.end_of_descriptor - bits_processed)/ BITS_IN_BYTE);
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveRecordingDesc
 *  Description   : Get the recording parameters of a particular Application
 *                  from the Application Recording Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *rec_flags          [IN/OUT]
 *                  *rec_desc           [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveRecordingDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_RECORDING_FLAG *rec_flags,
                                          AIT_APP_REC_DESC *rec_desc,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessAppRecordingDesc(section, application_id, rec_flags, rec_desc);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessAppRecordingDesc
 *  Description   : Parse the Application Recording Descriptor and fill in the
 *                  output parameter rec_desc.
 *
 *  Parameters    : *section        [IN]
 *                  *rec_flags      [IN/OUT]
 *                  *rec_desc       [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessAppRecordingDesc(UBYTE *section,
                                              AIT_APPLICATION_IDENTIFIER  *application_id,
                                              AIT_APP_RECORDING_FLAG *rec_flags,
                                              AIT_APP_REC_DESC *rec_desc)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE label_index = 0;
    UBYTE byte_index = 0;
    UBYTE temp_label_count = 0;
    UBYTE temp_component_tag_len = 0;
    UBYTE temp_private_len = 0;
    UBYTE temp_reserved_len = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_REC)
                {
                    rec_flags->app_rec_flags = RetrieveByteBitsFromSection(section,&bits_processed,6);
                    bits_processed += BITS_RESERVED_2;
                    temp_label_count = RetrieveByteFromSection(section,&bits_processed);
                    label_index = 0;
                    while((label_index < rec_flags->label_count) &&
                            (label_index < temp_label_count) &&
                            (rec_desc->rec_label))
                    {
                        rec_desc->rec_label[label_index].label_length = RetrieveByteFromSection(section,&bits_processed);
                        for(byte_index = 0;byte_index < rec_desc->rec_label[label_index].label_length; byte_index++)
                        {
                            rec_desc->rec_label[label_index].label[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                        }
                        rec_desc->rec_label[label_index].storage_properties = RetrieveByteBitsFromSection(section,&bits_processed,2);
                        bits_processed += BITS_RESERVED_6;
                        label_index++;
                    }
                    rec_flags->label_count = label_index;
                    temp_component_tag_len = RetrieveByteFromSection(section,&bits_processed);
                    byte_index = 0;
                    while((byte_index < rec_flags->component_tag_list_length) &&
                            (byte_index < temp_component_tag_len) &&
                            (rec_desc->component_tag))
                    {
                        rec_desc->component_tag[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                        byte_index++;
                    }
                    rec_flags->component_tag_list_length =  byte_index;
                    temp_private_len = RetrieveByteFromSection(section,&bits_processed);
                    byte_index = 0;
                    while((byte_index < rec_flags->private_length) &&
                            (byte_index < temp_private_len) &&
                            (rec_desc->private_byte))
                    {
                        rec_desc->private_byte[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                        byte_index++;
                    }
                    rec_flags->private_length = byte_index;
                    temp_reserved_len = (UBYTE)((desc.end_of_descriptor - bits_processed)/ BITS_IN_BYTE);
                    byte_index = 0;
                    while((byte_index < rec_flags->reserved_length) &&
                            (byte_index < temp_reserved_len) &&
                            (rec_desc->reserved))
                    {
                        rec_desc->reserved[byte_index] = RetrieveByteFromSection(section,&bits_processed);
                        byte_index++;
                    }
                    rec_flags->reserved_length = byte_index;
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveUsageDesc
 *  Description   : This function retrieves the Application Usage descriptor of
 *                  the corresponding Application.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *usage_type         [OUT]
 *                  xconnection         [DONT CARE]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveUsageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *usage_type,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessUsageDesc(section, application_id, usage_type);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessUsageDesc
 *  Description   : Processes the Application Usage Desc , if it is present
 *                   for the particular application.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *usage_type     [OUT]
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessUsageDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    UBYTE *usage_type)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_USAGE)
                {
                    *usage_type = RetrieveByteFromSection(section, &bits_processed);
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveSimpleAppLocDesc
 *  Description   : Gets the application location from the
 *                  Simple Application Location Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *app_location
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS RetrieveSimpleAppLocDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_SIMPLE_APP_LOCATION *app_location,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessSimpleAppLocDesc(section, application_id, app_location);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSimpleAppLocDesc
 *  Description   : Parse the Simple Application Location Descriptor and
 *                  fills in the app_location.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *app_location   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessSimpleAppLocDesc(UBYTE *section,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            AIT_SIMPLE_APP_LOCATION *app_location)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT byte_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_SIMPLE_APP_LOC)
                {
                    app_location->simple_app_loc_length = (UBYTE)((desc.end_of_descriptor - bits_processed) / BITS_IN_BYTE);
                    for(byte_index = 0 ; byte_index < app_location->simple_app_loc_length; byte_index++)
                    {
                        app_location->initial_path_bytes[byte_index] = RetrieveByteFromSection(section, &bits_processed);
                    }
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveAppIconsDesc
 *  Description   : This function gets the Application icons descriptor details.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *icon_desc          [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveAppIconsDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_ICON_DESC *icon_desc,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessAppIconsDesc(section, application_id, icon_desc);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveAppStorageDesc
 *  Description   : This function gets the Application storage descriptor details.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *storage_desc          [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveAppStorageDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_APP_STORAGE_DESC *storage_desc,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessAppStorageDesc(section, application_id, storage_desc);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessAppIconsDesc
 *  Description   : This function parses and extracts the
 *                  Application Icons Descriptor.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *icon_desc      [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessAppIconsDesc(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        AIT_APP_ICON_DESC *icon_desc)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT byte_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_ICONS)
                {
                    icon_desc->icon_locator_length = RetrieveByteFromSection(section, &bits_processed);
                    for(byte_index = 0 ; byte_index < icon_desc->icon_locator_length; byte_index++)
                    {
                        icon_desc->icon_locator[byte_index] = RetrieveByteFromSection(section, &bits_processed);
                    }
                    icon_desc->icon_flags = RetrieveShortFromSection(section, &bits_processed);
                    icon_desc->reserved_length = (UBYTE)((desc.end_of_descriptor - bits_processed) / BITS_IN_BYTE);
                    for(byte_index = 0 ; byte_index < icon_desc->reserved_length; byte_index++)
                    {
                        icon_desc->reserved[byte_index] = RetrieveByteFromSection(section, &bits_processed);
                    }
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessAppStorageDesc
 *  Description   : This function parses and extracts the
 *                  Application Storage Descriptor.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *storage_desc      [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessAppStorageDesc(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        AIT_APP_STORAGE_DESC *storage_desc)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_APP_STORAGE)
                {
                    storage_desc->storage_property = RetrieveByteFromSection(section, &bits_processed);
                    storage_desc->storage_flags = RetrieveByteFromSection(section, &bits_processed);
                    storage_desc->storage_version = RetrieveLongFromSection(section, &bits_processed);
                    storage_desc->storage_priority = RetrieveByteFromSection(section, &bits_processed);
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveNumofBoundaryExts
 *  Description   : This function gets the total number of boundary extensions
 *                  described in the AIT through Simple Application Boundary Desc.
 *
 *  Parameters    : application_type        [IN]
 *                  *application_id         [IN]
 *                  *boundary_ext_count     [OUT]
 *                  xconnection             [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveNumberofBoundaryExts(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *boundary_ext_count,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = GetNumofBoundaryExt(section, application_id, boundary_ext_count);
                }while((status == AIT_DESC_NOT_PRESENT) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetNumofBoundaryExt
 *  Description   : This function will gives back the caller, total number of
 *                  boundary extensions present in the
 *                  Simple Application Boundary Descriptor.
 *                  If multiple descriptor instances are present
 *                  for an application, this will give total count of boundary
 *                  ext's in all the Simple Application Boundary Descriptor's
 *
 *  Parameters    : *section            [IN]
 *                  *application_id     [IN]
 *                  *boundary_ext_count [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetNumofBoundaryExt(UBYTE *section,
                                        AIT_APPLICATION_IDENTIFIER  *application_id,
                                        UBYTE *boundary_ext_count)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_DESC_NOT_PRESENT;

    *boundary_ext_count = 0;
    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_SIMPLE_APP_BOUNDARY)
                {
                    *boundary_ext_count += RetrieveByteFromSection(section, &bits_processed);
                    status = OK;
                    /*
                     * Since multiple boundary desc can be present,
                     * we are not breaking
                     */
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
/*******************************************************************************
 *
 *  Function Name : RetrieveAppBoundaryExtensions
 *  Description   : This function gets all the Application Boundary extensions
 *                  for a particular Application.
 *
 *  Parameters    : application_type        [IN]
 *                  *application_id         [IN]
 *                  *boundary_ext_count     [IN/OUT]
 *                  *boundary_ext           [OUT]
 *                  xconnection             [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveAppBoundaryExtensions(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          UBYTE *boundary_ext_count,
                                          AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessSimpleAppBoundaryDesc(section, application_id, boundary_ext_count, boundary_ext);
                }while((status == AIT_DESC_NOT_PRESENT) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSimpleAppBoundaryDesc
 *  Description   : Parse the Simple Application Boundary Descriptor and fill in
 *                  the output parameter - baoundary_ext
 *
 *  Parameters    : *section            [IN]
 *                  *application_id     [IN]
 *                  *boundary_ext_count [IN/OUT]
 *                  *boundary_ext       [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessSimpleAppBoundaryDesc(UBYTE *section,
                                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                                    UBYTE *boundary_ext_count,
                                                    AIT_SIMPLE_APP_BOUNDARY_EXT *boundary_ext)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_DESC_NOT_PRESENT;
    UBYTE temp_boundary_ext_count = 0;
    UBYTE ext_index = 0;
    UBYTE byte_index = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_SIMPLE_APP_BOUNDARY)
                {
                    temp_boundary_ext_count += RetrieveByteFromSection(section, &bits_processed);
                    while((ext_index < temp_boundary_ext_count) &&
                            (ext_index < *boundary_ext_count))
                    {
                        boundary_ext[ext_index].boundary_extension_length = RetrieveByteFromSection(section, &bits_processed);
                        for(byte_index = 0; byte_index < boundary_ext[ext_index].boundary_extension_length; byte_index++)
                        {
                            boundary_ext[ext_index].boundary_extension_byte[byte_index] = RetrieveByteFromSection(section, &bits_processed);
                        }
                        ext_index++;
                    }
                    status = OK;
                }
                bits_processed = desc.end_of_descriptor;
            }
            *boundary_ext_count = ext_index;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveGraphicsConsDesc
 *  Description   : Get the Graphica Constraints of a particular Application
 *                  from the Graphics Constraints Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *graphics_desc      [OUT]
 *                  xconnection         [DONT CARE]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS RetrieveGraphicsConsDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc,
                                          XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessGraphicsConsDesc(section, application_id, graphics_desc);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessGraphicsConsDesc
 *  Description   : Parse the Graphics Constraints Descriptor and fill in the
 *                  output parameter graphics_desc.
 *
 *  Parameters    : *section            [IN]
 *                  *application_id     [IN]
 *                  *graphics_desc      [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessGraphicsConsDesc(UBYTE *section,
                                              AIT_APPLICATION_IDENTIFIER  *application_id,
                                              AIT_GRAPHICS_CONSTRAINTS_DESC *graphics_desc)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE byte_index = 0;

    /* Search in Application Loop */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if (bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_GRAPHICS_CONSTRAINTS)
                {
                    graphics_desc->graphics_flags = RetrieveByteFromSection(section, &bits_processed);
                    graphics_desc->graphics_config_length = desc.length - 1;
                    for(byte_index = 0; byte_index < graphics_desc->graphics_config_length; byte_index++)
                    {
                        graphics_desc->graphics_config[byte_index]= RetrieveByteFromSection(section, &bits_processed);
                    }
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }

        if(status != OK)
        {
            /*
             * Graphics Constraints Descriptor not present in Application loop
             * Check in Common Loop also
             */
            bits_processed = 0;
            /* Extract the Ait Header */
            ExtractPureAitHeader(section, &bits_processed, &aithead);
            /* Search for Graphics Constraints Desc in Common Loop */
            while(bits_processed < aithead.end_of_common_desc)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_GRAPHICS_CONSTRAINTS)
                {
                    graphics_desc->graphics_flags = RetrieveByteFromSection(section, &bits_processed);
                    graphics_desc->graphics_config_length = desc.length - 1;
                    for(byte_index = 0; byte_index < graphics_desc->graphics_config_length; byte_index++)
                    {
                        graphics_desc->graphics_config[byte_index]= RetrieveByteFromSection(section, &bits_processed);
                    }
                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractPureAitHeader
 *  Description   : Extracts the details of the AIT header till the beginning of
 *                  Common Loop
 *
 *  Parameters    : *section        [IN]
 *                  *bits_processed [IN/OUT]
 *                  *aithead        [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ExtractPureAitHeader(UBYTE *section,USHORT *bits_processed, AIT_HEADER *aithead)
{
    USHORT temp_bits_processed = 0;

    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    aithead->end_of_section = RetrieveThreeNibblesFromSection(section, bits_processed);
    aithead->application_type = RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += BITS_RESERVED_2;
    aithead->ait_version= RetrieveByteBitsFromSection(section, bits_processed, BITS_VERSION_NUMBER);
    bits_processed[0] += BITS_CURRENT_NEXT;
    bits_processed[0] += (BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + BITS_RESERVED_4);
    aithead->end_of_common_desc = RetrieveThreeNibblesFromSection(section, bits_processed);
    aithead->end_of_common_desc = (USHORT)((aithead->end_of_common_desc * BITS_IN_BYTE) + bits_processed[0]);
    temp_bits_processed = (USHORT)(aithead->end_of_common_desc);
    temp_bits_processed += BITS_RESERVED_4;
    aithead->end_of_application_loop = RetrieveThreeNibblesFromSection(section, &temp_bits_processed);
    aithead->end_of_application_loop = (USHORT)((aithead->end_of_application_loop * BITS_IN_BYTE) + temp_bits_processed);
    aithead->end_of_section = (USHORT)(((aithead->end_of_section  - LEN_CRC) + LEN_SEC_START) * BITS_IN_BYTE);
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ValidateAitSection
 *  Description   : If the section is having the application identifier, then
 *                  this function will check whether all the
 *                  mandatory descriptor's are present for the Application.
 *
 *  Parameters    : *section        [IN]
 *                  *bits_processed [IN/OUT]
 *                  *aithead        [OUT]
 *                  *application_id [IN]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ValidateAitSection(UBYTE *section,
                            USHORT *bits_processed,
                            AIT_HEADER *aithead,
                            AIT_APPLICATION_IDENTIFIER  *application_id)
{
    AIT_APP_SPECIFIC_INFO app_info;
    DESCRIPTOR_HEAD desc;
    USHORT temp_bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    BOOLEAN application_desc = FALSE;
    BOOLEAN application_name_desc = FALSE;
    BOOLEAN transport_protocol_desc = FALSE;

    ExtractPureAitHeader(section, bits_processed, aithead);
    /*
     * Check for the presence of
     * Transport Protocol Descriptor in the Common Loop
     */
    while(bits_processed[0] < aithead->end_of_common_desc)
    {
        /* Extract the Descriptor Header */
        ExtractDescriptorHeader(section, bits_processed, &desc);
        if(desc.tag == (UBYTE)DT_AIT_TRANSPORT_PROTOCOL)
        {
            transport_protocol_desc = TRUE;
            break;
        }
        bits_processed[0] = desc.end_of_descriptor;
    }
    bits_processed[0] = aithead->end_of_common_desc + BITS_RESERVED_4 + BITS_IN_THREE_NIBBLES;
    /*
     * Check for the presence of Application Descriptor,
     * Application Name descriptor, and Transport Protocol Desc
     * in the Application Loop
     */
    while (bits_processed[0] < aithead->end_of_application_loop)
    {
        temp_bits_processed = bits_processed[0];
        /* Extract Application Specific Informations */
        ExtractApplicationInfo(section, bits_processed, &app_info);
        if((app_info.app_id.organization_id == application_id->organization_id) &&
            (app_info.app_id.application_id == application_id->application_id))
        {
            while(bits_processed[0] < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, bits_processed, &desc);
                switch(desc.tag)
                {
                    case DT_AIT_APPLICATION:
                        application_desc = TRUE;
                    break;
                    case DT_AIT_APP_NAME:
                        application_name_desc = TRUE;
                    break;
                    case DT_AIT_TRANSPORT_PROTOCOL:
                        transport_protocol_desc = TRUE;
                    break;
                    default :
                    break;
                }
                if((application_desc == TRUE) &&
                    (application_name_desc == TRUE) &&
                    (transport_protocol_desc == TRUE))
                {
                    /*
                     * Validation Success
                     * All mandatory descriptors are present.
                     * Now reposition the bits_processed to head of this application loop.
                     */
                    status = OK;
                    bits_processed[0] = temp_bits_processed;
                    break;
                }
                else
                {
                    status = AIT_VALIDATION_FAILED;
                }
                bits_processed[0] = desc.end_of_descriptor;
            }
            break;
        }
        bits_processed[0] = app_info.end_of_app_info;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractApplicationInfo
 *  Description   : This function extracts the application id, control code,
 *                  application loop length from the application loop and
 *                  calculates the end of that particular application loop.
 *
 *  Parameters    : *section  [IN]
 *                  *bits_processed [IN,OUT]
 *                  *app_info [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ExtractApplicationInfo(UBYTE *section,
                                        USHORT *bits_processed,
                                        AIT_APP_SPECIFIC_INFO *app_info)
{
    app_info->app_id.organization_id = RetrieveLongFromSection(section,bits_processed);
    app_info->app_id.application_id = RetrieveShortFromSection(section,bits_processed);
    app_info->app_ctrl_code = RetrieveByteFromSection(section,bits_processed);
    bits_processed[0] += BITS_RESERVED_4;
    app_info->app_loop_len = RetrieveThreeNibblesFromSection(section, bits_processed);
    app_info->end_of_app_info = bits_processed[0] + (USHORT)(app_info->app_loop_len * BITS_IN_BYTE);
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ValidateApplicationTypeAndID
 *  Description   : This function will validate whether the application identifier
 *                  as well as the application type is valid one or not.
 *
 *  Parameters    : *application_id [IN]
 *                  application_type [IN]
 *  Changes       :
 *  Returns       : TRUE : if application id as well as application type is valid.
 *                  FALSE : if application id /application type is invalid.
 *
 ******************************************************************************/
static BOOLEAN ValidateApplicationIdAndType(AIT_APPLICATION_IDENTIFIER *application_id,
                                                    AIT_APPLICATION_TYPE application_type)
{
    BOOLEAN status = FALSE;

    if((application_type != DVB_INVALID_APPLICATION) &&
        (application_type != DVB_ALL_APPLICATIONS) &&
        (application_id->organization_id != 0x0000) &&
        (application_id->application_id != 0x0000) &&
        (application_id->application_id != 0xfffe) &&
        (application_id->application_id != 0xffff))
    {
        status = TRUE;
    }
    return(status);
}

#ifdef ENABLE_SARFT_SUPPORT

/****************************************************************************
 *
 *  Function Name : APIAITGetNGBJavaApplication
 *  Description   : This function gets the parameters of the NGB_J Application
 *                 Descriptor.
 *
 *  Parameters    : application_type[IN]    Application type of the application.
 *
 *                  application_id[IN]      Application identifier which,
 *                                          uniquely identifies an Application.
 *
 *                  xconnection[IN]         The xconnection to which the current
 *                                          request corresponds to.
 *
 *                  ngb_j_application[OUT]  Retrieve the NGB Java Application from
 *                                          NGB-J Application Descriptor.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNGBJavaApplication(AIT_APPLICATION_TYPE application_type,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    XCONNECTION xconnection,
                                    AIT_NGB_J_APPLICATION   *ngb_j_application)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (ngb_j_application != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveNGBJavaAppDesc(application_type, application_id,
                                            xconnection, ngb_j_application);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITGetNGBJavaApplicationLocation
 *  Description   : This function gets the parameters of the NGB_J Application
 *                 location Descriptor.
 *
 *  Parameters    : application_type[IN]    Application type of the application.
 *
 *                  application_id[IN]      Application identifier which,
 *                                          uniquely identifies an Application.
 *
 *                  xconnection[IN]         The xconnection to which the current
 *                                          request corresponds to.
 *
 *                  ngb_j_app_location[OUT]  Retrieve the NGB Java Application from
 *                                          NGB-J Application Descriptor.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITGetNGBJavaApplicationLocation(AIT_APPLICATION_TYPE application_type,
                                            AIT_APPLICATION_IDENTIFIER  *application_id,
                                            XCONNECTION xconnection,
                                            AIT_NGB_J_APP_LOCATION  *ngb_j_app_location)
{
    STATUS status = NOT_OK;

    /* validate input parameters */
    if((application_id != NULL) &&
        (ngb_j_app_location != NULL) &&
        (ValidateApplicationIdAndType(application_id, application_type)))
    {
        status = RetrieveNGBJavaAppLocDesc(application_type, application_id,
                                            xconnection, ngb_j_app_location);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIAITStartApplication
 *  Description   : This function is used to start the DSMCC signaling from
 *                  application manager for the input component tag.
 *
 *  Parameters    : xconnection[IN]         The xconnection to which the current
 *                                          request corresponds to.
 *
 *                  component_tag[IN]       The component tag present in selector byte
 *                                          of transport protocol descriptor which matches the input
 *                                          application type and application id.
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APIAITStartApplication(XCONNECTION xconnection,UBYTE component_tag)
{
    STATUS status = NOT_OK;
    SVM_PL_AIT_START_APPLICATION payload = {0};

    payload.xconnection = xconnection;
    payload.component_tag = component_tag;

    SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIAITStartApplication", "Xconn(%d) ComponentTag(0x%x)", xconnection, payload.component_tag));

    status = OSQEasyPost(&payload, sizeof(SVM_PL_AIT_START_APPLICATION), SVM_EV_QUEUE,
                           OSGetTaskID(), SVM_TASK, SVM_EV_AIT_START_APPLN);
    status = (status == OK) ? OK : NOT_OK;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ValidateInputParamCopySize
 *  Description   : Validate the input parameter length is more than that to copy.
 *
 *  Parameters    : param_length    [IN]
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE ValidateInputParamCopySize(UBYTE param_length)
{
    return (param_length < MAX_BYTE_STRING_LENGTH)? param_length : MAX_BYTE_STRING_LENGTH;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveNGBJavaAppDesc
 *  Description   : Gets the application from NGB-J Application Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *ngb_j_application
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS RetrieveNGBJavaAppDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          XCONNECTION xconnection,
                                          AIT_NGB_J_APPLICATION *ngb_j_application)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessNGBJavaAppDesc(section, application_id, ngb_j_application);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSimpleAppLocDesc
 *  Description   : Parse the NGB-J Application Descriptor and
 *                  fills in the ngb_j_application.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *ngb_j_application   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessNGBJavaAppDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    AIT_NGB_J_APPLICATION *ngb_j_application)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE copy_size = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_NGB_J_APP)
                {
                    ngb_j_application->param_length = RetrieveByteFromSection(section,&bits_processed);
                    copy_size = ValidateInputParamCopySize(ngb_j_application->param_length);
                    memcpy(&ngb_j_application->param_byte[0], &section[bits_processed >> BITS_TO_BYTES], copy_size);
                    bits_processed += (USHORT)copy_size * BITS_IN_BYTE;

                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveNGBJavaAppLocDesc
 *  Description   : Gets the application from NGB-J Application Location Descriptor.
 *
 *  Parameters    : application_type    [IN]
 *                  *application_id     [IN]
 *                  *ngb_j_app_location
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS RetrieveNGBJavaAppLocDesc(AIT_APPLICATION_TYPE application_type,
                                          AIT_APPLICATION_IDENTIFIER  *application_id,
                                          XCONNECTION xconnection,
                                          AIT_NGB_J_APP_LOCATION	*ngb_j_app_location)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    UBYTE *section;

    /* Open the AIT table. */
    if((status = OpenTable(&access, AIT, AIT_TIMEOUT, xconnection)) == DB_TABLE_OPEN)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = (USHORT)application_type;
        if((status = LocateSubTable(&access, &tid_extensions)) == DB_SUB_TABLE_AVAILABLE)
        {
            if((status = LocateFirstSection(&access, &section)) == DB_SECTION_AVAILABLE)
            {
                do
                {
                    status = ProcessNGBJavaAppLocDesc(section, application_id, ngb_j_app_location);
                }while((status == AIT_APP_ID_NOT_FOUND) &&
                        (LocateNextSection(&access, &section) == DB_SECTION_AVAILABLE));
            }
        }
        CloseTable(&access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessNGBJavaAppLocDesc
 *  Description   : Parse the NGB-J Application Location Descriptor and
 *                  fills in the ngb_j_app_location.
 *
 *  Parameters    : *section        [IN]
 *                  *application_id [IN]
 *                  *ngb_j_app_location   [OUT]
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ProcessNGBJavaAppLocDesc(UBYTE *section,
                                    AIT_APPLICATION_IDENTIFIER  *application_id,
                                    AIT_NGB_J_APP_LOCATION	*ngb_j_app_location)
{
    AIT_HEADER  aithead;
    DESCRIPTOR_HEAD desc;
    AIT_APP_SPECIFIC_INFO app_info;
    USHORT bits_processed = 0;
    USHORT byte_index = 0;
    STATUS status = AIT_APP_ID_NOT_FOUND;
    UBYTE initial_class_byte_length = 0;
    UBYTE copy_size = 0;

    /* Validate the Ait Header */
    if((status = ValidateAitSection(section, &bits_processed, &aithead, application_id)) == OK)
    {
        if(bits_processed < aithead.end_of_application_loop)
        {
            /* Extract Application Specific Informations */
            ExtractApplicationInfo(section, &bits_processed, &app_info);
            status = AIT_DESC_NOT_PRESENT;
            while(bits_processed < app_info.end_of_app_info)
            {
                /* Extract the Descriptor Header */
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_AIT_NGB_J_APP_LOC)
                {
                    ngb_j_app_location->base_dir_length = RetrieveByteFromSection(section,&bits_processed);
                    copy_size = ValidateInputParamCopySize(ngb_j_app_location->base_dir_length);
                    memcpy(&ngb_j_app_location->base_dir_byte[0], &section[bits_processed >> BITS_TO_BYTES], copy_size);
                    bits_processed += (USHORT)copy_size * BITS_IN_BYTE;

                    ngb_j_app_location->classpath_extn_length = RetrieveByteFromSection(section,&bits_processed);
                    copy_size = ValidateInputParamCopySize(ngb_j_app_location->classpath_extn_length);
                    memcpy(&ngb_j_app_location->classpath_extn_byte[0], &section[bits_processed >> BITS_TO_BYTES], copy_size);
                    bits_processed += (USHORT)copy_size * BITS_IN_BYTE;

                    initial_class_byte_length = desc.length - ngb_j_app_location->base_dir_length - ngb_j_app_location->classpath_extn_length - 2;
                    copy_size = ValidateInputParamCopySize(initial_class_byte_length);
                    memcpy(&ngb_j_app_location->initial_class_byte[0], &section[bits_processed >> BITS_TO_BYTES], copy_size);
                    bits_processed += (USHORT)copy_size * BITS_IN_BYTE;

                    status = OK;
                    break;
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
    }
    return(status);
}
#endif /* ENABLE_SARFT_SUPPORT */

