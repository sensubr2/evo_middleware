
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "cmi_cmm.h"

#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_sgw.h"
#include "http_resp_internal.h"


#ifdef HTTP_SGW_USED

static const AUTHENTICATE_ATTRIBUTE f_authenticate_attr_list[] =
{
   { ALGORITHM,         "algorithm"        },
   { REALM,             "realm"            },
   { NONCE,             "nonce"            },
   { OPAQUE,            "opaque"           },
   { AUTH_ATTR_NONE,    NULL               }
};

extern HTTP_CONNECTION *GetHttpConnectionByClientId(HTTPFNCLBK client_id);

/****************************************************************************
 *
 *  Function Name : RequestNewCookieStruct
 *  Description   : This function allocates new database entry and populates
 *                  with given input parameters.
 *
 *  Context       : Called in the context of HTTP task
 *
 *  Input Params  : mem_tag - pointer to which this entry should be added
 *                  server_addr - Server from which response is received
 *                  name_value_tag - cookie memory tag
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK - 
 *                  NOT_OK - 
 *
 ******************************************************************************/
STATUS RequestNewCookieStruct(MEMORY_TAG *mem_tag,
        ADDR_OBJECT*server_addr,
        MEMORY_TAG cookie_tag)
{
    COOKIE_INFO *server_cookie;
    STATUS status = NOT_OK;

    if(OK == CMIMemoryRequest(mem_tag, NO_DISCARD, sizeof(COOKIE_INFO)))
    {
        if(OK == CMIMemoryLock(*mem_tag, (void **)&server_cookie))
        {
            server_cookie->cookie_in_use          = TRUE;      
            server_cookie->cookie_tag             = cookie_tag;
            server_cookie->next_server_cookie_tag = NULL;
            server_cookie->server_addr.port       = server_addr->port;
            strcpy(server_cookie->server_addr.ip_addr,server_addr->ip_addr);

            HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "RequestNewCookieStruct",
                        "Adding the new cookie to the DB"));

            status = OK;
            CMIMemoryUnlock(*mem_tag);
        }
        else
        {
            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "RequestNewCookieStruct",
                        "CMI Memory lock failed"));
            CMIMemoryRelease(*mem_tag);
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "RequestNewCookieStruct",
                    "CMI Memory request failed"));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : HTTUpdateCookieDatabase
 *  Description   : This function maintains list of cookies based on client
 *                  and server from which response is received.
 *                  It updates the existing cookie if already a cookie available
 *                  for given input set. If not it adds the new entry to db.
 *
 *  Context       : Called in the context of HTTP task
 *
 *  Input Params  : client_id - Client to which this response belongs
 *                  server_addr - Server from which response is received
 *                  name_value_tag - cookie memory tag
 *  Note          : Input parameters shouldn't be NULL
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK - if updation/new entry addition succeeds
 *                  NOT_OK - otherwise
 *
 ******************************************************************************/
STATUS HTTUpdateCookieDatabase(HTTPFNCLBK client_id,
        ADDR_OBJECT*server_addr,
        MEMORY_TAG cookie_tag)
{
    STATUS status = NOT_OK;
    HTTP_CONNECTION *http_conn;
    COOKIE_INFO *server_cookie;
    BOOLEAN entry_found = FALSE;
    MEMORY_TAG mem_tag;
    MEMORY_TAG *update_ptr;

    http_conn = GetHttpConnectionByClientId(client_id);

    if(NULL != http_conn)
    {
        mem_tag = http_conn->server_cookie_tag;
        update_ptr = &(http_conn->server_cookie_tag);

        while(NULL != mem_tag)
        {
            if(OK == CMIMemoryLock(mem_tag, (void **)&server_cookie))
            {
                if((server_cookie->cookie_in_use == TRUE) &&
                        ( 0 == (strcmp(server_cookie->server_addr.ip_addr,server_addr->ip_addr))) &&
                        (server_cookie->server_addr.port == server_addr->port))
                {
                    /* remove the old, update with new cookie */
                    CMIMemoryRelease(&server_cookie->cookie_tag);
                    server_cookie->cookie_tag = cookie_tag;

                    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "HTTUpdateCookieDatabase",
                                "Updating the existing cookie tag[%p] cookie_tag[%p]",server_cookie->cookie_tag,cookie_tag));

                    entry_found = TRUE;
                    status = OK;
                    break;
                }
                else
                {        
                    CMIMemoryUnlock(mem_tag);
                    mem_tag = server_cookie->next_server_cookie_tag;
                    update_ptr = &(server_cookie->next_server_cookie_tag);
                }
            }
            else
            {
                HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "HTTUpdateCookieDatabase",
                            "CMI Memory lock failed"));
                break;
            }
        }

        if(FALSE == entry_found)
        {
            if((status = RequestNewCookieStruct(update_ptr, server_addr, cookie_tag)) != OK)
            {
                HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "HTTUpdateCookieDatabase",
                            "Failed to add the cookie"));
            }
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTUpdateCookieDatabase",
                    "ERROR - Invalid client_id passed"));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : HTTGetServerCookie
 *  Description   : This function checks whether any cookie is available for
 *                  given server and client.
 *
 *  Context       : Called in the context of HTTP task.
 *
 *  Input Params  : client_id - Client that is making the request
 *                  server_addr - Server to which request is being made
 *
 *  Output Params : name_value_tag - cookie memory tag
 *  Changes       :
 *  Returns       : OK - when cookie available for given inputs.
 *                  NOT_OK - otherwise
 *
 ******************************************************************************/
STATUS HTTGetServerCookie(HTTPFNCLBK  client_id,
        ADDR_OBJECT *server_addr,
        MEMORY_TAG  *cookie_tag)
{
    STATUS status = NOT_OK;
    HTTP_CONNECTION *http_conn;
    COOKIE_INFO *server_cookie;
    MEMORY_TAG mem_tag;
    char *ptr;

    *cookie_tag = NULL;

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "HTTGetServerCookie",
                "Entry"));

    http_conn = GetHttpConnectionByClientId(client_id);
    if(NULL != http_conn)
    {
        mem_tag = http_conn->server_cookie_tag;

        while(NULL != mem_tag)
        {
            if(OK == CMIMemoryLock(mem_tag, (void **)&server_cookie))
            {
                if((server_cookie->cookie_in_use == TRUE) &&
                        ( 0 == (strcmp(server_cookie->server_addr.ip_addr,server_addr->ip_addr))) &&
                        (server_cookie->server_addr.port == server_addr->port))
                {
                    *cookie_tag = server_cookie->cookie_tag;
                    status = OK;

                    CMIMemoryLock(*cookie_tag, (void **)&ptr);                      


                    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "HTTGetServerCookie",
                                "Found the cookie entry from given params"));
                    break;
                }
                else
                {
                    CMIMemoryUnlock(mem_tag);
                    mem_tag = server_cookie->next_server_cookie_tag;
                }
            }
            else
            {
                /* if we can't access one, we can access NONE!! */
                HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "HTTGetServerCookie",
                            "CMI Memory lock failed"));
                break;
            }
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTGetServerCookie",
                    "ERROR - Invalid client_id passed"));
    }
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "HTTGetServerCookie",
                "Exit"));

    return status;
}

/****************************************************************************
*
*  Function Name:  ReadCookie   
*  Description   :    read cookie info from the http response, and keep it in HTTP_RESPONSE_HEADER.
*  Parameters    :
*  Returns       :     READSTATUS.
*    
*****************************************************************************/

READSTATUS ReadCookie(HEADER_BUFFER_OBJECT*buffer, HTTP_RESPONSE_HEADER *header_response)
{   
    READSTATUS      rd_status = HEADER_FINISHED;
    COOKIE_OBJECT   *cookie = &header_response->cookie;

    cookie->size = MAX_COOKIE_CRUMB_LENGTH;

    if(OK == RequestMemory(cookie))
    {
        rd_status = ReadHeaderInformation (buffer, (char *)cookie->ptr, cookie->size);

    }

    return rd_status;
}




/******************************************************************************
 *
 *  Function Name : ReadAuthenticateTokenValue
 *  Description   : Reads HTTP authenticate header attributes and convert it to enum
 authenitcate attribute from target attribute list provided.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : p_session    SOCKET_SESSION pointer
 *                  p_attrList   pointer to authenticate attr list
 *
 *  Output Params : p_ret_attr  - authenticate attribute
 *
 *  Changes       : NONE
 *  Returns       : READ_FAILURE
 *                  HEADER_FINISHED
 *                  HEADER_UNFINISHED
 *
 ******************************************************************************/

READSTATUS ReadAuthenticateAttr(HEADER_BUFFER_OBJECT *buffer,
        const AUTHENTICATE_ATTRIBUTE *p_attrList,
        AUTHENTICATE_ATTRIBUTE_TYPE *p_ret_attr)
{
    READSTATUS rd_status        = HEADER_UNFINISHED;
    BOOLEAN    b_stopProcessing = FALSE;
    BOOLEAN    b_no_text        = TRUE;
    BOOLEAN    b_end_line       = FALSE;
    UBYTE       rx_data;
    UBYTE      m_char_count     = 0;
    UBYTE      indx            = 0;
    char      *p_target_attr;

    *p_ret_attr = AUTH_ATTR_NOT_IN_LIST;    /* token not on target token list */
    p_target_attr = p_attrList[indx].authAttrText;

    /* loop until matching token found, target token list exhausted, headers section ended or error */
    while (!b_stopProcessing)
    {
        if (ReadChar(buffer, &rx_data) != OK)
        {
            rd_status = READ_FAILURE;
            b_stopProcessing = TRUE;
        }
        else /* one char read successfully */
        {

            if (rx_data == CARRIAGE_RETURN)
            {
                /* Ignore <CR>, there will be a <LF> next */
            }
            else if (rx_data == LINE_FEED)
            {
                /* assume end of headers section - empty line (CRLF) only*/
                if (b_no_text)
                {
                    *p_ret_attr = AUTH_HEADER_SECTION_END;
                    rd_status = HEADER_FINISHED;
                    b_stopProcessing = TRUE;
                }
                else if (b_end_line)
                {
                    UnGetChar(buffer);  /* put back last char read */
                    /* assume matching token found */
                    if (*p_target_attr == '\0')
                    {
                        *p_ret_attr = p_attrList[indx].authAttrType;  /* confirm token matched */
                    }
                    rd_status = HEADER_FINISHED;/* header end confirmed */
                    b_stopProcessing = TRUE;
                }
                else
                {
                    b_end_line = TRUE;
                }
            }
            else if (rx_data == '=')
            {
                /* assume end of token value, otherwise skip any leading space */
                if (*p_target_attr == '\0')
                {
                    b_stopProcessing = TRUE;  /* end of token confirm */
                    *p_ret_attr = p_attrList[indx].authAttrType;  /* confirm token matched */

                }
                else
                {
                    b_end_line = FALSE;
                }
            }
            else  /* other chars */
            {
                /* check for end of header */
                if (b_end_line)
                {
                    UnGetChar(buffer);  /* put back last char read */
                    /* assume matching token found */
                    if (*p_target_attr == '\0')
                    {
                        *p_ret_attr = p_attrList[indx].authAttrType;  /* confirm token matched */
                    }
                    rd_status = HEADER_FINISHED;/* header end confirmed */
                    b_stopProcessing = TRUE;
                }
                else  /* header not ended - more token chars */
                {
                    b_no_text = FALSE;

                    /* match char read against token string on list */
                    if (!FindMatchedChar((char)tolower(rx_data), &m_char_count, (TOKEN *)p_attrList, (char **)&p_target_attr, &indx))
                    {
                        rd_status = HEADER_UNFINISHED;
                        b_stopProcessing = TRUE;  /* stop - no matching token found on list */
                    }
                }
            }
        }
    }  /* end while */
    return (rd_status);
}
/******************************************************************************
 *
 *  Function Name :ReadAuthenticateAttrValue
 *  Description   :Reads required attribute-value from the authenticate header being
 sent by SGW sever(realm, digest, opaque, nonce, algorithm )
 *  Context       :Called in the context of the HTTP Task.
 *  Input Params  :p _session - SOCKET_SESSION pointer
 *  Output Params :attr_value - attribute value read from authenticate header
 *
 *  Changes       :NONE
 *  Returns       :READSTATUS - READ_FAILURE - on failure
 READ_DONE - on success

 *  Ex: 401 UnAuthorized Response from SGW:
 WWW-Authenticate: Digest realm="default", nonce="BCF9A70D10D0FA6EB1878BF939B7E180",
 opaque="1", algorithm="NDS"
 ******************************************************************************/
READSTATUS ReadAuthenticateAttrValue(HEADER_BUFFER_OBJECT *buffer,
        UBYTE *attr_value,
        USHORT attr_value_len)
{
    BOOLEAN     b_stopReading = FALSE;
    READSTATUS  rd_status = HEADER_FINISHED;
    USHORT      i = 0;
    UBYTE        data;

    while (!b_stopReading)
    {
        if (ReadChar(buffer, &data) != OK)
        {
            rd_status = READ_FAILURE;
            b_stopReading = TRUE;
        }
        /* one char read successfully */
        else
        {
            if (data == CARRIAGE_RETURN)
            {
                /* put back last char read and stop reading */
                UnGetChar(buffer);  
                b_stopReading = TRUE;
            }
            else if (data != ';'  && data != (LINE_FEED) && data != SPACE)
            {
                if (data != '"' && data != ',')
                {
                    if(i < attr_value_len)
                    {
                        attr_value[i++] = data;
                    }
                    else
                    {
                        rd_status = READ_FAILURE;
                    }
                }
            }
            else
            {
                b_stopReading = TRUE;
            }
        }
    }/* end of while */
    return rd_status;
}

/******************************************************************************
 *
 *  Function Name :ReadAuthenticateHeaderInfo
 *  Description   :read the http authenticate header(401 response recvd from
 SGW server) 
 *  Context       :Called in the context of the HTTP Task.
 *  Input Params  :buffer - HEADER_BUFFER_OBJECT pointer
 *  attribute - HTTP_AUTH_ATTR pointer
 *
 *  Returns       :STATUS -  OK
 *                           ILLEGAL_PARAMETER
 *                           MEMORY_ERROR
 *                           NOT_OK
 *
 *  Example:
 *   401 UnAuthorized Response received from SGW:
 *   WWW-Authenticate: Digest realm="default", nonce="BCF9A70D10D0FA6EB1878BF939B7E180",
 *           opaque="1", algorithm="NDS"
 *      here we will read realm,nonce,opaque,algorithm values and keep it in HTTP_AUTH_ATTR structure
         for future use.
 
 ******************************************************************************/

READSTATUS ReadAuthenticateHeaderInfo(HEADER_BUFFER_OBJECT *buffer,HTTP_AUTH_ATTR *attribute)
{
    BOOLEAN b_AuthHeaderEnd = FALSE;
    READSTATUS rd_status = HEADER_FINISHED;
    AUTHENTICATE_ATTRIBUTE_TYPE auth_attr_type;

    while (!b_AuthHeaderEnd  && rd_status != READ_FAILURE)
    {
        rd_status = ReadAuthenticateAttr(buffer, &f_authenticate_attr_list[0], &auth_attr_type);

        if (rd_status != READ_FAILURE )
        {
            switch (auth_attr_type)
            {
                case OPAQUE:
                    rd_status = ReadAuthenticateAttrValue(buffer, attribute->opaque , sizeof(attribute->opaque));
                    break;

                case REALM:
                    rd_status = ReadAuthenticateAttrValue(buffer,  attribute->realm, sizeof(attribute->realm));
                    break;

                case NONCE:
                    rd_status = ReadAuthenticateAttrValue(buffer,  attribute->nonce, sizeof(attribute->nonce));
                    break;

                case ALGORITHM:
                    rd_status = ReadAuthenticateAttrValue(buffer,  attribute->algorithm, sizeof(attribute->algorithm));
                    break;

                case AUTH_ATTR_NOT_IN_LIST:
                    break;

                case AUTH_HEADER_SECTION_END:
                    b_AuthHeaderEnd = TRUE;
                    rd_status = HEADER_FINISHED;
                    break;

                default:
                    break;
            }
        }
    }/* end of while*/
    return rd_status;
}

/******************************************************************************
 *
 *  Function Name :ParseAuthenticateRespHeader
 *  Description   :Parses the http authenticate header(401 response recvd from
 SGW server) and read "digest" from the response.
 *  Context       :Called in the context of the HTTP Task.
 *  Input Params  :buffer - HEADER_BUFFER_OBJECT pointer
 *  attribute - HTTP_AUTH_ATTR pointer
 *
 *  Changes       :auth_head_len
 *  Returns       :STATUS -  OK
 *                           ILLEGAL_PARAMETER
 *                           MEMORY_ERROR
 *                           NOT_OK
 *
 *  Example:
 *   401 UnAuthorized Response received from SGW:
 *   WWW-Authenticate: Digest realm="default", nonce="BCF9A70D10D0FA6EB1878BF939B7E180",
 *           opaque="1", algorithm="NDS"

 *      here we will read digest and keep it in HTTP_RESPONSE_HEADER structure
         for future use.

 ******************************************************************************/
READSTATUS ParseAuthenticateRespHeader(HEADER_BUFFER_OBJECT *buffer,HTTP_RESPONSE_HEADER *header_response)
{

    READSTATUS rd_status = HEADER_FINISHED;
    HTTP_AUTH_ATTR *attribute = &header_response->auth_details.attr;

    /* skip first space to start up reading attribute value */
    buffer->curr_indx_to_buffer++;

    /* first read authorization type "Digest" from authentication header before reading
       other attribute values */
    rd_status = ReadAuthenticateAttrValue(buffer, attribute->auth_type, sizeof(attribute->auth_type));

    if(rd_status != READ_FAILURE)
        rd_status = ReadAuthenticateHeaderInfo(buffer,attribute);

    return rd_status;
}

/******************************************************************************
 *
 *  Function Name :GetCookie
 *  Description   :get the cookie which was received from the same server in 401 response message.
 *  Context       :Called in the context of the HTTP Task.
 *  Input Params  :HttpSession - HTTP_SESSION pointer
 *  Inputs - HTTP_HEADER_INPUTS pointer
 *
 *  Returns       : void
 ******************************************************************************/

void GetCookie(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs)
{
    char *mem_ptr = NULL;
    MEMORY_TAG cookie_mem_tag = NULL;

    (void)HTTGetServerCookie(HttpSession->acq_params.notify_cb,
            GetAddressFromCurrentIndex(&(HttpSession->http_socket_object)),
            &cookie_mem_tag);


    if(NULL != cookie_mem_tag)
    {
        if(OK == CMIMemoryLock(cookie_mem_tag, (void **)&mem_ptr))
        {
            HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                        "GetCookie","mem_ptr = [%s]",mem_ptr));

            memcpy(Inputs->cookie,mem_ptr,strlen(mem_ptr));
        }
    }  

}


void GetAuthenticationDetails(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs)
{
    memcpy(&(Inputs->attr),
            &(HttpSession->parsed_response.auth_details.attr),
            sizeof(HTTP_AUTH_ATTR));
}


#else

STATUS HTTUpdateCookieDatabase(HTTPFNCLBK client_id,
        ADDR_OBJECT*server_addr,
        MEMORY_TAG cookie_tag)
{
    return OK;
}



READSTATUS ReadCookie(HEADER_BUFFER_OBJECT*buffer, HTTP_RESPONSE_HEADER *header_response)
{
    return HEADER_FINISHED;
}

READSTATUS ReadAuthenticateAttr(HEADER_BUFFER_OBJECT *buffer,
                                     const AUTHENTICATE_ATTRIBUTE *p_attrList,
                                     AUTHENTICATE_ATTRIBUTE_TYPE *p_ret_attr)
{
    return HEADER_UNFINISHED;
}

READSTATUS ReadAuthenticateAttrValue(HEADER_BUFFER_OBJECT *buffer,
        UBYTE *attr_value,
        USHORT attr_value_len)  

{  
    return HEADER_UNFINISHED;
}

READSTATUS ReadAuthenticateHeaderInfo(HEADER_BUFFER_OBJECT *buffer,HTTP_AUTH_ATTR *attribute)
{
    return HEADER_UNFINISHED;
}

READSTATUS ParseAuthenticateRespHeader(HEADER_BUFFER_OBJECT *buffer,HTTP_RESPONSE_HEADER *header_response)
{
    return HEADER_FINISHED;
}

void GetCookie(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs)
{
}
void GetAuthenticationDetails(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs)
{
}

#endif

