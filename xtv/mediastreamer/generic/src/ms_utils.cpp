/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file is POSIX specific (because of the poll()
  function), i.e. it will only work on a POSIX compliant OS.

  Utility functions used by mediastreamer filters.


  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h> /* for va_list */
#include <assert.h>

/* project include files */
extern "C" {
#include "x37_common.h"
#include "xtvtypes.h"
#include "ms_types.h"
#include "ms_xdebug.h" /* for PrintDebugInfo functions */
#include "ms_port.h" /* for gettimeinmilli() */
#include "config_mgr.h" /* to get the IsAbortEnabled from config file */
}
#include "ms_utils.hpp"
#include "destination.hpp"

#if !defined(EXCLUDE_WELL_KNOWN_LINT)
#include <stdio.h>
#endif

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UTILS_FILE_ID, "MS_UTILS");

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XI64 ms_zero64;
XI64 ms_max64;
XI64 ms_one64;
XI64 ms_minus_one64;
XI64 ms_invalid_pts;
int crash_variable =2;

unsigned long ms_max_ulong ;

char MSUTILS::StringBuff[MAX_STR_LEN];

#ifdef ENABLE_STACK_CHECK
MS_THREADS_INFO   MSUTILS::MsThreadsInfo[MS_MAX_THREADS];
#endif /* ENABLE_STACK_CHECK */

/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Stubs for functions which are missing due to lack of libc++ but should
   never be called within our C++ subset.
\*****************************************************************************/
#ifndef SYSTEM_TYPE_MOR_CDI  /* don't imp delete in MOR. see MSCQ1100698 */
#ifndef ENABLE_ABR /*ABR lib is using everything in c++ we can't enable this protective code then *\/ */
/*should never get here... we don't use delete*/

/* call to a pure virtual function happened... should never happen */

extern "C"
{
/** In some platforms, the function is not implemented, meaning
    that we should provide an implementation */
    void __cxa_pure_virtual(void);


    void __cxa_pure_virtual(void)
    {
	XDEBUG_DEFINE_FUNC_INFO("__cxa_pure_virtual");
	crash_variable -=1;
	XDEBUG_WARN1_2("is valud is %d, new value : %d ", crash_variable, 5/(crash_variable-1)) ;
	MS_ASSERT_ZERO("Pure virtual function call");
    }

#if !defined(STBS)
    void operator delete(void *)
    {
	XDEBUG_DEFINE_FUNC_INFO("operator delete");
	MS_ASSERT_ZERO("Operator delete may not be used");
    }
#endif /* STBS */

}
#endif /* #ifndef ENABLE_ABR */
#endif /* #ifndef SYSTEM_TYPE_MOR_CDI */


using namespace MSCPP;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void MSUTILS::Init(void)
{
    XI64SetLong(&ms_zero64, 0 , 0);
    XI64SetLong(&ms_max64, 0x7fffffff, 0xffffffff);
    XI64SetLong(&ms_one64, 0, 1);
    XI64SetLong(&ms_invalid_pts, 0x80000000, 0);
    XI64Sub(&ms_minus_one64, &ms_zero64, &ms_one64);
    ms_max_ulong = 0xFFFFFFFF;


#ifdef ENABLE_STACK_CHECK
    memset(MsThreadsInfo, 0, sizeof(MsThreadsInfo));
#endif /* ENABLE_STACK_CHECK */

    return;
}


/*===========================================================================*/
XULONG MSUTILS::XI64Low(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return low;
}

/*===========================================================================*/
XLONG MSUTILS::XI64Hi(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return high;
}

#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
uint32_t MSUTILS::uint64_t_low(uint64_t value)
{
    return (uint32_t)(value);
}

/*===========================================================================*/
uint32_t MSUTILS::uint64_t_high(uint64_t value)
{
    return (uint32_t)(value >> 32);
}

/*===========================================================================*/
uint64_t MSUTILS::uint32_to_uint64_t(uint32_t high, uint32_t low)
{
    return (((uint64_t) high) << 32U) | (uint64_t) low;
}

/*===========================================================================*/
uint64_t MSUTILS::XI64_to_uint64_t(_in_ const XI64 *p_xi64)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_XI64_to_uint64_t");
    XLONG       high_val_64;
    XULONG      low_val_64;
    uint32_t    high;
    uint32_t    low;
    uint64_t    uint64_t_value;

    /* should not be called for negative values */
    MS_ASSERT(XI64Negative(p_xi64) == XFALSE);

    XI64GetLong(p_xi64, &high_val_64, &low_val_64);

    high    = (uint32_t)high_val_64;
    low     = (uint32_t)low_val_64;

    uint64_t_value = (((uint64_t) high) << 32U) | (uint64_t)low;

    return uint64_t_value;
}
#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
MS_STATUS MSUTILS::XI64ToChar(
    _out_ char *str,
    _in_  const XI64 *p_num64,
    _in_  XULONG str_len)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_XI64ToChar");
    MS_STATUS ms_status = MS_STATUS_OK;

    if (sprintf (str, "%ld, %lu",XI64Hi(p_num64), XI64Low(p_num64)) < 0)
    {
	ms_status = MS_STATUS_ERROR;
    }

    XDEBUG_TRACE1_3("got XI64 (%ld, %lu), and returned %s",
		    XI64Hi(p_num64),
		    XI64Low(p_num64),
		    str);

    return ms_status;
}

/*===========================================================================*/
MS_STATUS MSUTILS::CharToXI64(
    _in_ const char 	*str,
    _out_ XI64 	*p_num64)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_CharToXI64");
    MS_STATUS 	 ms_status = MS_STATUS_OK;
    const char 	*p_chr;

    p_chr = strchr(str,',');
    if (p_chr != NULL)
    {
	XI64SetLong(p_num64, strtol(str,NULL,0), strtoul(p_chr+1,NULL,0));
    }
    else
    {
	ms_status = MS_STATUS_ERROR;
    }

    XDEBUG_TRACE1_3("got %s and returned XI64 (%ld, %lu)",
		    str,
		    XI64Hi(p_num64),
		    XI64Low(p_num64));

    return ms_status;
}
/*===========================================================================*/
MS_STATUS MSUTILS::XI64ToDecimalStr(
    _out_ char *str,
    _in_  const XI64 *p_num64,
    _in_  XULONG str_len)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_XI64ToDecimalStr");

    XULONG    j = 0;
    XULONG    num_str_len = 0;
    char      temp = 0;
    char      *value_str;
    XULONG    value_str_len;
    XI64      input;
    XI64      mod_val;
    XI64      mod_result;
    XLONG     mod_high;
    XULONG    mod_low;
    XBOOL     is_negative = XFALSE;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* if len is 0, or equal to 1 (null only)
       cannot convert the number to string */
    if (str_len <=1 )
    {
	MS_ASSERT_ZERO("str len is less than 1. "
		       " Failed to convert to string.");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Copy of the input parameters */
    XI64Set(&input, p_num64);
    value_str = str;
    value_str_len = str_len;

    /* If negative, move the value_str pointer and adjust the length */
    if(!XI64GE(&input, &ms_zero64))
    {
        is_negative = XTRUE;
        value_str[0] = '-';
        value_str++;
        value_str_len--;
    }

    XDEBUG_TRACE2_2("input=[%ld, %lu]",
		    XI64Hi(&input),
		    XI64Low(&input));

    /* itoa */
    j = 0U;
    XI64SetLong(&mod_val, 0, 10U);
    while ((!XI64Equal(&input, &ms_zero64)) &&
	   (j < value_str_len))
    {
        /* Calculate the modulus taking into account negative */
        XI64Div(&mod_result, &input, &mod_val);
        XI64Mul(&mod_result, &mod_result, &mod_val);
        if (is_negative)
        {
            XI64Sub(&mod_result, &mod_result, &input);
        }
        else
        {
            XI64Sub(&mod_result, &input, &mod_result);
        }
        XI64GetLong(&mod_result, &mod_high, &mod_low);
	MS_XERR_AB(mod_high == 0);

	value_str[j] = (char)(mod_low + '0');

	XI64Div(&input, &input, &mod_val);

        j++;
    }

    /* ensure null termination of the string */
    if (j == value_str_len)
    {
	/* if the len of the converted number
	   equal or larger than str len, we couldn't
	   convert the whole number - return error.
	   Put null termination just for safety */
	value_str[j-1] = '\0';
	XDEBUG_ERR1_3("Failed to convert num=[%ld, %lu] to str, given len=%lu "
		      "is not enough",
		      XI64Hi(p_num64),
		      XI64Low(p_num64),
		      str_len);
	MS_ASSERT_ZERO("str len is not enough for the given number. "
		       " Failed to convert to string.");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else if (j == 0U)
    {
	/* the number given to convert is 0.
           Need to place a zero string. */
	value_str[0] = '0';
	value_str[1] = '\0';
    }
    else /* a normal string - just put a null */
    {
	value_str[j] = '\0';
    }

    num_str_len = j;
    for (j = 0U; j < (num_str_len / 2); j++)
    {
	temp = value_str[j];
	value_str[j] = value_str[(num_str_len-j)-1];
	value_str[(num_str_len-j)-1] = temp;
    }

    XDEBUG_TRACE2_4("finish convert num=[%ld, %lu] to str=[%s] str_len=%lu.",
		    XI64Hi(p_num64),
		    XI64Low(p_num64),
		    str,
		    str_len);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
MS_STATUS MSUTILS::DecimalStrToXI64(
    _in_ const char *str,
    _out_  XI64 *p_num64,
    _out_  const char ** endptr)
{
    MS_STATUS ms_status = MS_STATUS_ERROR;
    int negative = 0;
    XI64 prev64, digit64, base64;
    const char *end;
    XBOOL digit_seen = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_DecimalStrToXI64");
    XDEBUG_TRACE2_1("given string is '%s'", str);
    XI64SetLong(p_num64, 0, 0U);
    XI64SetLong(&base64, 0, 10U);

    end = str;

    /* Remove leading spaces (' ') from the string*/
    while (isspace(*end))
    {
        end++;
    }

    /* Check for negative\positive character*/
    if (*end == '-')
    {
        negative = 1;
        end++;
    }
    else if (*end == '+')
    {
        end++;
    }
    else
    {
	/* just to suppress MISRA.IF.NO_ELSE warning */
    }

    while ((*end >= '0') && (*end <= '9'))
    {
        digit_seen = XTRUE;
        XI64SetLong(&digit64, 0, *end - '0');
        XI64Set(&prev64, p_num64);
        XI64Mul(p_num64, p_num64, &base64);
        if (negative)
        {
            XI64Sub(p_num64, p_num64, &digit64);
            XERR_GO(XI64GE(&prev64, p_num64) == XTRUE);
        }
        else
        {
            XI64Add(p_num64, p_num64, &digit64);
            XERR_GO(XI64GE(p_num64, &prev64) == XTRUE);
        }
        end++;
    }

    /*
     * If we haven't seen a digit return an error
     */
    if (digit_seen == XTRUE)
    {
        ms_status = MS_STATUS_OK;
    }

XDEBUG_EXIT_POINT:

    if (endptr)
    {
        *endptr = end;
    }
    return ms_status;
}

/*===========================================================================*/
void MSUTILS::Mod64(
    _out_ XI64 *p_result,
    _in_  XI64 *p_num64,
    _in_  const XI64 *p_mod_val64)
{
    XI64Set(p_result, &ms_zero64);

    /* p_result = num - ((num / mod_val) * mod_val) */
    XI64Div(p_result, p_num64, p_mod_val64);
    XI64Mul(p_result, p_result, p_mod_val64);
    XI64Sub(p_result, p_num64, p_result);

    return;
}

/*===========================================================================*/
void MSUTILS::XI64_to_xint64_t(
            _in_  const XI64 *p_xi64,
            _out_ xint64_t *p_xint64_t)
{
    XLONG       high_val_64;
    XULONG      low_val_64;
    int32_t     high;
    uint32_t    low;

    XI64GetLong(p_xi64, &high_val_64, &low_val_64);

    high    = (int32_t)high_val_64;
    low     = (uint32_t)low_val_64;

   *p_xint64_t = (((xint64_t) high) << 32U) | (xint64_t)low ;
    return;
}

/*===========================================================================*/
void MSUTILS::xint64_t_to_XI64(
               _in_ const xint64_t *p_xint64_t,
               _out_ XI64 *p_xi64)
{
    XLONG       high_val_64;
    XULONG      low_val_64;
    int32_t     high;
    uint32_t    low;

    high = xint64_t_high(p_xint64_t);
    low  = xint64_t_low(p_xint64_t);

    high_val_64 = (XLONG)high;
    low_val_64  = (XULONG)low;

    XI64SetLong(p_xi64, high_val_64, low_val_64);
    return;
}

/*===========================================================================*/
void MSUTILS::SplitHeader(
    _in_ const DEST_CONTENT_HEADER      *p_header,
    _in_ unsigned int           	packet_size,
    _in_ XULONG                 	split_point,
    _out_ DEST_CONTENT_HEADER   	*p_begin,
    _out_ DEST_CONTENT_HEADER   	*p_end)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_SplitHeader");
    XULONG  num_packets;
    XI64    temp_packet_num64;
    XI64    split_packet_time_stamp = {{0,0}};
    XI64    split_packet_num64;
/*     DEST_CONTENT_HEADER begin = {0}; */
/*     DEST_CONTENT_HEADER end = {0}; */

    /* argument checks assert that pointers aren't null */
    MS_ASSERT((p_header!=XNULL) &&
	      ((p_begin != XNULL) || (p_end != XNULL)));

    XDEBUG_TRACE3_2("IN split_point = %d, header = %s", split_point,
		    MSUTILS::HeaderToString(p_header));

    MS_ASSERT(split_point <= DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header));

/*     if (split_point >= DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header)) */
/* 	/\* after whole header *\/ */
/*     { */
/* 	begin = *p_header; */
/*     } */

/*     else  */

    if (split_point <= p_header->garbage_bytes_before) /* in garbage_bytes_before */
    {
	if (p_begin)
	{
	    *p_begin = *p_header;
	    p_begin->is_end_of_file = XFALSE;
	    p_begin->is_end_of_chunk = XFALSE;
	    p_begin->is_begin_of_file = p_header->is_begin_of_file;
	    p_begin->is_discontinuity = p_header->is_discontinuity;
	    p_begin->garbage_bytes_before = split_point;
	    p_begin->packet_bytes_data = 0;
	    p_begin->garbage_bytes_after = 0;
	}

	if (p_end)
	{
	    *p_end = *p_header;
	    p_end->is_begin_of_file = XFALSE;
	    p_end->is_discontinuity = XFALSE;
	    p_end->garbage_bytes_before =
		p_header->garbage_bytes_before - split_point;
	}
    }

    else if (split_point <=
	     ( p_header->garbage_bytes_before + p_header->packet_bytes_data))

	/* in packet_bytes_data */
    {
	/* truncate split_point to be relative to content_data, to ease calculations */
	split_point -= p_header->garbage_bytes_before;

	/* calculate the number of the last packet whole header */
	XI64SetLong(&temp_packet_num64, 0,
		    (p_header->offset_into_first_packet +
		     p_header->packet_bytes_data) / packet_size);
	XI64Add(&temp_packet_num64, &temp_packet_num64, &p_header->first_packet_number);

	/* Calculate the packet number of the split point */
	XI64SetLong(&split_packet_num64, 0,
		    (p_header->offset_into_first_packet + split_point) / packet_size);
	XI64Add(&split_packet_num64, &split_packet_num64, &p_header->first_packet_number);

	if (XI64GR(&temp_packet_num64, &p_header->first_packet_number))
	{
	    /* get the time of the packet in the split point */
	    Interpolate(&p_header->first_packet_number,
			&p_header->first_packet_time_stamp,
			&temp_packet_num64,
			&p_header->last_packet_time_stamp,
			&split_packet_num64,
			&split_packet_time_stamp);
	}

        if (p_begin)
	{
	    *p_begin = *p_header;
	    if (split_point < p_header->packet_bytes_data) /* before end */
	    {
		p_begin->is_end_of_file = XFALSE;
		p_begin->is_end_of_chunk = XFALSE;
		p_begin->is_end_of_key_frame = XFALSE;
		p_begin->is_end_of_reverse_block = XFALSE;
	    }
	    p_begin->packet_bytes_data = split_point;
	    p_begin->last_packet_time_stamp = split_packet_time_stamp;
	    p_begin->garbage_bytes_after = 0;
	}

        if(p_end)
	{
	    *p_end = *p_header;
	    p_end->garbage_bytes_before = 0;
	    if (split_point > 0) /* after begining */
	    {
		p_end->is_begin_of_file = XFALSE;
		p_end->is_discontinuity = XFALSE;
		p_end->is_begin_of_key_frame = XFALSE;
                p_end->is_begin_of_reverse_block = XFALSE;
	    }
	    p_end->packet_bytes_data = p_header->packet_bytes_data - split_point;
	    if ((p_header->offset_into_first_packet + split_point) < packet_size)
	    {  /* in first packet */
		p_end->offset_into_first_packet += split_point;
	    }
	    else
	    { /* not in first packet */
		p_end->offset_into_first_packet =
		    (split_point + p_header->offset_into_first_packet) % packet_size;

		num_packets = (p_header->offset_into_first_packet + split_point) /
		    packet_size;

		XI64SetLong(&temp_packet_num64, 0, num_packets);
		XI64Add(&p_end->first_packet_number, &p_header->first_packet_number,
			&temp_packet_num64);
	    }
	    p_end->first_packet_time_stamp = split_packet_time_stamp;
	}
    }

    /* in garbage_bytes_after */
    else
    {
	/* truncate split_point to be relative to garbage_bytes_after */
	split_point -=
	    (p_header->garbage_bytes_before + p_header->packet_bytes_data);

	if (p_begin)
	{
	    *p_begin = *p_header;
	    p_begin->garbage_bytes_after = split_point;
	}

	if (p_end)
	{
	    *p_end = *p_header;
	    p_end->garbage_bytes_before = 0;
	    p_end->packet_bytes_data = 0;
	    p_end->garbage_bytes_after = p_header->garbage_bytes_after - split_point;
	}

	/* this case of splitting in garbage_bytes_after doesn't make sense,
	   if decided to remove the assert, need to review all the parmas that are sets in the 'if' above */
	MS_ASSERT("are you sure you want to split the header at the middle of g_after?");
    }


    /* the next code of updating the num_bytes num_bytes_aux fields is the same for all cases */
    if (p_begin)
    {
	if((p_begin->packet_bytes_data + p_begin->garbage_bytes_after + p_begin->garbage_bytes_before) > p_header->num_bytes)
	{
	    p_begin->num_bytes = p_header->num_bytes;
	    p_begin->num_bytes_aux = (p_begin->packet_bytes_data + p_begin->garbage_bytes_after + p_begin->garbage_bytes_before) - p_header->num_bytes;
	}
	else
	{
	    p_begin->num_bytes = (p_begin->packet_bytes_data + p_begin->garbage_bytes_after + p_begin->garbage_bytes_before);
	    p_begin->num_bytes_aux = 0;
	}
    }

    if (p_end)
    {
	if((p_end->packet_bytes_data + p_end->garbage_bytes_after + p_end->garbage_bytes_before) > p_header->num_bytes)
	{
	    p_end->num_bytes = p_header->num_bytes;
	    p_end->num_bytes_aux = (p_end->packet_bytes_data + p_end->garbage_bytes_after + p_end->garbage_bytes_before) - p_header->num_bytes;
	}
	else
	{
	    p_end->num_bytes = (p_end->packet_bytes_data + p_end->garbage_bytes_after + p_end->garbage_bytes_before);
	    p_end->num_bytes_aux = 0;
	}

	/* Split always takes the IV and transcode append point to the "begin" header.
	   NOTE: There's no case where MS has to send garbage data along with IV and discontinuity indicator;
	   If ever such a scenario happens (split in garbage bytes before when there's an IV present)
	   then the logic is to send the IV and append point indication only for the garbage (begin) header. */
	p_end->drm_info.iv_info.is_valid = XFALSE;
	p_end->is_transcode_discontinuity = XFALSE;
    }

    if(XTRUE == p_header->is_secure)
    {
    /* assign PACKET_DESC pointer to both Begin & End Headers according to the Split Point created above */
    XULONG split_point_bytes;
    XULONG count_of_packets=0;
    XULONG byte_count;
    PACKET_DESC *p_packet_desc_curr;

    if(p_begin)
    {
        /* Begin header is not NULL.
        1.Get the split point i.e count of bytes present in Begin header
        */
        split_point_bytes = p_begin->packet_bytes_data + p_begin->garbage_bytes_after + p_begin->garbage_bytes_before;

        /* 2. Traverse to the packet corresponding to split point to get count of packets in Begin Header */
        byte_count = 0;
        for(p_packet_desc_curr = p_header->p_packet;
            (p_packet_desc_curr != NULL) && (split_point_bytes >= (p_packet_desc_curr->es_data_size + p_packet_desc_curr->pes_header_size));
            p_packet_desc_curr = p_packet_desc_curr->next)
        {
            split_point_bytes  = split_point_bytes  - (p_packet_desc_curr->es_data_size + p_packet_desc_curr->pes_header_size);
            byte_count +=  (p_packet_desc_curr->es_data_size + p_packet_desc_curr->pes_header_size);
            count_of_packets++;
        }

        /* 3. update the count of packets, packet list pointer and byte count accordingly */
        p_begin->p_packet = p_header->p_packet;
        p_begin->no_of_packet = count_of_packets;
        p_begin->packet_bytes_data = byte_count; /* no of bytes of data occupied by packets in p_begin */
    }

    if(p_end)
    {
        /* End header is not NULL.
            1.Get the split point i.e count of bytes present in End header
        */
        split_point_bytes =
        (p_header->packet_bytes_data + p_header->garbage_bytes_before + p_header->garbage_bytes_after)-
        (p_end->packet_bytes_data + p_end->garbage_bytes_after + p_end->garbage_bytes_before);

        /* 2. Traverse to the packet corresponding to split point to get packet pointer and no of packets for End Header */
        byte_count = 0;
        for(p_packet_desc_curr = p_header->p_packet;
            (p_packet_desc_curr != NULL) && (split_point_bytes >= (p_packet_desc_curr->es_data_size+ p_packet_desc_curr->pes_header_size));
            p_packet_desc_curr = p_packet_desc_curr->next)
        {
            split_point_bytes  = split_point_bytes  - (p_packet_desc_curr->es_data_size + p_packet_desc_curr->pes_header_size);
            byte_count +=  (p_packet_desc_curr->es_data_size+ p_packet_desc_curr->pes_header_size);
            count_of_packets++;
        }

        /* 3. update the count of packets and packet list pointer accordingly */
        p_end->p_packet = p_packet_desc_curr;
        p_end->no_of_packet = p_header->no_of_packet - count_of_packets;
        p_end->packet_bytes_data = p_header->packet_bytes_data - byte_count; /* no of bytes of data occupied by packets in p_end */
    }
    }

    XDEBUG_TRACE3_1("OUT first_part = %s", MSUTILS::HeaderToString(p_begin));
    XDEBUG_TRACE3_1("OUT second_part = %s", MSUTILS::HeaderToString(p_end));

    /* TODO: fix the end of frame parameter, currently it was ignored */
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*===========================================================================*/
const char *MSUTILS::HeaderToString(_in_ const DEST_CONTENT_HEADER *p_header)
{
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
    if (p_header)
    {
       snprintf(StringBuff, MAX_STR_LEN,
              "{chunk_id=0x%x,bof=%d,g_before=%lu,first_p=%lu,first_t=%lu,"
              "offset=%lu,packet_bytes_data=%lu,num_byte=%lu, num_byte_aux=%lu,num_packets=%lu,slast_t=%lu,eorb=%d,bokf=%d,eokf=%d,"
              "dvb=%d,id=%lu,g_after=%lu,eof=%d,eoc=%d,discont=%d,sync=%d,"
              "drm_info.sub_license_info.is_valid=%s,drm_info.sub_license_info.length=%d}",
              p_header->chunk_number,
              p_header->is_begin_of_file,
              p_header->garbage_bytes_before,
              XI64Low(&p_header->first_packet_number),
              XI64Low(&p_header->first_packet_time_stamp),
              p_header->offset_into_first_packet,
              p_header->packet_bytes_data,
              p_header->num_bytes,
              p_header->num_bytes_aux,
              p_header->no_of_packet,
              XI64Low(&p_header->last_packet_time_stamp),
              p_header->is_end_of_reverse_block,
              p_header->is_begin_of_key_frame,
              p_header->is_end_of_key_frame,
              p_header->is_dvb_i_frame,
              p_header->i_frame_id,
              p_header->garbage_bytes_after,
              p_header->is_end_of_file,
              p_header->is_end_of_chunk,
              p_header->is_discontinuity,
              p_header->sync_number,
              ((p_header->drm_info.sub_license_info.is_valid == XTRUE)? "XTRUE":"XFALSE"),
              p_header->drm_info.sub_license_info.length);
    }
    else
    {
	sprintf(StringBuff, "NULL");
    }
#endif

    return StringBuff;
}

/*===========================================================================*/
const char *MSUTILS::HeaderPointersToString(_in_ const DEST_CONTENT_HEADER *p_header)
{
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
    if (p_header)
    {
       snprintf(StringBuff, MAX_STR_LEN,
              "{packet_bytes_data=%lu,num_byte=%lu,p_src=%p,num_byte_aux=%lu,p_src_aux=%p,"
              "num_packet=%lu, packet_list=%p,1st packet = (%ld, %lu) }",
              p_header->packet_bytes_data,
              p_header->num_bytes,
              p_header->p_src,
              p_header->num_bytes_aux,
              p_header->p_src_aux,
              p_header->no_of_packet,
              p_header->p_packet,
              XI64Hi(&p_header->first_packet_number),
              XI64Low(&p_header->first_packet_number));
    }
    else
    {
	sprintf(StringBuff, "NULL");
    }
#endif

    return StringBuff;
}

/*===========================================================================*/
const char *MSUTILS::HeaderDrmInfoToString(_in_ const DEST_CONTENT_HEADER *p_header)
{
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
    if (p_header)
    {
	snprintf(StringBuff, MAX_STR_LEN,
		 "{drm_info.sub_license_info.is_valid=%s,drm_info.sub_license_info.length=%d,"
		 "drm_info.sub_license_info.info=%p,"
		 "drm_info.raw_license_info.is_valid=%s,drm_info.raw_license_info.length=%d,"
		 "drm_info.raw_license_info.p_buf=%p,"
		 "drm_info.iv_info.is_valid=%s,drm_info.iv_info.length=%d,"
		 "drm_info.iv_license_info.p_buf=%p"
		 "is_transcode_discontinuity=%s" ,
		 ((p_header->drm_info.sub_license_info.is_valid == XTRUE)? "XTRUE":"XFALSE"),
		 p_header->drm_info.sub_license_info.length,
		 p_header->drm_info.sub_license_info.info,
 		 ((p_header->drm_info.raw_license_info.is_valid == XTRUE)? "XTRUE":"XFALSE"),
		 p_header->drm_info.raw_license_info.length,
		 p_header->drm_info.raw_license_info.p_buf,
		 ((p_header->drm_info.iv_info.is_valid == XTRUE)? "XTRUE":"XFALSE"),
		 p_header->drm_info.iv_info.length,
		 p_header->drm_info.iv_info.p_buf,
		 ((p_header->is_transcode_discontinuity == XTRUE)? "XTRUE":"XFALSE"));
    }
    else
    {
	sprintf(StringBuff, "NULL");
    }
#endif

    return StringBuff;
}
/*===========================================================================*/
const char *MSUTILS::PlaybackModeToString(_in_ const PLAYBACK_MODE mode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_PlaybackModeToString");

    switch(mode)
    {
	case E_PB_MODE_INVALID:
	    return "E_PB_MODE_INVALID";
	case E_PB_MODE_SMOOTH:
	    return "E_PB_MODE_SMOOTH";
	case E_PB_MODE_I_FRAMES_FORWARD:
	    return "E_PB_MODE_I_FRAMES_FORWARD";
	case E_PB_MODE_I_FRAMES_REVERSE:
	    return "E_PB_MODE_I_FRAMES_REVERSE";
	case E_PB_MODE_REVERSE_BLOCKS:
	    return "E_PB_MODE_REVERSE_BLOCKS";
	case E_PB_MODE_DSFF:
	    return "E_PB_MODE_DSFF";
	case E_PB_MODE_LAST:
	    return "E_PB_MODE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PLAYBACK_MODE to print");
    return "Illegal PLAYBACK_MODE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*===========================================================================*/
void MSUTILS::Interpolate(
    _in_  const XI64 *p_x1,
    _in_  const XI64 *p_y1,
    _in_  const XI64 *p_x2,
    _in_  const XI64 *p_y2,
    _in_  const XI64 *p_x,
    _out_ XI64 *p_y)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_Interpolate");

    XI64 x_diff64;
    XI64 y_diff64;
    XI64 offset_from_x1;

    XDEBUG_TRACE3_5("IN x1 = %lu, y1 = %lu, "
		    "x2 = %lu, y2 = %lu, x = %lu",
		    XI64Low(p_x1), XI64Low(p_y1),
		    XI64Low(p_x2), XI64Low(p_y2),
		    XI64Low(p_x));

    MS_ASSERT(XI64GE(p_x2, p_x1));
    MS_ASSERT(XI64GE(p_y2, p_y1));

    XI64Sub(&x_diff64, p_x2, p_x1);

    /* there is a difference between x1 and x2 - we can continue */
    if(!XI64Equal(&x_diff64, &ms_zero64))
    {
	/*
	  y = ((y_diff * offset_from_x1)/x_diff) + y1
	*/
	XI64Sub(&offset_from_x1, p_x, p_x1);
	XI64Sub(&y_diff64, p_y2, p_y1);
	XI64Mul(p_y, &y_diff64, &offset_from_x1);
	XI64Div(p_y, p_y, &x_diff64);
	XI64Add(p_y, p_y, p_y1);
    }
    /* first x equals last x and split offset equals zero */
    else
    {
	MS_ASSERT(XI64Equal(p_y1, p_y2) &&
		  XI64Equal(p_x, p_x1));

	*p_y = *p_y1;
    }

    XDEBUG_TRACE3_1("OUT interpolated y  = %lu",
		    XI64Low(p_y));
}

/*===========================================================================*/
unsigned int MSUTILS::Lcm(_in_    unsigned int 	num1,
			  _in_    unsigned int 	num2)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_Lcm");
    unsigned int bigger, smaller, lcm;

    XDEBUG_TRACE3_2("IN num1 = %d, num2 = %d", num1, num2);

    bigger = MAX(num1, num2);
    smaller = MIN(num1, num2);

    for( lcm = bigger; (lcm % smaller); lcm += bigger){}

    XDEBUG_TRACE3_3("OUT lcm (%d, %d) = %d", num1, num2, lcm);

    return lcm;
}

/*===========================================================================*/
void MSUTILS::PadBufferWithNullPackets(
    _in_out_ char   *p_buffer,
    _in_     XULONG  packet_size,
    _in_     XULONG  nbytes,
    _in_     bool  do_sync)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_UTILS_PadBufferWithNullPackets");

    char   *p_padding = p_buffer;
    XULONG msync_buffer_start_address = 0;
    XULONG packets_counter = 0;
    XULONG num_packets_added = 0;
    XULONG bytes_counter = 0;
    XUCHAR null_packet_header[4];
    XULONG payload_size = packet_size - 4;

    /* number of bytes to write must be multiple of packet_size */
    MS_ASSERT((nbytes % packet_size) == 0);

    /* calculate the number of packets to write */
    num_packets_added = nbytes / packet_size;

    /* build null packet header */
    null_packet_header[0] = 0x47; /* sync byte */
    null_packet_header[1] = 0x1F; /* null packet PID 0x1FFFF */
    null_packet_header[2] = 0xFF; /* null packet PID 0x1FFFF */
    null_packet_header[3] = 0x10; /* mark only payload exist */


    /* fill the buffer */
    bytes_counter = 0;
    for (packets_counter = 0;
	 ((packets_counter < num_packets_added) && (bytes_counter < nbytes));
	 ++packets_counter)
    {
	/* copy null packet header */
	memcpy(p_padding, null_packet_header, 4);
	p_padding += 4;

	/* set the payload bytes as zeros */
	memset(p_padding, 0, payload_size);
	p_padding += payload_size;

	/* update the bytes counter */
	bytes_counter += packet_size;
    } /* for */

    /* calc buffer start address for memsync. Need to be aligned to page size */
    msync_buffer_start_address =
#ifdef ENABLE_LP64_SUPPORT
    (XULONG)ROUND_DOWN((uintptr_t)p_buffer, MS_PORT_GetPageSize());
#else
	(XULONG)ROUND_DOWN((int)p_buffer, MS_PORT_GetPageSize());
#endif /*ENABLE_LP64_SUPPORT*/

    if (do_sync)
    {
	/* call msync on the destination buffer, so that we can use it.
	   memsync len = start null offset - start of the msync buffer - 1 + num null bytes */
#ifdef ENABLE_LP64_SUPPORT
    MS_PORT_MemSync((char *)msync_buffer_start_address,
		        (uintptr_t)(((p_buffer - msync_buffer_start_address) - 1) + nbytes));
#else
	MS_PORT_MemSync((char *)msync_buffer_start_address,
		        (int)(((p_buffer - msync_buffer_start_address) - 1) + nbytes));
#endif /*ENABLE_LP64_SUPPORT*/
    }

    /* verify that the padidng was at exact amount */
    MS_ASSERT((packets_counter == num_packets_added) &&
	      (bytes_counter == nbytes));

    XDEBUG_TRACE1_3("Buffer p_buffer=0x%x, Added %d packets, %d bytes",
		    p_buffer,
		    packets_counter,
		    bytes_counter);
    return;
}

/*===========================================================================*/
void MSUTILS::RoundDown64(_in_ const XI64 *p_num,
			  _in_ const XI64 *p_unit,
			  _out_ XI64 *p_result)
{
    /* result = ((num / unit) * unit) */
    XI64Div(p_result, p_num, p_unit);
    XI64Mul(p_result, p_result, p_unit);

    return;
}

/*===========================================================================*/
void MSUTILS::RoundUp64(_in_ const XI64 *p_num,
			_in_ const XI64 *p_unit,
			_out_ XI64 *p_result)
{
    XI64 temp64;

    XI64Add(&temp64, p_num, p_unit);
    XI64Sub(&temp64, &temp64, &ms_one64);

    /* result = round_down (num + unit - 1)  */
    RoundDown64(&temp64, p_unit, p_result);

    return;
}

/*===========================================================================*/
uint32_t MSUTILS::CalcualateTimeDiff(_in_ uint32_t 	start_time,
				     _in_ uint32_t 	end_time)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_CalcualateTimeDiff");
    uint32_t diff;

    if (end_time >= start_time) /* normal behaviour */
    {
	diff  = end_time - start_time;
    }
    else   /* wrap-around occured */
    {
	diff = ((uint32_t)UINT32_MAX - start_time) + end_time;
	XDEBUG_TRACE2_3("wrap-around detected: start = %u, end = %u, "
			"diff = %u", start_time, end_time, diff);
    }

    XDEBUG_TRACE3_3("start_time = %u, end_time = %u, diff = %u",
		    start_time, end_time, diff);

    return diff;
}

/*===========================================================================*/
void MSUTILS::ConvertMdiPacketNumberToBytes(
    _in_  const XI64             *p_packet_number,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_ConvertMdiPacketNumberToBytes");
    XI64 packet_size64;
    XI64 number_of_packets64;
    MS_ASSERT(packet_size != 0);

    if(!XI64Equal0(p_packet_number))
    {
	XI64SetLong(&packet_size64, 0, packet_size);

	/* calculate the number of packets. Since MDI indexing starts
	   from zero, the number of packets is the packet_number + 1 */
	XI64Add(&number_of_packets64, p_packet_number, &ms_one64);

	/* multiple number of packets by packet size */
	XI64Mul(p_bytes, &number_of_packets64, &packet_size64);
    }
    else
    {
	XI64Set(p_bytes, &ms_zero64);
	XDEBUG_ERR1_0("Got packet number 0. edge case with MDI API - "
		      "how to diff between 1 packet with index 0 to"
		      "0 packets case.");
    }

    return;
}

/*===========================================================================*/
void MSUTILS::ConvertBytesToMdiPacketNumber(
    _in_  const XI64            *p_bytes,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_ConvertBytesToMdiPacketNumber");
    XI64 packet_size64;
    MS_ASSERT(packet_size != 0);

    XI64SetLong(&packet_size64, 0, packet_size);

    /* divide bytes by packet size */
    XI64Div(p_packet_number, p_bytes, &packet_size64);

    if (!XI64Equal0(p_packet_number))
    {
	XI64Sub(p_packet_number, p_packet_number, &ms_one64);
    }
    else
    {
	XDEBUG_ERR1_0("Got packet number 0 before subtruct one!"
		      " edge case with MDI API - how to diff between "
		      " 1 packet with index 0 to 0 packets case.");
    }

    return;
}

/*===========================================================================*/
void MSUTILS::PrintPacket(_in_ char 	*p_title,
			  _in_ char 	*p_packet,
			  _in_ XULONG 	 packet_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintPacket");

    XULONG 		k = 0;
    int                 j = 0;
    char 		p_nibble[5];
    char                p_packet_line[100];

    XDEBUG_TRACE1_0(" ");
    XDEBUG_TRACE1_0(" ");
    XDEBUG_TRACE1_1(" ------%s------", p_title);

    XDEBUG_TRACE1_1("packet length is %d",packet_length);

    for(k=0; k<packet_length; k++)
    {
	sprintf(p_nibble, "%2X ", ((unsigned char*)p_packet)[k]);
	memcpy(p_packet_line + (j*3), p_nibble, 3);
	j++;
	if((k%18 == 0) && (k != 0))
	{
	    p_packet_line[19*3] = '\0';
	    XDEBUG_TRACE1_1("%s",p_packet_line);
	    memset(p_packet_line, 0, 100);
	    j = 0;
	}
    }

    /*printing the rest of the packet */
    p_packet_line[(packet_length%18)*3] = '\0';
    XDEBUG_TRACE1_1("%s",p_packet_line);

    XDEBUG_TRACE1_0(" ");
    XDEBUG_TRACE1_0(" ");
}

/*===========================================================================*/
char *MSUTILS::Strrchr(const char *s, int c)
{
    int last_index = strlen(s)-1;
    while (last_index >= 0)
    {
	if (s[last_index] == c)
	{
	    return (char*)&(s[last_index]);
	}
	--last_index;
    }
    return NULL;
}

/*===========================================================================*/
bool MSUTILS::SafeStringCopy(char *dest, const char *src, size_t max_len)
{
    bool res = false;
    if (strnlen(src, (max_len)) < max_len)
    {
        strncpy(dest, src, (max_len - 1));
        dest[max_len - 1] = 0x0;
        res = true;
    }
    return res;
}
/*===========================================================================*/


MS_STATUS MSUTILS::GetDirName(_in_  const char  *path,
			      _out_ char        dir[])
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSUTILS_GetDirName");
    MS_STATUS ms_status = MS_STATUS_OK;
    int j;

    XDEBUG_TRACE3_1("path = %s", (char*)path);

    /* if assert fails filename path is too long */
    MS_ASSERT(strlen(path) < MS_MAX_FILE_NAME);

    strcpy(dir, path);

    /* find index of first path separator from the end */
    for (j = strlen(dir); (dir[j] != MS_PATH_SEPARATOR) && (j != 0); j--)
    {
	;
    }

    if (j == 0)
    {
	/* note that we are NOT asserting here, as it is possible that
	   path does not contain directory. leave decision to caller */
	XDEBUG_TRACE2_1("Separator was not found in given path %s; "
			"Check separator", path);
	ms_status = MS_STATUS_ERROR;
    }

    /* set '\0' instead of the last path separator */
    dir[j] = 0;

    return ms_status;
}


/*===========================================================================*/
void MSUTILS::FlushAllPagesContainingGivenBuffer(char* p_buffer_address, XULONG length)
{
    XDEBUG_DEFINE_FUNC_INFO("MSUTILS::FlushAllPagesContainingGivenBuffer");
    static XULONG 	page_size = MS_PORT_GetPageSize();
    XULONG 		num_byte_to_add_for_alignment;

    /* when calling msync, the buffer need to be aligned to PAGE_SIZE */
    num_byte_to_add_for_alignment = (XULONG) p_buffer_address % page_size;
    XDEBUG_TRACE1_3("Flush address = %p  length = %d, num_byte_to_add_for_alignment = %d",
		    p_buffer_address, length, num_byte_to_add_for_alignment);

    MS_PORT_MemSync((char *)(p_buffer_address - num_byte_to_add_for_alignment),
		    (length + num_byte_to_add_for_alignment));
}

void MSUTILS::RemoveAuxFromHeader(_in_out_ DEST_CONTENT_HEADER *p_header)
{

    XDEBUG_DEFINE_FUNC_INFO("MSUTILS:: RemoveAuxFromHeader");
    XULONG      left_bytes_to_remove;


    XDEBUG_TRACE1_4("Before remove: num_byte_aux = %lu, garbage_bytes_after = %lu, "
		    "packet_bytes_data = %lu, garbage_bytes_before = %lu",
		    p_header->num_bytes_aux, p_header->garbage_bytes_after,
		    p_header->packet_bytes_data, p_header->garbage_bytes_before);

    /* clear num_bytes_aux */
    left_bytes_to_remove = p_header->num_bytes_aux;
    p_header->num_bytes_aux = 0;

    /* [ G_after  | ..... |  G_before  |  Data ] */
    /* [ G_after  | ..... |  G_before  |  Data | G_after] */
    if (left_bytes_to_remove <= p_header->garbage_bytes_after)
    {
	p_header->garbage_bytes_after -= left_bytes_to_remove;
    }
    else
    {
	/* clear garbage_bytes_after */
	left_bytes_to_remove -= p_header->garbage_bytes_after;
	p_header->garbage_bytes_after = 0;

	/* [  Data | G_after  | ..... |  G_before ] */
	/* [  Data | G_after  | ..... |  G_before |  Data  ] */
	if (left_bytes_to_remove <= p_header->packet_bytes_data)
	{
	    p_header->packet_bytes_data -= left_bytes_to_remove;
	}
	else /* [  G_before | Data | G_after  | ..... |  G_before ] */
	{
	    /* clear packet_bytes_data */
	    left_bytes_to_remove -= p_header->packet_bytes_data;
	    p_header->packet_bytes_data = 0;

	    MS_ASSERT(left_bytes_to_remove < p_header->garbage_bytes_before);
	    p_header->garbage_bytes_before -= left_bytes_to_remove;
	}
    }

    XDEBUG_TRACE1_4("After remove: num_byte_aux = %lu, garbage_bytes_after = %lu, "
                    "packet_bytes_data = %lu, garbage_bytes_before = %lu",
                    p_header->num_bytes_aux, p_header->garbage_bytes_after,
                    p_header->packet_bytes_data, p_header->garbage_bytes_before);

}
#ifdef ENABLE_STACK_CHECK
/*===========================================================================*/
void MSUTISL::STACKCHECK_AddThread(MS_PORT_THREAD_TYPE thread_type)
    PUBFUNC XBOOL MS_UTILS_IsNetworkError(_in_ MS_STATUS ms_status)
{
    XBOOL return_val = XTRUE ;
    switch(ms_status)
    {
	case MS_STATUS_NETWORK_ERROR:
	case MS_STATUS_NETWORK_TIMED_OUT:
	case MS_STATUS_NETWORK_RESET:
	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_NETWORK_ERR_CONTENT_EXPORT_RESTRICTED:
	case MS_STATUS_NETWORK_ERR_RESOURCE_CONFLICT:
	case MS_STATUS_NETWORK_ERR_INTERNAL_SERVER_ERROR:
	case MS_STATUS_NETWORK_ERR_UNAUTHORIZED:
	case MS_STATUS_NETWORK_ERR_PAYMENT_REQUIRED:
	case MS_STATUS_NETWORK_ERR_FORBIDDEN:
	case MS_STATUS_NETWORK_ERR_PROXIMITY_CHECK_FAILED:
	case MS_STATUS_NETWORK_ERR_AUTHENTICATION_FAILED:
	case MS_STATUS_NETWORK_ERR_SERVER_ENTITLEMENT_FAILED:
	case MS_STATUS_NETWORK_ERR_CONTENT_EXPORT_DISABLED:
	case MS_STATUS_NETWORK_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	case MS_STATUS_NETWORK_ERR_METHOD_NOT_ALLOWED:
	case MS_STATUS_NETWORK_ERR_NOT_ACCEPTABLE:
	case MS_STATUS_NETWORK_ERR_PROXY_AUTHENTICATION_REQUIRED:
	case MS_STATUS_NETWORK_ERR_REQUEST_TIMEOUT:
	case MS_STATUS_NETWORK_ERR_CONFLICT:
	case MS_STATUS_NETWORK_ERR_GONE:
	case MS_STATUS_NETWORK_ERR_LENGTH_REQUIRED:
	case MS_STATUS_NETWORK_ERR_PRECONDITION_FAILED:
	case MS_STATUS_NETWORK_ERR_REQUEST_ENTITY_TOO_LARGE:
	case MS_STATUS_NETWORK_ERR_REQUEST_URI_TOO_LONG:
	case MS_STATUS_NETWORK_ERR_UNSUPPORTED_MEDIA_TYPE:
	case MS_STATUS_NETWORK_ERR_EXPECTATION_FAILED:
	case MS_STATUS_NETWORK_ERR_NOT_IMPLEMENTED:
	case MS_STATUS_NETWORK_ERR_BAD_GATEWAY:
	case MS_STATUS_NETWORK_ERR_SERVICE_UNAVAILABLE:
	case MS_STATUS_NETWORK_ERR_GATEWAY_TIMEOUT:
	case MS_STATUS_NETWORK_ERR_VERSION_NOT_SUPPORTED:
	case MS_STATUS_LAST:
	    return_val = XTRUE;
	default:
	    return_val = XFALSE;
    }
    return return_val ;
}

/*===========================================================================*/
{
    unsigned long sp;
    XDEBUG_DEFINE_FUNC_INFO("MS_STACKCHECK_AddThread");
    unsigned long stack_size = 0u;
    static int index = 0;

    /* @note this function assumes to be called only at init time
       when threads are being created.
       We do not look for a free slot in the threads array, only use a
       growing index, since all threads should be loaded at init time, one
       by one */

    GetThreadStackSize(thread_type, &stack_size);

    XDEBUG_TRACE1_4("STACK_CK: ADD[pid=%d,tid=%d]: sp=0x%x, stack_size=%lu.",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID(),
		    &sp,
		    stack_size);

    if (index < MS_MAX_THREADS)
    {
	MsThreadsInfo[index].stack_size = stack_size;
	MsThreadsInfo[index].thread_id  = MS_PORT_GetThreadID();
	MsThreadsInfo[index].pid        = MS_PORT_GetProcessID();
	MsThreadsInfo[index].stack_base_addrs = (unsigned long)&sp;
	MsThreadsInfo[index].max_usage_sampled   = 0;
	MsThreadsInfo[index].is_in_stack_checking = XFALSE;
	MsThreadsInfo[index].is_valid   = XTRUE;
	index++;
    }
    else
    {
	XDEBUG_ERR1_1("Failed to add thread to stack check array, num threads=%d.",
		      index);
	MS_ASSERT_ZERO("Failed to add thread to stack check array");
    }

    return;
}

/*===========================================================================*/
int MSUTILS::STACKCHECK_Check(void)
{
    int    stack_usage = 0;
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_STACKCHECK_Check");
    int    i = 0;
    int    remaining = 0;
    XULONG thread_id = MS_PORT_GetThreadID();

    for (i = 0; i < MS_MAX_THREADS; i++)
    {
	if ((MsThreadsInfo[i].is_valid == XTRUE) &&
	    (thread_id == MsThreadsInfo[i].thread_id))
	{
	    break;
	}
    }

    if ((i < MS_MAX_THREADS) && (MsThreadsInfo[i].is_in_stack_checking == XFALSE))
    {
	MsThreadsInfo[i].is_in_stack_checking = XTRUE;

	/* total_stack_size - (start pointer - current pointer) */
	stack_usage = MsThreadsInfo[i].stack_base_addrs - (unsigned long)&stack_usage;
	/* get abs value, to support cases that the stack address increasing
	   or decreasing */
	if (stack_usage < 0)
	{
	    stack_usage *= -1;
	}
	if (stack_usage > MsThreadsInfo[i].max_usage_sampled)
	{
	    MsThreadsInfo[i].max_usage_sampled = stack_usage;
	}

	if (MsThreadsInfo[i].stack_size < stack_usage)
	{
	    remaining = 0;
	    XDEBUG_ERR1_7("STACK_CK[slot=%d,tid=%lu,pid=%lu]: OVERFLOW: total=%lu,sp=0x%x,cur=0x%x,used=%d",
			  i,
			  thread_id,
			  MsThreadsInfo[i].pid,
			  MsThreadsInfo[i].stack_size,
			  MsThreadsInfo[i].stack_base_addrs,
			  &stack_usage,
			  (int)stack_usage);

#define ENABLE_STACK_CHECK_ABORT
#ifdef ENABLE_STACK_CHECK_ABORT
	    MS_PRINT(("STACK_CK[tid=%lu, pid=%lu]: OVERFLOW: total=%lu,sp=0x%x,cur=0x%x,used=%d.\n ",
		      thread_id,
		      MsThreadsInfo[i].pid,
		      MsThreadsInfo[i].stack_size,
		      MsThreadsInfo[i].stack_base_addrs,
		      &stack_usage,
		      (int)stack_usage));
	    MS_PRINT(("aborting... "));
	    sleep(5);
	    i = 0;
	    i = 5 / i;
#endif /* ENABLE_STACK_CHECK_ABORT */
	}
	else
	{
	    remaining = MsThreadsInfo[i].stack_size - stack_usage;
	    /* if remaining size is less than 2KB, print warning
	       @note might be a LOT of warnings for threads with 4KB/6KB total stack size. */
	    if (remaining < 4*1024)
	    {
		XDEBUG_WARN1_7("STACK_CK[slot=%d,tid=%lu,pid=%lu]: total=%lu,sp=0x%x,cur=0x%x,left=%d",
			       i,
			       thread_id,
			       MsThreadsInfo[i].pid,
			       MsThreadsInfo[i].stack_size,
			       MsThreadsInfo[i].stack_base_addrs,
			       &stack_usage,
			       (int)remaining);
	    }

	} /* stack overflowed */

	MsThreadsInfo[i].is_in_stack_checking = XFALSE;
    } /* i < MS_MAX_THREADS && !in stack check */

    return remaining;
}
#endif /* ENABLE_STACK_CHECK */

/*---------------------------------------------------------------------------*/
/* static */ MS_STATUS MSUTILS::XStatusToMSStatus(XSTATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("XStatusToMSStatus");

    XDEBUG_TRACE1_0("in");

    switch (status)
    {
	case XSTATUS_IP_IMPORT_BAD_FILE:
	    return MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE;

	case XSTATUS_IP_USER_ABORT:
	    return MS_STATUS_NETWORK_IP_USER_ABORT;

	case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
	    return MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;

	case XSTATUS_IP_ERR_BAD_REQUEST:
	    return MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;

	case XSTATUS_IP_ERR_NAME_LOOKUP_FAILED:
	    return MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED;

	case XSTATUS_IP_ERR_NO_DATA:
	    return MS_STATUS_NETWORK_IP_ERR_NO_DATA;

	case XSTATUS_IP_ERR_PROTO_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR;

	case XSTATUS_IP_ERR_CONNECTION_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;

	case XSTATUS_IP_ERR_TCP_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_TCP_ERROR;

	case XSTATUS_IP_ERR_CONTENT_GONE:
	    return MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE;

	case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
	    XDEBUG_TRACE1_0("returning MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND");
	    return MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;

	case XSTATUS_IP_ERR_INVALID_URL:
	    return MS_STATUS_NETWORK_IP_ERR_INVALID_URL;

	case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
	    return MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED;

	case XSTATUS_IP_ERR_INTERNAL:
	    return MS_STATUS_NETWORK_IP_ERR_INTERNAL;

	case XSTATUS_IP_ERR_SERVER_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

	case XSTATUS_IP_ERR_UNSPECIFIED:
	    return MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED;

	case XSTATUS_IP_ERR_IP_NETWORK_DOWN:
	    return MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;

	case XSTATUS_IP_ERR_CONNECTION_REFUSED:
	    return MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;

	case XSTATUS_IP_ERR_CA_BAD_CARD:
	    return MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD;

	case XSTATUS_IP_ERR_CA_CONTENT_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR;

	case XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND:
	    return MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND;

	case XSTATUS_IP_ERR_CA_INTERNAL:
	    return MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL;

	case XSTATUS_IP_ERR_REQUEST_OUT_OF_RANGE:
	    return MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE;

	default:
	    MS_ASSERT_ZERO("Xstatus error not recognized");
	    break;
    }

    /* If we could not identify specific error - just return general error */
    return MS_STATUS_NETWORK_ERROR;
}


/*===========================================================================*/
MS_STATUS MSUTILS::GeneratePatPmtPackets(_in_ const PAT_PMT_INFO *p_pmt_info,
					 _out_  char *p_pat_pmt_data,
					 _in_out_  XULONG *pat_pmt_data_size)
{
    return PAT_PMT_GENERATOR::GetInstance()->GeneratePatPmtPackets(p_pmt_info, p_pat_pmt_data, pat_pmt_data_size);
}

extern "C"
{
    PUBFUNC void MSUTILS_AlignDown(_out_ XULONG *p_aligned_number,
				   _in_ XULONG number_to_align,
				   _in_ XULONG alignment_unit)
    {
	*p_aligned_number = (number_to_align / alignment_unit) * alignment_unit;
    }

    PUBFUNC void MSUTILS_AlignUp(_out_ XULONG *p_aligned_number,
				 _in_ XULONG number_to_align,
				 _in_ XULONG alignment_unit)
    {
	XULONG number_to_align_next_field ;
	number_to_align_next_field = number_to_align + alignment_unit - 1 ;
	MSUTILS_AlignDown(p_aligned_number,number_to_align_next_field,alignment_unit);
    }

    PUBFUNC void MS_UTILS_Mod64(
	_out_ XI64 *p_result,
	_in_  XI64 *p_num64,
	_in_  XI64 *p_mod_val64)
    {
	return MSUTILS::Mod64(p_result,p_num64,p_mod_val64);
    }

    PUBFUNC uint32_t MSUTILS_CalcualateTimeDiff(_in_ uint32_t       start_time,
						_in_ uint32_t       end_time)
    {
	return MSUTILS::CalcualateTimeDiff(start_time,end_time);
    }


    PUBFUNC XULONG XI64Low(const XI64 *value)
    {
	return MSUTILS::XI64Low(value);
    }

    PUBFUNC XLONG XI64Hi(const XI64 *value)
    {
	return MSUTILS::XI64Hi(value);
    }

    PUBFUNC unsigned int MSUTILS_Lcm(_in_    unsigned int   num1,
				     _in_    unsigned int   num2)
    {
	return MSUTILS::Lcm(num1,num2);
    }

    PUBFUNC void MSUTILS_ConvertMdiPacketNumberToBytes(
	_in_  XI64             *p_packet_number,
	_in_  unsigned int     packet_size,
	_out_ XI64             *p_bytes)
    {
	return MSUTILS::ConvertMdiPacketNumberToBytes(p_packet_number,packet_size,p_bytes);
    }

    PUBFUNC void MSUTILS_ConvertBytesToMdiPacketNumber(
	_in_  XI64            *p_bytes,
	_in_  unsigned int     packet_size,
	_out_ XI64             *p_packet_number)
    {
	return MSUTILS::ConvertBytesToMdiPacketNumber(p_bytes,packet_size,p_packet_number);
    }

    PUBFUNC void MSUTILS_RoundUp64(_in_ const XI64 *p_num,
				   _in_ const XI64 *p_unit,
				   _out_ XI64 *p_result)
    {
	return MSUTILS::RoundUp64(p_num,p_unit,p_result);
    }

    PUBFUNC MS_STATUS MSUTILS_GetDirName(_in_  const char  *path,
					 _out_ char        dir[])
    {
	return MSUTILS::GetDirName(path,dir);
    }

    /*===========================================================================*/
/*lint -save -e960*/
    int MSUTILS_Abort(const char *filename,
		      const char *funcname,
		      int linenum,
		      char 	*format,
		      ...)
    {
	int j;
	va_list args;
	va_start(args, format);

	for (j=0;j<3;++j)
	{
	    MS_PRINT(("MSASSERT MSASSERT MSASSERT MSASSERT MSASSERT MSASSERT\n"));
	}
	MSUTILS_PrintDebugInfo("MSASSERT FAILED", filename, funcname, linenum);
	MSUTILS_PrintfWithNewline(format, args);
	va_end(args);
	for (j=0;j<3;++j)
	{
	    MS_PRINT(("MSASSERT MSASSERT MSASSERT MSASSERT MSASSERT MSASSERT\n"));
	}
	MS_PORT_Fsync(1); // flush stdout

	/* Do assert only if XDEBUG and MS_DEBUG_TO_PRINTF both have asserts enabled.  */
#if !defined(XDEBUG_CONFIG_DISABLE_ABORT)
#if !defined(MS_DEBUG_CONTINUE_AFTER_ASSERT)
	MS_PRINT(("doing assert %d" , j/(j-3)));
#endif
#endif /* XDEBUG_CONFIG_DISABLE_ABORT */

	return 0;
    }

/*lint -restore*/

/*===========================================================================*/

    int MSUTILS_PrintDebugInfo(const char *prefix,
			       const char *filename,
			       const char *funcname,
			       int linenum)
    {
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
	MS_PRINT(("MSDEBUG/%s: {%u,%s,%d,%s}:  ",
		  prefix, MS_PORT_GetTimeInMilli(),
		  filename, linenum, funcname));
#endif
	return 1;
    }

/*===========================================================================*/
/*lint -save -e960*/

    void MSUTILS_PrintfWithNewline(char* format, ...)
    {
	va_list args;
	va_start(args, format);

	vprintf(format, args);

	if (format[strlen(format)-1] != '\n')
	{
	    MS_PRINT(("\n"));
	}

	va_end(args);
    }

/*lint -restore*/


/*===========================================================================*/

    uint64_t MSUTILS::atoi64(char *num_as_string)
    {
	uint64_t num_as_int64 = 0;
	char *p_current_digit = NULL;
	int current_digit_as_number = 0;


	for(p_current_digit = num_as_string; *p_current_digit != '\0' ; p_current_digit++)
	{
	    current_digit_as_number = ((int)*p_current_digit) - ((int)'0') ;
	    num_as_int64*=10;
	    num_as_int64+=current_digit_as_number;
	}
	return num_as_int64;
    }

/*===========================================================================*/



    PUBFUNC uint64_t MSUTILS_atoi64(char *num_as_string)
    {
	return MSUTILS::atoi64(num_as_string);
    }

}


int MSUTILS_HexToAscii(uint8_t *given_array,
		       int given_array_len,
		       char *res_str,
		       int res_str_len)
{
    XDEBUG_DEFINE_FUNC_INFO("MSUTILS_HexToAscii");

    int i = 0;
    int j = 0;

    uint8_t low_mask = 0x0f;
    uint8_t temp_byte = 0;

    if(res_str_len < (given_array_len*2 +1))
    {
	XDEBUG_ERR1_2("res_str_len is too small (%d), it must be at least twice plus 1 than given_array_len(%d) ", res_str_len, given_array_len);
	return -1;
    }

    for(i=0; i<given_array_len; i++)
    {
	/* convert the first half of the byte */
	temp_byte = (given_array[i]>>4) & (low_mask);
	if(temp_byte <= 9)
	{
	    res_str[j] = temp_byte + 0x30;
	}
	else if ((temp_byte > 9) && (temp_byte <= 0xf))
	{
	    res_str[j] = temp_byte + 0x37;
	}
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	    MS_ASSERT_ZERO("ivalid value");
	}
	j++;

	/* convert the second half of the byte */
	temp_byte = ((given_array[i]) & (low_mask));
	if(temp_byte <= 9)
	{
	    res_str[j] = temp_byte + 0x30;
	}
	else if ((temp_byte > 9) && (temp_byte <= 0xf))
	{
	    res_str[j] = temp_byte + 0x37;
	}
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	    MS_ASSERT_ZERO("ivalid value");
	}
	j++;
    }

    /* adding null terminator */
    res_str[j] = 0;
    return j+1; /* including the null terminator */
}


/*===========================================================================*/
int MSUTILS_AsciiToHex(const char *str, int str_len, char *array, int array_len)
{
    XDEBUG_DEFINE_FUNC_INFO("MSUTILS_AsciiToHex");
    int j = 0;
    char c;
    int res = 0;
    int can_perform_action = 0;

    if(array_len < (str_len/2))
    {
	can_perform_action = 0;
	XDEBUG_ERR1_2("given buffer is smaller than half of the given string length, can't perform the requested conversion!!  array_len=%d, str_len=%d",
		      array_len,
		      str_len);
    }
    else
    {
	can_perform_action = 1;
    }

    while( (j < str_len) && (can_perform_action == 1))
    {
        c = str[j]; /* take the most significant character */
        if ((c > 0x2F) && (c < 0x3A)) /* The digit is in [0...10] */
	{
	    array[j>>1] = (c - 0x30)<<4; /* set the most significant four bits */
	}
        else if((c > 0x40) && (c < 0x47)) /* The digit is in [A...F]*/
	{
            array[j>>1] = (c - 0x37)<<4; /* set the most significant four bits */
	}
        else if ((c > 0x60) && (c < 0x67)) /* The digit is in [a...f]*/
	{
            array[j>>1] = (c - 0x57)<<4; /* set the most significant four bits */

	}
        else
	{
	    break; /* illegal char */
	}
        c = str[j+1]; /* take the least significant character */
        if ((c > 0x2F) && (c < 0x3A)) /* The digit is in [0...10] */
	{
            array[j>>1] += (c - 0x30); /* set the least significant four bits */
	}
        else if((c > 0x40) && (c < 0x47)) /* The digit is in [A...F]*/
	{
            array[j>>1] += (c - 0x37); /* set the least significant four bits */
	}
        else if ((c > 0x60) && (c < 0x67)) /* The digit is in [a...f]*/
	{
            array[j>>1] += (c - 0x57); /* set the least significant four bits */
	}
        else
	{
            break; /* illegal char */
	}

        j += 2;
        res++;
    }

    return res;
}



/*===========================================================================*/
const char *MSUTILS_ThreadPoolToString(THREAD_POOL_TYPE pool_id)
{
    XDEBUG_DEFINE_FUNC_INFO("ThreadPoolToString");
    switch(pool_id)
    {
	case E_THREAD_POOL_TYPE_NETWORK:
	    return "E_THREAD_POOL_TYPE_NETWORK";
	case E_THREAD_POOL_TYPE_NETWORK_ERRORS:
	    return "E_THREAD_POOL_TYPE_NETWORK_ERRORS";
	case E_THREAD_POOL_TYPE_DECODER_WRITER:
	    return "E_THREAD_POOL_TYPE_DECODER_WRITER";
	case E_THREAD_POOL_TYPE_ABR_WT:
	    return "E_THREAD_POOL_TYPE_ABR_WT";
	case E_THREAD_POOL_TYPE_ABR_HTTP_WT:
	    return "E_THREAD_POOL_TYPE_ABR_HTTP_WT";
	case E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT:
	    return "E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT";
	case E_THREAD_POOL_TYPE_DLI_WT:
	    return "E_THREAD_POOL_TYPE_DLI_WT";
	case E_THREAD_POOL_TYPE_GENERAL_POOL:
	    return "E_THREAD_POOL_TYPE_GENERAL_POOL";
	case E_THREAD_POOL_TYPE_INVALID:
	    return "E_THREAD_POOL_TYPE_INVALID";
	case E_THREAD_POOL_TYPE_LAST:
	    return "E_THREAD_POOL_TYPE_LAST";
	case E_THREAD_POOL_TYPE_DRM_WT:
	    return"E_THREAD_POOL_TYPE_DRM_WT";

    }
    MS_ASSERT_ZERO("invalid theread pool");
    return "invalid thread pool id";

}


PUBFUNC void MSUTILS_PrintPacket(_in_ char 	*p_title,
				 _in_ char 	*p_packet,
				 _in_ XULONG 	 packet_length)
{
    return MSUTILS::PrintPacket(p_title,
				p_packet,
				packet_length);
}
PUBFUNC void  MSUTILS_FlushAllPagesContainingGivenBuffer(char* p_buffer_address, XULONG length)
{
    return MSUTILS::FlushAllPagesContainingGivenBuffer(p_buffer_address, length);
}



/*---------------------------------------------------------------------------*/
PAT_PMT_GENERATOR *PAT_PMT_GENERATOR::GetInstance(void)
{
    static PAT_PMT_GENERATOR      s_instance;

    return &s_instance;
}

/*---------------------------------------------------------------------------*/
MS_STATUS PAT_PMT_GENERATOR::GeneratePatPmtPackets(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info,
						   _out_  char *p_pat_pmt_data,
						   _in_out_  XULONG *pat_pmt_data_size)
{
    MS_STATUS		ms_status = MS_STATUS_ERROR;
    PID			pmt_pid;
    XULONG		pmt_data_size;
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::GeneratePatPmtPackets");

    /* start from '0'  incresed by one (modulus 16)) every PMT/PMT packet.
       used for continuity_counter in TS header */
    m_pat_counter = 0;
    m_pmt_counter = 0;
    /* the first packet in the PMT buffer should be pat */
    MS_XERR_AB(*pat_pmt_data_size > PACKET_SIZE);
    ms_status = PreparePat( p_pmt_info->p_pat_section, p_pmt_info->pat_section_size,
			    p_pat_pmt_data);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = GetPmtPidFromPat( p_pmt_info->p_pat_section, p_pmt_info->pat_section_size, &pmt_pid);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    pmt_data_size = *pat_pmt_data_size - PACKET_SIZE;
    ms_status = PreparePmt(p_pmt_info->p_pmt_section, p_pmt_info->pmt_section_size, &pmt_pid,
			   p_pat_pmt_data + PACKET_SIZE, /* PMT starts after the PAT packet */
			   &pmt_data_size);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    *pat_pmt_data_size = pmt_data_size + PACKET_SIZE; /* adding the PAT length */

    PrintPatPmtData(p_pat_pmt_data, *pat_pmt_data_size);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS PAT_PMT_GENERATOR::PreparePat(_in_ const char* p_pat_section,
					_in_  XULONG pat_section_size,
					_out_  char* pat_buffer)
{
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::PreparePat");
    MS_STATUS	ms_status = MS_STATUS_ERROR;
    char 	ts_header_char_array[sizeof(TS_HEADER)];
    PID			pid;
    XDEBUG_TRACE1_0("in");

    XDEBUG_TRACE1_2("pat(buff= %p, size=%d)", p_pat_section, pat_section_size);
    if (pat_section_size >  DATA_SIZE_IN_PACKET)
    {
	XDEBUG_ERR1_1("pat_section_size is too big (%d)", pat_section_size);
	MS_XERR_AB(pat_section_size <= DATA_SIZE_IN_PACKET);
    }

    /* PAT PID is "0" */
    pid.high_5_bits_of_pid = 0;
    pid.low_8_bits_of_pid = 0;

    PrepareTsHeader(&pid, m_pat_counter % 16, ts_header_char_array);

    /* clear the 188 bytes of the given pat buffer before populating it with the data prepared above */
    memset(pat_buffer, 0, PACKET_SIZE);

    /* copy the ts header to the start of the pat buffer */
    memcpy(pat_buffer, ts_header_char_array, sizeof(TS_HEADER));

    memcpy(pat_buffer + DATA_START_OFFSET_IN_PACKET, p_pat_section, pat_section_size);

    /* set the bytes from the PAT section end to the end of the packet as staff bytes (0xFF) */
    memset(pat_buffer + DATA_START_OFFSET_IN_PACKET + pat_section_size, 0xFF,
	   DATA_SIZE_IN_PACKET - pat_section_size);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS PAT_PMT_GENERATOR::GetPmtPidFromPat(_in_ const char* p_pat_section,
					      _in_	  XULONG pat_section_size,
					      _out_  PID *p_pmt_pid)
{
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::GetPmtPidFromPat");
    MS_STATUS		ms_status = MS_STATUS_ERROR;
    unsigned char	high_5_bits_mask = 0x1F; /* only 5 bits are relevant */
    XDEBUG_TRACE1_0("in");

    if (pat_section_size <  12)
    {
	XDEBUG_ERR1_1("pat_section_size is too small (%d)", pat_section_size);
	MS_XERR_AB(pat_section_size >= 12);
    }

    p_pmt_pid->high_5_bits_of_pid = (p_pat_section[10] & high_5_bits_mask);
    p_pmt_pid->low_8_bits_of_pid = p_pat_section[11];

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return ms_status;

}

/*---------------------------------------------------------------------------*/
MS_STATUS PAT_PMT_GENERATOR::PreparePmt(_in_ const char* p_pmt_section,
					_in_  XULONG pmt_section_size,
					_in_  PID	*p_pmt_pid,
					_out_  char* pmt_buffer,
					_in_out_ XULONG *p_pmt_data_size)
{
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::PreparePmt");
    MS_STATUS	    ms_status = MS_STATUS_ERROR;
    char	    ts_header_char_array[sizeof(TS_HEADER)];
    unsigned int    i = 0;
    XULONG          left_bytes_to_packetize = 0;
    XULONG             current_payload_size = 0;
    XULONG             actual_pmt_data_size = 0;
    XDEBUG_TRACE1_0("in");

    XDEBUG_TRACE1_2("pmt(buff= %p, size=%d)", p_pmt_section, pmt_section_size);

    left_bytes_to_packetize = pmt_section_size;

    actual_pmt_data_size = PACKET_SIZE * (pmt_section_size / DATA_SIZE_IN_PACKET);
    if (pmt_section_size % DATA_SIZE_IN_PACKET != 0) /*adding another packet if there is reminder*/
    {
	actual_pmt_data_size += PACKET_SIZE;
    }
    XDEBUG_TRACE1_1(" actual_pmt_data_size=%d", actual_pmt_data_size);

    if (actual_pmt_data_size > *p_pmt_data_size)
    {
	XDEBUG_ERR1_2("actual_pmt_data_size is too big (%d). p_pmt_data_size (buffer size) = %d", actual_pmt_data_size,
		      *p_pmt_data_size);
	MS_XERR_AB(actual_pmt_data_size <= *p_pmt_data_size);
    }
    /* clear the size of the given pat buffer before populating it with the data prepared above */
    memset(pmt_buffer, 0, actual_pmt_data_size);

    while(left_bytes_to_packetize != 0)
    {
	/* increasing the continuity counter by one for every PMT packet in the PMT data,
	   the first one should stay '0' */
	if(i>0)
	{
	    m_pmt_counter ++;
	}

	/* optimization- after first prepare, update only continuity counter. currently I want to minimaze optional bugs... */
	PrepareTsHeader(p_pmt_pid, m_pmt_counter % 16, ts_header_char_array);

	/* copy the ts header to the start of the packet */
	memcpy(pmt_buffer + ( i * PACKET_SIZE), ts_header_char_array, sizeof(TS_HEADER));

	if(left_bytes_to_packetize > DATA_SIZE_IN_PACKET)
	{
	    current_payload_size = DATA_SIZE_IN_PACKET;
	    /*preparing the value for the next iterarition */
	    left_bytes_to_packetize -= DATA_SIZE_IN_PACKET;
	}
	else
	{
	    current_payload_size = left_bytes_to_packetize;
	    /*preparing the value for the next iterarition */
	    left_bytes_to_packetize = 0;
	}

	/* copying the relevant pmt_section part to the i+1 packet */
	memcpy(pmt_buffer + (i * PACKET_SIZE) + DATA_START_OFFSET_IN_PACKET,
	       p_pmt_section + (pmt_section_size - left_bytes_to_packetize - current_payload_size),
	       current_payload_size);

	/* add staff bytes in the last PMT packet if needed */
	if(current_payload_size < DATA_SIZE_IN_PACKET)
	{
	    /* mark the bytes from the PMT section end to the packet end as staff bytes (0xFF) */
	    memset(pmt_buffer + (i*PACKET_SIZE) + DATA_START_OFFSET_IN_PACKET + current_payload_size,
		   0xFF,
		   DATA_SIZE_IN_PACKET - current_payload_size);
	}

	i++;
    }
    /* update pmt_data_size with the actual pmt size */
    *p_pmt_data_size = actual_pmt_data_size;
    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void PAT_PMT_GENERATOR::PrepareTsHeader(_in_ PID *p_pid,
					_in_  XULONG continuity_counter,
					_out_ char* ts_header_buffer)
{
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::PrepareTsHeader");
    TS_HEADER 		ts_header;

    XDEBUG_TRACE1_3("high_5_bits_of_pid = %d, low_8_bits_of_pid = %d, continuity_counter = %d",
		    p_pid->high_5_bits_of_pid, p_pid->low_8_bits_of_pid, continuity_counter);

    memset(&ts_header, 0, sizeof(TS_HEADER));

    ts_header.sync_byte 	       = 0x47;
    ts_header.error_indicator 	       = 0;
    ts_header.payload_start_indicator  = 1;	/* pusi, indicate that this is start of the PSI */
    ts_header.transport_priority       = 1;
    ts_header.pid_a 		       = p_pid->high_5_bits_of_pid;
    ts_header.pid_b 		       = p_pid->low_8_bits_of_pid;
    ts_header.scrambled_control        = 0;          /* bin 00 clear */
    ts_header.adaptation_field_control = 1;	/* bin 01 means no adaptation field */
    ts_header.continuity_counter       = continuity_counter;  /* start from '0'  incresed by one (modulu 16)) every PAT/PMT packet*/

    SerializeTsHeader(&ts_header, ts_header_buffer);
}

/*---------------------------------------------------------------------------*/
void PAT_PMT_GENERATOR::SerializeTsHeader(_in_ TS_HEADER *p_ts_header,
					  _out_ char *p_ts_bytes_buffer)
{
    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::SerializeTsHeader");

    XULONG  i = 0;
    XDEBUG_TRACE3_0("in");

    /* serializing the ts header to ensure it's ordered properly and to avoid care about LITTLE/BIG ENDIANS */
    memset(p_ts_bytes_buffer, 0, sizeof(TS_HEADER));

    p_ts_bytes_buffer[0] = p_ts_header->sync_byte;

    p_ts_bytes_buffer[1] |= (p_ts_header->error_indicator << 7);
    p_ts_bytes_buffer[1] |= (p_ts_header->payload_start_indicator << 6);
    p_ts_bytes_buffer[1] |= (p_ts_header->transport_priority  << 5);
    p_ts_bytes_buffer[1] |=  p_ts_header->pid_a;

    p_ts_bytes_buffer[2] |= p_ts_header->pid_b;

    p_ts_bytes_buffer[3] |=  (p_ts_header->scrambled_control << 6);
    p_ts_bytes_buffer[3] |=  (p_ts_header->adaptation_field_control  << 4);
    p_ts_bytes_buffer[3] |=  (p_ts_header->continuity_counter);

    for( i = 0; i < sizeof(TS_HEADER); i++)
    {
	XDEBUG_TRACE1_2("p_ts_bytes_buffer[%d]=%d",i, p_ts_bytes_buffer[i]);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void  PAT_PMT_GENERATOR::PrintPatPmtData( _in_ char *p_pat_pmt_data,
					  _in_  XULONG pat_pmt_data_size)
{
    char         pat_packet_title[256] = "----prepared pat----\0";
    char         pmt_packet_title[256] = "----prepared pmt----\0";
    int		     i = 0;
    int			 num_pmt_packets = 0;
    char		 *p_current_packet;

    XDEBUG_DEFINE_FUNC_INFO("PAT_PMT_GENERATOR::PrintPatPmtData");

    MS_ASSERT((NULL != p_pat_pmt_data) && (pat_pmt_data_size % PACKET_SIZE == 0));

    /* print the PAT */
    p_current_packet = p_pat_pmt_data;
    MSUTILS::PrintPacket(pat_packet_title, p_current_packet, PACKET_SIZE);
    p_current_packet += PACKET_SIZE;
    num_pmt_packets = (pat_pmt_data_size - PACKET_SIZE) / PACKET_SIZE;

    /* printing the PMT packets*/
    for ( i = 0; i < num_pmt_packets; i++)
    {
	MSUTILS::PrintPacket(pmt_packet_title, p_current_packet, PACKET_SIZE);
	p_current_packet += PACKET_SIZE;
    }
    return;
}
XULONG MSUTILS::XI64TimeInMilliToSeconds(_in_  XI64 *p_num64)
{
    XLONG     high;
    XULONG    low;
    XI64      second_unit;
    XI64      sec_time;
    XDEBUG_DEFINE_FUNC_INFO("MSUTILS_XI64TimeInMilliToSeconds");

    XI64SetLong(&second_unit, 0, 1000);
    XI64Div(&sec_time, p_num64, &second_unit);
    XI64GetLong(&sec_time, &high, &low);
    XDEBUG_ASSERT(high == 0);
    return low;
}

/*===========================================================================*/
void MSUTILS::XI64TimeInSecondsToMilli(_in_  XULONG time_in_second, _out_ XI64 *p_num64)
{
    XI64      second_unit;

    XI64SetLong(&second_unit, 0, 1000);
    XI64SetLong(p_num64, 0, time_in_second);
    XI64Mul(p_num64, p_num64, &second_unit);
    return;
}

/*===========================================================================*/

extern "C"
{
    PUBFUNC MS_STATUS MSUTILS_XStatusToMSStatus(_in_ XSTATUS xstatus)
    {
        return MSUTILS::XStatusToMSStatus(xstatus);
    }

}

