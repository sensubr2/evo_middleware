/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHC SDLM Client
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : sdlm_parsepait.c
*  Author              : Keerthana rupanagudi
*  Originated          : 24/10/2016
*
*  Description         :This file has functions to parse pait.xml
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemutil_xml.h"
#include "systemutil_common.h"

/* API Includes */
#include "api_cmm.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apimhc.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
#include "sdlm_cc_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_mhch_if.h"
#include "sdlm_mhch_int.h"
#include "sdlm_appinfo.h"
#include "sdlm_parsepait.h"

/* Intramodule Includes */
#include "sdlm_memman.h"
#include "sdlm_log.h"
#include "sdlm_module_handler.h"


static STATUS SDLM_ProcessApplicationList(SYSTEMUTIL_XML_Node_t  node, APP_INFO_LIST** appList);
static STATUS SDLM_ProcessApplicationDesc(SYSTEMUTIL_XML_Node_t  node, APPLICATION_DESC* appDesc);
static STATUS SDLM_ProcessApplicationEditorialDesc(SYSTEMUTIL_XML_Node_t  node, APP_EDITORIAL_DESCRIPTOR* appEditDesc);
static STATUS SDLM_ProcessApplicationDependsDesc(SYSTEMUTIL_XML_Node_t  node, APP_DEPENDS_DESC* appDependsDesc);
static STATUS SDLM_ProcessApplicationSignallingDesc(SYSTEMUTIL_XML_Node_t  node, APP_SIGNALLING_DESC* appSigDesc);
static STATUS SDLM_ProcessApplicationTransportDesc(SYSTEMUTIL_XML_Node_t  node,APP_TRANSPORT_DESC* appTransDesc);
static STATUS SDLM_ProcessApplicationStorageDesc(SYSTEMUTIL_XML_Node_t  node, APP_STORAGE_DESC* appStorageDesc);
static STATUS SDLM_ParseApplicationDesc(SYSTEMUTIL_XML_Node_t  node, APPLICATION_DESC* appDesc);

static const DOMString parse_node_value (SYSTEMUTIL_XML_NamedNodeMap_t  nodeMap, const DOMString itemName);

static void SDLM_PrintAppInfoList( APP_INFO_LIST** list);
static LONG safeStrCmp(const UBYTE* dst,const UBYTE* src);
static ULONG SDLM_PARSEPAIT_atoi(char* s);
static void printApplicationInfo(APPLICATION_INFO*appInfo) ;

/* sdlm context */
extern SYSTEMUTIL_CTX_Context g_sdlm_thread_context;

/* List to store parsed Application Info at run time. */
static APP_INFO_LIST* f_app_info_list = NULL;

/* List to store parsed Application Info at run time to find any Applications
   removed from MHC AppCatalog. */
static APP_INFO_LIST* f_app_info_list_uninstall = NULL;

/*******************************************************************************
 *  Function Name : parse_node_value
 ******************************************************************************/
 /*!
 *  \brief          This function parses the node and checks the node value
 *
 *  \param[in]  SYSTEMUTIL_XML_NamedNodeMap_t nodeMap, const uint8_t * itemName
 *
 *  \return       String value of the node
 ******************************************************************************/

static const DOMString parse_node_value (SYSTEMUTIL_XML_NamedNodeMap_t  nodeMap, const DOMString itemName)
{
    SYSTEMUTIL_XML_Node_t   xmlNode;
    const DOMString         str = NULL;
    SDLM_DECLARE_FUNCTION("parse_node_valuel");

    xmlNode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(nodeMap,itemName);

    if ( xmlNode )
    {
        str = SYSTEMUTIL_XML_Node_getNodeValue(xmlNode);
    }
    else
    {
        SDLM_LOG_ERROR(("Node value of the itemName is not present [%s]",itemName));
    }

    return str;
}


/*******************************************************************************
 *  Function Name : safeStrCmp
 ******************************************************************************/
 /*!
 *  \brief      This function compares the source and the destination strings
 *
 *  \param[in]  Destinatin charecter pointer and the source charecter
 *              pointer that is cloned to store at the destination
 *
 *  \return    0 if success and 1 if failed
 ******************************************************************************/

LONG safeStrCmp(const UBYTE* dst,const UBYTE* src)
{
    if ( src && dst )
    {
        return (strcmp((const char *)src,(const char *)dst));
    }
    return 1;
}


/*******************************************************************************
 *  Function Name : SDLM_PARSEPAIT_atoi
 ******************************************************************************/
 /*!
 *  \brief          This function converts the strings into integers
 *
 *  \param[in]  String to be converted
 *
 *  \return       the integer value of the string
 ******************************************************************************/

static ULONG SDLM_PARSEPAIT_atoi(char* s)
{
    ULONG i, n = 0;

    if ( !s ) return 0;

    for ( i=0; s[i]>='0' && s[i]<='9'; i++ )
    {
        n = 10*n + (s[i] - '0');
    }
    return n;
}


/*******************************************************************************
 *  Function Name : SDLM_convertVersionToDecimal
 ******************************************************************************/
 /*!
 *  \brief          This function converts the version string to
 *                  decimal and stores it in a temporary buffer
 *
 *  \return       void
 ******************************************************************************/

static void SDLM_convertVersionToDecimal(char *input, UBYTE *version)
{
    UBYTE   tempBuffer[Max_BUFFER_SIZE];
    USHORT  i = 0, j = 0;

    SDLM_DECLARE_FUNCTION("SDLM_convertVersionToDecimal");

    /*Parsing the major version now*/
    while ((input[j] != '.') && (input[j] != '\0'))
    {
        tempBuffer[i] = input[j];
        i++; j++;
    }
    tempBuffer[i] = '\0';

    *version = SDLM_PARSEPAIT_atoi((char*)tempBuffer);
    SDLM_LOG_APP(("convert: version %d ",*version));
}


/*****************************************************************************
 *  Function Name : SDLM_ParseXMLData
 ****************************************************************************/
 /*!
 *  @brief     This function is used to parse the PAIT.xml Data that
 *             is stored in a buffer
 *
 *  @param[in]  xml data buffer
 *  @param[out]  AppInfo List derived from xml data buffer
 *
 *  @return     system status
 *
 *****************************************************************************/

STATUS SDLM_ParseXMLData(const uint8_t *data, APP_INFO_LIST **appList)
{
    SYSTEMUTIL_XML_Document_t      doc           = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEM_STATUS                  system_status = SYSTEM_STATUS_NOT_OK;
    const DOMString                elementName   = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t  nnMap;
    SYSTEMUTIL_XML_Node_t          node;
    SYSTEMUTIL_XML_Node_t          child;
    SYSTEMUTIL_XML_Node_t          childNode;
    UBYTE                          version       = 0;
    STATUS                         status        = OK;
    const DOMString                ver           = NULL;
    LIST_STATUS                    listStatus;

    SDLM_DECLARE_FUNCTION("SDLM_ParseXMLData");
    SDLM_LOG_FN_ENTRY();

    system_status = SYSTEMUTIL_XML_ParseBuffer(data, &doc, g_sdlm_thread_context);

    if ( system_status != SYSTEMUTIL_STATUS_OK )
    {
        *appList = NULL;
        status = ERROR;
        SDLM_LOG_ERROR(("failed to parse xml data, status [%x]", status));
        goto clean_up;
    }

    node = (SYSTEMUTIL_XML_Node_t) doc;

    if ( !node )
    {
        *appList = NULL;
        status = ERROR;
        SDLM_LOG_ERROR((" failed to get node  status [%x]", status));
        goto clean_up;
    }

    child = SYSTEMUTIL_XML_Node_getFirstChild(node);
    elementName = SYSTEMUTIL_XML_Node_getNodeName(child);
    SDLM_LOG_APP(("node name :[%s] ",elementName));

    if ( safeStrCmp((const UBYTE*)elementName, (const UBYTE*)"PAIT") )
    {
        SDLM_LOG_ERROR(("could not get PAIT node."));
        status = ERROR;
        goto clean_up;
    }

    nnMap = SYSTEMUTIL_XML_Node_getAttributes(child);

    if ( !nnMap )
    {
        SDLM_LOG_ERROR(("could not get PAIT node attributes"));
        status = ERROR;
        goto clean_up;
    }

    ver = parse_node_value(nnMap,(const uint8_t *)"ver");
    if ( ver == NULL )
    {
        SDLM_LOG_ERROR(("Version in PAIT is not present "));
        status = ERROR;
        goto clean_up;
    }

    SDLM_LOG_APP(("raw version %s ",ver));
    SDLM_convertVersionToDecimal((char*)ver,&version);

    childNode = SYSTEMUTIL_XML_Node_getFirstChild(child);

    if ( !childNode )
    {
        *appList = NULL;
        status = ERROR;
        SDLM_LOG_ERROR(("failed to get first child node status [%x]", status));
        goto clean_up;
    }

    elementName = SYSTEMUTIL_XML_Node_getNodeName(childNode);
    SDLM_LOG_APP(("node name :[%s] ", elementName));

    status = SDLM_ProcessApplicationList(childNode,appList);

    if ( status == OK )
    {
        SDLM_PrintAppInfoList(appList);

        /* Store current application Info Version */
        (*appList)->version = version;
        SDLM_LOG_APP(("appList version %d ",(*appList)->version));
        SDLM_PostEventToSDLMTask( SDLM_CC_EV_NEW_CLIENT_CREATED, NULL, 0U );
    }
    else
    {
        SDLM_LOG_ERROR(("Destroy the list"));
        listStatus = SDLM_AppInfoList_Destroy(appList);

        if ( listStatus == LIST_STATUS_OK )
        {
            SDLM_LOG_APP(("destroys the application list"));
        }
        else
        {
            SDLM_LOG_ERROR(("function SDLM_AppInfoList_Destroy failed"));
        }
    }

    clean_up:
    SYSTEMUTIL_XML_Document_free(doc);
    SDLM_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationList
 ****************************************************************************/
 /*!
 *  @brief     This function is used to parse the applications tag of PAIT.xml
 *
 *  @param[in]....node pointer to the pait.xml document and
 *                pointer to the application list where the
 *                node values of applications tag is stored
 *
 *  @return       status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationList(SYSTEMUTIL_XML_Node_t  node, APP_INFO_LIST** appList)
{
    SYSTEMUTIL_XML_NamedNodeMap_t   nnMap;
    SYSTEMUTIL_XML_Node_t           sibling;
    const DOMString                 elementName  = NULL;
    ULONG                           count;
    APP_INFO_LIST                   *list;
    APPLICATION_DESC                *appDesc;
    STATUS                          status       = OK;
    LIST_STATUS                     listStatus;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationList");

    listStatus = SDLM_AppInfoList_Create(&list);

    if ( listStatus == LIST_STATUS_OK )
    {
        SDLM_LOG_APP(("Application list is created"));
    }
    else
    {
        SDLM_LOG_ERROR(("function SDLM_AppInfoList_Creat failed"));
    }

    if ( !list )
    {
        *appList = NULL;
        SDLM_LOG_ERROR(("SDLM_ProcessApplicationList failed to create list "));
        return ERROR;
    }

    elementName = SYSTEMUTIL_XML_Node_getNodeName(node);
    SDLM_LOG_APP(("processed element name applications :[%s] ",elementName));

    if ( safeStrCmp((const UBYTE *)elementName,(const UBYTE *)"applications") )
    {
        *appList = NULL;
        SDLM_LOG_ERROR(("SDLM_ProcessApplicationList failed to get 'applications' tag "));
        return ERROR;
    }

    nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);
    elementName = parse_node_value(nnMap,(const uint8_t *)"count");
    if ( elementName == NULL )
    {
        status = ERROR;
        SDLM_LOG_ERROR(("count field is not present in'applications' tag "));
    }
    else
    {
        count = SDLM_PARSEPAIT_atoi((char *)elementName);
        SDLM_LOG_APP(("applications count :[%d] ", count));
        SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);

        sibling = SYSTEMUTIL_XML_Node_getFirstChild(node);

        while ( count )
        {
            if ( !sibling )
                break;

            elementName = SYSTEMUTIL_XML_Node_getNodeName(sibling);

            if ( safeStrCmp((const UBYTE*)elementName,(const UBYTE*)"application") )
                break;

            SDLM_LOG_APP(("siblingName :[%s] ",elementName));

            appDesc = SDLM_MallocCallback(sizeof(APPLICATION_DESC));

            if ( !appDesc )
                break;

            memset(appDesc,0,sizeof(APPLICATION_DESC));
            status = SDLM_ProcessApplicationDesc(sibling,appDesc);

            if ( status == OK )
            {
                if (( appDesc->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_MHC)
                    ||(appDesc->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_HTTP) )
                {
                    /* By Default Applications are marked with action as install */
                    appDesc->action = APP_PACKAGE_ACTION_INSTALL;

                    listStatus = SDLM_AppInfoList_AddElement(list,appDesc);

                    if ( listStatus == LIST_STATUS_OK )
                    {
                        SDLM_LOG_APP(("elemets are added to the application list"));
                    }
                    else
                    {
                        SDLM_LOG_ERROR(("function SDLM_AppInfoList_AddElement failed"));
                    }
                }
                else
                {
                    listStatus = SDLM_AppInfo_Destroy(appDesc);

                    if ( listStatus == LIST_STATUS_OK )
                    {
                        SDLM_LOG_APP(("deletes the application descriptor"));
                    }
                    else
                    {
                        SDLM_LOG_ERROR(("function SDLM_AppInfo_Destroyfailed"));
                    }
                }
            }

            sibling = SYSTEMUTIL_XML_Node_getNextSibling(sibling);
            count--;
        }

        /* cleanup the previous appInfo's */
        if ( *appList != NULL )
        {
            SDLM_LOG_INFO(("Cleanup the previous list"));
            listStatus = SDLM_AppInfoList_Destroy(appList);
        }

        *appList = list;
    }
    return status;
}

/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationDesc
 ****************************************************************************/
 /*!
 *  @brief       This function is used to parse the application tag of PAIT.xml
 *
 *  @param[in].   node pointer to the pait.xml document and
 *                pointer to the application descripor structure where
 *                the node values of application tag is stored
 *
 *  @return       status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationDesc(SYSTEMUTIL_XML_Node_t  node, APPLICATION_DESC* appDesc)
{
    const DOMString                  str;
    SYSTEMUTIL_XML_NamedNodeMap_t    nnMap = NULL;
    SYSTEMUTIL_XML_Node_t            childNode;
    ULONG                            var;
    STATUS                           status = ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationDesc");
    SDLM_LOG_FN_ENTRY();
    do
    {
        nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);
        str = parse_node_value(nnMap,(const uint8_t *)"type");
        SDLM_LOG_APP(("type value :[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        var = SDLM_PARSEPAIT_atoi((char *)str);
        appDesc->type = var;

        str = parse_node_value(nnMap,(const uint8_t *)"org_id");
        SDLM_LOG_APP(("org_id value :[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        var = SDLM_PARSEPAIT_atoi((char *)str);
        appDesc->providerID = var;

        str = parse_node_value(nnMap,(const uint8_t *)"app_id");
        SDLM_LOG_APP(("app_id value  :[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        SDLM_CloneString((char **)&(appDesc->appID),(char *)str);


        str = parse_node_value(nnMap,(const uint8_t *)"version");
        SDLM_LOG_APP(("version value  :[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        SDLM_CloneString((char **)&(appDesc->version),(char *)str);

        str = parse_node_value(nnMap,(const uint8_t *)"softwaretype");
        SDLM_LOG_APP(("software type:[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        SDLM_CloneString((char **)&(appDesc->softwareType),(char *)str);

        str =  parse_node_value(nnMap,(const uint8_t *)"genre");
        SDLM_LOG_APP(("genre :[%s] ", str));
        SDLM_CloneString((char **)&(appDesc->genre),(char *)str);

        str = parse_node_value(nnMap,(const uint8_t *)"downloadtype");
        SDLM_LOG_APP(("download type:[%s] ", str));
        if ( str == NULL )
        {
            break;
        }
        SDLM_CloneString((char **)&(appDesc->downloadType),(char *)str);

        childNode = SYSTEMUTIL_XML_Node_getFirstChild(node);
        status = SDLM_ParseApplicationDesc( childNode, appDesc);

    }while(0);
    if ( nnMap != NULL )
    {
        SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
    }

    return status;
}


/*****************************************************************************
 *  Function Name :SDLM_ParseApplicationDesc
 ****************************************************************************/
 /*!
 *  @brief        This function is used to parse the application tag of PAIT.xml
 *
 *  @param[in]....node pointer to the pait.xml document and
 *                pointer to the application descripor structure where the
 *                node values of application tag is stored
 *
 *  @return       status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ParseApplicationDesc(SYSTEMUTIL_XML_Node_t  node, APPLICATION_DESC* appDesc)
{
    const DOMString                str;
    STATUS                         status = ERROR;
    UBYTE                          count  = 0;

    SDLM_DECLARE_FUNCTION("SDLM_ParseApplicationDesc");
    str = SYSTEMUTIL_XML_Node_getNodeName(node);

    while ( node )
    {
        if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"editorial") )
        {
            status = SDLM_ProcessApplicationEditorialDesc(node,&(appDesc->editorialData));
            count++;
            if ( status != OK )
            {
                SDLM_LOG_ERROR(("editorial Descriptor is not there in PAIT "));
                break;
            }
        }
        else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"depends") )
        {
            status = SDLM_ProcessApplicationDependsDesc(node,&(appDesc->dependsData));
            count++;
            if ( status != OK )
            {
                SDLM_LOG_ERROR(("depends Descriptor is not there in PAIT "));
                break;
            }
       }
       else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"signaling") )
       {
           status = SDLM_ProcessApplicationSignallingDesc(node,&(appDesc->signallingData));
           count++;
           if ( status != OK )
           {
               SDLM_LOG_ERROR(("signalling Descriptor is not there in PAIT "));
               break;
           }
       }
       else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"storage") )
       {
           status = SDLM_ProcessApplicationStorageDesc(node,&(appDesc->storageData));
           count++;
           if ( status != OK )
           {
               SDLM_LOG_ERROR(("storagel Descriptor is not there in PAIT "));
               break;
           }
       }

       node = SYSTEMUTIL_XML_Node_getNextSibling(node);
       str = SYSTEMUTIL_XML_Node_getNodeName(node);
       status = OK;
    }
    SDLM_LOG_APP(("processed element count :[%d] ",count));
    if ( count != MAX_DESCRIPTOR_FIELD )
    {
        SDLM_LOG_ERROR(("All Mandator Descriptors are not there in PAIT "));
        status = ERROR;
    }

    return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationEditorialDesc
 ****************************************************************************/
 /*!
 *  @brief         This function is used to parse the application
 *                 editorial tag of PAIT.xml
 *
 *  @param[in].....node pointer  and pointer to the application
 *                 editorial descripor structure where the node
 *                 values of application tag is stored
 *
 *  @return        status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationEditorialDesc(SYSTEMUTIL_XML_Node_t  node, APP_EDITORIAL_DESCRIPTOR* appEditDesc)
{
    ULONG                          numNames = 0;
    ULONG                          numDesc  = 0;
    ULONG                          numIcons = 0;
    const DOMString                str;
    SYSTEMUTIL_XML_NamedNodeMap_t  nnMap;
    SYSTEMUTIL_XML_Node_t          childNode;
    STATUS                         status   = ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationEditorialDesc");

    childNode = SYSTEMUTIL_XML_Node_getFirstChild(node);
    str  = SYSTEMUTIL_XML_Node_getNodeName(childNode);

    while ( childNode )
    {
        if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"name") )
        {
            if ( numNames < MAX_EDITORIAL_DESC_ENTRIES )
            {
                nnMap = SYSTEMUTIL_XML_Node_getAttributes(childNode);
                str = parse_node_value(nnMap,(const uint8_t *)"lang");
                if ( str == NULL )
                {
                    SDLM_LOG_ERROR(("language editorial node is not present "));
                    break;
                }
                SDLM_LOG_APP(("editorial name laguage :[%s] ", str));
                if ( appEditDesc->names == NULL )
                {
                    appEditDesc->names = SDLM_MallocCallback(sizeof(APP_EDITORIAL_NAME)*MAX_EDITORIAL_DESC_ENTRIES);
                }
                if ( appEditDesc->names != NULL )
                {
                    SDLM_CloneString((char **)&(appEditDesc->names[numNames].langCode),(char *)str);
                    str = SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_getFirstChild(childNode));
                    SDLM_CloneString((char **)&(appEditDesc->names[numNames].name),(char *)str);
                    appEditDesc->numNameInfos ++;
                    numNames++;
                }
                SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
            }
        }
        else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"description") )
        {
            if ( numDesc < MAX_EDITORIAL_DESC_ENTRIES )
            {
                nnMap = SYSTEMUTIL_XML_Node_getAttributes(childNode);
                str = parse_node_value(nnMap,(const uint8_t *)"lang");
                if ( str == NULL )
                {
                    SDLM_LOG_ERROR(("language editorial node is not present in description"));
                    break;
                }
                SDLM_LOG_APP(("editorial description language :[%s] ", str));
                if ( appEditDesc->descriptions == NULL )
                {
                    appEditDesc->descriptions = SDLM_MallocCallback(sizeof(APP_EDITORIAL_DESC)*MAX_EDITORIAL_DESC_ENTRIES);
                }
                if( appEditDesc->descriptions != NULL )
                {
                    SDLM_CloneString((char **)&(appEditDesc->descriptions[numDesc].langCode),(char *)str);

                    str = SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_getFirstChild(childNode));
                    SDLM_CloneString((char **)&(appEditDesc->descriptions[numDesc].desc),(char *)str);
                    appEditDesc->numDescInfos ++;
                    numDesc++;
                }
                SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
            }
        }
        else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"icon") )
        {
            if ( numIcons < MAX_EDITORIAL_DESC_ENTRIES )
            {
                char *ptr = NULL;
                nnMap = SYSTEMUTIL_XML_Node_getAttributes(childNode);
                str = parse_node_value(nnMap,(const uint8_t *)"size");
                if ( str == NULL )
                {
                    SDLM_LOG_ERROR(("size editorial node is not present "));
                    break;
                }
                SDLM_LOG_APP(("editorial size :[%s] ", str));
                if ( appEditDesc->IconInfos == NULL )
                {
                    appEditDesc->IconInfos = SDLM_MallocCallback(sizeof(APP_EDITORIAL_ICON)*MAX_EDITORIAL_DESC_ENTRIES);
                }
                if ( appEditDesc->IconInfos != NULL )
                {
                    appEditDesc->IconInfos[numIcons].height = SDLM_PARSEPAIT_atoi((char *)str);
                    ptr = strstr((const char *)str, (const char *)"x");
                    if  ( ptr != NULL )
                    {
                        ++ptr;
                        appEditDesc->IconInfos[numIcons].width = SDLM_PARSEPAIT_atoi(ptr);
                    }
                }

                str = parse_node_value(nnMap,(const uint8_t *)"src");
                if ( str == NULL )
                {
                    SDLM_LOG_ERROR(("src editorial node is not present "));
                    break;
                }
                SDLM_LOG_APP(("editorial src:[%s] ", str));
                SDLM_CloneString((char **)&(appEditDesc->IconInfos[numIcons].location),(char *)str);
                appEditDesc->numIconInfos ++;
                numIcons++;

                SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
            }
        }
        else
        {
            SDLM_LOG_ERROR(("Not a manadatory editorial field "));
            status = ERROR;
        }

        childNode = SYSTEMUTIL_XML_Node_getNextSibling(childNode);
        str = SYSTEMUTIL_XML_Node_getNodeName(childNode);
        status = OK;
    }

    return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationDependsDesc
 ****************************************************************************/
 /*!
 *  @brief         This function is used to parse the application
 *                 editorial tag of PAIT.xml
 *
 *  @param[in].....node pointer  and pointer to the application depends
 *                 descripor structure where the node values of application
 *                 tag is stored
 *
 *  @return        status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationDependsDesc(SYSTEMUTIL_XML_Node_t  node, APP_DEPENDS_DESC* appDependsDesc)
{
    SYSTEMUTIL_XML_NamedNodeMap_t    nnMap = NULL;
    const DOMString                  str;
    STATUS                           status = ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationDependsDesc");

    str = SYSTEMUTIL_XML_Node_getNodeName(node);
    SDLM_LOG_APP(("child name  of depends:[%s] ", str));

    do
    {
        nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);
        str = parse_node_value(nnMap,(const uint8_t *)"platformvariant");
        if ( str == NULL )
        {
            SDLM_LOG_ERROR(("depends platformvariant is not present "));
            break;
        }
        SDLM_CloneString((char **)&(appDependsDesc->platformVariant),(char*)str);

        str = parse_node_value(nnMap,(const uint8_t *)"platformversion");
        if ( str == NULL )
        {
            SDLM_LOG_ERROR(("depends platformversion is not present "));
            break;
        }
        SDLM_CloneString((char **)&(appDependsDesc->platformVersion),(char*)str);

        str = parse_node_value(nnMap,(const uint8_t *)"apiversion");
        SDLM_CloneString((char **)&(appDependsDesc->apiVersion),(char*)str);

        SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
        status = OK;
    }while(0);

    if ( nnMap != NULL )
    {
         SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
    }

    return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationSignallingDesc
 ****************************************************************************/
 /*!
 *  @brief         This function is used to parse the application
 *                 signalling tag of PAIT.xml
 *
 *  @param[in].....node pointer to the pait.xml document and
 *                 pointer to the application signalling descripor structure
 *                 where the node values of application tag is stored
 *
 *  @return      status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationSignallingDesc(SYSTEMUTIL_XML_Node_t  node, APP_SIGNALLING_DESC* appSigDesc)
{
    const DOMString                       str;
    SYSTEMUTIL_XML_NamedNodeMap_t         nnMap;
    ULONG                                 var ;
    STATUS                                status = ERROR;
    SYSTEMUTIL_XML_Node_t                 childNode = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationSignallingDesc");

    nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);
    str = parse_node_value(nnMap,(const uint8_t *)"control");
    if ( str== NULL )
    {
        SDLM_LOG_ERROR(("control field of signalling descriptor is not present "));
        status = ERROR;
    }
    else
    {
        var = SDLM_PARSEPAIT_atoi((char *)str);
        appSigDesc->control = var;

        SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
        childNode = SYSTEMUTIL_XML_Node_getFirstChild(node);
        str = SYSTEMUTIL_XML_Node_getNodeName(childNode);

        SDLM_LOG_APP(("NodeName in signalling descriptor :[%s] ",str));

        /* Process the transport Info */
        if ( !safeStrCmp((const UBYTE *)str,(const UBYTE *)"transport") )
        {
           status = SDLM_ProcessApplicationTransportDesc(childNode,&(appSigDesc->transportData));
           if ( status != OK )
           {
               SDLM_LOG_ERROR(("Transport Descriptor returned Error"));
               status = ERROR;
           }
       }
       else
       {
            SDLM_LOG_ERROR(("Not the transport descriptor field "));
       }
    }

    return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationTransportDesc
 ****************************************************************************/
 /*!
 *  @brief       This function is used to parse the application
 *               transport tag of PAIT.xml
 *
 *  @param[in]...node pointer to the pait.xml document and
 *               pointer to the application transport descripor structure
 *               where the node values of application tag is stored
 *
 *  @return      status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationTransportDesc(SYSTEMUTIL_XML_Node_t  node,APP_TRANSPORT_DESC* appTransDesc)
{
    const DOMString                 str;
    SYSTEMUTIL_XML_NamedNodeMap_t   nnMap;
    UBYTE                           count     = 0;
    STATUS                          status    = ERROR;
    SYSTEMUTIL_XML_Node_t           childNode = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationTransportDesc");

    nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);

    /* Process the attributes */
    str = parse_node_value(nnMap,(const uint8_t *)"protocol");
    if( str == NULL )
    {
        SDLM_LOG_ERROR(("protocol of transport descriptor is not present "));
        status = ERROR;
    }
    else
    {
        if ( safeStrCmp((const UBYTE*)str,(const UBYTE*)"MHC") == 0 )
        {
            appTransDesc->protocol = TRANSPORT_PROTOCOL_MHC;
        }
        else if ( safeStrCmp((const UBYTE*)str,(const UBYTE*)"HTTP") == 0 )
        {
            appTransDesc->protocol = TRANSPORT_PROTOCOL_HTTP;
        }
        else if ( safeStrCmp((const UBYTE*)str,(const UBYTE*)"DSMCC") == 0 )
        {
            appTransDesc->protocol = TRANSPORT_PROTOCOL_DSMCC;
        }
        else
        {
            SDLM_LOG_ERROR(("unknow transport protocol:[%s] ",str));
        }
        SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);

        childNode = SYSTEMUTIL_XML_Node_getFirstChild(node);
        str = SYSTEMUTIL_XML_Node_getNodeName(childNode);
        SDLM_LOG_APP(("NodeName of transport descriptor:[%s] ",str));
    }
    while ( childNode )
    {
        if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"start_object") )
        {
            str = SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_getFirstChild(childNode));
            count++;
            if ( str == NULL )
            {
                SDLM_LOG_ERROR(("start_object of transport descriptor is not present "));
                break;
            }
            SDLM_LOG_APP(("Node valueof start object :[%s] ",str));
            SDLM_CloneString((char **)&(appTransDesc->startObject),(char *)str);
        }
        else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"root_directory") )
        {
            str = SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_getFirstChild(childNode));
            count++;
            if ( str == NULL )
            {
                SDLM_LOG_ERROR(("root_directory of transport descriptor is not present "));
                break;
            }
            SDLM_LOG_APP(("Node value of root directory :[%s] ",str));
            SDLM_CloneString((char **)&(appTransDesc->rootDir),(char *)str);
       }
       else if ( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"URI") )
       {
           str = SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_getFirstChild(childNode));
           count++;
           if ( str == NULL )
           {
               SDLM_LOG_ERROR(("URI of transport descriptor is not present "));
               break;
           }
           SDLM_LOG_APP(("Node valueof URI :[%s] ",str));
           SDLM_CloneString((char **)&(appTransDesc->URI),(char *)str);
      }
      else
      {
          SDLM_LOG_ERROR(("Not a mandatory field of transport descriptor "));
      }

      childNode = SYSTEMUTIL_XML_Node_getNextSibling(childNode);
      str = SYSTEMUTIL_XML_Node_getNodeName(childNode);

      }
      if ( count == MAX_TRANSPORT_DESC )
      {
          status = OK;
          SDLM_LOG_APP(("All mandatory fields of transport descriptor are present"));
      }
      return status;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessApplicationStorageDesc
 ****************************************************************************/
 /*!
 *  @brief         This function is used to parse the application
 *                 storage tag of PAIT.xml
 *
 *  @param[in].....node pointer to the pait.xml document and
 *                 pointer to the application storage descripor structure
 *                 where the node values of application tag is stored
 *
 *  @return        status OK or ERROR
 *
 *****************************************************************************/

static STATUS SDLM_ProcessApplicationStorageDesc(SYSTEMUTIL_XML_Node_t  node, APP_STORAGE_DESC* appStorageDesc)
{
    SYSTEMUTIL_XML_NamedNodeMap_t    nnMap;
    const DOMString                  str;
    ULONG                            var;
    STATUS                           status = ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessApplicationStorageDesc");

    do
    {
        nnMap = SYSTEMUTIL_XML_Node_getAttributes(node);

        /* Process the attributes */
        str = parse_node_value(nnMap,(const uint8_t *)"required");
        SDLM_LOG_APP(("required :[%s] ", str));
        if ( str == NULL )
        {
            SDLM_LOG_ERROR(("required field is missing"));
            break;
        }
        var = SDLM_PARSEPAIT_atoi((char *)str);
        appStorageDesc->isRequired = (BOOLEAN)var;

       str = parse_node_value(nnMap,(const uint8_t *)"location");
       SDLM_LOG_APP(("location :[%s] ", str));
       if ( str == NULL )
       {
           SDLM_LOG_ERROR(("location field is missing"));
           break;
       }
       if ( !safeStrCmp((const UBYTE*)str, (const UBYTE*)"Flash") )
       {
           appStorageDesc->location = APP_STORAGE_LOCATION_FLASH;
       }
       else if ( !safeStrCmp((const UBYTE*)str, (const UBYTE*)"Disk") )
       {
           appStorageDesc->location =APP_STORAGE_LOCATION_DISK;
       }
       else
       {
           SDLM_LOG_APP(("Unknown Storage Location value :[%s] ",str));
       }

       str = parse_node_value(nnMap,(const uint8_t *)"size");
       SDLM_LOG_APP(("size :[%s] ", str));
       if ( str == NULL )
       {
           SDLM_LOG_ERROR(("sizefield is missing"));
           break;
       }
       var = SDLM_PARSEPAIT_atoi((char *)str);
       appStorageDesc->size = var;

       SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
       nnMap = SYSTEMUTIL_XML_Node_getAttributes(SYSTEMUTIL_XML_Node_getFirstChild(node));
       str = parse_node_value(nnMap,(const uint8_t *)"expiry");
       if ( str == NULL )
       {
           SDLM_LOG_ERROR(("expiry of the storage descriptor is not present "));
           status = ERROR;
        }
        SDLM_CloneString((char **)&(appStorageDesc->expiryDate),(char *)str);
        status = OK;
    }while(0);

    SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);

    return status ;
}


/*****************************************************************************
 *  Function Name : SDLM_ProcessPAITXMLVersion
 ****************************************************************************/
 /*!
 *  @brief     This function is used to parse PAIT.xml version
 *
 *  @param[in].....node pointer to xml data and and version
 *
 *  @return      status OK or ERROR
 *
 *****************************************************************************/

/*PAIT version is parsed and printed */
STATUS SDLM_ProcessPAITXMLVersion(const uint8_t *data,UBYTE* version)
{
    SYSTEMUTIL_XML_NamedNodeMap_t    nnMap         = NULL;
    SYSTEMUTIL_XML_Document_t        doc           = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEM_STATUS                    system_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Node_t            node;
    SYSTEMUTIL_XML_Node_t            child;
    const DOMString                  elementName   = NULL;
    STATUS                           status        = OK;
    const DOMString                  ver           = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_ProcessPAITXMLVersion");
    SDLM_LOG_FN_ENTRY();

    system_status = SYSTEMUTIL_XML_ParseBuffer(data, &doc,g_sdlm_thread_context);

    if ( system_status != SYSTEMUTIL_STATUS_OK )
    {
        SDLM_LOG_ERROR(("unable to parse buffer."));
        status = ERROR;
        goto clean_up;
    }

    node = (SYSTEMUTIL_XML_Node_t) doc;

    if ( !node )
    {
        SDLM_LOG_ERROR(("node is null."));
        status = ERROR;
        goto clean_up;
    }
    child = SYSTEMUTIL_XML_Node_getFirstChild(node);
    elementName = SYSTEMUTIL_XML_Node_getNodeName(child);
    SDLM_LOG_APP(("node name :[%s] ",elementName));

    if ( safeStrCmp((const UBYTE*)elementName, (const UBYTE*)"PAIT") )
    {
        SDLM_LOG_ERROR(("could not get PAIT node."));
        status = ERROR;
        goto clean_up;
    }

    nnMap = SYSTEMUTIL_XML_Node_getAttributes(child);

    if ( !nnMap )
    {
        SDLM_LOG_ERROR(("could not get PAIT node attributes"));
        status = ERROR;
        goto clean_up;
    }
    ver = parse_node_value(nnMap,(const uint8_t *)"ver");
    if( ver == NULL )
    {
        SDLM_LOG_ERROR(("Version in PAIT is not present "));
        status = ERROR;
        goto clean_up;
    }

    SDLM_LOG_APP(("raw version %s ",ver));
    SDLM_convertVersionToDecimal((char*)ver,version);
    SDLM_LOG_APP(("decimal version %d ",*version));

    clean_up:
    SYSTEMUTIL_XML_NamedNodeMap_free(nnMap);
    SYSTEMUTIL_XML_Document_free(doc);
    SDLM_LOG_FN_EXIT(status);
    return status;

}


/*****************************************************************************
 *  Function Name : SDLM_PrintAppInfoList
 ****************************************************************************/
 /*!
 *  @brief         This function is used to print the node values that
 *                 are stored in the application list
 *  @param[in].....node pointer to the application list
 *
 *  @return        void
 *
 *****************************************************************************/

/*The application Information List struture is printed for verification*/
static void SDLM_PrintAppInfoList( APP_INFO_LIST** list)
{
    ULONG             var;
    APP_INFO_NODE     *node;

    SDLM_DECLARE_FUNCTION("SDLM_PrintAppInfoList");

    if ( !*list )
    {
        SDLM_LOG_ERROR(("Application list is empty "));
        return ;
    }

    var = (*list)->listSize;
    SDLM_LOG_APP((" size of the application info:[%d] ",var));

    node = (*list)->head;
    while ( node != NULL )
    {
        printApplicationInfo(node->appInfo);
        node = node->next;
    }
    return;
}


/*****************************************************************************
 *  Function Name : printApplicationInfo
 ****************************************************************************/
 /*!
 *  @brief        This function is used to print the elemenets in the
 *                application information structure
 *
 *  @param[in]....pointer to application information descriptor
 *
 *  @return       void
 *
 *****************************************************************************/

/*This Function is used to print the nodes that are populated in the appinfo structure */
static void printApplicationInfo(APPLICATION_INFO*  appInfo) /*Should be removed once all the testing has been completed*/
{
    ULONG i;

    SDLM_DECLARE_FUNCTION("printApplicationInfo");
    SDLM_LOG_APP(("---------------------------------------- "));
    SDLM_LOG_APP(("AppInfo = %u ", appInfo));

    if ( appInfo )
    {
        if ( appInfo->appID != NULL )
        {
            SDLM_LOG_APP(("appID = [%s] ", appInfo->appID));
        }

        SDLM_LOG_APP(("providerID = [%d]", appInfo->providerID));

        if ( appInfo->version != NULL )
        {
            SDLM_LOG_APP(("version =[%s] ", appInfo->version));
        }

        if ( appInfo->genre != NULL )
        {
            SDLM_LOG_APP(("genre = [%s]", appInfo->genre));
        }

        if ( appInfo->softwareType!= NULL )
        {
            SDLM_LOG_APP(("softwareType = [%s] ", appInfo->softwareType));
        }

        if ( appInfo->downloadType != NULL )
        {
            SDLM_LOG_APP(("downloadType = [%s] ", appInfo->downloadType));
        }

        for ( i = 0; i < appInfo->editorialData.numNameInfos; i++ )
        {
            SDLM_LOG_APP(("editorial name = [%s] ",appInfo->editorialData.names[i].name));
            SDLM_LOG_APP(("editorial langCode = [%s] ",appInfo->editorialData.names[i].langCode));
        }

        for ( i = 0; i < appInfo->editorialData.numDescInfos; i++ )
        {
            SDLM_LOG_APP(("editorial description = [%s] ",appInfo->editorialData.descriptions[i].desc));
            SDLM_LOG_APP(("editorial langCode= [%s]",appInfo->editorialData.descriptions[i].langCode));
        }

        for ( i = 0; i < appInfo->editorialData.numIconInfos; i++ )
        {
            SDLM_LOG_APP(("editorial height = [%d] ",appInfo->editorialData.IconInfos[i].height));
            SDLM_LOG_APP(("editorial width = [%d] ",appInfo->editorialData.IconInfos[i].width));
            SDLM_LOG_APP(("editorial location = [%s] ",appInfo->editorialData.IconInfos[i].location));
        }

        if ( appInfo->dependsData.platformVariant != NULL )
        {
            SDLM_LOG_APP(("depends platformvariant= [%s] ", appInfo->dependsData.platformVariant));
        }

        if ( appInfo->dependsData.platformVersion != NULL )
        {
            SDLM_LOG_APP(("platformversion= [%s] ", appInfo->dependsData.platformVersion));
        }

        if ( appInfo->dependsData.apiVersion != NULL )
        {
            SDLM_LOG_APP(("apiversion= [%s] ", appInfo->dependsData.apiVersion));
        }

        if ( appInfo->signallingData.transportData.rootDir != NULL )
        {
            SDLM_LOG_APP(("rootDIr = %s ", appInfo->signallingData.transportData.rootDir));
        }

        if ( appInfo->signallingData.transportData.startObject != NULL )
        {
            SDLM_LOG_APP(("startObject = %s ", appInfo->signallingData.transportData.startObject));
        }

        if ( appInfo->signallingData.transportData.URI != NULL )
        {
            SDLM_LOG_APP(("URI= %s ", appInfo->signallingData.transportData.URI));
        }

        SDLM_LOG_APP(("storage location = %d ", appInfo->storageData.location));
        SDLM_LOG_APP(("size= %d ", appInfo->storageData.size));

        if ( appInfo->storageData.expiryDate != NULL )
        {
            SDLM_LOG_APP(("expiry date= [%s] ", appInfo->storageData.expiryDate));
        }
        SDLM_LOG_APP((" "));

    }
}


/*****************************************************************************
 *  Function Name : SDLM_GetAppInfoList
 ****************************************************************************/
 /*!
 *  @brief     This function is retrieves the Application Info list.
 *
 *  @param    none
 *
 *  @return   APP_INFO_LIST pointer
 *
 *****************************************************************************/

APP_INFO_LIST** SDLM_GetAppInfoList(void)
{
    return &f_app_info_list;
}


/*****************************************************************************
 *  Function Name : SDLM_GetAppInfoListToUnInstall
 ****************************************************************************/
 /*!
 *  @brief     This function is retrieves the Application Info list which was the previous Appcatalog
 *                MHC broadcast.
 *
 *  @param    none
 *
 *  @return  APP_INFO_LIST pointer
 *
 *****************************************************************************/

APP_INFO_LIST** SDLM_GetAppInfoListToUnInstall(void)
{
    return &f_app_info_list_uninstall;
}

/*****************************************************************************
 *  Function Name : SDLM_MarkApplicationsToUnInstall
 ****************************************************************************/
 /*!
 *  @brief     This function compares the previous and current Application catalog and marks
*                the previous Appcatalog that needs to be uninstalled. If the AppInfo need not
*                be uninstalled, its deleted from the list.
 *
 *  @param    none
 *
 *  @return  none
 *
 *****************************************************************************/

void SDLM_MarkApplicationsToUnInstall(void)
{
    APP_INFO_NODE* curr_list = NULL;
    APP_INFO_NODE* prev_list = NULL;
    ULONG i                  = 0;
    ULONG list_len           = 0;
    ULONG app_id_length      = 0;
    BOOLEAN found            = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_MarkApplicationsToUnInstall");
    if ( f_app_info_list_uninstall != NULL )
    {
        prev_list = f_app_info_list_uninstall->head;
        list_len = f_app_info_list_uninstall->listSize;
    }
    else
    {
        SDLM_LOG_INFO((" Appcatlog to uninstall is empty"));
    }

    for ( i = 0; i < list_len; i++)
    {
        found = FALSE;
        curr_list = f_app_info_list->head;
        while ( curr_list )
        {
            app_id_length = strlen((const char*)prev_list->appInfo->appID);
            if ( strncmp((const char*)curr_list->appInfo->appID,
                (const char*)prev_list->appInfo->appID, app_id_length) == 0)
            {
                found = TRUE;
                SDLM_LOG_INFO((" appID[%s] present in both previous and current App Catalog", prev_list->appInfo->appID));
                break;
            }
            curr_list = curr_list->next;
        }

        if ( found == FALSE )
        {
            SDLM_LOG_INFO((" appID[%s] NOT present in current App Catalog", prev_list->appInfo->appID));
            prev_list->appInfo->action = APP_PACKAGE_ACTION_UNINSTALL;
            prev_list = prev_list->next;
        }
        else
        {
            SDLM_LOG_INFO(("Deleting appID[%s] ", prev_list->appInfo->appID));

            /* Delete the current element as its not to be uninstalled */
            f_app_info_list_uninstall->current = prev_list;
            prev_list = prev_list->next;

            SDLM_AppInfoList_DeleteCurrentElement(f_app_info_list_uninstall);
        }
    }

}


