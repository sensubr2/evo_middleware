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

/** @addtogroup bit_pacer bit_pacer
 * @{
 */
/**
 * 
 * @file   bit_pacer.c
 * @author Amiel Fisher
 * @date   Thu Feb 4 12:05:07 2010
 * 
 * @brief  
 * 
 */

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */

/* project include files */
#include "bit_pacer_obj.hpp"
extern "C"
{
#include "ms_xdebug.h"
}
using namespace MSCPP;
/*****************************************************************************\
  \Internal private functions prototypes
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_BIT_PACER_OBJ_FILE_ID, "BIT_PACER_OBJ");


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/

/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*===========================================================================*/
/** 
 * @brief construct this object - set the bit_pacer struct members
          to be used for this pacing session
 * @pre 
 * 
 * @param p_this - Pointer to this object 
 * @param bit_pacing_interval_milli - the time interval to check the bitrate for in the history array
 * @param bit_pacing_allowed_bytes_in_interval - allowed number of bits in the given interval      
                                                 (the interval and this param defines the bit rate) 
 * @param clbk - the client function to be called to enable resume streaming
 * @param p_user_data 
 * @param min_sleep_threshold_milli - if the time to sleep calculated by this obj 
                                      is less than this value we'll not sleep it 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void BIT_PACER::Construct(
    _in_ XULONG      bit_pacing_interval_milli,
    _in_ XULONG      bit_pacing_allowed_bytes_in_interval,
    _in_ BIT_PACER_RESUME_DATA_STREAMING_NFY_FUNC clbk,
    _in_ void       *p_user_data,
    _in_ XULONG      min_sleep_threshold_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_Construct");
    
    XDEBUG_TRACE3_1("IN this = 0x%x", this);

    /*set the bit pacer stuct members*/
    m_bit_pacing_interval_milli = bit_pacing_interval_milli;
    m_bit_pacing_allowed_bytes_in_interval = bit_pacing_allowed_bytes_in_interval;
    
    m_last_buffer_index = MAX_CHUNKS_IN_INTERVAL - 1;
   
    m_cb = clbk;
    m_p_user_data = p_user_data;
    
    m_min_sleep_threshold_milli = min_sleep_threshold_milli;
	
    /*constraucting the timer object*/
    m_timer.Construct(TimerDoneCallback, (void*)this);
    m_is_timer_destructed = XFALSE;
    return;
}

/*===========================================================================*/
/** 
 * @brief destruct this object
 * @pre 
 * 
 * @param p_this - Pointer ti this object
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
BIT_PACER::~BIT_PACER()
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_Destruct");
    int actual_bit_rate = 0;
    GetActualBitRate(&actual_bit_rate,XFALSE 
    /* want the bitrate during all the streaming and not only the last window */);

   
    XDEBUG_TRACE2_1("actual bitrate during the streamin was %dbps",
		    actual_bit_rate);

    if (m_timer.IsSet() == XTRUE)
    {
	m_timer.Cancel();
    }

    if(m_is_timer_destructed == XFALSE)
    {
	m_is_timer_destructed = XTRUE;       
	m_timer.~TIMER();
    }

    XDEBUG_TRACE1_0("end of bit pacer destructor");
    return;
}

/*===========================================================================*/
MS_STATUS BIT_PACER::Start()
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_Start");

    XDEBUG_TRACE1_0("");

    /*total time and bits passed needed for total avarge calcutlation*/
    m_total_streaming_milli_seconds = 0; 
    m_total_bit_transffered = 0;
    m_actual_bps_bitrate_for_last_window = 0;

    /*zeroing the history array before starting the pacing*/
    memset(m_history_array,
	   0,
	   (sizeof(BIT_PACER_HISTORY_ENTRY)*MAX_CHUNKS_IN_INTERVAL));
    
    m_last_buffer_index = MAX_CHUNKS_IN_INTERVAL-1;
    
    m_last_sample_time = MS_PORT_GetTimeInMilli();
    
    /* saving the start pacing time in order to be able
       to calculate the total avarage bit rate later */
    m_start_time=m_last_sample_time;
    
    /* caling back the client - enabling the 
       client to resume the next bytes chunk */
    m_cb(XFALSE, /* is sleep needed  */ 
	       m_p_user_data);
    
    return MS_STATUS_OK;
}

/*===========================================================================*/
/** 
 * @brief Used by the client to report the num of bytes were streamed on the last read
          The function will update the History array and caculate the time to sleep 
 * @pre 
 * 
 * @param p_this - Pointer to this object
 * @param bits_passed - num of bits were passed
 * 
 * @return MS_Status
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS BIT_PACER::ReportBitsPassed(_in_ XULONG     bits_passed)
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_ReportBitsPassed");

    int    time_to_sleep = 0;
    int    time_passed_from_last_chunk = 0;
    XULONG cur_time = MS_PORT_GetTimeInMilli();

    XDEBUG_TRACE2_0("");

    /* updating the total time and bits 
       passed for total avarge calcutlation 
       (not needed for the pacing itself)*/
    m_total_streaming_milli_seconds = cur_time - m_start_time; 
    m_total_bit_transffered += bits_passed; 

    /*time passed from the last chunk until now*/
    time_passed_from_last_chunk = cur_time - m_last_sample_time;

    /*updating the last sample time with the curent time*/
    m_last_sample_time = cur_time;

    /*updating the chunk history array 
      with the last bits chunk and time passed*/
    UpdateHistoryArray(bits_passed, time_passed_from_last_chunk);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    PrintHistoryBuffer();
#endif
    

    /*calculation of the needed time to sleep in milii seconds for bit rate correction*/
    time_to_sleep=CalcTimeToSleepMilli(
	m_bit_pacing_allowed_bytes_in_interval,
	m_bit_pacing_interval_milli);


    if (time_to_sleep > m_min_sleep_threshold_milli)
    { 
	XDEBUG_TRACE2_1("Time to sleep in milli is %d", time_to_sleep);
				
	/*registering to timeout - when timeout bursts calling to the client clbk function*/
	m_timer.Set(time_to_sleep);
    }
    else
    {
	XDEBUG_TRACE2_0("No sleep needed");
	m_cb(XFALSE,m_p_user_data);
    }

    return MS_STATUS_OK;
}

/*===========================================================================*/
/** 
 * @brief Set the bit rate during thr streamin
          will set the bit rate parameters, and will not clear the history array
 * @pre 
 * 
 * @param p_this - pointer to this object
 * @param bit_pacing_interval_milli 
 * @param bit_pacing_allowed_bytes_in_interval 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS BIT_PACER::SetBitRate(
    _in_ XULONG bit_pacing_interval_milli,
    _in_ XULONG bit_pacing_allowed_bytes_in_interval)
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_SetBitRate");

    XDEBUG_TRACE1_2("new bitrate params: bit_pacing_interval_milli=%lu, bit_pacing_allowed_bytes_in_interval=%lu.",
		    bit_pacing_interval_milli,
		    bit_pacing_allowed_bytes_in_interval );

    /* set the bit rate parameters with the new values.
       we're not zeroiwing the history array in order to have
       gradation and not a step in the bit rate change */
    m_bit_pacing_interval_milli = bit_pacing_interval_milli;
    m_bit_pacing_allowed_bytes_in_interval = bit_pacing_allowed_bytes_in_interval;
    
    return MS_STATUS_OK;
}

/*===========================================================================*/
/** 
 * @brief returns the actual bit rate from the beginning of the streaming
 * @pre 
 * 
 * @param p_this - Pointer to this object
 * @param p_actual_bit_rate - out parameter which hold the actual bit rate 
 * 
 * @return MS_STATUS 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS  BIT_PACER::GetActualBitRate(
    _out_ int      *p_actual_bit_rate,
    XBOOL           is_per_window)
{
    if (is_per_window)
    {
	if (m_actual_bps_bitrate_for_last_window != 0)
	{
	    *p_actual_bit_rate = m_actual_bps_bitrate_for_last_window;
	}
	else
	{    /* return "0" in case the request from the client got too early 
		and we don't have enough info to calculate the actual bitrate */
	    *p_actual_bit_rate = 0;
	}
    }
    else /* calculate the bitrate from the beggining of the streaming and not per the last window */
    {
	if ((m_total_streaming_milli_seconds/1000) != 0)
	{
	    *p_actual_bit_rate = 
		m_total_bit_transffered/(m_total_streaming_milli_seconds/1000);
	}
	else
	{
	    *p_actual_bit_rate = 0;
	    return MS_STATUS_ERROR;
	}
    }

    return MS_STATUS_OK;
}

/*===========================================================================*/
/** 
 * @brief Stops the pacing activity
 * @pre 
 * 
 * @param p_this - Pointer to this object 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void BIT_PACER::Stop()
{
    XDEBUG_DEFINE_FUNC_INFO("BIT_PACER_Stop");
    XDEBUG_TRACE1_0("");

    if (m_timer.IsSet() == XTRUE )
    {
	m_timer.Cancel();
    }     
}

/*****************************************************************************\
  \Private Methods
\*****************************************************************************/


/*===========================================================================*/
/** 
 * @brief called by the timer object when the timer timout occur
 * @pre 
 * 
 * @param event - type fo Timer event that was the trigger to the clbk (we're interesting only in EVENT_TICKED) 
 * @param p_timer_owner - the owner of the timer (in our case the bit pacer object)
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void BIT_PACER::TimerDoneCallback(_in_       TIMER_EVENT event,
				  _in_ void *p_timer_owner)
{	
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerDoneCallback");

    BIT_PACER *p_this;

    XDEBUG_TRACE2_0("");

    p_this = (BIT_PACER*)p_timer_owner;
    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_TRACE2_0("Got clbk from the TIMER");
	/*when the timer is done, enabling the client to continue the streaming*/
	p_this->m_cb(XTRUE,p_this->m_p_user_data); 
    }

    return;
}

/*===========================================================================*/
/** 
 * @brief inset the num of bits and time alapsed from 
          the current bits report in to the history array
	  The array is cyclic.
 * @pre 
 * 
 * @param p_this - pointer to this object
 * @param bits num of bits to fill in the array
 * @param milli num of milli seconds to fill in the array
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void BIT_PACER::UpdateHistoryArray(
    _in_ unsigned int bits,
    _in_ unsigned int milli)
{
    /*populating the buffer cyclicly*/

    if (m_last_buffer_index < MAX_CHUNKS_IN_INTERVAL-1)
    {
	m_last_buffer_index+=1;
    }
    else
    {
	m_last_buffer_index=0;
    }

    m_history_array[m_last_buffer_index].bits_passed=bits;
    m_history_array[m_last_buffer_index].time_milli=milli;

    return;
}

/*===========================================================================*/
/** 
 * @brief calculate the time we have to sleep if we exceeded 
 *        the bit rate defined by the interval_mili and allowed_bits params. 
 * @pre 
 * 
 * @param p_this bit_pacer object
 * @param allowed_bits - number of bits allowed to pass in the interval
 * @param interval_milli - time window in milli which we want to check how many bits were passed in
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
int BIT_PACER::CalcTimeToSleepMilli(
    _in_ int allowed_bits,
    _in_ int interval_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcTimeToSleepMilli");
    int i;
    int index;
    int total_milli_secs=0;
    int total_bits_num=0; 
    int time_to_sleep=0;

    int defined_bit_rate_milli;
    
    MS_XERR_AB(interval_milli != 0);
    defined_bit_rate_milli=allowed_bits/interval_milli;

    for (i = m_last_buffer_index; 
	 (i > (m_last_buffer_index-MAX_CHUNKS_IN_INTERVAL)); 
	 i--)
    {
	if (i<0)
	{
            /*Buffer is cyclic - converting negative index to the
	      correct index at the end side of the buffer*/
	    index=i+MAX_CHUNKS_IN_INTERVAL;
	}
	else
	{
	    index=i;
	}

	total_milli_secs += m_history_array[index].time_milli;
	total_bits_num += m_history_array[index].bits_passed;

	if ((total_milli_secs >= interval_milli) || 
	    (m_history_array[index].time_milli == 0))
	{
	    break; /* reached the defined time interval or no anymore filled enteries in the array */
	}
    }
   

    if (total_milli_secs == 0)
    {
	XDEBUG_WARN1_2("total_milli_sec is 0!! current array index is %d, amount bits in this index is %d .",
		       m_last_buffer_index ,
		       total_bits_num);
	/* if the time took to stream the data is zero, 
	   we're seting it to be 1 milli in order to avoid
	   devision by zero, but still to sleep the needed time*/
	total_milli_secs = 1;
    }
   
    
    /* if the actual bit rate is larger than the defined one, calculate the needed time to sleep */
    if ((total_bits_num/total_milli_secs) > defined_bit_rate_milli)
    {
	/*sanity chek that we're not going to devide by zero*/
	if (defined_bit_rate_milli == 0)
	{
	    XDEBUG_WARN1_2("defined_bit_rate_milli = 0, please check you CFG file"
			   "allowed_bits=%d, interval_milli=%d",
			   allowed_bits ,
			   interval_milli );
	    time_to_sleep = 0;
            MS_XERR_AB(defined_bit_rate_milli != 0);
        }	
	
       	     
	time_to_sleep=(total_bits_num/defined_bit_rate_milli)-total_milli_secs;
    }
    
    if(time_to_sleep<0)
    {
	XDEBUG_TRACE1_1("negative time to sleep!! - time_to_sleep=%d",time_to_sleep);
	time_to_sleep=0;
    }	

    /* calculating the bps bitrate up to the last window
       (taking the needed time to sleep in account) */
    if((total_milli_secs + time_to_sleep) != 0) /* avoiding devision by zero */
    {
	m_actual_bps_bitrate_for_last_window = 
	    (total_bits_num/(total_milli_secs + time_to_sleep)) * 1000; /* '* 1000' -> convertin from  bitrate per milli to per second */
    }

    XDEBUG_TRACE2_1("actual_bps_bitrate_for_last_window=%lu bps", m_actual_bps_bitrate_for_last_window);
    
XDEBUG_EXIT_POINT: 
    XDEBUG_TRACE2_4("Total_bits_num is %d ,total_milli_secs is %d ," 
		    " current array index is %d, Defined_bit_rate_milli is %d",
		    total_bits_num,
		    total_milli_secs,
		    m_last_buffer_index,
		    defined_bit_rate_milli);
    
    XDEBUG_TRACE2_2("need to sleep %d milli , array index which rais the sleep is %d",
		    time_to_sleep,								
		    index);

    return time_to_sleep;
}



/*===========================================================================*/
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/** 
 * @brief printing the history array to the log 
 * @pre 
 * 
 * @param p_this - pointer to this object
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void BIT_PACER::PrintHistoryBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("PrintHistoryBuffer");
    int j;
   
    XDEBUG_TRACE2_0("========= START OF BIT PACER HISTORY ARRAY ======================== ");
    for(j=0;j<MAX_CHUNKS_IN_INTERVAL;j++)
    {
      	XDEBUG_TRACE2_3("index=%d  values=(%d,%d) ",
			j,
			m_history_array[j].bits_passed,
			m_history_array[j].time_milli);
    }
    XDEBUG_TRACE2_0("========= END OF BIT PACER HISTORY ARRAY ======================== ");
}
#endif

