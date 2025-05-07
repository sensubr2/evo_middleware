/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * policymanager.cpp
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the policymanager related interfaces which were exposed to retreive voicecontroller
 configuration data from vcconfig.json
 */


#include "policymanager.h"
#include "vclog.h"
#include "vcdbusserver.h"
#include "vccore.h"
EXTERNC 
{
#include "vctask.h"
}

#define POLICYCONFIGFILE "/NDS/config/vcconfig.json"

static SYSTEMUTIL_CTX_Context f_vc_policymngmsg_ctx = NULL;
SYSTEMUTIL_JSON_Item l_pmjson_response = NULL;

VC_STATUS policymanager_init()
{
    FILE * filePtr;
    SYSTEM_STATUS return_status=SYSTEMUTIL_STATUS_OK;
    int  length;
    char *policymngr_data = NULL;

    VC_LOG_INFO1(("POLICY MANAGER INIT"));
    filePtr = fopen(POLICYCONFIGFILE, "rb");
    if (filePtr != NULL)
    {
        fseek(filePtr, 0L, SEEK_END);
        length = (int) ftell(filePtr);
        fseek(filePtr, 0L, SEEK_SET);
        policymngr_data = (char*) VC_AllocStaticP(length);
        fread(policymngr_data, sizeof(char*), length, filePtr);
        fclose(filePtr);
    }
    else
    {
        VC_LOG_INFO1(("POLICY MANAGER JSON FILE MISSING FAILED "));
        return_status=SYSTEMUTIL_STATUS_FAILED;
    }

    if (return_status != SYSTEMUTIL_STATUS_FAILED)
    {
        return_status = SYSTEMUTIL_CTX_ContextCreate(&f_vc_policymngmsg_ctx,
            VC_AllocStaticP,
            VC_FreeStaticP,
            NULL,
            NULL);
    
        if (return_status != SYSTEMUTIL_STATUS_OK)
        {
            VC_LOG_INFO1((" SYSTEMUTIL_CTX_ContextCreate Failed"));
        }
    
        if ((l_pmjson_response = SYSTEMUTIL_JSON_Parse(policymngr_data, f_vc_policymngmsg_ctx)) == NULL)
        {
            VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
            return_status=SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return return_status;
}

char *vcpolicy(std::string Client,std::string Appname, std::string Command)
{
    char *pbuffer = NULL;
    SYSTEMUTIL_JSON_Item  array_obj = NULL, client_obj = NULL;
    SYSTEMUTIL_JSON_Item  l_pmjson_object1 = NULL, l_pmjson_object_param = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    string l_action, l_client,client_appname;
    size_t len = strlen(Appname.c_str());
    int arraysize;

    VC_LOG_INFO1((" vcpolicy :clientname:%s,appanme:%s, command:%s", Client.c_str(),Appname.c_str(), Command.c_str()));
    if(len!=0)
    {
        client_appname=string(Client.c_str()) +"_"+ string(Appname.c_str());
    }
    if (f_vc_policymngmsg_ctx != NULL)
    {
        l_pmjson_object_param = SYSTEMUTIL_JSON_Object_GetItem(l_pmjson_response, client_appname.c_str());
        if (l_pmjson_object_param == NULL)
        {
            VC_LOG_INFO1(("client_appname:%s json data not found , looking for client:%s json data  msg ",client_appname.c_str(),Client.c_str()));
            l_pmjson_object_param = SYSTEMUTIL_JSON_Object_GetItem(l_pmjson_response, Client.c_str());
        }

        if (l_pmjson_object_param != NULL)
        {
            l_pmjson_object1 = SYSTEMUTIL_JSON_Object_GetItem(l_pmjson_object_param, Command.c_str());
            if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(l_pmjson_object1, f_vc_policymngmsg_ctx)))
            {
                VC_LOG_INFO1(("pbuffer  json data  msg %s", pbuffer));
            }
        }
        else
        {
            VC_LOG_INFO1(("   NO JSON PARSE configuration found for given   client:%s client_appname:%s AND  command :%s", Client.c_str(),client_appname.c_str(), Command.c_str()));
        }

    }
    return pbuffer;
}
