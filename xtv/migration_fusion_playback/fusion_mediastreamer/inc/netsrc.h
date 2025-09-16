/** @addtogroup netsrc netsrc
 * @{
 */
/**
 * 
 * @file   netsrc.h
 * @author Ariel Zentner
 * @date   Sun Dec 30 15:43:19 2007
 * 
 * @brief  NetSrc filter header file. NETSRC is the entry point filter in
 * a network client STB.
 * 
 * Netsrc is the first "filter" in the chain, but it does not read the packets
 * directly from the network stack. In order to access the network stack, the
 * filter uses a server (worker thread). The server also parses any network
 * specific headers and replaces them with <i>standard</i> dest_content_headers.
 * The Netsrc can request to be notified when a certain amount of packets have
 * been read, instead of reading every packet.The number of packets to
 * accumalate is configurable.
 * 
 * 
 * <b>Module's FSM:</b>
 * 
 *  \htmlonly <a href="../../low_level_design/netsrc.mdl"> Link to FSM diagram </a> \endhtmlonly
 */


#ifndef NETSRC_HPP
#define NETSRC_HPP


/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "srcpush.hpp"
#include "destpush.hpp"
#include "ms_utils.h"
#include "hfifo.hpp"
#include "buffer_mgr.hpp"
#include "net_recv_server.h"


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/**
 * @brief upcast to filter
 */
#define NETSRC_UPCAST_FILTER(p_this) (&(p_this)->filter)
/**
 * @brief upcast to src_push
 */
#define NETSRC_UPCAST_SRC_PUSH(p_this) (&(p_this)->src_push)


/**
 * @brief states for the netsrc pumping state-machine. This fsm is in charge of
 * pumping data to the chain of filters.
 */
typedef enum _NETSRC_PUMP_STATE
{
    E_NSRC_PUMP_ST_UNDEFINED = 0,
    
    E_NSRC_PUMP_ST_STOPPED,     /*!< @brief Filter is not pumping */
    E_NSRC_PUMP_ST_WAIT_DATA,   /*!< @brief Waiting for content from net_server */
    E_NSRC_PUMP_ST_READ_IN_PROGRESS,	/*!< @brief A ReadNeeded in progress */
    E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY,	/*!< @brief wait for buffers empty event */
    E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH,   /*!< @brief waiting for read_done
						 before flushing buffers */
    E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP,   /*!< @brief waiting for read_done
						before stopping pumping */
    E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP,  /*!< @brief waiting for buffers_empty
						  before stopping pumping */ 
    E_NSRC_PUMP_ST_PUSH_ERROR,  /*!< @brief error occured when pushing data to dest */
    
    E_NSRC_PUMP_ST_LAST
} NETSRC_PUMP_STATE;

/**
 * @brief States for the threshold setting fsm. This fsm is used to buffer up
 * some initial buffering before RunItem has been called, in order to improve
 * reaction time when RunItem is called.
 */
typedef enum _NETSRC_THRESH_STATE
{
    E_NSRC_THRESH_ST_UNDEFINED = 0,
    
    E_NSRC_THRESH_ST_OVERRUN_BUFFERS,  /*!< @brief continuously overrun buffer keeping
					 only most recent data at the optimal
					 level */
    E_NSRC_THRESH_ST_FILLING_BUFFER,  /*!< @brief fill up buffer until optimal level and 
					then set threshold to normal level */
    E_NSRC_THRESH_ST_NORMAL,          /*!< @brief regular streaming */

    E_NSRC_THRESH_ST_LAST   
} NETSRC_THRESH_STATE;

/**
 * @brief The Netsrc filter struct (class).
 */
struct _NETSRC_FILTER
{
    /*Shali: this file is obselete, removed MS_FILTER on purpose*/
    MS_DEST_PUSH	*p_attached_dest; /*!< @brief pointer to next filter
					    in chain */
    
    ITEM                *p_item;	 /*!< @brief A pointer to our item */   
    NETSRC_PUMP_STATE    pump_state;	 /*!< @brief The state of the pump fsm */
    NETSRC_THRESH_STATE  thresh_state;	 /*!< @brief The state of the threshold fsm */
    
    NET_RX_SRV_OBJECT   *p_net_rx_server;	 /*!< @brief network server object */
    unsigned int        normal_threshold;	 /*!< @brief thresh for regular pushing */
    unsigned int        num_pushed_bytes;  /*!< @brief bytes that were pushed
					      (read_needed) but not yet read
					      (no data_was_read) */
    unsigned int        push_quantum;    /*!< @brief all pushes and released must be a
					    multiple of this quantum */
    HFIFO                hfifo;           /*!< @brief hfifo to keep track of headers */
    BUFFER_MGR           buffer;          /*!< @brief buffer mgr to keep track of read
					    pointers */
    XULONG               current_packet;  /*!< @brief keeps track of last packet,
					    used to check discontinuities
					    and bandwith */
    XULONG               ref_packet;       /*!< @brief reference packet for
					     calculating bandwith */
    unsigned int         ref_time;	 /*!< @brief used for bandwitch calculation */
    XBOOL                is_empty_buffers_job;  /*!< @brief used to remember if the empty
						  buffers command was issued do
						  to the job or not */
};




/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Initialize the NETSRC class.
 * 
 * 
 * @return MS_STATUS_OK, MS_STATUS_ERROR 
 * @sa 
 */
PUBFUNC MS_STATUS NETSRC_Init(void);


/** 
 * @brief Uses Memory Manager to declare any additional memory required by
 *	  filter, e.g. for dynamic allocation of polymorphic objects.
 * 
 * @return MS_STATUS_OK    upon success
 *         MS_STATUS_ERROR otherwise
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
 PUBFUNC MS_STATUS NETSRC_DeclareMemory(int num_instances);

/** 
 * @brief  Initialize a newly created NETSRC object.
 * 
 * @param[in,out] p_this the filter object created to be initialized.
 * @param[in] p_item pointer to item
 * @sa 
 */
PUBFUNC void NETSRC_Construct(_in_ NETSRC_FILTER   *p_this,
			      _in_ ITEM            *p_item);

/** 
 * @brief cleanup NETSRC object before deletion.
 * 
 * @param[in,out] p_this the filter object to destruct
 * @sa 
 */
PUBFUNC void NETSRC_Destruct(NETSRC_FILTER *p_this);

/** 
 * @brief Terminates the NETSRC class.
 * @sa 
 */
PUBFUNC void NETSRC_Term(void);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup netsrc
 */


#endif	/* NETSRC_HPP */
