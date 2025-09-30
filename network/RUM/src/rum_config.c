/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : Remote Ui Manager
*  File Name                : rum_config.c
*  Author                       : Sujit P
*  Originated               : 16/09/2011
*
*  Description              : Calls related to config parameters
*
*
******************************************************************************/
#include "rum_config.h"
#include "string.h"

#define RUM_CONFIG_SECTION          "RUM_CONFIG"
#define RUM_CONFIG_PORT             "PORT"
#define RUM_CONFIG_UI_ID            "UI_ID"
#define RUM_CONFIG_NAME             "NAME"
#define RUM_CONFIG_DESCRIPTION      "DESCRIPTION"
#define RUM_CONFIG_APP_ID           "APP_ID"
#define RUM_KEYWORD_PROTOCOL_TYPE   "RUM_PROTO_TYPE"
#define RUM_KEYWORD_KEYINP          "RUM_KEY_INP_SUP"
#define RUM_KEYWORD_FB              "RUM_FB_SUP"
#define RUM_KEYWORD_AUTH            "RUM_PROTO_AUTH"
#define RUM_KEYWORD_MAX_CON         "RUM_PROTO_MAX_CON"
#define RUM_KEYWORD_CON_TIMEOUT     "RUM_PROTO_CON_TIMEOUT"
#define RUM_KEYWORD_FIFO_PATH       "RUM_FIFO_FILE_PATH"


static RUM_CONFIG g_rum_config = {0};
char remote_ui_config_file_name[30] = "rum.cfg";

/*--------------------------------------------
             RUM_ConfigRead
--------------------------------------------*/
/*!
    \brief
         Read parameters for RUM config file

    \param[in] void
    \return RUM_CONFIG_STATUS_OK/ RUM_CONFIG_STATUS_NOT_OK
*/
RUM_STATUS RUM_ConfigRead(void)
{
    RUM_STATUS               l_status = RUM_CONFIG_STATUS_OK;
    uint32_t                 l_length = MAX_LABEL_CONFIG_FIELD_LEN;
    SYSTEMCONFIG_HANDLE   configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_RUM_ReadConfig"));
    l_status = SYSTEMCONFIG_OpenFile(RUM_CONFIG_FILE, &configHandle);
    if ((SYSTEMCONFIG_STATUS_OK != l_status) || (SYSTEMCONFIG_HANDLE_INVALID == configHandle))
    {
        RUM_DIAG_LOG_FATAL(("RUM Open Config File failed return status 0x%X %lu",l_status,configHandle));
        l_status = RUM_CONFIG_STATUS_NOT_OK;
    }
    else
    {
        do {
            if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(configHandle,
                                                                    RUM_CONFIG_SECTION,
                                                                    RUM_CONFIG_PORT,
                                                                    &g_rum_config.port_number)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_CONFIG_PORT not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_CONFIG_APP_ID,
                                                                &l_length,
                                                                g_rum_config.ui_app_id)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_CONFIG_APP_ID not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            g_rum_config.ui_app_id[l_length] = '\0';

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_CONFIG_UI_ID,
                                                                &l_length,
                                                                g_rum_config.uiID)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_CONFIG_UI_ID not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            g_rum_config.uiID[l_length] = '\0';

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_CONFIG_NAME,
                                                                &l_length,
                                                                g_rum_config.ui_name)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_CONFIG_NAME not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            g_rum_config.ui_name[l_length] = '\0';

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_CONFIG_DESCRIPTION,
                                                                &l_length,
                                                                g_rum_config.ui_description)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_CONFIG_DESCRIPTION not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_PROTOCOL_TYPE,
                                                                &l_length,
                                                                g_rum_config.ui_protocol_name)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_PROTOCOL_TYPE not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            g_rum_config.ui_protocol_name[l_length] = '\0';
            if (0 == strcmp(g_rum_config.ui_protocol_name,"VNC"))
            {
                g_rum_config.ui_protocol = RUM_PROTOCOL_VNC;
            }


            RUM_DIAG_LOG_INFO(("port_number=%u, app_id=%s, name=%s, description=%s", g_rum_config.port_number, g_rum_config.ui_app_id,
            g_rum_config.ui_name, g_rum_config.ui_description));
            l_status = RUM_CONFIG_STATUS_NOT_OK;



            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(configHandle,
                                                                    RUM_CONFIG_SECTION,
                                                                    RUM_KEYWORD_KEYINP,
                                                                    &g_rum_config.key_input_support)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_KEYINP not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_FB,
                                                                &g_rum_config.framebuff_support)))
            {

                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_FB not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }


            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_CON_TIMEOUT,
                                                                &g_rum_config.conn_timeout)))
            {

                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_CON_TIMEOUT not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_AUTH,
                                                                &g_rum_config.authorization)))
            {

                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_AUTH not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_MAX_CON,
                                                                &g_rum_config.max_con)))
            {

                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_MAX_CON not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            else if (g_rum_config.max_con > RUM_MAX_ALLOWED_CLIENTS)
            {
                RUM_DIAG_LOG_FATAL(("Max connections in config file  > RUM_MAX_ALLOWED_CLIENTS !!! Things will get too slow!!"));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }

            l_length = MAX_LABEL_CONFIG_FIELD_LEN;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(configHandle,
                                                                RUM_CONFIG_SECTION,
                                                                RUM_KEYWORD_FIFO_PATH,
                                                                &l_length,
                                                                g_rum_config.fifo_file_name)))
            {
                RUM_DIAG_LOG_FATAL(("RUM_KEYWORD_FIFO_PATH not found (found in config file %s)", RUM_CONFIG_FILE));
                l_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
            }
            g_rum_config.fifo_file_name[l_length] = '\0';

            /*If we reached here then everything above was fine*/
            l_status = RUM_CONFIG_STATUS_OK;
        }
        while(false);

        if (l_status == RUM_CONFIG_STATUS_OK)
        {
            g_rum_config.configReadComplete = true;
        }
        if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(configHandle)))
        {
            l_status = RUM_CONFIG_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("Close failed for (config file %s)", RUM_CONFIG_FILE));
        }

    }


    RUM_DIAG_LOG_FN_EXIT((l_status));
    return l_status;
}


/******************************************************************************
 *  Function Name : RUM_ConfigGetValue
 *****************************************************************************/
 /*!
 *  \brief        : RUM_ConfigGetValue - get config value for type
 *  \param[in]    : config_type
 * \param[out]     : configVal
 *
 *  \return       : RUM_CONFIG_STATUS_OK/ RUM_CONFIG_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_ConfigGetValue(RUM_CONFIG_TYPE config_type, void ** configVal)
{
    RUM_STATUS ret_status = RUM_CONFIG_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_ConfigGetValue"));

    if (g_rum_config.configReadComplete)
    {

        switch(config_type)
        {
            case RUM_CONFIG_TYPE_UIID:
                *configVal = g_rum_config.uiID;
                break;
            case RUM_CONFIG_TYPE_UINAME:
                *configVal = g_rum_config.ui_name;
                break;
            case RUM_CONFIG_TYPE_UIDESC:
                *configVal = g_rum_config.ui_description;
                break;
            case RUM_CONFIG_TYPE_UIPROTO:
                *configVal = &g_rum_config.ui_protocol;
                break;
            case RUM_CONFIG_TYPE_UI_APP_ID:
                *configVal = g_rum_config.ui_app_id;
                break;
            case RUM_CONFIG_TYPE_KEY_SUPPORT:
                *configVal = &g_rum_config.key_input_support;
                break;
            case RUM_CONFIG_TYPE_FRAME_BUFFER_SUPPORT:
                *configVal = &g_rum_config.framebuff_support;
                break;
            case RUM_CONFIG_TYPE_PORT:
                *configVal = &g_rum_config.port_number;
                break;
            case RUM_CONFIG_TYPE_UIPROTO_NAME:
                *configVal =  g_rum_config.ui_protocol_name;
                break;
            case RUM_CONFIG_TYPE_AUTH:
                *configVal =  &g_rum_config.authorization;
                break;
            case RUM_CONFIG_TYPE_MAX_CONN:
                *configVal =  &g_rum_config.max_con;
                break;
            case RUM_CONFIG_TYPE_TIMEOUT:
                *configVal =  &g_rum_config.conn_timeout;
                break;
            case RUM_CONFIG_TYPE_FIFO_FILE_NAME:
                *configVal = g_rum_config.fifo_file_name;
                    break;
            default:
                RUM_DIAG_LOG_ERROR(("Invalid Conifg value requested"));
                ret_status = RUM_CONFIG_STATUS_NOT_OK;
                break;
        }
    }
    else
    {
        RUM_DIAG_LOG_ERROR(("Value queried before all data read from config file"));
        ret_status = RUM_CONFIG_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;

}







