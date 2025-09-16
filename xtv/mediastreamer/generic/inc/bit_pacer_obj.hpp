/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup bit_pacer_obj bit_pacer_obj
 * @{
 */
/**
 * 
 * @file   bit_pacer_obj.h
 * @author Amiel Fisher
 * @date   Tue Feb 16 15:25:26 2010
 * 
 * @brief  
 * 
 * 
 */

#ifndef BIT_PACER_HPP
#define BIT_PACER_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

extern "C"
{
#include "ms_utils.hpp"
#include "ms_types.h"
}
#include "timer.hpp"

/*****************************************************************************\
  \Definitions 
\*****************************************************************************/

#define MAX_CHUNKS_IN_INTERVAL  30

namespace MSCPP
{

typedef struct _BIT_PACER_HISTORY_ENTRY
{
    unsigned int bits_passed;
    unsigned int time_milli;
} BIT_PACER_HISTORY_ENTRY;

/*clbk functionto be execute after the needed sleep is done and the client can resume the streaming*/
typedef void(*BIT_PACER_RESUME_DATA_STREAMING_NFY_FUNC)(XBOOL,void *p_user_data);


class BIT_PACER
{
public:

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void Construct(
    _in_ XULONG      bit_pacing_interval_milli,
    _in_ XULONG      bit_pacing_allowed_bytes_in_interval,
    _in_ BIT_PACER_RESUME_DATA_STREAMING_NFY_FUNC clbk,
    _in_  void      *p_user_data,
    _in_ XULONG      min_sleep_threshold_milli);
/*!<
  \Description: This function constructs the BIT_PACER object pointed by p_this parameter. 
  This function must be called before calling any function on this BIT_PACER
  instance. 
  \Parameters: 
  \- p_this : This object pointer.    
  \- defined_bit_rate : the bit rate the system wants to work with 
  \  (the pacer will ensure the system not cross this bitrate).
  \Returns: void
  ===========================================================================*/

/*===========================================================================*/
~BIT_PACER();
/*!<
  \Description: Destructs the BIT_PACER object pointed by p_this. 
  \Parameters: 
  \- p_this : This object pointer.
  \Returns: void
  ===========================================================================*/

/*===========================================================================*/
MS_STATUS Start();
/*!<
  \Description: Starting the pacing activities.
  \Parameters: p_this the pacer object instance
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  ===========================================================================*/

/*===========================================================================*/
MS_STATUS ReportBitsPassed(_in_ XULONG     bits_passed);
/*!<
  \Description: The client call this function to report
  \about amount data (in bytes) that were passed.
  \Parameters: bits_passed - the number of bits were passed
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  ===========================================================================*/

/*===========================================================================*/
MS_STATUS SetBitRate(
    _in_ XULONG     bit_pacing_interval_milli,
    _in_ XULONG     bit_pacing_allowed_bytes_in_interval);
/*!<
  \Description:  set the expected bit rate.
  \Parameters: bit_rate in unit of bits (per seconds)
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  ===========================================================================*/

/*===========================================================================*/
MS_STATUS GetActualBitRate(
    _out_ int      *p_actual_bit_rate,
    XBOOL           is_per_window);
/*!<
  \Description:  set the actual bit rate (avarage from the bginning of the streamin).
  \Parameters: out param p_actual_bit_rate in unit of bits (per seconds)
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  \*===========================================================================*/

/*===========================================================================*/
void Stop();
/*!<
  \Description: Stopping the pacing activities.
  \Parameters:  p_this - pointer to the bit pacer object
  \Returns:     MS_STATUS_OK, MS_STATUS_ERROR 
  ===========================================================================*/

private:

    XULONG m_bit_pacing_interval_milli;
    XULONG m_bit_pacing_allowed_bytes_in_interval;
    
    /* the chunk history array for the bit rate
       calculation based of tine interval window */
    BIT_PACER_HISTORY_ENTRY m_history_array[MAX_CHUNKS_IN_INTERVAL];
    /* used to manage the history array cyclicly */ 
    int    m_last_buffer_index;
   
    /* the time sample from the last time the client report on byte_passed */
    XULONG m_last_sample_time; 
    /* time from the beginning of the pacing */
    XULONG m_start_time;
    
    /* the clbk function of the client to call in order
       to enable it resume the streaming */    
    BIT_PACER_RESUME_DATA_STREAMING_NFY_FUNC m_cb;
    void   *m_p_user_data;

    XULONG m_total_streaming_milli_seconds;
    XULONG m_total_bit_transffered;
    XULONG m_actual_bps_bitrate_for_last_window;
    TIMER  m_timer;
    XLONG m_min_sleep_threshold_milli;
    XBOOL m_is_timer_destructed;

    static void TimerDoneCallback(_in_ TIMER_EVENT event,
			   _in_ void       *p_timer_owner);

    int CalcTimeToSleepMilli(
	_in_ int        allowed_bits,
	_in_ int        interval);

    void  UpdateHistoryArray(
	_in_ unsigned int bits,
	_in_ unsigned int milli);


    void PrintHistoryBuffer();


};
};  
#endif /* BIT_PACER_H */

/** @} end addtogroup bit_pacer_obj
 */

