
#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "cmi_cmm.h"

#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_sgw.h"
#include "httpcint.h"
#include "httpresp_exclusive.h"

#include "http_resp_internal.h"
#include "rtc.h"

static STATUS ConvertHttpDateToTimeStamp(HTTP_DATE *p_objModDate,
        HTTP_TIME_STAMP *p_TimeStamp);

READSTATUS ReadToken(HEADER_BUFFER_OBJECT *buffer,
        const TOKEN *p_tokenList,
        TOKEN_TYPE *p_ret_token)
{
    READSTATUS rd_status          = HEADER_UNFINISHED;
    UBYTE      indx               = 0;
    BOOLEAN    b_stopProcessing   = FALSE;
    BOOLEAN    b_no_text          = TRUE;
    BOOLEAN    b_end_line         = FALSE;
    UBYTE       rx_data;
    UBYTE      m_char_count       =   0;
    char       *p_target_token;

    *p_ret_token = TOKEN_NOT_IN_LIST;    /* token not on target token list */
    p_target_token = p_tokenList[indx].tokenText;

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
                    *p_ret_token = HEADERS_SECTION_END;
                    rd_status = HEADER_FINISHED;
                    b_stopProcessing = TRUE;
                }
                else if (b_end_line)
                {
                    UnGetChar(buffer);  /* put back last char read */
                    /* assume matching token found */
                    if (*p_target_token == '\0')
                    {
                        *p_ret_token = p_tokenList[indx].tokenType;  /* confirm token matched */
                    }
                    rd_status = HEADER_FINISHED;/* header end confirmed */
                    b_stopProcessing = TRUE;
                }
                else
                {
                    b_end_line = TRUE;
                }
            }
            else if (rx_data == SPACE ||
                     rx_data == HORIZONTAL_TAB ||
                     rx_data == ':')
            {
                /* assume end of token, otherwise skip any leading space */
                if (*p_target_token == '\0')
                {
                    b_stopProcessing = TRUE;  /* end of token confirm */
                    *p_ret_token = p_tokenList[indx].tokenType;  /* confirm token matched */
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
                    if (*p_target_token == '\0')
                    {
                        *p_ret_token = p_tokenList[indx].tokenType;  /* confirm token matched */
                    }
                    rd_status = HEADER_FINISHED;/* header end confirmed */
                    b_stopProcessing = TRUE;
                }
                else  /* header not ended - more token chars */
                {
                    b_no_text = FALSE;

                    /* match char read against token string on list */
                    if (!FindMatchedChar((char)tolower(rx_data), &m_char_count, p_tokenList,&p_target_token, &indx))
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

READSTATUS ReadNumber(HEADER_BUFFER_OBJECT *buffer, ULONG *p_numValue)
{
    UBYTE data;
    ULONG retValue;
    BOOLEAN b_stopReading;
    BOOLEAN b_digitFound;

    READSTATUS rd_status;

    rd_status = HEADER_UNFINISHED;
    b_stopReading = FALSE;
    b_digitFound = FALSE;
    retValue = 0;

    /* read until content length obtained, line feed or err found */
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
            /* digits */
            if (isdigit(data))
            {
                b_digitFound = TRUE;
                data -= '0';
                retValue = (retValue * 10) + (ULONG)data;
            }
            /* stop when non-digital char is encountered - skip any leading SP and CR*/
            else
            {
                if (b_digitFound)
                {
                    b_stopReading = TRUE;
                    UnGetChar(buffer);  /* put back last char read */
                }
            }
        }
    }

    *p_numValue = retValue;

    return (rd_status);
}


READSTATUS SwallowUnwantedCharsInHeader(HEADER_BUFFER_OBJECT *buffer)
{
    UBYTE data;
    BOOLEAN lf_found;
    BOOLEAN b_stopReading;
    READSTATUS rd_status;

    lf_found = FALSE;
    rd_status = HEADER_FINISHED;
    b_stopReading = FALSE;

    /* read until end of header or err found */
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
            /* header may consist of a multiple of lines -
               with leading SP or HT as start of extra line */
            if ((data == LINE_FEED) && (lf_found == FALSE))
            {
                lf_found = TRUE;
            }
            else
            {
                /* check for non SP or non HT to confirm end of header */
                if ((data != SPACE) && (data != HORIZONTAL_TAB))
                {
                    if (lf_found == TRUE)
                    {
                        UnGetChar(buffer); /* put back last char read */
                        b_stopReading = TRUE; /* end of header confirmed */
                    }
                }
                else
                {
                    lf_found = FALSE; /* continue to next LF */
                }
            }
        }
    } /* end while */
    return (rd_status);
}

READSTATUS ReadResponseStatusLine(HEADER_BUFFER_OBJECT *buffer,
        ULONG *p_response_status,
        HTTP_RESPONSE_HEADER* header_response)
{
    READSTATUS rd_status;
    TOKEN_TYPE http_version;
    HTTP_VERSION *version_num = &header_response->version;
    //reset the byte processed count
    buffer->curr_indx_to_buffer = 0;

    rd_status = ReadToken(buffer, &f_http_version_list[0], &http_version);
    if (rd_status != READ_FAILURE)
    {
        if (http_version == HTTP_V1_0 || http_version == HTTP_V1_1)
        {
            if (http_version == HTTP_V1_0)
            {
                version_num->major = 1;
                version_num->minor = 0;
            }
            else
            {
                version_num->major = 1;
                version_num->minor = 1;
            }
            rd_status = ReadNumber(buffer, p_response_status);
            if (rd_status == HEADER_UNFINISHED)
            {
                rd_status = SwallowUnwantedCharsInHeader(buffer);
            }
        }

    }

    return rd_status;
}

READSTATUS SwallowUnwantedCharsInSubHeader(HEADER_BUFFER_OBJECT *buffer)
{
    UBYTE data;
    BOOLEAN b_stopReading;
    READSTATUS rd_status;

    rd_status = HEADER_FINISHED;
    b_stopReading = FALSE;

    /* read until end of header or err found */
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
            /* consume till LF */
            if(data == LINE_FEED)
            {
                b_stopReading = TRUE;
            }
            else if ((data != SPACE) && (data != HORIZONTAL_TAB) && (data != ','))
            {
                UnGetChar(buffer); /* put back last char read */
                rd_status = HEADER_UNFINISHED;
                b_stopReading = TRUE; /* go back and parse */
            }
            else
            {
                continue;
            }
        }
    } /* end while */
    return (rd_status);
}

READSTATUS ReadSubToken(HEADER_BUFFER_OBJECT *buffer,
        const TOKEN *p_tokenList,
        TOKEN_TYPE *p_ret_token)
{
    READSTATUS rd_status        = HEADER_UNFINISHED;
    UBYTE      indx             = 0;
    BOOLEAN    b_stopProcessing = FALSE;
    UBYTE       rx_data;
    UBYTE      m_char_count     = 0;
    char       *p_target_token;

    *p_ret_token = TOKEN_NOT_IN_LIST;    /* token not on target token list */
    p_target_token = p_tokenList[indx].tokenText;

    /* loop until matching token found, target token list exhausted, headers section ended or error */
    while (!b_stopProcessing)
    {
        if (ReadChar(buffer, (UBYTE *)&rx_data) != OK)
        {
            rd_status = READ_FAILURE;
            b_stopProcessing = TRUE;
        }
        else /* one char read successfully */
        {

            if (rx_data == LINE_FEED)
            {
                *p_ret_token = HEADERS_SECTION_END;
                rd_status = HEADER_FINISHED;
                b_stopProcessing = TRUE;
            }
            else if (rx_data == CARRIAGE_RETURN || rx_data == SPACE ||
                   rx_data == HORIZONTAL_TAB ||
                   rx_data == ':' ||
                   rx_data == '=' ||
                   rx_data == ',')
            {
                /* assume end of token, otherwise skip any leading space */
                if (*p_target_token == '\0')
                {
                    b_stopProcessing = TRUE;  /* end of token confirm */
                    *p_ret_token = p_tokenList[indx].tokenType;  /* confirm token matched */
                }
                else
                {
                    rd_status = HEADER_UNFINISHED;
                    b_stopProcessing = TRUE;
                }
            }
            else  /* other chars */
            {
                /* match char read against token string on list */
                if (!FindMatchedChar((char)tolower(rx_data), &m_char_count, p_tokenList,&p_target_token, &indx))
                {
                    rd_status = HEADER_UNFINISHED;
                    b_stopProcessing = TRUE;  /* stop - no matching token found on list */
                }
            }
        }
    }  /* end while */
    return (rd_status);
}

STATUS ReadChar(HEADER_BUFFER_OBJECT *hdr_obj, UBYTE *p_rt_data)
{
    STATUS status = OK;
    ULONG buffer_size = hdr_obj->hdr_mem_obj.size;
    UBYTE *buffer = (UBYTE *)(hdr_obj->hdr_mem_obj.ptr);

    if (hdr_obj->curr_indx_to_buffer < buffer_size)
    {
        *p_rt_data = (char)(buffer[hdr_obj->curr_indx_to_buffer++]);
    }
    else
    {
        status = BUFFER_EXHAUSTED;
    }

    return (status);
}

void UnGetChar(HEADER_BUFFER_OBJECT *buffer)
{
    buffer->curr_indx_to_buffer--;
}
/******************************************************************************
 *
 *  Function Name : FindMatchedChar
 *  Description   : find a matching token string on list
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : data
 *  Output Params : p_matched_str
 *                  p_matched_char_count
 *                  p_token_text
 *                  p_index
 *
 *  Changes       :
 *  Returns       : TRUE
 *                  FALSE
 *
 ******************************************************************************/

BOOLEAN FindMatchedChar(const char data,
        UBYTE *p_matched_char_count,
        const TOKEN *p_tokenList,
        char **p_token_text,
        UBYTE *p_index)
{
    BOOLEAN b_stopProcessing;
    BOOLEAN b_matchFound;
    char *p_text;

    b_matchFound = FALSE;
    b_stopProcessing = FALSE;
    p_text = *p_token_text;

    while (!b_stopProcessing)
    {
        /* matched char found */
        if (data == *p_text)
        {
            *p_matched_char_count += 1;
            *p_token_text = p_text + 1;
            b_matchFound = TRUE;
            b_stopProcessing = TRUE;
        }
        /* repeat search for next possible matching token on list
           when current char failed to match token string
           - this may involve re-matching the previously read chars */
        else
        {
            *p_index +=1; /* move on to next token entry on list
                     - token text is in alphabetical order */
            p_text = p_tokenList[*p_index].tokenText;
            if (p_text == NULL)
            {
                *p_token_text = NULL; /* no more entry fits */
                *p_matched_char_count = 0;
                b_stopProcessing = TRUE;
            }
            if (*p_matched_char_count > 0)
            {
                /* check new entry in list contains chars and
                   matches the chars previously read */
                if (memcmp((void*)p_tokenList[*p_index-1].tokenText,
                            (void*)p_tokenList[*p_index].tokenText,
                            *p_matched_char_count) == 0)
                {
                    /* matches the stub of the next token */
                    p_text = &p_tokenList[*p_index].tokenText[0] +
                        (int)*p_matched_char_count;
                }
                else
                {
                    *p_token_text = NULL; /* no more entry fits */
                    *p_matched_char_count = 0;
                    b_stopProcessing = TRUE;
                }
            }/* end inner else */
        } /* end outer else */
    } /* end outer while */

    return (b_matchFound);
}
READSTATUS ReadEntityHeaders(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    READSTATUS rd_status   = HEADER_FINISHED;
    BOOLEAN b_headersEnd   = FALSE;
    TOKEN_TYPE field_name;

    while (!b_headersEnd && rd_status != READ_FAILURE)
    {
        rd_status = ReadToken(buffer, &f_field_name_list[0], &field_name);

        if (rd_status != READ_FAILURE)
        {

            if ((field_name != TOKEN_NOT_IN_LIST) &&
                    (field_name != HEADERS_SECTION_END) &&
                    (ent_handler[field_name]) != NULL)
            {
                rd_status = ent_handler[field_name](buffer, header_response);
                HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadEntityHeaders",
                            "Readstatus = [%d],field_name = [%d]",rd_status,field_name));

            }

            if (field_name == HEADERS_SECTION_END)
            {
                b_headersEnd = TRUE;
                rd_status = READ_DONE;
            }

            if (rd_status == HEADER_UNFINISHED)
            {
                rd_status = SwallowUnwantedCharsInHeader(buffer);
            }
            else if ((NO_MEMORY == rd_status) && (CONTENT_LENGTH == field_name))
            {
                b_headersEnd = TRUE;
            }

        }
    }

    return (rd_status);
}

READSTATUS ReadMaxAgeValue(HEADER_BUFFER_OBJECT *buffer, char *value)
{

    READSTATUS rd_status;
    USHORT i = 0;
    UBYTE data;
    BOOLEAN b_stopReading = FALSE;

    rd_status = HEADER_UNFINISHED;

    /* read until content type obtained, line feed or err found */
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
            if ( data != ',' && data != ';' &&
                    data != (SPACE) && data != (HORIZONTAL_TAB) &&
                    data != (CARRIAGE_RETURN) && data != (LINE_FEED) && (i < (MAX_AGE_FIELD_LENGTH - 1)))/* check for delimiter????? */
            {
                value[i++] = data;
                value[i] = 0;
            }
            else
            {
                rd_status = READ_DONE;
                b_stopReading = TRUE;
                UnGetChar(buffer);  /* put back last char read */
            }
        }

    }/* end of while */

    return (rd_status);
}

READSTATUS ReadCacheControl(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{

    BOOLEAN b_headersEnd;
    READSTATUS rd_status = HEADER_UNFINISHED;
    TOKEN_TYPE cache_field_name;
    char max_age[MAX_AGE_FIELD_LENGTH]={0,};

    b_headersEnd = FALSE;


    while (!b_headersEnd && rd_status != READ_FAILURE && rd_status != HEADER_FINISHED)
    {
        rd_status = ReadSubToken(buffer, &f_misc_list[0], &cache_field_name);
        if (rd_status != READ_FAILURE)
        {
            switch (cache_field_name)
            {
                case  NO_CACHE:
                case  PRIVATE:
                case  NO_STORE:
                case  MUST_REVALIDATE:
                    /* Page must not be cached, so zap any timestamp we have found */
                    header_response->content.time_stamp = 0;
                    header_response->cache_control_info.http_resp_expires = INVALID_TIMESTAMP_VALUE;
                    header_response->cache_control_info.http_resp_cache_maxage = INVALID_TIMESTAMP_VALUE;
                    break;
                case  MAX_AGE:
                    rd_status = ReadMaxAgeValue(buffer, (char *)max_age);
                    header_response->cache_control_info.http_resp_cache_maxage = (ULONG)atoi((const char*)max_age);
                    break;
                case HEADERS_SECTION_END:
                    b_headersEnd = TRUE;
                    rd_status = READ_DONE;
                    break;
                case TOKEN_NOT_IN_LIST:
                    break;
                default:
                    break;
            }
            if (rd_status == HEADER_UNFINISHED)
            {
                rd_status = SwallowUnwantedCharsInSubHeader(buffer);
            }
        }
    }


    return (rd_status);
}

READSTATUS ReadConxStatus(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    TOKEN_TYPE conx_status;
    HTTP_KEEP_ALIVE *conx_live = &header_response->keep_alive;
    READSTATUS rd_status = HEADER_UNFINISHED;
    conx_live->alive_status = FALSE;


    rd_status = ReadToken(buffer, f_misc_list, &conx_status);

    if ( rd_status != READ_FAILURE )
    {
        if(conx_status == CONX_KEEPALIVE) /* connection token with keep-alive value present */
        {
            conx_live->alive_status = TRUE;
        }

    }
    return (rd_status);
}

READSTATUS ReadAcceptRange(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    READSTATUS rd_status = READ_DONE;
    return rd_status;
}


READSTATUS ReadContentRange(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    READSTATUS rd_status = READ_DONE;
    return rd_status;
}

READSTATUS ReadContentLength(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    UBYTE data;
    ULONG_ULONG retValue = 0;
    BOOLEAN b_stopReading = FALSE;
    BOOLEAN b_digitFound = FALSE;
    READSTATUS rd_status = HEADER_UNFINISHED;
#ifndef SUPPORTED_64_BIT_TYPES
    ULONG_ULONG prevValue = 0;    /*CQ895662*/
#endif


    header_response->content.IsContentLengthPresent = TRUE;

    /* read until content length obtained, line feed or err found */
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
            /* digits */
            if (isdigit(data))
            {
                b_digitFound = TRUE;
                data -= '0';

#ifndef SUPPORTED_64_BIT_TYPES
                prevValue = retValue;   /* CQ895662 */
#endif
                retValue = (retValue * 10) + (ULONG_ULONG)data;
            }
            else
            {
                if (b_digitFound)
                {
                    b_stopReading = TRUE;
                    UnGetChar(buffer);  /* put back last char read */
                }
            }
        }
    }

    /* RFC2068#4.4 says ignore Content-Length
       if "chunked" Transfer-Encoding */
    header_response->content.size = retValue;

    return (rd_status);
}

READSTATUS ReadContentType(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    READSTATUS rd_status = HEADER_UNFINISHED;
    HTTP_CONTENT_TYPE *content_type = &header_response->content_type;

    content_type->size = MAX_CONTENT_TYPE_LENGTH;
    if(OK == RequestMemory(content_type))
    {
        rd_status = ReadHeaderInformation (buffer, (char *)content_type->ptr, MAX_CONTENT_TYPE_LENGTH);
    }
    if (rd_status == READ_FAILURE)
    {
        ReleaseMemory (content_type);
    }
    return (rd_status);
}

READSTATUS ReadHeaderInformation (HEADER_BUFFER_OBJECT *buffer,char *p_data,int length)
{
    USHORT indx = 0;
    BOOLEAN b_stopReading = FALSE;
    READSTATUS rd_status=HEADER_UNFINISHED;
    UBYTE data;

    /* read until name-value pair is obtained, line feed or err found */
    while(!b_stopReading)
    {
        if(ReadChar(buffer, &data) != OK)
        {
            rd_status = READ_FAILURE;
            b_stopReading = TRUE;
        }
        /* one char read successfully */
        else
        {
            if( data != ';'  && data != (CARRIAGE_RETURN) && data != (LINE_FEED) )
            {
                if(indx < (length - 1))
                {
                    p_data[indx++] = data;
                    p_data[indx] = 0;
                }
            }
            else
            {

                b_stopReading = TRUE;
                UnGetChar(buffer);  /* put back last char read */
            }
        }
    }/* end of while */
    return rd_status;
}
READSTATUS ReadLastModified(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    READSTATUS rd_status = HEADER_FINISHED;
    HTTP_DATE  objModDate;

    if (header_response->content.IsCacheble)
    {
        rd_status = ConvertTimeStrToHttpDate(buffer, &objModDate);
        if (rd_status != READ_FAILURE )
        {
          (void)ConvertHttpDateToTimeStamp(&objModDate, &header_response->content.time_stamp);
        }
    }
    else
        header_response->content.time_stamp = 0;

    return rd_status;
}

READSTATUS  ReadNewURL(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    STATUS status;
    HTTP_REDIRECTED_URL *new_url_obj = &(header_response->new_url);
    char *p_newURL;
    ULONG buffer_size = buffer->hdr_mem_obj.size - buffer->curr_indx_to_buffer;
    char *data = (char *)buffer->hdr_mem_obj.ptr + buffer->curr_indx_to_buffer;
    BOOLEAN initial_delemeter = TRUE;

    if (new_url_obj->ptr != NULL)
        ReleaseMemory(new_url_obj);

    new_url_obj->size = 1024;//MAX_BUF_SIZE;
    status = RequestMemory(new_url_obj);

    if (status== OK)
    {
        p_newURL = (char *)new_url_obj->ptr;

        /* read until end of header, or err found */
        while (buffer_size--)
        {
            if (*data == LINE_FEED && *(data-1) == CARRIAGE_RETURN)
            {
                *(p_newURL-1) = '\0';
                buffer->curr_indx_to_buffer = data - (char *) buffer->hdr_mem_obj.ptr;
                return HEADER_FINISHED;
            }
            if ((*data == SPACE || *data == HORIZONTAL_TAB) && initial_delemeter)
            {
                data++;
                continue;
            }

            initial_delemeter = FALSE;
            *(p_newURL++) = *(data++);
        } /* end while */
    }
    else
    {
        ReleaseMemory((MEMORY_OBJECT *)&new_url_obj);
    }

    buffer->curr_indx_to_buffer = buffer->hdr_mem_obj.size;
    return READ_FAILURE;
}

READSTATUS ReadTransferEncoding(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response)
{
    TOKEN_TYPE token;
    READSTATUS rd_status = HEADER_UNFINISHED;



    rd_status = ReadToken(buffer, f_misc_list, &token);

    if (rd_status != READ_FAILURE)
    {
        header_response->content.transfer_state =  ((TRANSFER_STATE)(token == CHUNKED));
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadTransferEncoding",
                    "TRANSFER_STATE = [%d]",header_response->content.transfer_state));

    }
    if (header_response->content.transfer_state)
    {
        /* RFC2068#4.4 says ignore Content-Length  if "chunked" Transfer-Encoding */
        header_response->content.IsContentLengthPresent = FALSE;
        header_response->content.size = 0;
    }

    return (rd_status);
}

READSTATUS ReadKeepAlive(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    ULONG read_value = 0;
    READSTATUS rd_status;
    TOKEN_TYPE p_ret_token;
    BOOLEAN b_headerEnd = FALSE;
    HTTP_KEEP_ALIVE *conx_live = &header_response->keep_alive;


    rd_status = HEADER_UNFINISHED;
    while((!b_headerEnd) && (READ_FAILURE != rd_status) && (rd_status != HEADER_FINISHED))
    {
        rd_status = ReadSubToken(buffer, f_misc_list, &p_ret_token);

        if(READ_FAILURE != rd_status)
        {
            switch(p_ret_token)
            {
                case KEEPALIVE_TIME:
                    read_value = 0;
                    rd_status = ReadNumber(buffer, &read_value);
                    if(READ_FAILURE != rd_status)
                    {
                        /* converting keep-alive time from seconds to http polltimerticks*/
                        conx_live->alive_time = (ULONG)(((read_value *SECS_TO_MS) /RTC_TIMER_UNITS_MS) /RTC_TIMER_TICKS);

                    }
                    break;

                case MAX_REQUESTS:
                    read_value = 0;
                    rd_status = ReadNumber(buffer, &read_value);
                    if(READ_FAILURE != rd_status)
                    {
                        header_response->max_requests = read_value;
                    }
                    break;

                case HEADERS_SECTION_END:
                    b_headerEnd = TRUE;
                    rd_status = READ_DONE;
                    break;

                default :
                    break;
            }
            if(rd_status == HEADER_UNFINISHED)
            {
                rd_status = SwallowUnwantedCharsInSubHeader(buffer);
            }
        }
    }

    return rd_status;
}
READSTATUS ConvertTimeStrToHttpDate(HEADER_BUFFER_OBJECT *buffer, HTTP_DATE *p_objModDate)
{
    UBYTE data;
    DATE_TYPE d_type;
    DATE_ELEMENTS element;
    UBYTE indx;
    UBYTE i;
    BOOLEAN b_stopReading;
    READSTATUS rd_status;


    (void)memset(p_objModDate, 0, sizeof(HTTP_DATE));

    rd_status = HEADER_UNFINISHED;
    d_type = FM_ASCTIME_DATE;
    indx = 0;
    i = 0;
    b_stopReading = FALSE;

    while (!b_stopReading)  /* read until date obtained, line feed, EOF or err found */
    {
        element = f_date_format[d_type].rule[indx];

        if (ReadChar(buffer, &data) != OK)
        {
            rd_status = READ_FAILURE;
            b_stopReading = TRUE;
        }
        else     /* one char read successfully */
        {
            switch (element)
            {
                case WKDAY:                     /* always come here first as FM_ASCTIME_DATE */
                    if (i == 0)
                    {
                        if (isalpha(data))          /* Ignore leading non-alphas */
                        {
                            ++i;
                        }
                    }
                    else if (i < 3)
                    {
                        if (isalpha(data))
                        {
                            ++i;                      /* just count chars */
                        }
                        else
                        {
                            b_stopReading = TRUE;     /* syntax error */
                        }
                    }
                    else /* i == 3 */
                    {
                        /* After 3 chars, the next one is used to distinguish between the 3 date formats */
                        if (isalpha(data))
                        {
                            d_type = FM_RFC850_DATE;  /* looks like we have a WEEKDAY here - RFC850 type */
                            indx = 0;                /* leave i == 3 */
                            UnGetChar(buffer);     /* recycle current character */
                        }
                        else if (data == SPACE)     /* FM_ASCTIME_DATE WKDAY terminator */
                        {
                            ++indx;                  /* FM_ASCTIME_DATE confirmed, next field */
                            i = 0;                    /* clear counter ready for re-use */
                            UnGetChar(buffer);     /* recycle current character */
                        }
                        else
                        {
                            d_type = FM_RFC1123_DATE; /* go straight to second field of FM_RFC1123_DATE type */
                            indx = 1;
                            i = 0;                    /* clear counter ready for re-use */
                            UnGetChar(buffer);
                        }
                    }
                    break;

                case WEEKDAY:
                    /* Come here from WKDAY after first 3 chars have been read */
                    if (isalpha(data))
                    {
                        ++i;   /* just count characters -not really necessary as we don't use it! */
                    }
                    else
                    {
                        ++indx;                  /* next field */
                        i = 0;                    /* clear counter ready for re-use */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case SP:
                    if (data == SPACE)
                    {
                        ++i;                      /* just count space */
                    }
                    else if (i > 0)
                    {
                        ++indx;                  /* next field */
                        i = 0;                    /* clear counter ready for re-use */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    else
                    {
                        b_stopReading = TRUE;     /* syntax error */
                    }
                    break;

                case COMMA:
                    if (data == ',')
                    {
                        ++indx;                  /* next field */
                    }
                    else
                    {
                        b_stopReading = TRUE;
                    }
                    break;

                case HYPHEN:
                    if (data == '-')
                    {
                        ++indx;                  /* next field */
                    }
                    else
                    {
                        b_stopReading = TRUE;
                    }
                    break;

                case COLON:
                    if (data == ':')
                    {
                        ++indx;                  /* next field */
                    }
                    else
                    {
                        b_stopReading = TRUE;
                    }
                    break;

                case DAY:
                    if (isdigit(data))
                    {
                        p_objModDate->Day = (UBYTE)((p_objModDate->Day * 10) + (data -'0'));
                    }
                    else
                    {
                        ++indx;                  /* next field */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case MONTH:
                    if (isalpha(data))
                    {
                        if (i < 3)
                        {
                            p_objModDate->Month[i] = data; /* Preserve case */
                            i++;
                        }
                        else
                        {
                            b_stopReading = TRUE;   /* syntax error */
                        }
                    }
                    else
                    {
                        p_objModDate->Month[3] = '\0';
                        ++indx;                  /* next field */
                        i = 0;                    /* clear counter ready for re-use */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case YEAR:
                    if (isdigit(data))
                    {
                        p_objModDate->Year = (USHORT)((p_objModDate->Year * 10) + (data -'0'));
                    }
                    else
                    {
                        /* check if yrs is 2 digits only */
                        if (p_objModDate->Year < 100 )
                        {
                            /* convert 2 digits year to 4 digits year base on year 1970 */
                            if (p_objModDate->Year > 70)
                            {
                                p_objModDate->Year += 1900;
                            }
                            else
                            {
                                p_objModDate->Year += 2000;
                            }
                        }
                        ++indx;                  /* next field */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case HOUR:
                    if (isdigit(data))
                    {
                        p_objModDate->Hor = (UBYTE)((p_objModDate->Hor * 10) + (data -'0'));
                    }
                    else
                    {
                        ++indx;                  /* next field */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case MIN:
                    if (isdigit(data))
                    {
                        p_objModDate->Min = (UBYTE)((p_objModDate->Min * 10) + (data -'0'));
                    }
                    else
                    {
                        ++indx;                  /* next field */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case SEC:
                    if (isdigit(data))
                    {
                        p_objModDate->Sec = (UBYTE)((p_objModDate->Sec * 10) + (data -'0'));
                    }
                    else
                    {
                        ++indx;                  /* next field */
                        UnGetChar(buffer);     /* recycle current character */
                    }
                    break;

                case EMPTY:
                    UnGetChar(buffer);     /* recycle current character */
                    b_stopReading = TRUE;
                    break;

                default:
                    break;
            } /* end switch */
        }
    }  /* while */

    return (rd_status);
}


static STATUS ConvertHttpDateToTimeStamp(HTTP_DATE *p_objModDate,
        HTTP_TIME_STAMP *p_TimeStamp)
{
  NDS_TIME ndsTime;
  UBYTE  uMonth;
  STATUS status;

  status = ERROR;
  for (uMonth = 0; uMonth < 12; ++uMonth)
  {
    if (strcmp(f_httpMonthNames[uMonth], p_objModDate->Month) == 0)
    {
      ndsTime.mutc = (p_objModDate->Hor * 60L + p_objModDate->Min) * 60
                      + p_objModDate->Sec;
      YMDToMjd(&ndsTime.mjd,
               (USHORT)(p_objModDate->Year - 1900),
               (UBYTE)uMonth,
               (UBYTE)p_objModDate->Day); /* month 0..11 (not as CCIR 808) */

      /* Convert NDS_TIME to TimeStamp */
      *p_TimeStamp = ConvertNdsTimeToTimeStamp(&ndsTime);
      status = OK;
      break;
    }
  }
  return (status);
}


READSTATUS ReadDateHeader(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    READSTATUS rd_status = HEADER_FINISHED;
    HTTP_DATE  objModDate;

    /* Get Date value for caching purpose */
    memset(&objModDate,0,sizeof(HTTP_DATE));
    rd_status = ConvertTimeStrToHttpDate(buffer, &objModDate);
    if(rd_status != READ_FAILURE)
    {
        (void)ConvertHttpDateToTimeStamp(&objModDate, &header_response->cache_control_info.http_resp_date);
    }


    return rd_status;
}

READSTATUS ReadExpireHeader(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response)
{
    READSTATUS rd_status = HEADER_FINISHED;
    HTTP_DATE objModDate;

    /* Get Expires value for caching purpose */
    memset(&objModDate,0,sizeof(HTTP_DATE));

    rd_status = ConvertTimeStrToHttpDate(buffer, &objModDate);
    if(rd_status != READ_FAILURE)
    {
        (void)ConvertHttpDateToTimeStamp(&objModDate, &header_response->cache_control_info.http_resp_expires);
    }


    return rd_status;
}




READSTATUS PARSE_Http_Response(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER* header_response)
{
    READSTATUS rd_status = READ_FAILURE;
    ULONG status_code = 0;

    rd_status = ReadResponseStatusLine(buffer, &status_code,header_response);

    if (rd_status == HEADER_FINISHED)
    {
        header_response->status_code = status_code;
        rd_status = ReadEntityHeaders(buffer, header_response);

    }
    return rd_status;
}


/******************************************************************************
 *
 *  Function Name : ConvertTimeStampToHttpDate
 *  Description   : converts a 32-bit value to an HTTP Date string.
 *                  Timestamps are stored as seconds since 01-Jan-1970, so WILL
 *                  WRAPAROUND SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 *  Context       : Called in the context of the HTTP Task.
 *  Inputs        : time_stamp  a 32-bit timestamp
 *                  p_HttpDate  points to a buffer of AT LEAST 30 BYTES LENGTH
 *                              into which the Date string is to be written
 *  Output Params : none
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ConvertTimeStampToHttpDate(HTTP_TIME_STAMP time_stamp, UBYTE *p_HttpDate)
{
  NDS_TIME ndsTime;
  struct tm ansiTime;

  ConvertTimeStampToNdsTime(time_stamp, &ndsTime);

  (void)ConvertNdsTimeToAnsiTime(&ndsTime, &ansiTime); /* always returns OK */

  /* Now expand the ANSI time to the HTTP Date & Time string */
  (void)sprintf((char *)p_HttpDate,
                "%s, %02d %s %04d %02d:%02d:%02d GMT",
                f_httpDayNames[ansiTime.tm_wday],
                ansiTime.tm_mday,
                f_httpMonthNames[ansiTime.tm_mon],
                ansiTime.tm_year + 1900,
                ansiTime.tm_hour,
                ansiTime.tm_min,
                ansiTime.tm_sec);
}



void FreeNewURLMemoryFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    ReleaseMemory(&session_parsed_response->new_url);
}
