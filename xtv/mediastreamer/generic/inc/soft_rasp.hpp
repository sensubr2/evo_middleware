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

#ifndef _SOFT_RASP_HPP_
#define _SOFT_RASP_HPP_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* includes of cpp header files */
#include "srcpush.hpp"
#include "destpush.hpp"
#include "ms_utils.hpp"
#include "item.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{    
    class SOFT_RASP_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
    {
    public:

 	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                 *p_other);

	virtual void DetachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);

	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

	virtual void Command(_in_ CMD          *p_cmd) ;

	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PUSH *p_dest);
	
	virtual void DetachDest(_in_ ITEM        *p_item);
	
	virtual MS_FILTER *SrcPushCast2Filter();
	
	virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			     _in_ const SRC_CMD      *p_command);
	
	virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query);
	
	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes);
	
	virtual void DataWasRead(
	    _in_ MS_DEST_PUSH                		*p_caller,
	    _in_ MS_STATUS                  		 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);


	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/

	virtual void AttachSource(
	    _in_ ITEM         *p_item,
	    _in_ MS_SRC_PUSH  *p_src);
	
	virtual void DetachSource(
	    _in_ ITEM         *p_item);
	
	virtual MS_FILTER *DestPushCast2Filter();
	
	virtual void Command(
	    _in_ MS_SRC_PUSH  *p_caller,
	    _in_ const DEST_CMD     *p_command);
	
	virtual void QueryProp(
	    _in_ MS_SRC_PUSH       *p_caller,
	    _in_ DEST_QUERY        *p_query);
	
	virtual void ReadNeeded(
	    _in_ MS_SRC_PUSH                *p_caller,
	    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
	
	virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   *p_caller);
	
	virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
	
	
	/*************         METHODS           *************/

	/**  @brief class constructor   */
	SOFT_RASP_FILTER(_in_ ITEM            	*p_item);
	
	/** @brief class destructor     */
	virtual ~SOFT_RASP_FILTER();	


	static MS_STATUS Init(void);

	static void Term(void);

	static MS_STATUS DeclareMemory(int num_instances);

	/* handle the job to open session against MDI for transcode to disk */
	static void HandleOpenMetadata4TranscodeToDiskJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	/* open session against MDI for transcode to disk */
	void DoOpenMetadata4TranscodeToDiskJob();

	/* close session against MDI for transcode to disk */	
	void UndoOpenMetadata4TranscodeToDiskJob();

/* callback functions  */

	/* callback from MDI on open session for transcode to disk */
	static void OpenMDITranscodeToDiskSessionCB(_in_ void *                   user_data,
						    _in_ const MDI_SERVER_INFO    *p_info);

	/* callback from MDI on close session for transcode to disk */
	static void StopMDITranscodeToDiskSessionCB(_in_ void *                   user_data,
						    _in_ const MDI_SERVER_INFO    *p_info);

	/* callback from MDI on saving entry */
	static void MDISaveEntryTranscodeToDiskCB(_in_ void                     *user_data,
						  _in_ const MDI_SERVER_INFO    *p_info);

    protected:


	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/**
	 * @brief Load global params from the configuration manager and perform sanity checks.
	 *
	 * @return MS_STATUS_OK, MS_STATUS_ERROR
	 *
	 * @temporal synchronous, immediate
	 */
	static MS_STATUS LoadConfiguration(void);
	
	/************          MEMBERS           *************/

	MS_SRC_PUSH     *m_p_attached_src;

	MS_DEST_PUSH    *m_p_attached_dest;

	ITEM        	*m_p_item;

	/* save the pts of the first chunk, as an anchor to calculate the time diff of the other chunks */
        XI64                            m_anchor_pts;
	/* save the number of packets already passed through the filter */
        XI64                            m_packets_counter;
	/* save read_needed_info until the callback from MDI is returned */
	DEST_PUSH_READ_NEEDED_INFO      m_read_needed_info;
	/* The name of the output directory */
	char                    m_recording_dir[MS_MAX_FILE_NAME];


    private:
	/*************        DEFINTIONS         *************/
        enum SOFT_RASP_FSM_STATE
        {
	    E_SOFT_RASP_FSM_STATE_INVALID = 0,
	    E_SOFT_RASP_FSM_STATE_IDLE,
	    E_SOFT_RASP_FSM_STATE_WAIT_RN,
	    E_SOFT_RASP_FSM_STATE_WAIT_MDI,
	    E_SOFT_RASP_FSM_STATE_WAIT_DWR,
	    E_SOFT_RASP_FSM_STATE_LAST
        }; 
        enum SOFT_RASP_FSM_EVENT_TYPE
        {
            E_SOFT_RASP_FSM_EVENT_TYPE_INVALID = 0,
            E_SOFT_RASP_FSM_EVENT_TYPE_READ_NEEDED,
            E_SOFT_RASP_FSM_EVENT_TYPE_MDI_CALLBACK,  
            E_SOFT_RASP_FSM_EVENT_TYPE_DATA_WAS_READ,  
            E_SOFT_RASP_FSM_EVENT_TYPE_LAST
        }; 
        
        struct SOFT_RASP_FSM_EVENT
        {
            SOFT_RASP_FSM_EVENT_TYPE type;
            MS_STATUS              ms_status;
	    union
	    {
		const DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info;
		const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
		const MDI_SERVER_INFO             *p_mdi_server_info;
	    } data;
        };	

        SOFT_RASP_FSM_STATE    m_fsm_state;

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

        /** 
         * @brief FSM to of this filter. 
         * 
         * @param event the entry event  to the FSM. 
         * 
         */
        MS_STATUS Fsm(_in_ 
                      SOFT_RASP_FSM_EVENT event); 

        /** 
         * @brief Set the state. this method will print the 'old' and 'new' states. 
         *
         * @param new_state state you would like to move to . 
         * 
         */
        void FsmSetState(_in_ SOFT_RASP_FSM_STATE new_state);
        
        /** 
         * @brief method to handle RN requests. 
         * 
         * @param p_read_needed_info RN info. 
         */
        MS_STATUS HandleReadNeededEvent(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info); 

        /** 
         * @brief method to handle the callback from MDI on saving entry. 
         */
	MS_STATUS HandleMDIEntrySavedTranscodeToDisk(
	    _in_ const MDI_SERVER_INFO  *p_info);


        /** 
         * @brief method to handle DWR events
         */
	MS_STATUS HandleDataWasReadEvent(
	    _in_ MS_STATUS          			 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info);

	/************          MEMBERS           *************/
        

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* printing functions are not compiled in non_debug version */
    static const char *FsmEventToString(_in_ SOFT_RASP_FSM_EVENT_TYPE fsm_event); 
    static const char *FsmStateToString(_in_ SOFT_RASP_FSM_STATE fsm_state); 
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
        
    };
    
};


#endif   /* _cplusplus_ */
#endif /* _SOFT_RASP_HPP_ */

