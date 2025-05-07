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
*  Project Name        :  VOD over IP
*  Task/Module Name    :  PLAYER
*  File Name           :  srm.c
*  Author              :  Alex J
*  Originated          :  April 29, 2006
*
*  Description         :  SRM Communication Module
*                         The VOD session establishment is done by communicating
*                         with the SRM. All taskes relevant to the SRM are
*                         performed here.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   natarajanb  $$Date:   Apr 25 2007 12:53:30  $
*
******************************************************************************/
#include <stdio.h>
#ifdef SRM_USED
/* Standard includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdiipstr.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "svmevent.h"
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "v_ip.h"
#include "pfm.h"
#include "bb_if.h"
#include "coredbg.h"
#include "dvb.h"
#include "ca_core.h"
#include "socket.h"
#include "provmgr.h"
#include "oct_nq.h"
#include "ofs.h"
#include "vcal.h"
#include "cmi_cmm.h"
#include "enqutils.h"


/* Defines */
#define MAX_TICKET_STR_LEN      (512)
#define MAX_SRM_XML_REQ_LEN     (1024)

#ifndef MAX_IPV4_ADDR_LENGTH
#define MAX_IPV4_ADDR_LENGTH (16)
#endif

/* Global Variables */
static STATUS  ofs_error_code;
static ULONG   asx_file_size;
static UBYTE   *asx_file_ptr;
static OBJ_TAG asx_file_tag;
static IP_NETWK_IFACE srm_ntwkif_config;

static PROXY_SERVER srm_proxy = {
                                    "", /* iChannel IP address */
                                    80,  /* Normal HTTP Port */
                                    7777, /* Secure port*/
                                };

STATUS GetPlayListFromSRM( UBYTE *ticket_blob, UBYTE ticket_blob_len, UBYTE *asset_id, USHORT asset_id_len, BOOLEAN use_ichannel, MEMORY_TAG *playlist_tag,
                                       ULONG *playlist_len, USHORT *player_error_code, UBYTE *extended_error_info);

/* Static functions */
static void OfsSrmCallbackFn(ULONG event, void *payload, UBYTE payload_size);
static void ConstructSRMRequest(UBYTE *ticket_assetid_stbip, UBYTE *asset_id, USHORT asset_id_len, UBYTE *stb_ip, UBYTE * ticket, USHORT *size);
static void ConstructSRMPostURL(UBYTE *srm_post_url, UBYTE *server_domain_name, USHORT port, BOOLEAN use_ichannel,
                                              UBYTE *server_root_path, USHORT *player_error_code, UBYTE *extended_error_info);

static USHORT RetrieveSRMErrorCode(UBYTE *asx_fl_ptr, ULONG asx_fl_size);
static BOOLEAN FindThirdEntryInASXFile(UBYTE *asx_fl_ptr, ULONG asx_fl_size, int *start, int *end);
static BOOLEAN PickSRMErrorString(UBYTE *buff, char start,char end,UBYTE *err_code);
static char* StringInString(const char *h, const char *n);
static void ByteToHexString(UBYTE *binary_ticket, USHORT binary_ticket_len, char *ticket_string);

extern OS_EVENT *srm_sync_sem;

/*******************************************************************************
 *
 *  Function Name : GetPlayListFromSRM
 *  Description   : Communicate with the SRM using iChannel as proxy as
 *                  specified in the parameter and return the playlist
 *                  file. A HTTP POST of a XML buffer which contains the
 *                  asset id, ticket and STB IP to the SRM returns the
 *                  playlist file in ASX file format.
 *
 *  Parameters    : ticket_blob & ticket_len - Ticket.
 *                  asset_id - Asset ID & the length.
 *                  use_ichannel - iChannel usage flag
 *                  playlist & playlist_len - Buffer to store the playlist
 *                        - Memory allocated here - to be freed by caller.
 *
 *
 *  Changes       : playlist_error_code - IP Player Error Code.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetPlayListFromSRM( UBYTE *ticket_blob,
                           UBYTE ticket_blob_len,
                           UBYTE *asset_id,
                           USHORT asset_id_len,
                           BOOLEAN use_ichannel,
                           MEMORY_TAG *playlist_tag,
                           ULONG *playlist_len,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info)
{
    UBYTE stb_ip_addr[MAX_IPV4_ADDR_LENGTH] = {0};
    UBYTE srm_post_url[MAX_SERV_STR_LEN + MAX_PARAM_STR_LEN] = {0};
    UBYTE ticket_assetid_stbip[MAX_SRM_XML_REQ_LEN] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?> \
        <!DOCTYPE Session SYSTEM \"srm-1.dtd\"> \
        <Session> \
        <AssetID>";
    static UBYTE ticket_string[MAX_TICKET_STR_LEN] = {0}, err = 0;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION serv_info = {{0}};
    OCT_SERVER_INFO_LIST serv_list = {0};
    UBYTE *playlist_buffer = NULL;
    USHORT param_len = 0;
    USHORT srm_req_size = 0, srm_err_code = 0;
    STATUS status = NOT_OK;
    UBYTE indx = 0, size = 1;
    UBYTE last_used_ins = 0xFF;

    do
    {
        if((status = GetEthernetIPAddress(stb_ip_addr)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "GetEthernetIPAddress Failure ret = %d", status));
            break;
        }

        /* Convert the ticket array into a string */
        ByteToHexString(ticket_blob, ticket_blob_len, (char *)ticket_string);

        /*Construct  the request for SRM using the AssetId,STBIP, and the Ticket
            in XML format*/
        ConstructSRMRequest(ticket_assetid_stbip, asset_id, asset_id_len,
                            stb_ip_addr, ticket_string, &srm_req_size );

        if(TRUE == use_ichannel)
        {
            /* Construct Proxy server configuration */
            serv_list.oct_server_info = &serv_info;
            serv_list.index = indx;
            serv_list.size = size;
            prov_info.server_name_list = serv_list;

            if((status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)ICHANNEL_INFO, &prov_info, &last_used_ins)) != OK)
            {
                *player_error_code = IP_PLAYER_ICHANNEL_INFO_UNAVAILABLE;
                *extended_error_info = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "GetOCTServerInformation ICHANNEL_INFO Failure ret = %d", status));
                break;
            }
            strcpy((char *)srm_proxy.server_domain, (char *)prov_info.server_name_list.oct_server_info[0].server);
            srm_proxy.secure_port = atoi(prov_info.server_name_list.oct_server_info[0].port);
        }

        srm_ntwkif_config.ifType = IP_IF_ETHERNET;

        if((status = OFSConfigReturnPath(&srm_ntwkif_config, OfsSrmCallbackFn))!= OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "OFSConfigReturnPath Failure ret = %d", status));
            break;
        }

        if(TRUE == use_ichannel)
        {
            if((status = OFSConfigServer(&srm_proxy, OfsSrmCallbackFn))!= OK)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "OFSConfigServer Failure ret = %d", status));
                break;
            }
        }

        if((status = OFSMakeConnectionEx( IP_IF_ETHERNET, OfsSrmCallbackFn)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "OFSMakeConnection Failure ret = %d", status));
            break;
        }

        memset(&serv_info, 0 , sizeof(OCT_SERVER_INFORMATION));
        prov_info.server_name_list.index = 0;
        prov_info.server_name_list.size = 1;

        if((status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SRM_INFO, &prov_info, &last_used_ins)) != OK)
        {
            *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
            *extended_error_info = NOT_OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "SRM_INFO Failure ret = %d", status));
            break;
        }
        DVBSI_UpdateActiveServerInstance(last_used_ins, SRM_SERVER_PROTOCOL);

        if((param_len = strlen((char *)prov_info.server_name_list.oct_server_info[0].parameter)) > 0)
        {
            if(prov_info.server_name_list.oct_server_info[0].parameter[param_len - 1] == '/')
                prov_info.server_name_list.oct_server_info[0].parameter[param_len - 1] = '\0';
        }

        ConstructSRMPostURL(srm_post_url, prov_info.server_name_list.oct_server_info[0].server,
                            atoi(prov_info.server_name_list.oct_server_info[0].port), use_ichannel,
                            (UBYTE *)prov_info.server_name_list.oct_server_info[0].parameter,
                             player_error_code, extended_error_info);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "SRM POST URL => %s", srm_post_url));

        if((status = OFSPost((const UBYTE *)srm_post_url, srm_req_size, (const UBYTE*)ticket_assetid_stbip, &asx_file_tag, OfsSrmCallbackFn))!= OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "OFSPost Failure ret = %d", status));
            break;
        }

        OSSemPend((OS_EVENT*)srm_sync_sem, (USHORT)0, (UBYTE*)&err);

        if((status = CMIMemoryRequest(playlist_tag, NO_DISCARD, asx_file_size + 1)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "CMIMemoryRequest Failure ret = %d", status));
            break;
        }

        if((status = CMIMemoryLock(*playlist_tag, (void **)&playlist_buffer)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "CMIMemoryLock Failure ret = %d", status));
            break;
        }
        memset(playlist_buffer, 0, asx_file_size + 1);

    }while(FALSE);

    /* All SRM error conditions checked here */
    if((status != OK) ||
       (ofs_error_code != OK) ||
       ((srm_err_code = RetrieveSRMErrorCode(asx_file_ptr, asx_file_size)) != OK ) ||
       (playlist_tag == NULL))
    {
        /* OFS Connect failed */
        if(status != OK)
        {
          *player_error_code = IP_PLAYER_INTERN_ERROR;
          *extended_error_info = NOT_OK;
        }
        /* HTTP Request posted - but no response i.e OBJECT_NOT_ACQUIRED */
        else if(ofs_error_code != OK)
        {
          *player_error_code = IP_PLAYER_SRM_NOT_AVAILABLE;
          *extended_error_info = ofs_error_code;
          if(TRUE == use_ichannel)
          {
              if(ofs_error_code == ERR_OFS_DNS_NAME_RESOLVE_ERROR)
              {
                  *player_error_code = IP_PLAYER_ICHANNEL_NAME_RESOLUTION_FAILED;
              }
              else if(ofs_error_code == ERR_OFS_SOCKET_CONNECTION_ERROR)
              {
                  *player_error_code = IP_PLAYER_ICHANNEL_CONNECT_ERROR;
              }
          }
          OFSClose(asx_file_tag);
          ofs_error_code = 0;
        }
        /* SRM sent a XML error response */
        else if(srm_err_code != OK)
        {
          *player_error_code = IP_PLAYER_SRM_ERROR;
          *extended_error_info = srm_err_code;
          OFSClose(asx_file_tag);
        }
        /* Failed to allocate memory for playlist ASX file */
        else if(playlist_tag == NULL)
        {
          *player_error_code = IP_PLAYER_MEMORY_ERROR;
          *extended_error_info = NOT_OK;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayListFromSRM", "ERROR !!! Player Error = %d Ext. Err = %d",
                                                                                     *player_error_code,
                                                                                     *extended_error_info));

        OFSCloseConnection(OfsSrmCallbackFn);

        *playlist_len = 0;

        CMIMemoryUnlock(*playlist_tag);

        status = NOT_OK;
    }
    else
    {
        memcpy((void *)playlist_buffer, (void *)asx_file_ptr, (size_t)asx_file_size);
        *playlist_len = asx_file_size + 1;


        CMIMemoryUnlock(*playlist_tag);

        OFSCloseConnection(OfsSrmCallbackFn);
        OFSClose(asx_file_tag);
    }

    return status;
}

/*******************************************************************************
 *  Function Name   : OfsSrmCallbackFn
 *  Description     : This callback function will handle the events raised by the OFS module while
 *                    communicating with the SRM server.
 *
 *  Parameters      :
 *  Changes         :
 *  Returns         : void
 *
 ******************************************************************************/
static void OfsSrmCallbackFn(ULONG event, void *payload, UBYTE payload_size)
{
    payload_size = payload_size;
    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
            {
                PL_OFS_OBJECT_ACQUIRED *asx_obj_pl;
                asx_obj_pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
                if(asx_obj_pl->object_tag == asx_file_tag)
                {
                    asx_file_size = asx_obj_pl->object_size;
                    asx_file_ptr = asx_obj_pl->obj_ptr;
                    OSSemPost((OS_EVENT*)srm_sync_sem);
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsSrmCallbackFn", "OFS Object Acquired"));
                }
            }
        break;
        case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
                PL_OFS_OBJECT_NOT_ACQUIRED *asx_obj_pl;
                asx_obj_pl = (PL_OFS_OBJECT_NOT_ACQUIRED*)payload;
                ofs_error_code = asx_obj_pl->status;
                OSSemPost((OS_EVENT*)srm_sync_sem);
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsSrmCallbackFn", "OFS Object Not Acquired Error = %d", ofs_error_code));
            }
        break;
        case EV_OFS_SERVER_CONFIG_STATUS:
        {
            PL_OFS_SERVER_CONFIG_STATUS *pl_srm_cfg;
            pl_srm_cfg = (PL_OFS_SERVER_CONFIG_STATUS *)payload;

            if(pl_srm_cfg->server_status == SERVER_CONFIGURED)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsSrmCallbackFn", "iChannel set as proxy successfully"));
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsSrmCallbackFn", "ERROR !! Failed to set iChannel as Proxy"));
            }
        }
        break;
        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : ConstructSRMRequest
 *  Description   : Constructs the SRM post URL.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ConstructSRMPostURL(UBYTE *srm_post_url,
                                UBYTE *server_domain_name,
                                USHORT port,
                                BOOLEAN use_ichannel,
                                UBYTE *server_root_path,
                                USHORT *player_error_code,
                                UBYTE *extended_error_info)
{
    char *p_str = NULL;
    char string_port[10] = {0};
    PFHOSTENT  host_entry = NULL;
    struct in_addr in = {0};

    /* Assign a pointer to the return URL buffer */
    p_str = (char *)srm_post_url;
    *p_str = '\0';

    if(TRUE == use_ichannel)
    {
        strcat((char *)p_str, "https://");
    }
    else
    {
        strcat((char *)p_str, "http://");
    }

    /* Convert the domain name into dotted decimal notation */
    host_entry = gethostbyname((PFCHAR)server_domain_name);

    if(NULL != host_entry)
    {
        in.s_addr = host_entry->ip_addr.s_un.s_addr;
    }
    else
    {
        *player_error_code = IP_PLAYER_SRM_NAME_RESOLUTION_FAILED;
        *extended_error_info = NOT_OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConstructSRMPostURL", "host_entry = NULL"));
    }

    strcat(p_str, ((char *)inet_ntoa(in)));

    /* Append the SRM communication port */
    strcat(p_str, ":");
    sprintf(string_port, "%d", port);
    strcat(p_str, string_port);

    /* Append the path - here this is the file to which the post needs to be done */
    strcat(p_str, (char *)server_root_path);

    return;
}

/*******************************************************************************
 *
 *  Function Name : ConstructSRMRequest
 *  Description   : Creates the XML request to be sent to the SRM.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ConstructSRMRequest(UBYTE *ticket_assetid_stbip, UBYTE *asset_id, USHORT asset_id_len, UBYTE *stb_ip, UBYTE * ticket, USHORT *size)
{
    USHORT i;
    UBYTE srm_req_str1[] = "</AssetID> <STBIP>";
    UBYTE srm_req_str2[] = "</STBIP> <Ticket>";
    UBYTE srm_req_str3[] = "</Ticket> </Session>";

    /*Construct  the request for SRM using the AssetId,STBIP, and the Ticket
        in XML format*/
    *size = strlen((char*)ticket_assetid_stbip);

    for(i=0;i<asset_id_len;i++)
    {
        ticket_assetid_stbip[(*size)++] = asset_id[i];
    }


    strcpy((char*)&ticket_assetid_stbip[*size],(const char*)srm_req_str1);
    *size = *size + strlen((char*)srm_req_str1);

    /*Ip address*/
    strcpy((char *)&ticket_assetid_stbip[*size],(const char*)stb_ip);
    *size = *size + strlen((char*)stb_ip);
    strcpy((char*)&ticket_assetid_stbip[*size],(const char*)srm_req_str2);

    *size = *size + strlen((char*)srm_req_str2);

    /*Ticket*/
    for(i = 0; i < strlen((char*)ticket); i++)
    {
        ticket_assetid_stbip[(*size)++] = ticket[i];
    }

    strcpy((char*)&ticket_assetid_stbip[*size],(const char*)srm_req_str3);

    /* Update the size pointer */
    *size = *size + strlen((char*)srm_req_str3);

}

/*******************************************************************************
 *
 *  Function Name : ByteToHexString
 *  Description   : Converts an array of bytes to string.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ByteToHexString(UBYTE *byte_arr_ticket, USHORT byte_arr_ticket_len, char *ticket_string)
{
    int i, j = 0;

    for(i = 0; i < byte_arr_ticket_len; i++)
    {
        sprintf(&ticket_string[j],"%02x", byte_arr_ticket[i]);
        j = j + 2;
    }
}

/*******************************************************************************
 *
 *  Function Name : RetrieveSRMErrorCode
 *  Description   : Retrieves the SRM error code from the ASX file returned by SRM
 *                  in case of an error.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : The error code embedded in the ASX file.
 *
 ******************************************************************************/
static USHORT RetrieveSRMErrorCode(UBYTE *asx_fl_ptr, ULONG asx_fl_size)
{
    int start;
    int end;
    unsigned char temp = 0;
    unsigned char str1[] = "Error";
    unsigned char str2[] = "code";
    unsigned char err_string[20] = {0};
    USHORT err_code = OK;

    if(FindThirdEntryInASXFile(asx_fl_ptr, asx_fl_size,&start,&end) == (BOOLEAN)1)
    {
        temp  = asx_fl_ptr[end+1];
        asx_fl_ptr[end+1]= '\0';

        if(StringInString((const char *)&asx_fl_ptr[start],(const char*)str1 )!= NULL)
        {
            if(StringInString((const char*)&asx_fl_ptr[start],(const char*)str2 )!= NULL)
            {
                PickSRMErrorString(&asx_fl_ptr[start],'"','"',err_string);
                err_code = atoi((char *)err_string);

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveSRMErrorCode ", "%s",&asx_fl_ptr[start]));
            }
            else
            {
                asx_fl_ptr[end+1] = temp;
                return err_code;

            }
        }
        else
        {
            asx_fl_ptr[end+1] = temp;
            return err_code;
        }

    }
    asx_fl_ptr[end+1] = temp;
    return err_code;
}

/*******************************************************************************
 *
 *  Function Name : FindThirdEntryInASXFile
 *  Description   :
 *
 *  Parameters    : asx_fl_ptr - Pointer to the ASX file.
 *                  asx_fl_size - ASX file size.
 *
 *  Changes       :
 *  Returns       : TRUE or FALSE.
 *
 ******************************************************************************/
static BOOLEAN FindThirdEntryInASXFile(UBYTE *asx_fl_ptr, ULONG asx_fl_size, int *start, int *end)
{
    ULONG i;
    unsigned char count = 0;

    for(i = 0;i < asx_fl_size;i++)
    {
        if( asx_fl_ptr[i] == '<')
        {
            *start = (int)i;
        }
        if( asx_fl_ptr[i] == '>')
        {
            count++;
            if(count == 3)
            {
                *end = (int)i;
                return TRUE;
            }

        }

    }

    return FALSE;
}

/*******************************************************************************
 *
 *  Function Name : PickSRMErrorString
 *  Description   : Picks the SRM error string.
 *
 ******************************************************************************/
static BOOLEAN PickSRMErrorString(UBYTE *buff, char start, char end, UBYTE *err_code)
{
    int i = 0,j = 0;

    while(buff[i] != start )
    {
        if(buff[i] == '\0')
        {
            return FALSE;
        }
        i++;
    }

    i++;

    while(buff[i] != end)
    {
        if(buff[i] == '\0')
        {
            return FALSE;
        }
        err_code[j] = buff[i];
        j++;
        i++;
    }

    err_code[j] = '\0';

    return TRUE;
}

/*******************************************************************************
 *
 *  Function Name : StringInString
 *  Description   : Finds first occurrence of a string within another, case
 *                  insensitive.
 *
 ******************************************************************************/
static char *StringInString(const char *src_string, const char *search_string)
{
    char    fast, *ret;

    if(!*search_string)
        return((char *)src_string);

    fast = tolower(*search_string);

    for(; *src_string; src_string++)
    {
        while(tolower(*src_string) != fast)
        {
            if(!*src_string)
                return(0);
            src_string++;
        }

        ret = (char *)src_string;

        do
        {
            src_string++;
            search_string++;
            if(!*search_string)
                return(ret);
        } while(tolower(*src_string) == tolower(*search_string));
    }

    return(0);
}

#endif  /* SRM_USED */

