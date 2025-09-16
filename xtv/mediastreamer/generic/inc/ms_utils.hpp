/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Provides all purpos utils to the Media Streamer.

\*****************************************************************************/

#ifndef MS_UTILS_HPP
#define MS_UTILS_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#ifdef __cplusplus
extern "C"
{
#endif
/* project include files */
#include "xtvtypes.h"
#include "ms_types.h"
#include "ms_port.h"
#include <stdlib.h>
#ifdef ENABLE_STACK_CHECK
#include "thread_params.h" /* for thread type */
#endif /* ENABLE_STACK_CHECK */


#ifdef __cplusplus
}

#include "destination.hpp"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* macros */
#define MAX_X64_DECIMAL_STR_LEN 21
/* char buffer size to represent 64 bit number including '-' sign and string terminator */
#define MAX_STR_LEN 1024
/* turn any "true" or "false" value into a valid XBOOL */
#define XBOOLIFY(x) ((x) ? XTRUE : XFALSE)
/* this macro has been added to xtvtypes, so we undefine it */
#undef XBOOL_TO_STRING
#define XBOOL_TO_STRING(x)    (((x)==XTRUE) ? "XTRUE" : \
(((x)==XFALSE) ? "XFALSE" : "???"))

#undef BOOL_TO_STRING
#define BOOL_TO_STRING(x)    ((x) ? "TRUE" : "FALSE")

/* max of two numbers */
#define MAX(a,b)  (((a)>(b)) ? (a) : (b))
/* min of two numbers */
#define MIN(a,b)  (((a)>(b)) ? (b) : (a))

/* check if value is power of two */
#define IS_POWER_OF_TWO(x) ( ((x) != 0) && (((unsigned)(x) & ((unsigned)(x)-1u)) == 0) )
/* get the mask of addresses which agree with the given alignment boundry
   NOTE: alignment boundry must be a power of two */
#ifdef ENABLE_LP64_SUPPORT
#define ALIGNMENT_MASK(alignb)  (~((unsigned)(alignb)-1ul))
#else
#define ALIGNMENT_MASK(alignb)  (~((unsigned)(alignb)-1u))
#endif
/* check if an address is aligned to the given alignment boundry,
   NOTE: alignment boundry must be a power of two */
#ifdef ENABLE_LP64_SUPPORT
#define IS_ALIGNED(addr,alignb) (((((uintptr_t)(addr))) & (((unsigned)alignb)-1)) == 0)
#else
#define IS_ALIGNED(addr,alignb) (((((uint32_t)(addr))) & (((unsigned)alignb)-1)) == 0)
#endif /*ENABLE_LP64_SUPPORT*/
/* convert the alignment mask (as returned from XTVFS, for example)
   to the alignment size. e.g. - 00000011 to 4 */
#ifdef ENABLE_LP64_SUPPORT
#define ALIGNMENT_MASK_TO_SIZE(mask) ((mask)+1ul)
#else
#define ALIGNMENT_MASK_TO_SIZE(mask) ((mask)+1u)
#endif

/* Rounds down the given 'num' to the next multiple of 'unit'.*/
#define ROUND_DOWN(num, unit) ((num)-((num)%(unit)))
/*Rounds up the given 'num' to the next multiple of 'unit'.*/
#define ROUND_UP(num, unit) ROUND_DOWN((num+unit)-1,unit)

/* macro to choose the more severe error status, currently is the same as
 MAX (assumes that error values escalate by severity) */
#define MORE_SEVERE_ERROR(a,b)  (((a)>(b)) ? (a) : (b))
/* check whether an error is fatal (assumes that error values escalate by
   severity)*/
#define IS_FATAL(ms_status) ((ms_status) >= MS_STATUS_FATAL_ERROR)

#define RESET_XI64(val)((val) = ms_minus_one64)

#define WAS_XI64_SET(val)(!XI64Equal(&(val), &ms_minus_one64))

 /************ defineds for PAT_PMT_GENERATOR  ************/

/*
   POINTER_FIELD_SIZE explanation from ISO/IEC 13818-1 spec:
   Within a Transport Stream, packet stuffing bytes of value 0xFF may be found in the payload of Transport Stream packets
   carrying PSI and/or private_sections only after the last byte of a section. In this case all bytes until the end of the
   Transport Stream packet shall also be stuffing bytes of value 0xFF. These bytes may be discarded by a decoder. In such a
   case, the payload of the next Transport Stream packet with the same PID value shall begin with a pointer_field of
   value 0x00 indicating that the next section starts immediately thereafter.
*/
#define POINTER_FIELD_SIZE 1
#define PACKET_SIZE 188
#define DATA_START_OFFSET_IN_PACKET (sizeof(TS_HEADER) + POINTER_FIELD_SIZE)
#define DATA_SIZE_IN_PACKET (PACKET_SIZE - DATA_START_OFFSET_IN_PACKET)

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
#define IS_SECURE(_p_item_)    _p_item_->GetParams()->source.user_content_src.is_secure
#else
#define IS_SECURE(_p_item_)    XFALSE
#endif

/*****************************************************************************\
    \C++ operator inplace new override
\*****************************************************************************/

#ifdef __cplusplus

#include <stddef.h> /* for size_t */
#include <string.h> /* for memset */

inline void* operator new(size_t size, void* __p)
{
    memset(__p, 0, size);
    return __p;
}

#endif // __cplusplus

/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{

class MSUTILS
{
public:

/*===========================================================================*/
static void Init(void);
/*!<
    \Description: Inits global variables
    \Parameters:
            None
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR

\*===========================================================================*/

/*===========================================================================*/
static XULONG XI64Low(const XI64 *value);
/*!<
    \Description: Return the low part of the 64 bit value
    \Parameters:
            None
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR

\*===========================================================================*/

/*===========================================================================*/
static XLONG XI64Hi(const XI64 *value);
/*!<
    \Description: Return the high part of the 64 bit value
    \Parameters:
            None
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR

\*===========================================================================*/

#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
static uint32_t uint64_t_low(const uint64_t value);
/*!<
    \Description: Return the low part of the uint64_t type 64 bit value
    \Parameters:
            value - the 64 bit value
    \Temporal Properties : synchronous, immediate
    \Returns: lower unsigned 32 bits of the given value

\*===========================================================================*/

/*===========================================================================*/
static uint32_t uint64_t_high(const uint64_t value);
/*!<
    \Description: Return the high part of the uint64_t type 64 bit value
    \Parameters:
            value - the 64 bit value
    \Temporal Properties : synchronous, immediate
    \Returns: higher unsigned 32 bits of the given value

\*===========================================================================*/

/*===========================================================================*/
static uint64_t uint32_to_uint64_t(_in_ uint32_t high, _in_ uint32_t low);
/*!<
    \Description: This function takes two 32-bit numbers high and low and
                  converts them into a 64-bit value of type uint64_t
    \Parameters:
            high - The most significant 32 bits of the 64-bit value
            low  - The least significant 32 bits of the 64-bit value
    \Temporal Properties : synchronous, immediate
    \Returns: 64-bit unsigned value
\*===========================================================================*/

/*===========================================================================*/
static uint64_t XI64_to_uint64_t(_in_ const XI64 *p_xi64);
/*!<
    \Description: convert a postive XI64 value to uint64_t type
    \Parameters:
            p_xi64 - pointer to XI64 type value
    \Temporal Properties : synchronous, immediate
    \Returns: given value in uint64_t type

\*===========================================================================*/
#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
static MS_STATUS XI64ToChar(
    _out_ char *str,
    _in_  const XI64 *p_num64,
    _in_  XULONG str_len);
/*!<
    \Description: Convert XI64 number to string in format "high, low"
    \Parameters:
          str - the returned string
	  p_num64 - pointer to XI64 number
	  str_len - max size to convert, the size of str buffer.
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
static MS_STATUS CharToXI64(
    _in_ const char 	*str,
    _out_ XI64 	*p_num64);
/*!<
    \Description: Convert a string in format "high, low" to XI64
    \Parameters:
          str - the input string
	  p_num64 - pointer to XI64 number to be filled
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
static MS_STATUS XI64ToDecimalStr(
    _out_ char  *str,
    _in_  const XI64  *p_num64,
    _in_  XULONG str_len);
/*!<
    \Description: Convert XI64 number to decimal string
    \Parameters:
          str - the returned string
          p_num64 - pointer to XI64 number
          str_len - max size to convert, the size of str buffer.
    \Temporal Properties : synchronous, immediate
    \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
static MS_STATUS DecimalStrToXI64(
    _in_ const char *str,
    _out_  XI64 *p_num64,
    _out_  const char ** endptr);
/*!<
	\Description: Convert decimal string to XI64 number
	\Parameters:
	  str - the decimal string
	  p_num64 - pointer to XI64 number
	  endptr  - pointer to pos in str after the last decimal digit.
	\Temporal Properties : synchronous, immediate
	\Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
static XULONG XI64TimeInMilliToSeconds(_in_  XI64 *p_num64);
/*!<
	\Description: Convert time in milli seconds (XI64) to time in seconds (XULONG)
	\Parameters:
	  p_num64 - pointer to XI64 number
	\Temporal Properties : synchronous, immediate
	\Returns: time in seconds
\*===========================================================================*/

/*===========================================================================*/
static void XI64TimeInSecondsToMilli(_in_  XULONG time_in_second, _out_ XI64 *p_num64);
/*!<
	\Description: Convert time in milli seconds (XI64) to time in seconds (XULONG)
	\Parameters:
	  p_num64 - pointer to XI64 number
	\Temporal Properties : synchronous, immediate
	\Returns: time in seconds
\*===========================================================================*/

/*===========================================================================*/
static void Mod64(
    _out_ XI64 *p_result,
    _in_  XI64 *p_num64,
    _in_  const XI64 *p_mod_val64);
/*!<
    \Description: Calculates module of XI64 numbers
    \Parameters:
          p_result - the returned value
	  p_num64 - pointer to XI64 number
	  p_mod_val - pointer to the XI64 number to module with
    \Temporal Properties : synchronous, immediate
    \Returns: nothing
\*===========================================================================*/

/*===========================================================================*/
static void XI64_to_xint64_t(
            _in_  const XI64 *p_xi64,
            _out_ xint64_t *p_xint64_t);
/*!<
    \Description: Convert a XI64 value to xint64_t
    \Parameters:
      p_xi64 - pointer to XI64 number
      p_xint64_t - pointer to the xint64_t number
    \Temporal Properties : synchronous, immediate
    \Returns: nothing
\*===========================================================================*/

static void xint64_t_to_XI64(
               _in_ const xint64_t *p_xint64_t,
               _out_ XI64 *p_xi64);
/*!<
    \Description: Convert a xint64_t value to XI64
    \Parameters:
      p_xint64_t - pointer to the xint64_t number
      p_xi64 - pointer to XI64 number
    \Temporal Properties : synchronous, immediate
    \Returns: nothing
\*===========================================================================*/

/*===========================================================================*/
static void SplitHeader(
    _in_ const DEST_CONTENT_HEADER    *p_header,
    _in_ unsigned int                 packet_size,
    _in_ XULONG                       split_point,
    _out_ DEST_CONTENT_HEADER         *p_begin,
    _out_ DEST_CONTENT_HEADER         *p_end);
/*!<
  \Description: Splits a header at the given split point and copies it's data
  into two sperate headers. The first half is copied into p_begin (if it isn't
  XNULL) , and the second half into p_end (if it isn't XNULL).
  \Parameters:
  \- p_header : Points to the header you wish to split
  \- packet_size: Size of packets, in bytes, used for this header.
  \- split_point : The amount of bytes from the begining of p_header (including
  the garbage bytes) after which you want the split.
  \- p_begin : If not XNULL, will hold a copy of the first portion of p_header,
  or the entire header if 'split_point' is bigger than or equal to whole header.
  \- p_end : If not XNULL, will hold a copy of the second portion of p_header,
  or nothing if 'split_point' is bigger than or equal to whole header.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
static const char *HeaderToString(_in_ const DEST_CONTENT_HEADER *p_header);
/*!<
    \Description: returns string representation of given header
    \Parameters:
     \- p_header: pointer to the header
    \Temporal Properties : synchronous, immediate
    \Returns: pointer to the string (static memory of course).

    \NOTE: This function is not thread safe and is not re-entrant.
\*===========================================================================*/

/*===========================================================================*/
static const char *HeaderPointersToString(_in_ const DEST_CONTENT_HEADER *p_header);
/*!<
    \Description: returns string representation of given header with pointers info
    \Parameters:
     \- p_header: pointer to the header
    \Temporal Properties : synchronous, immediate
    \Returns: pointer to the string (static memory of course).

    \NOTE: This function is not thread safe and is not re-entrant.
\*===========================================================================*/
/*===========================================================================*/
static const char *HeaderDrmInfoToString(_in_ const DEST_CONTENT_HEADER *p_header);
/*!<
    \Description: returns string representation of given header with pointers info
    \Parameters:
     \- p_header: pointer to the header
    \Temporal Properties : synchronous, immediate
    \Returns: pointer to the string (static memory of course).

    \NOTE: This function is not thread safe and is not re-entrant.
\*===========================================================================*/

/*===========================================================================*/
static const char *PlaybackModeToString(_in_ const PLAYBACK_MODE mode);
/*!<
  \Description: returns string representation of given playback mode
  \Parameters:
  \- p_header: pointer to the playback mode
  \Temporal Properties : synchronous, immediate
  \Returns: pointer to the string (static memory of course).
\*===========================================================================*/

/*===========================================================================*/
static void Interpolate(
    _in_  const XI64 *p_x1,
    _in_  const XI64 *p_y1,
    _in_  const XI64 *p_x2,
    _in_  const XI64 *p_y2,
    _in_  const XI64 *p_x,
    _out_ XI64 *p_y);
/*!<
    \Description: Interpolates (and also extrapolates the y value of point x,
    based on two points (x1,y1) and (x2, y2).
    \Parameters:
      p_x1 - x1 value
      p_y1 - y1 value
      p_x2 - x2 value
      p_y2 - y2 value
      p_x - x value
      p_y - will return the y value of the point with the given x value.
    \Temporal Properties : synchronous, immediate
\*===========================================================================*/

/*===========================================================================*/
static unsigned int Lcm(_in_    unsigned int 	num1,
				 _in_    unsigned int 	num2);
/*!<
    \Description: Calculates the LCM (least common multiplier) of two given
    numbers.
    The algorithm is as follows:
             lcm = max(num1, num2)
             while ((lcm % min(num1, num2)) != 0)
	           lcm += max(num1, num2)
    \Parameters:
    num1 - The first number
    num2 - The second number
    \Note: If you want to calculate the LCM of three numbers num1, num2 and num3
    user the function twice, e.g. first calculate lcm_1_2 = LCM(num1, num2)
    and then lcm_1_2_3 = LCM(lcm_1_2, num3)
\*===========================================================================*/

/*===========================================================================*/
static void PadBufferWithNullPackets(
    _in_out_ char   *p_buffer,
    _in_     XULONG  packet_size,
    _in_     XULONG  nbytes,
    _in_     bool    do_sync);
/*!<
    \Description: Add null packets to buffer till a given size.
    \Parameters:
    p_buffer - pointer to buffer in which we add padding
    packet_size - size of one packet
    nbytes - number of bytes to pad
    do_sync - should MS_PORT_MemSync be called.
\*===========================================================================*/

/*===========================================================================*/
static void RoundDown64(_in_ const XI64 *p_num,
				 _in_ const XI64 *p_unit,
				 _out_ XI64 *p_result);
/*!<
  \Description: Rounds down the given 64 bit 'num' to the next
  multiple of 'unit'.
    \Parameters:
    num - The number you want to round up
    unit - The unit you want to round up to
    result - The result of round down
\*===========================================================================*/

/*===========================================================================*/
static void RoundUp64(_in_ const XI64 *p_num,
			       _in_ const XI64 *p_unit,
			       _out_ XI64 *p_result);
/*!<
  \Description: Rounds up the given 64 bit 'num' to the next
  multiple of 'unit'.
    \Parameters:
    num - The number you want to round up
    unit - The unit you want to round up to
    result - The result of round up
\*===========================================================================*/

/*===========================================================================*/
static uint32_t CalcualateTimeDiff(_in_ uint32_t 	start_time,
					    _in_ uint32_t 	end_time);
/*!<
  \Description: Calculates the amount of time (in milliseconds) that has
  passed between start_time and end_time, considering wrap-around also.
  \Parameters:
  \- start_time:
  \- end_time:
  \Returns: number of milli seconds passed between start and end
\*===========================================================================*/

/*===========================================================================*/
static void ConvertMdiPacketNumberToBytes(
    _in_  const XI64             *p_mdi_packet_number,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_bytes);
/*!<
  \Description: convert metadata packet number (start at 0) to amount of bytes
  \Parameters:
  \- p_packet_number: packet number to convert
  \- packet_size: transport stream packet size
  \- p_bytes: [out] number of bytes corresponding to this packet number
\*===========================================================================*/

/*===========================================================================*/

static void ConvertBytesToMdiPacketNumber(
    _in_  const XI64            *p_bytes,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_packet_number);
/*!<
  \Description: convert number of bytes to metadata packet number
  \Parameters:
  \- p_bytes: number of bytes to convert
  \- packet_size: transport stream packet size
  \- p_packet_number: [out] mdi packet number corresponding to this number
  \-                  of bytes
\*===========================================================================*/

static void PrintPacket(_in_ char 	*p_title,
				 _in_ char 	*p_packet,
				 _in_ XULONG 	 packet_length);
/*!<
  \Description: printing a packet to the log
  \Parameters:
  \- p_title: title to be printed to the log for that packet (e.g. ECM, PMT, TS Video etc..)
  \- p_packet: baffer of the packet
  \- packet_length: length of this packet to print
  \*===========================================================================*/

/*===========================================================================*/
static char* Strrchr(const char *s, int c);
/*!<
  \Description: Private implementation of strrchr for STBS (strrchr is not
                alsway available, it is not in the posix subset and therefore
		not in available in STBS)
\*===========================================================================*/


/*===========================================================================*/
	static bool SafeStringCopy(char *dest, const char *src, size_t max_len);
/*!<
  \Description: The function will copy the string from src into dest, only
  if there's enough space in dest for the string. The function
  will always append '\0' to the end of the copied string,
  meaning that dest should have enough space for max_len - 1
  characters.
  \*===========================================================================*/

/*===========================================================================*/
static XBOOL MS_UTILS_IsNetworkError(_in_ MS_STATUS ms_status);
/*!<
  \Description: The function will return XTRUE for a network error status,
                such as MS_STATUS_NETWORK_ERROR.
\*===========================================================================*/


/*===========================================================================*/
static XBOOL IsAbortStatus(_in_ MS_STATUS ms_status);
/*!<
  \Description: Check the given status and return whether this status
                require abort or not.
\*===========================================================================*/

/*===========================================================================*/
static XBOOL GetIsAbortEnabled(void);
/*!<
  \Description: Returns whether abort enabled according to config file.
\*===========================================================================*/

/*===========================================================================*/
static MS_STATUS GetDirName(_in_  const char  *path,
				     _out_ char        dir[]);
/*!<
  \Description: Trim path string to contain only the directory name
  \Parameters:
  \- path: the given directory handle containing the full path to be trimmed
  \- dir: only the directory part of the given path
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/
/*===========================================================================*/

/**
 * @brief remove aux from header
 *
 * @param p_header - DEST_CONTENT_HEADER to update
 *
 * @temporal immediate
 */
static void RemoveAuxFromHeader(_in_out_ DEST_CONTENT_HEADER *p_header);
/*===========================================================================*/
    static void FlushAllPagesContainingGivenBuffer(char* p_buffer_address, XULONG length);
/**
 * @brief Flush given buffer via msync call.
 *		  Note that this operation is done on the caller thread.
 *
 * @param p_buffer_address the address of the CMD buffer that needs to be flushed.
 * @param length  the buffer lenght.
 *
 * @temporal synchronous
 */
/*===========================================================================*/

#ifdef ENABLE_STACK_CHECK
/*===========================================================================*/
static void STACKCHECK_AddThread(MS_PORT_THREAD_TYPE thread_type);
/*!<
  \Description: Add thread to stack check
\*===========================================================================*/

/*===========================================================================*/
static int STACKCHECK_Check(void);
/*!<
  \Description: Perform stack check
\*===========================================================================*/
#endif /* ENABLE_STACK_CHECK */

/*===========================================================================*/
/**
 * @brief convert xstatus to ms_status
 * @pre
 *
 * @param status
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
static MS_STATUS XStatusToMSStatus(_in_ XSTATUS xstatus);
/*===========================================================================*/

static XBOOL IsAbortEnabled;
static XBOOL ShouldAssertOnOverflow;

static char StringBuff[MAX_STR_LEN];
static uint64_t atoi64(char *num_as_string);

#ifdef ENABLE_STACK_CHECK
#define MS_MAX_THREADS  16
typedef struct _MS_THREADS_INFO
{
    XBOOL         is_valid;
    XBOOL         is_in_stack_checking;
    unsigned long thread_id;
    unsigned long pid;
    unsigned long stack_size;
    unsigned long stack_base_addrs;
    unsigned long max_usage_sampled;
} MS_THREADS_INFO;

static MS_THREADS_INFO   MsThreadsInfo[MS_MAX_THREADS];
#endif /* ENABLE_STACK_CHECK */

	typedef struct _PMT_INFO
	{
	    const char	*p_pat_section;
	    XULONG	pat_section_size;
	    const char	*p_pmt_section;
	    XULONG	pmt_section_size;
	}PAT_PMT_INFO;

/*===========================================================================*/
	static	MS_STATUS GeneratePatPmtPackets(_in_ const PAT_PMT_INFO *p_pmt_info,
				_out_  char *p_pat_pmt_data,
				_in_out_  XULONG *pat_pmt_data_size);
/*!<
  \Description: generate PAT and PMT packtes from a given PAT and PMT sections.
                calls PAT_PMT_GENERATOR function.
  \Parameters:
  \- p_pmt_info: struct of the PAT and PMT sections and size.
  \- p_pat_pmt_data: buffer for the PAT and PMT packtes
  \- packet_length: in -length of the buffer. out - length of the PAT and PMT packtes.
  \*===========================================================================*/

};
/*
    Use virtual public inheritance of MSCPP::NonCopyable to disalow copy constructor and operator = of a class.
    if the class is derived of FILTER/NET_LAYER/GENERAL_OBJECT base class - it automatically inherits NonCopyable.
    (adding inheritance of NonCopyable is pointless but will do no harm as it's a virtual inheritance)
    it's replacing PREVENT_ASSIGN_OPERATOR_AND_CCTOR(YOUR_CLASS_NAME) macro that was removed.
    for more information see MSCQ1093122.
*/
class NonCopyable
{
public:
    NonCopyable () {}
    ~NonCopyable () {}
private:
    NonCopyable (const NonCopyable &);
    NonCopyable & operator = (const NonCopyable &);
};

class PAT_PMT_GENERATOR
{
    public :

	 /*===========================================================================*/
		static PAT_PMT_GENERATOR *GetInstance(void);
	/*!<
	  \Description: The function returns a pointer to an instance of the PAT_PMT_GENERATOR class.
	  \ Note: the class is defined as a singleton. Therefore, the returned reference is of the same instance.
	  \*===========================================================================*/

	 /*===========================================================================*/
		MS_STATUS GeneratePatPmtPackets(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info,
					_out_  char *p_pat_pmt_data,
					_in_out_  XULONG *pat_pmt_data_size);
	/*!<
	  \Description: generate PAT and PMT packtes from a given PAT and PMT sections.
	  \Parameters:
	  \- p_pmt_info: struct of the PAT and PMT sections and size.
	  \- p_pat_pmt_data: buffer for the PAT and PMT packtes
	  \- packet_length: in -length of the buffer. out - length of the PAT and PMT packtes.
	  \*===========================================================================*/

        /* End of the new API section */

    private:

		PAT_PMT_GENERATOR():m_pat_counter(0),m_pmt_counter(0){};
		virtual ~PAT_PMT_GENERATOR(void){};

		XULONG                  m_pat_counter;
		XULONG                  m_pmt_counter;

		typedef struct _PID
		{
			unsigned char 	high_5_bits_of_pid;
			unsigned char 	low_8_bits_of_pid;
		}PID;

		/* no need to take care about ENDIAN, the c file serializes this data to avoid ENDIANS problems */
		typedef struct _TS_HEADER
		{
			unsigned char 	sync_byte:8;
			unsigned char 	error_indicator:1;
			unsigned char 	payload_start_indicator:1;	/* pusi, indicate that this is start of  the PSI */
			unsigned char 	transport_priority:1;	/* 1 means higher priority than other packets with the same PID */
			unsigned char 	pid_a:5;
			unsigned char 	pid_b:8;	/* pid length is 13 bytes, 5 were derfinded, this is the rest 8 */
			unsigned char 	scrambled_control:2; /* '00' = Not scrambled.
								'01' 	     = Reserved for future use,
								'10' 	     = Scrambled with even key,
								'11' 	     = Scrambled with odd key */
			unsigned char 	adaptation_field_control:2;  /* indicate if there is adaptation field in this packet:
									01   = no adaptation fields, payload only
									10   = adaptation field only
									11   = adaptation field and payload */
			unsigned char 	continuity_counter:4;  /* start from '0'  incresed by one (modulu 16)) every time there is packet from the same pid
								  in the stream */
		}TS_HEADER;

	/*===========================================================================*/
		MS_STATUS PreparePat(_in_ const char* p_pat_section,
					 _in_  XULONG pat_section_size,
					 _out_  char* pat_buffer);
	/*!<
	  \Description: generate PAT packet from a given PAT section. it assumes PAT size is up to one packet.
	  \Parameters:
	  \- p_pat_section: PAT section.
	  \- pat_section_size: PAT section size.
	  \- pat_buffer: buffer for the PAT packet. assuming buff size >= packet size.
	  \*===========================================================================*/

	/*===========================================================================*/
		MS_STATUS PreparePmt(_in_ const char* p_pmt_section,
					 _in_  XULONG pmt_section_size,
					 _in_  PID	*p_pmt_pid,
					 _out_  char* pmt_buffer,
					 _in_out_ XULONG *p_pmt_data_size);
	/*!<
	  \Description: generate PMT packets from a given PMT section.
	  \Parameters:
	  \- p_pat_section: PMT section.
	  \- pat_section_size: PMT section size.
	  \- p_pmt_pid: PMT pid.
	  \- pmt_buffer: buffer for the PMT packets.
	  \- p_pmt_data_size: in -length of the buffer. out - length of the PMT packtes.
	  \*===========================================================================*/

		MS_STATUS GetPmtPidFromPat(_in_ const char* p_pat_section,
					   _in_	  XULONG pat_section_size,
					   _out_  PID *pmt_pid);
		void PrepareTsHeader(_in_  PID *p_pid,
					 _in_  XULONG continuity_counter,
					 _out_  char* ts_header_buffer);
		void SerializeTsHeader(_in_ TS_HEADER *p_ts_header,
					   _out_ char *p_4_bytes_buffer);
		void  PrintPatPmtData( _in_ char *p_pat_pmt_data,
								_in_ XULONG pat_pmt_data_size);
}; /* class PAT_PMT_GENERATOR */


};
#endif

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

/* helper functions*/
PUBFUNC   void MSUTILS_AlignUp(
		_out_ XULONG *p_aligned_number,
		_in_ XULONG number_to_align,
		_in_ XULONG alignment_unit);
PUBFUNC   void MSUTILS_AlignDown(
		_out_ XULONG *p_aligned_number,
		_in_ XULONG number_to_align,
		_in_ XULONG alignment_unit);

PUBFUNC void MS_UTILS_Mod64(
    _out_ XI64 *p_result,
    _in_  XI64 *p_num64,
    _in_  XI64 *p_mod_val64);

PUBFUNC uint32_t MSUTILS_CalcualateTimeDiff(_in_ uint32_t       start_time,
                                            _in_ uint32_t       end_time);

PUBFUNC XULONG XI64Low(const XI64 *value);

PUBFUNC XLONG XI64Hi(const XI64 *value);

PUBFUNC unsigned int MSUTILS_Lcm(_in_    unsigned int   num1,
                                 _in_    unsigned int   num2);

PUBFUNC void MSUTILS_ConvertMdiPacketNumberToBytes(
    _in_  XI64             *p_packet_number,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_bytes);


PUBFUNC void MSUTILS_ConvertBytesToMdiPacketNumber(
    _in_  XI64            *p_bytes,
    _in_  unsigned int     packet_size,
    _out_ XI64             *p_packet_number);

PUBFUNC void MSUTILS_RoundUp64(_in_ const XI64 *p_num,
                               _in_ const XI64 *p_unit,
                               _out_ XI64 *p_result);


PUBFUNC MS_STATUS MSUTILS_GetDirName(_in_  const char  *path,
				     _out_ char        dir[]);

PUBFUNC uint64_t MSUTILS_atoi64(char *num_as_string);


/**
 * @brief get a string of  ascii presentation of a number and convvert it into byte array.
          each 2 bytes will be coinverted into a one byte.
	  example:
	  input string is: "02A13D"
	  ouput inb this case is array of 3 bytes: {0x2, 0xA1, 0x3D}
 * @pre
 *
 * @param str pointer to the input string
 * @param str_len length of the given string
 * @param array teh bytes array to put the output in
 * @param array_len length of the out array array
 *
 * @return the funtion will return the numbers of bytes that were popukated in the outcome array
           in case the given array length is smaller than str/2 the function will not perform the operation and will return 0!
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
PUBFUNC int MSUTILS_AsciiToHex(const char *str, int str_len, char *array, int array_len);

/*lint -save -e960*/
PUBFUNC int MSUTILS_Abort(const char *filename,
			   const char *funcname,
			   int linenum,
			   char 	*format,
			   ...);
/*lint -restore*/
/*!<
  \Description: Prints file information and aborts execution. Abort can be
  skipped by defining MS_DEBUG_CONTINUE_AFTER_ASSERT
  \Parameters:
  \- filename : self explanatory
  \- funcname : self explanatory
  \- linenum : self explanatory
  \Returns: The return value of the printf call
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC int MSUTILS_PrintDebugInfo(const char *prefix,
				   const char *filename,
				   const char *funcname,
				   int linenum);
/*!<
  \Description: Prints header for ms debug print
  \Parameters:
  \- filename : self explanatory
  \- funcname : self explanatory
  \- linenum : self explanatory
  \Returns: The return value of the printf call
\*===========================================================================*/

/*===========================================================================*/
/*lint -save -e960*/
PUBFUNC void MSUTILS_PrintfWithNewline(char* format, ...);
/*lint -restore*/

/*!<
  \Description: Prints a formatted string (like printf), and adds a newline
  at the enf of the print if it did not already exist.
  \Parameters:
  \- format : like printf
  \- ... : like printf
\*===========================================================================*/

    PUBFUNC int MSUTILS_HexToAscii(uint8_t *given_array,
				   int given_array_len,
				   char *res_str,
				   int res_str_len);
/*!<
  \Description: convert hex array to ascii hex (e.g in case given_array={0x3c, 0x5e}, the res_str wil be "3C5E\0")
  \ NOTE: res_str_len must be at least in size of (res_str_len*2 +1)
  \ the function is adding null terminator to the output string
  \Parameters:
  \-  *given_array : in the array ot conevrt
  \- given_array_len:  the length of the given array
  \- res_str : the buffre to locate the output in
  \- res_str_len : size of the output buffer (see note above)
  \Returns: size of the actual output string including the null terminator
\*===========================================================================*/
    PUBFUNC const char *MSUTILS_ThreadPoolToString(
	THREAD_POOL_TYPE pool_id);
/*!<
  \Description: returns a string desctiption of the given thread pool id
  \Parameters:
  \- pool_id : self explanatory
  \Returns: a string representing the thread pool.
\*===========================================================================*/
    PUBFUNC void MSUTILS_PrintPacket(_in_ char 	*p_title,
				     _in_ char 	*p_packet,
				     _in_ XULONG 	 packet_length);
/*!<
  \Description: printing a packet to the log
  \Parameters:
  \- p_title: title to be printed to the log for that packet (e.g. ECM, PMT, TS Video etc..)
  \- p_packet: baffer of the packet
  \- packet_length: length of this packet to print
  \*===========================================================================*/

    PUBFUNC void MSUTILS_FlushAllPagesContainingGivenBuffer(char* p_buffer_address, XULONG length);
/**
 * @brief Flush given buffer via msync call.
 *
 *
 * @param p_buffer_address the address of the CMD buffer that needs to be flushed.
 * @param length  the buffer lenght.
 *
 ===========================================================================*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
    PUBFUNC MS_STATUS MSUTILS_XStatusToMSStatus(_in_ XSTATUS xstatus);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
