/*
   Copyright (c) NDS Limited 2013
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/** @addtogroup PULL_PSI_FILTER PULL_PSI_FILTER
 * @{
 */
/**
 *
 * @file   pull_psi.hpp
 * @author Uri Faynberg
 * @date   Thu Apr 04 17:30:00 2013
 *
 * @brief  PULL_PSI_FILTER filter header file.
 This filter is in charge of:
 1. Wait for the the first read data to arrive, and notify
 2. Parse PAT/PMT data and raise the PSI object
 3. From this point - do nothing, passing the requests transparently
 *
 *



 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/PULL_PSI.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
#ifndef PULL_PSI_HPP
#define PULL_PSI_HPP

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "srcpull.hpp"
#include "destpull.hpp"
#include "filter.hpp"
#include "ms_templates.hpp"
#include "ts.hpp"
#include "pcr_restamper.hpp"




/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
/* forward declaraton only, no interface dependency in header: */
typedef struct _VQEC_FASTFILL_START_NFY_DATA VQEC_FASTFILL_START_NFY_DATA;

namespace MSCPP
{
    /** 
     * @brief PULL_PSI filter: parses PSI/ECM info from the data and raises to the Item
     */
    class PULL_PSI_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
    {
    public:

        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
        virtual void AttachFilter(_in_ ITEM                *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                *p_other);

        virtual void DetachFilter(_in_ ITEM                *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);

        virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

        virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

        virtual void Command(_in_ CMD          *p_cmd);

        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
        virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PULL *p_dest);

        virtual void DetachDest(_in_ ITEM        *p_item);

        virtual void Command(_in_ MS_DEST_PULL   *p_caller,
			     _in_ const SRC_CMD  *p_command);

        virtual void QueryProp(_in_ MS_DEST_PULL       *p_caller,
			       _in_out_ SRC_PULL_QUERY *p_query);

        virtual void Read(_in_ MS_DEST_PULL             *p_caller,
			  _in_ const SRC_PULL_READ_INFO *p_info);

        virtual void CancelRead(_in_ MS_DEST_PULL *p_caller);

        virtual MS_FILTER *SrcPullCast2Filter();
        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
        virtual void AttachSource(_in_ ITEM         *p_item,
				  _in_ MS_SRC_PULL  *p_src);

        virtual void DetachSource(_in_ ITEM *p_item);

        virtual void Command(_in_ MS_SRC_PULL    *p_caller,
			     _in_ const DEST_CMD *p_command);

        virtual void ReadDone (_in_ MS_SRC_PULL                    *p_caller,
			       _in_ MS_STATUS                       ms_status,
			       _in_ const DEST_PULL_READ_DONE_INFO *p_info);

        virtual void QueryProp(_in_ MS_SRC_PULL      *p_caller,
			       _in_out_ DEST_QUERY   *p_query);

        virtual MS_FILTER *DestPullCast2Filter();


        /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
        static MS_STATUS Init(void);

        static void Term(void);

        static MS_STATUS DeclareMemory(int num_instances);

        PULL_PSI_FILTER(_in_ ITEM *p_item);

        ~PULL_PSI_FILTER();


    protected:
	/* state machine events to handle */
        enum FSM_EVENT_TYPE
        {
            E_FSM_EVENT_INVALID,
            E_FSM_EVENT_READ,
            E_FSM_EVENT_READ_DONE,
            E_FSM_EVENT_CANCEL_READ,
	    E_FSM_EVENT_RESET,
            E_FSM_EVENT_LAST
        };

        struct FSM_EVENT
        {
            MS_STATUS ms_status;
            FSM_EVENT_TYPE type;
            union
            {
		/* this filter doesn't intended to change the data */
                const SRC_PULL_READ_INFO       *p_read_info;
                const DEST_PULL_READ_DONE_INFO *p_read_done_info;
            } data;
        };

	/* possible states in state machine */
        enum FSM_STATE
        {
            E_FSM_STATE_INVALID,
            E_FSM_STATE_INIT,
            E_FSM_STATE_WAIT_PSI_READY,
            E_FSM_STATE_CANCELLING,
            E_FSM_STATE_PASSTHROUGH,
	    E_FSM_STATE_RESTAMPING,
            E_FSM_STATE_LAST
        };


	/** 
	 * @brief class to parse the TS packets into PAT, PMT and ECM objects
	 */
	class MS_PSI_PARSER
	{
	public:

	    /************   Constants   *************/
	    static const size_t ts_packet_size = MPEG_PACKET_SIZE; /* size of TS packet */
	    static const size_t ts_data_size = ts_packet_size - MS_TS_HEADER::header_size;   /* size of TS data without header */
	    static const size_t pmt_max_size = 10 * ts_packet_size;   /* max. buffer length to store PMT */
	    static const size_t ecm_max_size = MAX_ECM_SIZE;   /* max. buffer length to store ECM */

	    /** 
	     * @brief Ctor; initializes buffers for PSI/ECM info
	     * 
	     * @temporal synchronous, immediate
	     */	
	    MS_PSI_PARSER();
	    
	    /* status of completeness of parsed objects */
	    enum PSI_STATUS
	    {
		PSI_STATUS_INVALID,
		PSI_STATUS_COMPLETE,    /* all the needed data is ready */
		PSI_STATUS_INCOMPLETE,  /* there are still incomplete objects */
		PSI_STATUS_ERROR,       /* error */
		PSI_STATUS_LAST
	    };
	    
	    /** 
	     * @brief Parse the read data packets to find the PSI/ECM info. Save the info if  found
	     * 
	     * @param p_header - object pointing to the read data, received from source
	     * 
	     * @return status of completeness - do we have all the needed info
	     * 
	     * @temporal synchronous, immediate
	     */
	    PSI_STATUS Parse(const DEST_CONTENT_HEADER *p_header);
	    
	    /** 
	     * @brief - Check if all the needed info is ready
	     * @return - completeness status
	     * 
	     * @temporal synchronous, immediate 
	     */
	    PSI_STATUS CheckComplete() const;
	    
	    /** 
	     * @brief - Fill the given ITEM_EVENT object with parsed PSI (i.e. PAT + PMT)
	     * @param p_item_event - object to fill
	     * 
	     * @return - completeness status
	     * 
	     * @temporal synchronous, immediate 
	     */
	    void       ToPsiItemEvent(ITEM_EVENT *p_item_event) const;

	    /** 
	     * @brief Fill the given ITEM_EVENT object with parsed ECM data, if present,
	     *         or with empty data, if no ECM present
	     * 
	     * @param p_item_event ITEM_EVENT object to fill
	     * 
	     * @return - completeness status
	     * 
	     * @temporal synchronous, immediate 
	     */
	    void       ToEcmBlobItemEvent(ITEM_EVENT *p_item_event) const;
	    
	    /** 
	     * @brief Clear all the info, reset the completeness state
	     * 
	     * @temporal synchronous , immediate 
	     */
	    void       Reset();

	private:
	    
	    /** 
	     * @brief Parse TS packet to find and save the PSI/ECM info
	     * 
	     * @param p_ts_packet - raw data to parse
	     * 
	     * @return true for success
	     * 
	     * @temporal synchronous, immediate
	     * @sa 
	     */
	    bool       ParseTsPacket(const char *p_ts_packet);
	    
	    bool   m_pat_ready; /* true if PAT is complete */
	    bool   m_pmt_ready; /* true if PMT is complete */
	    bool   m_ecm_ready; /* true if ECM is complete */
	    
	    /* buffer objects to save the parsed info */
	    MS_PAT_SECTION              m_pat;
	    STATIC_BUFFER<pmt_max_size> m_pmt;
	    STATIC_BUFFER<ecm_max_size> m_ecm;
	    
	    /* PID of the PMT packet for the current channel */
	    XULONG m_pmt_pid;
	};


        /****************** Members *******************/
        MS_SRC_PULL     *m_p_attached_src;   /* a PULL_SRC filter */
        MS_DEST_PULL    *m_p_attached_dest;  /* a PULL_DEST filter */
        ITEM            *m_p_item;           /* item object */
        FSM_STATE 	 m_fsm_state;        /* current state */

    private:
	/** 
	 * @brief Change the state machine current state
	 * @param new_state - new state to set
	 * 
	 * @temporal synchronous, immediate 
	 */
        void SetFsmState(_in_ FSM_STATE    new_state);

	/** 
	 * @brief Handle an FSM event according to current state
	 * @param p_event - event object
	 * 
	 * @temporal synchronous, immediate
	 */
        void Fsm(_in_ FSM_EVENT        *p_event);

	/***** FSM handlers for different event types ****/
        void FsmHandleReadEvent(_in_ FSM_EVENT *p_event);
        void FsmHandleReadDoneEvent(_in_ FSM_EVENT *p_event);
        void FsmHandleCancelReadEvent(_in_ FSM_EVENT *p_event);
        void FsmHandleResetEvent(_in_ FSM_EVENT *p_event);

	/** 
	 * @brief Process the data received from source:
	 *        - Notify if we got first read
	 *        - Try to parse the PSI/ECM info
	 *
	 * @param p_event - FSM event, poinintg to the data
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void ProcessReadDone(_in_ FSM_EVENT *p_event);


	/** 
	 * @brief Restamp the data received from source, during fast fill:
	 *        - Restamp PCR packets
	 *        - Pass the data on
	 *
	 * @param p_event - FSM event, poinintg to the data
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void RestampingProcessReadDone(_in_ FSM_EVENT *p_event);


	/** 
	 * @brief Notify the MS_JOB_ID_WAIT_FIRST_READ job done
	 * 
	 * @temporal synchronous, immediate
	 */
	void CompleteFirstReadJob();


	/** 
	 * @brief Raise the PSI object to Item
	 * @temporal synchronous, immediate 
	 */
	void RaisePsiObject();


	/** 
	 * @brief Raise the ECM blob object to Item
	 * @temporal synchronous, immediate 
	 */
	void RaiseEcmBlob();


	/** 
	 * @brief Check if we need to parse PSI/ECM info from the packets
	 * @temporal synchronous, immediate 
	 */
	bool IsPsiExpected();

	/** 
	 * @brief Check if we're going to receive Fast Fill VQE burst
	 * @temporal synchronous, immediate 
	 */
	bool IsFastfillExpected();

	/** 
	 * @brief Restamp PCR values in TS packets pointed by p_header
         * @param p_header - data read from source
	 * @temporal synchronous, immediate 
	 */
	void RestampPcrPackets(DEST_CONTENT_HEADER *p_header);


	/**
         * @brief Register the handler(s) for fast fill feature
         * @temporal synchronous, immediate
         */
	void RegisterFastFill();

        /**
         * @brief Get the VQE tuner id from the Item
	 * @param p_tuner_id - tuner id result
         * @temporal synchronous, immediate
         */
	MS_STATUS GetVqeTunerID(_out_ XULONG *p_tuner_id);

	/** 
	 * @brief Handle the MS_JOB_ID_WAIT_FIRST_READ job
	 * 
	 * @param job_id     must be MS_JOB_ID_WAIT_FIRST_READ
	 * @param operation  do/undo job
	 * @param p_user_data ptr to PULL_PSI filter
	 * 
	 * @temporal asynchronous, immediate 
	 */
	static void HandleWaitFirstReadJob(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data);

        /* VQEC_FASTFILL_START_NFY_CB callback: */
	static void HandleVqeFasfillStart(VQEC_FASTFILL_START_NFY_DATA *p_nfy);
	static void event_mgr_ctx_HandleVqeFasfillStart(EVENTMGR_NFY_DATA nfy_data);

        /**
         * @brief Restamp PCRs if the restamper is ready, postpone otherwise
         *
         * @param p_read_done_info read done info received from source
         * @temporal synchronous, immediate
         */
	void TryRestampingPcr(const DEST_PULL_READ_DONE_INFO *p_read_done_info);


        /**
         * @brief Now the restamper is ready. Send ReadDone, if there's data pending.
         * @temporal synchronous, immediate
         */
	void ProcessPostponedReadDone();


	/** 
	 * @brief Cancel the previously sent Read request
	 * @temporal asynchronous, immediate
	 */
	void CancelReadingFromSrc();

        /* printing functions */
        /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        static const char *FsmStateToString(_in_ FSM_STATE fsm_state);
        static const char *FsmEventToString(_in_ FSM_EVENT_TYPE fsm_event);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


	/************** Data members *****************/
        bool  	m_is_waiting_first_read;	/* the job already has been waiting */
        bool  	m_got_first_read;	/* first data already has been read */

	/* save the Read Done info if can't restamp the fastfill: */
	bool 				m_is_read_done_pending;
	DEST_PULL_READ_DONE_INFO 	m_postponed_read_done_info;
	MS_PCR_RESTAMPER 		m_pcr_restamper;

	MS_PSI_PARSER   m_psi;
    };
};
#endif /* PULL_PSI_HPP */

