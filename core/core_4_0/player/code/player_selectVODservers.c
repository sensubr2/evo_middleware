/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  CableVision
*  Task/Module Name         :  PLAYER
*  File Name                :  player_selectVODservers.c
*  Author                   :  Sankar P
*  Originated               :  April 5 2013
*
*  Description              :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:    $$ Date:     $
*
******************************************************************************/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION

#include <stdarg.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "mem_obj.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "systemutil_xml.h"
#include "ip_types.h"
#include "player_serverselection.h"
#include "player_selectVODservers.h"

#define PLAYER_MAX_VALUE_STR_LEN 100
static SYSTEMUTIL_CTX_Context f_player_xml_context = NULL;
static char *g_tag_list[] = {"Server","Nodegroup","IP", "DsmccPort", "Load", NULL};
typedef STATUS (* CreatePlayerContextHdlrs)(void);


static SYSTEM_STATUS PLAYER_XML_MemoryFree(void *ptr);
static void* PLAYER_XML_AllocMemory(uint32_t size);
static int PLAYER_XML_PrintMsg(char *msg);
static int PLAYER_XML_PrintError(char *msg);

static STATUS PLAYER_XML_SysXMLInit(void);

static STATUS PLAYER_XML_SysContextCreate(void);


STATUS PLAYER_UpdateServerInformation(SYSTEMUTIL_XML_NodeList_t element, ULONG node_index,
                                                uint32_t *server_index,
                                                PLAYER_SERVER_INFOLIST *server_info_list);

void Player_GetElementValue(SYSTEMUTIL_XML_NodeList_t l_elements,
                                    uint32_t node_index, char *field_name, UBYTE *value);

STATUS PLAYER_UpdateServerInfoList(SYSTEMUTIL_XML_NodeList_t l_elements,
                                            ULONG service_grp_id,
                                            PLAYER_SERVER_INFOLIST *server_info_list);

BOOLEAN PLAYER_IsServerFound(UBYTE *serverIdList, ULONG serverId);


static CreatePlayerContextHdlrs f_player_context_handlers[] =
{
    PLAYER_XML_SysXMLInit,
    PLAYER_XML_SysContextCreate,
    NULL
};


/************************ Browse Function Definitions ************************/

/*******************************************************************************
 *
 *  Function Name : PLAYER_XML_MemoryFree
 *
 *******************************************************************************/
/*!
 *  \brief    : This function frees the memory allocated for Systemutil_xml.
 *
 *  \param[in]: void *: Memory pointer whose pointing memory to be freed.
 *
 *  \return   :
 *              free the xml_memory
 *
 *******************************************************************************/
static SYSTEM_STATUS PLAYER_XML_MemoryFree(void *ptr)
{
    PseudoFree(ptr);
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : PLAYER_XML_AllocMemory
 *
 *******************************************************************************/
/*!
 *  \brief    : This function allocate the memory for Systemutil_xml.
 *
 *  \param[in]: : Number of memory bytes to be allocated.
 *
 *  \return   :
 *              void* : start address for newly allocated block.
 *              NULL  : if the block could not be allocated.
 *******************************************************************************/
static void* PLAYER_XML_AllocMemory(uint32_t size)
{
    return PseudoMalloc(size);
}

/*******************************************************************************
 *
 *  Function Name : PLAYER_XML_PrintMsg
 *
 *******************************************************************************/
/*!
 *  \brief    : This function prints the message from Systemutil_xml.
 *
 *  \param[in]: const char*: Pointer to the message to be printed
 *
 *  \return   : int : Number bytes printed
 *              [Note: Currently this return is not supported. Always returns zero]
 *******************************************************************************/
static int PLAYER_XML_PrintMsg(char *msg)
{
  /*  PLAYER_LOG_DECLARE_FUNCTION("PLAYER_XML_PrintMsg");

    PLAYER_LOG_LOW_REPORT((PLAYER_TRACE_INFO_LOW_REPORT,"%s",msg));
    msg = msg; To avoid PC Lint warnings*/
    return 0;
}


/*******************************************************************************
 *
 *  Function Name : PLAYER_XML_PrintError
 *
 *******************************************************************************/
/*!
 *  \brief    : This function prints the error message from Systemutil_xml.
 *
 *  \param[in]: const char*: Pointer to the message to be printed
 *
 *  \return   : int : Number bytes printed
 *              [Note: Currently this return is not supported. Always returns zero]
 *******************************************************************************/
static int PLAYER_XML_PrintError(char *msg)
{/*
    PLAYER_LOG_DECLARE_FUNCTION("PLAYER_XML_PrintError");

    PLAYER_LOG_WARNING((NAV_TRACE_INFO_WARNING,"%s",msg));
    msg = msg; To avoid PC Lint warnings*/
    return 0;
}



/******************************************************************************
*
*  Function Name : PLAYER_XML_SysXMLInit
*
******************************************************************************/
/*!
*  \brief     This function is used to allocate memory pool for system util and
*             for creating context for systemutil_xml .
*
*  \param[in]: None
*
*  \return    STATUS:
*                  - OK - If succesful with the creation of context.
*                  - NOT_OK - If context creation failed.
*
******************************************************************************/
static STATUS PLAYER_XML_SysXMLInit(void)
{

    STATUS status = OK;

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
        status = NOT_OK;

    return status;
}


/******************************************************************************
*
*  Function Name : PLAYER_XML_SysContextCreate
*
******************************************************************************/
/*!
*  \brief     This function is used to allocate memory pool for system util and
*             for creating context for systemutil_xml .
*
*  \param[in]: None
*
*  \return    STATUS:
*                  - OK - If succesful with the creation of context.
*                  - NOT_OK - If context creation failed.
*
******************************************************************************/
static STATUS PLAYER_XML_SysContextCreate(void)
{

    STATUS status = OK;

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_player_xml_context, PLAYER_XML_AllocMemory,
                                                             PLAYER_XML_MemoryFree, PLAYER_XML_PrintMsg,
                                                             PLAYER_XML_PrintError))
    {
        (void)SYSTEMUTIL_XML_Term();
        status = NOT_OK;
    }

    return status;

}

/******************************************************************************
*
*  Function Name : PLAYER_XML_CreateContext
*
******************************************************************************/
/*!
*  \brief     This function is used to allocate memory pool for system util and
*             for creating context for systemutil_xml .
*
*  \param[in]: None
*
*  \return    STATUS:
*                  - OK - If succesful with the creation of context.
*                  - NOT_OK - If context creation failed.
*
******************************************************************************/
STATUS PLAYER_XML_CreateContext(void)
{
    STATUS status = OK;
    UBYTE l_index = 0;

    while((f_player_context_handlers[l_index] != NULL) && (OK == status))
    {
        status = f_player_context_handlers[l_index]();
        l_index++;
    }

    return status;
}




void Player_GetElementValue(SYSTEMUTIL_XML_NodeList_t l_elements,
                                    uint32_t node_index, char *field_name, UBYTE *value)
{

    SYSTEMUTIL_XML_Node_t tag_node;
    SYSTEMUTIL_XML_NodeList_t list_elements = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    UBYTE num_node;
    const DOMString temp_node;

  do{
        tag_node = SYSTEMUTIL_XML_NodeList_item(l_elements, node_index);
        if (!tag_node)
          break;

        list_elements = SYSTEMUTIL_XML_Element_getElementsByTagName(
                               (SYSTEMUTIL_XML_Element_t)tag_node, (const DOMString)field_name);

        if (SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE != list_elements)
        {
            num_node = SYSTEMUTIL_XML_NodeList_length(list_elements);

            if (!num_node)
                break;

            tag_node = SYSTEMUTIL_XML_NodeList_item(list_elements, 0);

            if (!tag_node)
                break;

            textNode = SYSTEMUTIL_XML_Node_getFirstChild(tag_node);

            if (!textNode)
                break;

            temp_node = SYSTEMUTIL_XML_Node_getNodeValue((SYSTEMUTIL_XML_Node_t)textNode);

            if (temp_node)
                strncpy((char *)value,(const char*)temp_node,PLAYER_MAX_VALUE_STR_LEN);

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Player_GetElementValue",
                                "FAILED !!! "));
        }


    }while(FALSE);

    if(NULL != list_elements)
        SYSTEMUTIL_XML_NodeList_free(list_elements);
}

STATUS PLAYER_UpdateServerInformation(SYSTEMUTIL_XML_NodeList_t element, ULONG node_index,
                                                uint32_t *server_index,
                                                PLAYER_SERVER_INFOLIST *server_info_list)
{

    STATUS                      xml_status = NOT_OK;
    UBYTE                        value_sting[PLAYER_MAX_VALUE_STR_LEN] = {0};
    USHORT                      load = 0;
    char                         **tag_list = g_tag_list;
    PLAYER_SERVER_INFO          *server_info =
                                &(server_info_list->server_info_l[*server_index]);

    memset(server_info,0,sizeof(PLAYER_SERVER_INFO));
    Player_GetElementValue(element, node_index, tag_list[LOAD], value_sting);

    if (!*value_sting)
        return xml_status;
    load = atoi ((const char*)value_sting);

    if (load <= MAX_SERVER_LOAD)
    {
        server_info->load = load;
        Player_GetElementValue(element, node_index, tag_list[IP_ADDR], value_sting);

        strncpy (server_info->ip, (const char*)value_sting, IPV4_ADDRESS_STRING_LENGTH);

        Player_GetElementValue(element, node_index, tag_list[PORT], value_sting);

        server_info->port = atoi((const char*)value_sting);

        (*server_index)++;
         xml_status = OK;
    }

    return xml_status;
}

BOOLEAN PLAYER_IsServerFound(UBYTE *serverIdList, ULONG serverId)
{
    char *temp_grpId_list = (char *)serverIdList;
    USHORT flag = FALSE;

    while(temp_grpId_list != NULL)
    {
        if (serverId ==  atoi((const char*)temp_grpId_list) )
        {
            flag = TRUE;
            break;
        }

        temp_grpId_list = strstr((char*)temp_grpId_list, ",");
        if(temp_grpId_list)
            temp_grpId_list = temp_grpId_list + 1;
    }

    return flag;
}

STATUS PLAYER_UpdateServerInfoList(SYSTEMUTIL_XML_NodeList_t l_elements,
                                            ULONG service_grp_id,
                                            PLAYER_SERVER_INFOLIST *server_info_list)
{
    uint32_t    node_index;
    uint32_t    server_index =0;
    uint32_t    number_of_servers = 0;
    char        **tag_list = g_tag_list;
    UBYTE       server_groupid_list[PLAYER_MAX_VALUE_STR_LEN] = {0};
    STATUS      xml_status = NOT_OK;

    number_of_servers = SYSTEMUTIL_XML_NodeList_length(l_elements);


    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLAYER_UpdateServerInfoList",
                            "number_of_servers = [%d] ",number_of_servers));

    for (node_index = 0; node_index < number_of_servers; node_index++)
    {

        Player_GetElementValue(l_elements, node_index, tag_list[NODEGROUP], server_groupid_list);

        if (server_groupid_list != NULL)
        {
            if (PLAYER_IsServerFound(server_groupid_list, service_grp_id))
            {

                xml_status = PLAYER_UpdateServerInformation(l_elements, node_index,
                                                        &server_index, server_info_list);
            }
        }
    }
    server_info_list->no_of_server = server_index;
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLAYER_UpdateServerInfoList",
                "Final valid  num of servers = [%d] ",server_info_list->no_of_server));
    return xml_status;
}
/*Extraction not as exactly according to document , needs to be taken care once
   it becomes clear.

*/


STATUS ExtractVODServerIP(MEMORY_OBJECT *mem_block, ULONG service_grp_id,PLAYER_SERVER_IP* server_list)
{
    SYSTEM_STATUS               status = NOT_OK;
    SYSTEMUTIL_XML_Document_t   doc = NULL;
    SYSTEMUTIL_XML_NodeList_t   l_elements = NULL;
    PLAYER_SERVER_INFOLIST      server_info_list;
    char                        **tag_list = g_tag_list;
    const UBYTE *buffer = (const UBYTE*)mem_block->ptr;

    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractVODServerIP","Called"));



    status = SYSTEMUTIL_XML_ParseBuffer(buffer, &doc, f_player_xml_context);

    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SYSTEMUTIL_XML_ParseBuffer","Status = [%x]",status));

    ReleaseMemory(mem_block);
    ResetMemoryObject(mem_block);

    if(SYSTEMUTIL_STATUS_OK == status)
    {
         /* Get Server element */
        l_elements = SYSTEMUTIL_XML_Document_getElementsByTagName(doc, (const DOMString)tag_list[SERVER]);

        if (SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE != l_elements)
        {
            status = PLAYER_UpdateServerInfoList(l_elements,
                                             service_grp_id, &server_info_list);
            PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PLAYER_UpdateServerInfoList","Status = [%x]",status));
        }
        else
        {
             PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SYSTEMUTIL_XML_Document_getElementsByTagName",
                            "FAILED in getting Server node!!! "));

        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SYSTEMUTIL_XML_ParseBuffer",
                            "FAILED !!! "));
    }

    if(l_elements)
        SYSTEMUTIL_XML_NodeList_free( l_elements );

    if(doc)
        SYSTEMUTIL_XML_Document_free(doc);

    if(status == OK)
    {
        status = GetIpAddrofServer(&server_info_list,server_list);
    }

    return status;
}



#endif

