/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  UMS DM - MW Interface
*  File Name           :  ums_dm_mw_if.c
*  Author              :  Thinesh kumar P
*  Originated          :  12/02/2013
*
*  Description         :  file for the Interfacing between UMS DM & MW
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_upnp.h"
#include "coredbg.h"
#include "apixdbg.h"

#include "ums_dm_mw_if.h"
#include "systemstring.h"
#include "power_mgr.h"
#include "dbm_if.h"

extern void GetEnqPreferredStorage(ENQ_PREFERRED_STORAGE* pref_storage );
extern void BinaryToIso639(ULONG lang, ISO639 *language);
extern STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);

#define UMS_DM_DEVICE_MODE_ACTIVE            "Active"
#define UMS_DM_DEVICE_MODE_ACTIVE_STANDBY   "ActiveStandbyMode"
#define UMS_DM_STB_DELIVERY_MODE_SAT         "Satellite"
#define UMS_DM_STB_DELIVERY_MODE_IP          "IP"
#define UMS_DM_STB_DELIVERY_MODE_CABLE       "Cable"
#define UMS_DM_STB_DELIVERY_MODE_TERRESTRIAL "Terrestrial"
#define UMS_DM_STB_DELIVERY_MODE_HYBRID      "Hybrid"


/*******************************************************************************
 *  Function Name : UMS_DM_MW_GetOSDLanguage
 *  Description   : Function to get the OSD Language
 *
 *  Parameters    : [in/out]  Pointer  to store the ISO-639 Code
 *  Changes       :
 *  Returns       : Status OK --    got the OSD language Successfully
 *                 :Status NOT-OK -- Failed to get the OSD language
 ******************************************************************************/

STATUS UMS_DM_MW_GetOSDLanguage(UBYTE *lang)
{
    ISO639 language;
    ENQ_PREFERRED_STORAGE pref_stroage={0};

    GetEnqPreferredStorage(&pref_stroage);

    if(pref_stroage.language)
    {
        BinaryToIso639(pref_stroage.language, &language);
        strncpy((char*)lang, (char*)&(language.lang),3);
        lang[3] ='\0';
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMS_DM_MW_GetOSDLanguage","UMS_DM_MW_GetOSDLanguage NOT_OK"));
        return NOT_OK;
    }
    return OK;
}

/*******************************************************************************
 *  Function Name : UMS_DM_MW_GetDefaultLanguage
 *  Description   : Function to get the Deafult SI Language
 *
 *  Parameters    : [in/out]  Pointer  to store the ISO-639 Code
 *  Changes       :
 *  Returns       : Status OK --    got the Default SI language Successfully
 *                 :Status NOT-OK -- Failed to get the Default SI language
 ******************************************************************************/

STATUS UMS_DM_MW_GetDefaultLanguage(UBYTE *lang)
{
    ISO639 language;
    ENQ_PREFERRED_STORAGE pref_stroage={0};

    GetEnqPreferredStorage(&pref_stroage);

    if(pref_stroage.default_language)
    {
        BinaryToIso639(pref_stroage.default_language, &language);
        strncpy ((char*)lang, (char*)&(language.lang),3);
        lang[3] ='\0';
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMS_DM_MW_GetDefaultLanguage","UMS_DM_MW_GetOSDLanguage NOT_OK"));
        return NOT_OK;
    }

    return OK;
}


/*******************************************************************************
 *  Function Name : UMS_DM_MW_ConvertEncTypeDVBToUTF8
 *  Description   : Function to convert the DVB string to UTF8 string
 *
 *  Parameters    : [out] dest_string => Output string, UTF8 formatted
 *                  [in]src_string => Input string, this will be of any encode type with DVB prefix
 *                  [in]src_length => src length
 *                  [in]dest_buffer_len => String length of input string
 *  Changes       :
 *  Returns       : Status OK --    Conversion to UTF8 Success
 *                 :Status NOT-OK -- Conversion to UTF8 not Done. Src string will be copied to dest_string
 ******************************************************************************/
STATUS UMS_DM_MW_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len)
{
    STATUS return_status=NOT_OK;
    SYSTEMSTRING_Encoding encoding_type = SYSTEMSTRING_ENCODING_DVB;
    ULONG string_length =0;
    UBYTE prefix_length = 0;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_string_hdl;

    if (src_string != NULL)
    {
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                     src_length,
                                     encoding_type,
                                     SYSTEMLANG_ISO639_any,
                                     true,
                                     &sys_string_hdl))
        {
             CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed \n"));
        }
        else
        {
            /* Using the DVB SystemString Get the Encoding type and create system string of that Encoding Type*/
            status = SYSTEMSTRING_GetEncoding(sys_string_hdl,&encoding_type);
            status = SYSTEMSTRING_GetPrefixLength(sys_string_hdl,&prefix_length);

            if(prefix_length)
            {
                src_string += prefix_length; /* Skip the DVB Prefix */
                src_length -= prefix_length; /* CQ1719414*/
            }
            status = SYSTEMSTRING_Destroy(sys_string_hdl);

            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                         src_length,
                                         encoding_type,
                                         SYSTEMLANG_ISO639_any,
                                         true,
                                         &sys_string_hdl))
            {
                 CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed \n"));
            }
            else
            {
                status  = SYSTEMSTRING_GetBytes(sys_string_hdl,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    dest_buffer_len,
                                    (uint32_t *)&string_length,
                                    dest_string);
                if(SYSTEMSTRING_STATUS_OK  == status )
                {
                    return_status = OK;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SystemString GetBytes Failed"));
                }

                SYSTEMSTRING_Destroy(sys_string_hdl);
            }
        }

    }
    return return_status;
}
/*******************************************************************************
 *  Function Name : UMS_DM_MW_GetDeviceMode
 *  Description   : Function to get the Standby mode
 *
 *  Parameters   : in/out :  UBYTE *device_mode : pointer to device mode of size at least
 *                                     MAX_DEVICE_MODE_LENGTH.
 *  Returns       : Status OK --    got the standby mode  Successfully
 *                      Status NOT_OK -- Failed to get the standby mode
 ******************************************************************************/

STATUS UMS_DM_MW_GetDeviceMode(UBYTE *device_mode)
{
    STATUS status = NOT_OK;
    OPERATING_MODES standby_mode;


    if (device_mode != NULL)
    {
        (void)GetSTBOpMode(&standby_mode);

        if( NORMAL_MODE == standby_mode)
        {
            strcpy((char *)device_mode,UMS_DM_DEVICE_MODE_ACTIVE);
        }
        else
        {
            /*In case of Passive standby and shutdown mode, Upnp will be down so the query of standby
            mode is not expected for these 2 cases. Still, we return 'ActiveStandbyMode' as the default.*/
            strcpy((char *)device_mode,UMS_DM_DEVICE_MODE_ACTIVE_STANDBY);
        }
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : UMS_DM_MW_GetBouquetID
 *  Description   : Function to get the Bouquet ID
 *
 *  Parameters    : bouquet_id : will return the STB bouquet ID.
 *  Returns       : Status OK --    got the standby mode  Successfully
 *                 :Status NOT-OK -- Failed to get the standby mode
 ******************************************************************************/

STATUS UMS_DM_MW_GetBouquetID(USHORT *bouquet_id)
{

    STATUS status = NOT_OK;

    if (bouquet_id != NULL)
    {
        *bouquet_id= GetBouquetID();
        status = OK;
    }
    return status;

}

/*******************************************************************************
 *  Function Name : UMS_DM_MW_GetSTBDeliveryMode
 *  Description   : Function to get STB delivery mode
 *
 *  Parameters    :  UBYTE *delivery_mode : pointer to delivery mode.
 *  Returns       : Status OK --    got the delivery_mode  Successfully
 *                 :Status NOT-OK -- Failed to get the delivery_mode
 *****************************************************************************/

STATUS UMS_DM_MW_GetSTBDeliveryMode(UBYTE *delivery_mode)
{
    STATUS status = NOT_OK;
    FRONTEND_TYPE front_end_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};
    UBYTE num_of_fe_types = 0;

    if (delivery_mode != NULL)
    {
        status = OK;
        (void)GetFrontendTypes(front_end_types, &num_of_fe_types);

        if (num_of_fe_types > 1)
        {
            strcpy((char*)delivery_mode, UMS_DM_STB_DELIVERY_MODE_HYBRID);
        }
        else if (num_of_fe_types == 1)
        {
            switch(front_end_types[0])
            {
                case SATELLITE_FRONTEND:
                    strcpy((char*)delivery_mode, UMS_DM_STB_DELIVERY_MODE_SAT);
                    break;
                case IP_FRONTEND:
                    strcpy((char*)delivery_mode, UMS_DM_STB_DELIVERY_MODE_IP);
                    break;
                case CABLE_FRONTEND:
                    strcpy((char*)delivery_mode, UMS_DM_STB_DELIVERY_MODE_CABLE);
                    break;
                case TERRESTRIAL_FRONTEND:
                    strcpy((char*)delivery_mode, UMS_DM_STB_DELIVERY_MODE_TERRESTRIAL);
                    break;
                default:
                    status = NOT_OK;
                    break;
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    return status;
}

