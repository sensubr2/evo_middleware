/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* project include files */
extern "C"{
#include "x37_common.h"
#include "ms_xdebug.h"
#include "ms_port.h"
#include "sam.h"
#include "xtvfsapi.h"
}

/* cpp includes */
#include "event_mgr.hpp"
#include "local_net_layer.hpp"
#include "ms_common.hpp"
#include "ms_utils.hpp"
#include "memory_mgr.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/** @} end addtogroup local_net_layer
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_LOCAL_NET_LAYER_FILE_ID, "LOCAL_NET_LAYER");

/*****************************************************************************\
\ variables
\*****************************************************************************/
static XI64   s_xi64_sect_size;

/*****************************************************************************\
\ Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*===========================================================================*/
/** 
 * @pre 
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS LOCAL_NET_LAYER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    MS_STATUS ms_status   = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In:");

    /* todo : actual number of instances to be calculated based on HLSv3 or HLSv4 or HLSv5 support 
         * Currently hard coded as 2
         */
    ms_status = MEMORY_MGR::DeclareNeededMemory(MAX_USER_SPACE_BUF_SIZE, 2);

    XDEBUG_TRACE1_1("MEMORY_MGR::DeclareNeededMemory returned with ms_status : %d",ms_status);

    return ms_status;
}

/*===========================================================================*/
void LOCAL_NET_LAYER::Term(void)
{

}

/** 
 * @brief local network reader constructor
 * 
 * @pre 
 * 
 * @param p_clbk_func - the clbk function to be used for each async call of this object
 * @param p_user_data - GIGO to be return to the client(user) in the clbk

 * @temporal immediate
 * @sa 
 */
LOCAL_NET_LAYER::LOCAL_NET_LAYER(
                 _in_ NET_NFY_FUNC   p_clbk_func,
                 _in_ void          *p_user_data,
                 _in_ TRACE_ASSOCIATION *p_parent) : NET_LAYER (-1,p_clbk_func,p_user_data, p_parent)
{
    XTVFSSTATUS fs_status       = XTVFS_SUCCEED;
    XULONG      re_align        = 0;
    XULONG      sector_size     = 0;

    XDEBUG_DEFINE_FUNC_INFO("local_net_layer_constructor");
    XDEBUG_TRACE1_2("p_clbk_func=%x, p_user_data=%x",p_clbk_func,p_user_data);

    /* Get the sector size and store it in  XI64 format */
    fs_status = XTVFS_RequiredAlignment(&re_align, &sector_size);
    XDEBUG_TRACE1_2("XTVFS_RequiredAlignment returned with fs_status : %d sector_size = %ld", fs_status,sector_size);
    XERR_AB(fs_status == XTVFS_SUCCEED);

    XI64SetLong(&s_xi64_sect_size,0,sector_size);

    /* Init the file handle with invalid */
    m_file_handle = SAM_INVALID_FILE_HANDLE;

    /* Allocate the memory for m_p_aligned_buff */
    m_p_allocated_buff = (uint8_t *)MEMORY_MGR::malloc(MAX_USER_SPACE_BUF_SIZE);

    XERR_AB(m_p_allocated_buff != NULL);

    XDEBUG_TRACE1_1("Before alignment m_p_aligned_buff : 0x%X", m_p_allocated_buff);

    /* Align the address of the m_sector_adj_buff with sector size */
    if(NULL != m_p_allocated_buff)
    {
        m_p_aligned_buff = GetSectorAlignedAddress(m_p_allocated_buff);
        XDEBUG_TRACE1_1("After alignement m_p_aligned_buff : 0x%X", m_p_aligned_buff);
    }
XDEBUG_EXIT_POINT:
    return;
}

/*===========================================================================*/
/** 
 * @brief destructor
 * 
 * @pre 
 * 
 * @temporal immediate
 * @sa  */
LOCAL_NET_LAYER::~LOCAL_NET_LAYER()
    {
    SAM_STATUS sm_status = SAM_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("~LOCAL_NET_LAYER");
    XDEBUG_TRACE1_0("In");

    if(SAM_INVALID_FILE_HANDLE != m_file_handle)
    {
        sm_status = SAM_Close(SAM_CLIENT_ID,m_file_handle);
        XDEBUG_TRACE1_1("SAM_Close returned with sm_status : %d", sm_status);
        /* Assign SAM_INVALID_FILE_HANDLE to m_file_handle */
        m_file_handle = SAM_INVALID_FILE_HANDLE;
    }

    /* Release the memory allocated */
    MEMORY_MGR::free((void *) m_p_allocated_buff);
}
MS_STATUS LOCAL_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    /* Can't open the file here as URL is not avilable, so in set opt we are opening the file */ 

    return MS_STATUS_OK;
}
MS_STATUS LOCAL_NET_LAYER::DoSendHeadersAndChunks(
                                     _in_ NET_CONTAINER<NETWORK_HEADER> *p_headers,
                                     _in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
                                     _out_ unsigned int                 *p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSendHeadersAndChunks");
    MS_ASSERT_ZERO("NOT IMPLEMENTED");
    return MS_STATUS_ERROR;
}
MS_STATUS LOCAL_NET_LAYER::DoCancel()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancel");

    XDEBUG_TRACE1_0("Cancel has been called");

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief performing the actual local read operation action on a slave thread.
 * 
 * @pre 
 * 
 * @param p_net_read_chunk_array - pointer a list of chaunks data structs (pointer and length) to read from network
 * @param chunk_array_size - the size of the list above
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS LOCAL_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK> *p_net_chunks,
                                     _out_ unsigned int  *p_actual_bytes,
                                     _out_ XBOOL         *p_is_eof)
{
    NETWORK_CHUNK    *p_current_chunk;
    SAM_STATUS       sm_status = SAM_ERROR;
    MS_STATUS        ms_status = MS_STATUS_ERROR;
    XI64             xi64_bytes_read = {{0}};
    XI64             result     = {{0}};
    XI64             new_offset  = {{0}};
    XI64             offset_at_start = {{0}};
    XI64             temp_bytes_read = {{0}};
    XLONG            bytes_read = 0;
    XULONG           remainder  = 0;
    XULONG           bytes_to_copy = 0;
    uint32_t         bytes_to_read = 0;
    XULONG           garbage_bytes_at_end = 0;
    XULONG           garbage_bytes_at_start = 0;
    XLONG            high = 0;
    XI64             xi64_range_length = {{0}};

    XDEBUG_DEFINE_FUNC_INFO("DoRecv");

    *p_actual_bytes = 0;

    p_net_chunks->Begin();
    for(p_current_chunk = p_net_chunks->GetNext(); 
        ((p_current_chunk != (NETWORK_CHUNK*)XNULL) && (m_is_valid == XTRUE) && (sm_status != SAM_EOF)); 
        p_current_chunk = p_net_chunks->GetNext())
    {
        /* Calculate the offset_at_start  */
        /* offset = (m_start_val / s_xi64_sect_size) * s_xi64_sect_size */
        XI64Div(&result,(const XI64 *)&m_start_val,(const XI64 *)&s_xi64_sect_size);
        XI64Mul(&result,(const XI64 *)&result,(const XI64 *)&s_xi64_sect_size);
        XI64Set(&offset_at_start,(const XI64 *)&result);

        /* Todo : XI64ToChar API has to be used to print XI64 type */
        XDEBUG_TRACE1_2("offset_at_start.DontUseIt[1] = %ld, offset_at_start.DontUseIt[0] = %d", offset_at_start.DontUseIt[1], offset_at_start.DontUseIt[0]);
        XDEBUG_TRACE1_2("m_start_val.DontUseIt[1] = %ld, m_start_val.DontUseIt[0] = %d", m_start_val.DontUseIt[1], m_start_val.DontUseIt[0]);

        /* result = m_start_val - offset_at_start */
        XI64Sub((XI64 *)&result,(const XI64 *)&m_start_val,(const XI64 *)&offset_at_start);
        XDEBUG_TRACE1_2("result.DontUseIt[1] = %ld, result.DontUseIt[0] = %d", result.DontUseIt[1], result.DontUseIt[0]);
        /* garbage_bytes_at_start = lower 32 bits of result */
        XI64GetLong((const XI64 *)&result,&high,&garbage_bytes_at_start);
        XDEBUG_TRACE1_1("garbage_bytes_at_start = %d",garbage_bytes_at_start);

        /* Perform seek to reach start of required sector */
        XDEBUG_TRACE1_0("Calling SAM_Seek");
        sm_status = SAM_Seek(SAM_CLIENT_ID,m_file_handle,
                            &offset_at_start,SAM_SEEK_MODE_SET,&new_offset);
        XDEBUG_TRACE1_1("SAM_Seek returned with sm_status = %d", sm_status);
        /* This is required since size also require to be in sector align */
        bytes_to_read = CalculateBytesToRead((uint32_t)(p_current_chunk->m_buff_length + garbage_bytes_at_start));
        XDEBUG_TRACE1_1("bytes_to_read = %ld", bytes_to_read);
        /* Calculate garbage_bytes_at_end */
        garbage_bytes_at_end = bytes_to_read - p_current_chunk->m_buff_length - garbage_bytes_at_start;
        XDEBUG_TRACE1_1("garbage_bytes_at_end = %ld", garbage_bytes_at_end);
        bytes_read = 0;
        /* Perform read operation */
        XDEBUG_TRACE1_1("Calling SAM_Read for bytes %d",p_current_chunk->m_buff_length);
        sm_status = SAM_Read(SAM_CLIENT_ID,m_file_handle,
                            ((XCHAR *)m_p_aligned_buff),
                            (XLONG)bytes_to_read,
                            &bytes_read);
        XDEBUG_TRACE1_2("read %u bytes sm_status = %d", bytes_read,sm_status);

        XERR_AB(sm_status == SAM_OK);

        /* Copy the actual data only, i.e skip  garbage_bytes_at_start and garbage_bytes_at_end */
        bytes_to_copy = bytes_to_read - garbage_bytes_at_end - garbage_bytes_at_start;
        XDEBUG_TRACE1_1("bytes_to_copy = %ld", bytes_to_copy);
        memcpy(p_current_chunk->m_p_buff,m_p_aligned_buff + garbage_bytes_at_start,bytes_to_copy);
        /* Update the  *p_actual_bytes */
        *p_actual_bytes += bytes_to_copy;

        /* Update m_total_bytes_read, by adding the bytes read to its previous value */
        XI64SetLong(&temp_bytes_read,0,bytes_to_copy);
        XI64Add(&m_total_bytes_read,(const XI64 *)&m_total_bytes_read,(const XI64 *)&temp_bytes_read);

        /* Update the m_start_val with number of effective bytes read */
        XI64SetLong(&result,0,bytes_to_copy);
        XI64Add(&m_start_val,(const XI64 *)&m_start_val,(const XI64 *)&result);

    }

    XDEBUG_TRACE1_1("m_range_length = %ld", m_range_length);
    XDEBUG_TRACE1_2("m_total_bytes_read.DontUseIt[1] = %ld, m_total_bytes_read.DontUseIt[0] = %d", m_total_bytes_read.DontUseIt[1], m_total_bytes_read.DontUseIt[0]);

    XI64SetLong((XI64 *)&xi64_range_length,0,m_range_length);

    XDEBUG_TRACE1_2("xi64_range_length.DontUseIt[1] = %ld, xi64_range_length.DontUseIt[0] = %d", xi64_range_length.DontUseIt[1], xi64_range_length.DontUseIt[0]);
    /* Check for EOF, if yes send corresponding return status */
    XI64Sub(&result,(const XI64 *)&xi64_range_length,(const XI64 *)&m_total_bytes_read);

    XDEBUG_TRACE1_2("result.DontUseIt[1] = %ld, result.DontUseIt[0] = %d", result.DontUseIt[1], result.DontUseIt[0]);
    if(XI64Equal0((const XI64 *)&result))
    {
        sm_status = SAM_EOF;
        XDEBUG_TRACE1_1("sm_status = %d", sm_status);
    }
XDEBUG_EXIT_POINT:
    ms_status = SAMStatusToMsStatus(sm_status);

    /* raise the eof flag if status is E_FSSERVER_STATUS_EOF. This must be checked now,
       before calling FSServerStatusToMsStatus(), as that function ocnverts E_FSSERVER_STATUS_EOF
       to MS_STATUS_OK and the EOF condition will be lost */
    *p_is_eof = XBOOLIFY(sm_status == SAM_EOF);

    if(*p_is_eof == XTRUE)
    {
        XDEBUG_TRACE1_0("SAM returned EOF");
    }

    if(XFALSE == m_is_valid)
    {
        XDEBUG_TRACE1_0("Cancel for Read has been called so updating the status as MS_STATUS_OPERATION_CANCELED");
        ms_status = MS_STATUS_OPERATION_CANCELED;
    }
    return ms_status;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief performing the close action on a slave thread.
 * 
 * @pre 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS LOCAL_NET_LAYER::DoClose(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");

    SAM_STATUS 	sm_status      = SAM_ERROR;
    
    XDEBUG_TRACE1_0("In");

    if(SAM_INVALID_FILE_HANDLE != m_file_handle)
    {
        sm_status = SAM_Close(SAM_CLIENT_ID,m_file_handle);
        XDEBUG_TRACE1_1("SAM_Close returned with sm_status : %d", sm_status);
        /* Assign SAM_INVALID_FILE_HANDLE to m_file_handle */
        m_file_handle = SAM_INVALID_FILE_HANDLE;
    }

    XDEBUG_TRACE1_1("SAM_Close returned with sm_status = %d", sm_status);

    XERR_AB(sm_status == SAM_OK);
XDEBUG_EXIT_POINT:
    
    return SAMStatusToMsStatus(sm_status);
}

MS_STATUS LOCAL_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers)
{
    SAM_STATUS sm_status   = SAM_OK;
    XULONG i               = 0;
    NETWORK_HEADER *header = NULL;
    XLONG            phigh = 0;

    XDEBUG_DEFINE_FUNC_INFO("DoSend < data > ");

    XDEBUG_TRACE1_0("In");

    p_headers->Print();

    p_headers->Begin();

    /* Reset the  m_start_val to 0 */
    XI64Set(&m_start_val,(const XI64 *)&ms_zero64);
    /* Reset  m_range_length  to 0, so that fresh value will get copy at the end of this method*/
    m_range_length = 0;

    for (i=0; i < p_headers->Size(); i++)
    {
        /* Get one instance of p_headers */
        header = p_headers->GetNext();
        if(header != NULL)
        {
            /* most of the header types are not relevant for here, so if-else is better than switch case here */
            if ( header->m_type == NET_LAYER::E_NETWORK_HEADER_RANGE)
            {
                XDEBUG_TRACE1_1("setting the range at range : %s", header->u.m_range);
                ReadRequestParamRange(header->u.m_range);
            }
        }
    }
    /* if m_range_length = 0, then m_file_size will be set as m_range_length */
    if(0 == m_range_length)
    {
        XI64GetLong((const XI64 *)&m_file_size,&phigh,&m_range_length);
        XDEBUG_TRACE1_1("m_range_length : %ld", m_range_length);
    }

XDEBUG_EXIT_POINT:	
	return SAMStatusToMsStatus(sm_status);
}

/*---------------------------------------------------------------------------*/	
MS_STATUS LOCAL_NET_LAYER::DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER> *p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");

    int             status_code = HTTP_OK;
    NETWORK_HEADER  header;
    MS_STATUS       ms_status   = MS_STATUS_OK;

    p_headers->Clear();

    /* Fill m_content_length */
    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
    header.u.m_content_length = m_range_length;
    XDEBUG_TRACE1_1("header.u.m_content_length = %ld",header.u.m_content_length);
    p_headers->Insert(&header);

    XDEBUG_TRACE1_1("m_range_length = %ld",m_range_length);
    if(0 == m_range_length)
    {
        status_code = HTTP_ERROR;
    }
    /* Fill response code */
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE_CODE;
    header.u.m_response_status_code = status_code;
    p_headers->Insert(&header);
    /* TODO : 206 Response has to be sent if range header was sent in request */

XDEBUG_EXIT_POINT:
    
    /*in case of http 404 status, this function should return
            MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND*/
    if(HTTP_ERROR == status_code)
    {
        return MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
    }
    else
    {
        return ms_status;
    }
}

MS_STATUS LOCAL_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> *p_net_chunks,
                                     _out_ unsigned int *p_actual_bytes)

{
    XDEBUG_DEFINE_FUNC_INFO("DoSend < data > ");
    XDEBUG_ASSERT_ZERO("Not implemented");
    return MS_STATUS_ERROR;
}

MS_STATUS LOCAL_NET_LAYER::DoSuspend(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSuspend");
    MS_STATUS   ms_status = MS_STATUS_OK;

    return ms_status;
}

MS_STATUS LOCAL_NET_LAYER::DoSetOpt(_in_ NET_SET_OPT_ENTRY *p_set_opt_list,
                                       _in_ int list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");

    SAM_STATUS  sm_status = SAM_ERROR;
    XULONG      flags     = 0;
    int                 i = 0;
    char dot_three_extn_file[MAX_LEN_OF_DOT_3_EXTN_FILE] = {0};

    XDEBUG_TRACE1_0("In");

    for(i=0; i<list_num_entries; i++)
    {
        switch(p_set_opt_list[i].type)
        {
            case E_NET_SET_OPT_TYPE_URL:
                /* Get file name from the url */
                p_physical_filename = GetPhysicalFileNameFromURL((char *)p_set_opt_list[i].value);
                XDEBUG_TRACE1_1("p_physical_filename : %s", p_physical_filename);

                if(false == MSUTILS::SafeStringCopy(dot_three_extn_file,(const char *) p_physical_filename,
                                                     MAX_LEN_OF_DOT_3_EXTN_FILE+1))
                {
                    sm_status = SAM_ERROR;
                    XERR_AB(sm_status == SAM_OK);
                }
                /* Get extn in .3 format */
                GetDotThreeExtnFileName(dot_three_extn_file, &flags);

                if(SAM_INVALID_FILE_HANDLE != m_file_handle)
                {
                    sm_status = SAM_Close(SAM_CLIENT_ID,m_file_handle);
                    XDEBUG_TRACE1_1("SAM_Close returned with sm_status : %d", sm_status);
                    XERR_AB(sm_status == SAM_OK);
                }

                XDEBUG_TRACE1_1("dot_three_extn_file : %s", dot_three_extn_file);
                /* Open the file */
                sm_status = SAM_Open(SAM_CLIENT_ID,(XCHAR *)dot_three_extn_file, 
                                     flags, &m_file_size, &m_file_handle);
                XDEBUG_TRACE1_2("SAM_Open returned with sm_status : 0x%x m_file_handle = 0x%x", sm_status,m_file_handle);

                XERR_AB(sm_status == SAM_OK);
                /* Calling stat to get file size */
                sm_status = SAM_Stat(SAM_CLIENT_ID,(XCHAR *)dot_three_extn_file,&m_file_stat);
                XDEBUG_TRACE1_1("SAM_Stat returned with sm_status : 0x%x", sm_status);
                XERR_AB(sm_status == SAM_OK);

                XI64Set(&m_file_size,(const XI64 *)&m_file_stat.st_size);
                XDEBUG_TRACE1_2("m_file_size.DontUseIt[1] : 0x%x m_file_size.DontUseIt[0]", m_file_size.DontUseIt[1],m_file_size.DontUseIt[0]);
                /* Set m_total_bytes_read to 0 */
                XI64Set(&m_total_bytes_read,(const XI64 *)&ms_zero64);
                XERR_AB(sm_status == SAM_OK);
                break;
            case E_NET_SET_OPT_TYPE_INVALID:
            case E_NET_SET_OPT_TYPE_LAST:
            case E_NET_SET_OPT_TYPE_CHUNKED_ENCODING:
            case E_NET_SET_OPT_TYPE_SOCKET_PRIORITY:
            case E_NET_SET_OPT_TYPE_IP_TOS_VALUE:
            case E_NET_SET_OPT_TYPE_TCP_SEND_BUFFER_SIZE:	
            case E_NET_SET_OPT_TYPE_NET_JITTER:
            case E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT:
            case E_NET_SET_OPT_TYPE_MULTICAST_ADDRS:
            case E_NET_SET_OPT_TYPE_RANGE:
            case E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT:
            case E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT:
            case E_NET_SET_OPT_TYPE_STREAMING_TYPE:
                XDEBUG_TRACE1_2("p_set_opt_list[%d].type : %d", i, p_set_opt_list[i].type);
            default:
                break;
        }	
    }

XDEBUG_EXIT_POINT:
    return SAMStatusToMsStatus(sm_status);
}

MS_STATUS LOCAL_NET_LAYER::SAMStatusToMsStatus(SAM_STATUS sm_status)
{
    MS_STATUS  ms_status = MS_STATUS_ERROR; /* default to error */

    XDEBUG_DEFINE_FUNC_INFO("SAMStatusToMsStatus");

    switch (sm_status)
    {
        case SAM_OK:
        case SAM_EOF:
            ms_status = MS_STATUS_OK;
            break;
        case SAM_ERROR:
        case SAM_INVALID_HANDLE:
        case SAM_NOENT:
        case SAM_INVALID_ACCESS:
        case SAM_INVALID:
        case SAM_INVALID_PARAMETERS:
            ms_status = MS_STATUS_ERROR;
            break;

        case SAM_NO_SPACE:
            ms_status = MS_STATUS_NO_MEMORY;
            break;

        case SAM_IP_CONNECT_REQ_FAILED:
        case SAM_IP_NETWORK_DOWN:
        case SAM_SERVER_NOT_AVAILAVBLE:
            ms_status = MS_STATUS_NETWORK_ERROR;
            break;

        case SAM_IP_REQUEST_TIMEOUT:
            ms_status = MS_STATUS_NETWORK_TIMED_OUT;
            break;

        case SAM_MAX_SESSION_REACHED:
            ms_status = MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED;
            break;

        case SAM_ACCESS_FORBIDDEN:
            ms_status = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
            break;
        default:
            ms_status = MS_STATUS_ERROR;
            break;
    }
    XDEBUG_TRACE1_2("ms_status %d, ms_status %s", ms_status, MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

char* LOCAL_NET_LAYER::GetPhysicalFileNameFromURL(char *p_url)
{
    char *p_file_path = NULL;
    XBOOL is_local_file = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("GetPhysicalFileNameFromURL");

    if(NULL != (strstr(p_url,"127.0.0.1")))
    {
        is_local_file = XTRUE;
    }
    XDEBUG_TRACE1_1("is_local_file = %d",is_local_file);

    if(XTRUE == is_local_file)
    {
        p_file_path = strstr(p_url+7,"/") + BYTE_OFFSET_ONE;
        XDEBUG_TRACE1_1("addr_end = %s", p_file_path);
    }
    XDEBUG_TRACE1_1("file_path = %s", p_file_path);

    return p_file_path;
}

void LOCAL_NET_LAYER :: ReadRequestParamRange(char *text)
{
    size_t len = 0;
    char res[MAX_RANGE_STR_LENGTH] = {0};
    XI64 start_val = {0};
    XI64 end_val = {0};
    XI64 offset = {0};
    MS_STATUS ms_status = MS_STATUS_ERROR;
    char *p1 = NULL;
    char *p2 = NULL;
    XLONG phigh = 0;

    XDEBUG_DEFINE_FUNC_INFO("ReadRequestParamRange");

    p1 = strstr((const char*)text, (const char*)"-");

    /* Calculate the length of the substring which is left of '-' */
    len = p1-text;

    /* Find out the start value of the range offset */
    if(p1 != NULL)
    {
        strncpy(res, (const char*)text, len);
        res[len] = '\0';
        ms_status = MSUTILS::DecimalStrToXI64((const char *)res,&m_start_val,(const char **)&res);
        XDEBUG_TRACE1_3("ms_status = %d m_start_val.DontUseIt[1] = %ld m_start_val.DontUseIt[0] = %ld", ms_status, m_start_val.DontUseIt[1],m_start_val.DontUseIt[0]);
        XERR_AB(ms_status == MS_STATUS_OK);
    }
    /*avoiding '-' char and reading the end val*/
    if(p1 != NULL && *(p1+BYTE_OFFSET_ONE) != NULL)
    {
        p2 = (p1+BYTE_OFFSET_ONE);
        ms_status = MSUTILS::DecimalStrToXI64((const char *)p2,&m_end_val,(const char**)&p2);
        XDEBUG_TRACE1_3("ms_status = %d m_end_val.DontUseIt[1] = %ld m_end_val.DontUseIt[0] = %ld", ms_status, m_end_val.DontUseIt[1],m_end_val.DontUseIt[0]);
        XERR_AB(ms_status == MS_STATUS_OK);
    }

    /* case 1 : bytes=a- */
    if((!XI64Equal0(&start_val)) && (XI64Equal0(&end_val)))
    {
        XI64Sub(&offset,(const XI64 *)&m_file_size,(const XI64 *)&start_val);
    }
    else
    {
        XI64Sub(&offset,&m_end_val,&m_start_val);
        /* in case of range i.e inclusive of start value */
        XI64Add(&offset,(const XI64 *)&offset,(const XI64 *)&ms_one64);
    }

    /* Get m_range_length */
    XI64GetLong((const XI64 *)&offset,&phigh,&m_range_length);

    XDEBUG_EXIT_POINT:

    return;
}

void LOCAL_NET_LAYER::GetDotThreeExtnFileName(char *dot_3_ext_file, XULONG *flag)
{
    char *extn = NULL;

    /* Get the file extension */
    extn = strrchr((const char *)dot_3_ext_file,'.') + 1;

    if((NULL != extn) && strlen(extn) > 0)
    {
        /* Check for the STREAM file and set the corresponding mode */
        if(0 == strncmp(extn, "STR", 3))
        {
            *flag = (SAM_MODE_READ | SAM_MODE_VFS);
        }
        else
        {
            *flag = (SAM_MODE_READ | SAM_MODE_DFS);
        }
        /* move the pointer to reach the 4th byte in extn, xtvfs supports 8.3 format only */
        extn+=3;
        memset(extn,0,strlen(extn));
    }
}

int LOCAL_NET_LAYER::GetQuantumSize()
{
    XDEBUG_DEFINE_FUNC_INFO("GetQuantumSize");
    XDEBUG_ASSERT_ZERO("Not implemented");
    return 1;
}

uint8_t * LOCAL_NET_LAYER::GetSectorAlignedAddress(uint8_t *p_buffer_ptr)
{
    uint32_t align = 0;
    uint32_t remainder = 0;
    uint8_t *p_new_buffer_ptr = NULL;

    XDEBUG_DEFINE_FUNC_INFO("GetSectorAlignedAddress");

    align = GetSectorSize();

    if(NULL != p_buffer_ptr)
    {
        remainder = (uint32_t)p_buffer_ptr % align;
        p_new_buffer_ptr = (uint8_t *)((uint32_t)p_buffer_ptr + align - remainder);
    }
    XDEBUG_TRACE1_1("p_new_buffer_ptr = 0x%X", p_new_buffer_ptr);
    return p_new_buffer_ptr;
}

XULONG LOCAL_NET_LAYER::GetSectorSize(void)
{
    XULONG sector_size = 0;
    XLONG  high        = 0;

    XDEBUG_DEFINE_FUNC_INFO("GetSectorSize");

    XI64GetLong((const XI64 *)&s_xi64_sect_size, &high, &sector_size);
    XDEBUG_TRACE1_1("sector_size = %ld", sector_size);

    return sector_size;
}

uint32_t LOCAL_NET_LAYER::CalculateBytesToRead(uint32_t size)
{
    uint32_t sector_aligned_size = 0;
    uint32_t remainder = 0;
    uint32_t   sector_size = 0;

    XDEBUG_DEFINE_FUNC_INFO("CalculateBytesToRead");

    sector_size = (uint32_t)GetSectorSize();

    remainder = size % sector_size;
    sector_aligned_size = size + sector_size - remainder;

    XDEBUG_TRACE1_1("sector_aligned_size = %ld", sector_aligned_size);

    return sector_aligned_size;
}

