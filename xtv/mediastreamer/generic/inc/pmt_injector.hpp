/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: pmt_injector.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef PMTINJECTOR_HPP
#define PMTINJECTOR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "filter.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "ms_utils.hpp"

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ALIGNMENT_PADDING 1024 
#define MAX_SAVED_RN_DATA_LENGTH (MAX_PAT_PMT_LENGTH + ALIGNMENT_PADDING)  

#ifdef __cplusplus
namespace MSCPP
{

/* PMTINJECTOR filter object */
    class PMTINJECTOR_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
    {
    public:
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                 *p_other);
	virtual void DetachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);
	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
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
	virtual void DataWasRead(_in_ MS_DEST_PUSH                       *p_caller,
				 _in_ MS_STATUS                          ms_status,
				 _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info);
	virtual void EmptyBuffersDone( _in_ MS_DEST_PUSH   *p_caller,
				       _in_ MS_STATUS       ms_status);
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
	/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
	static MS_STATUS Init(void);
	static void Term(void);
	static MS_STATUS DeclareMemory(int num_instances);
	PMTINJECTOR_FILTER(_in_ ITEM *p_item);
	~PMTINJECTOR_FILTER();
	
	void UpdatePatPmtData(const char *p_pat_section, XULONG pat_section_size,
				   const char *p_pmt_section, XULONG pmt_section_size);
	void PreparePatPmtData();
	
    protected:

	/* fsm states */
	enum PMTINJECTOR_FSM_STATE
	{
	    E_PMTINJECTOR_FSM_STATE_INVALID = 0,
	    E_PMTINJECTOR_FSM_STATE_PASS_THROUGH,
	    E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT,
	    E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA,
	    E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA,
	    E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA,
	    E_PMTINJECTOR_FSM_STATE_LAST
	};


	/* pointer to the item and the adjacent filters */
	ITEM			*m_p_item;
	MS_SRC_PUSH		*m_p_attached_src;
	MS_DEST_PUSH	        *m_p_attached_dest;
	
	/* fsm state */
	PMTINJECTOR_FSM_STATE   m_state;
	
	/* config params */
	bool			m_is_enable_pmt_change;
	bool			m_is_enable_pmt_insertion; 
	
	/* pmt buffer params */
	char 			m_pat_pmt_data_array[MAX_PAT_PMT_LENGTH];
	XULONG                  m_pat_pmt_data_size;
	unsigned int            m_aligned_pat_pmt_data_size;

	bool                   m_is_intermediate_buffer_set;
	char                   m_copied_read_needed_data_array[MAX_SAVED_RN_DATA_LENGTH];
	struct STALLED_RN_INFO
	{
	    DEST_PUSH_READ_NEEDED_INFO  info;
	    char                       *p_copied_data_buffer;
	    XULONG                      copied_data_size;
	    XULONG                      data_buffer_size;
	};

	STALLED_RN_INFO m_stalled_rd;
	
    private:
	
	/* fsm events */
	enum PMTINJECTOR_FSM_EVENT_TYPE
	{
	    E_PMTINJECTOR_FSM_EVENT_TYPE_INVALID = 0,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_UPDATE_PMT_DATA,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_PREPARE_PMT_DATA,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_READ_NEEDED,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_DATA_WAS_READ,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_CANCEL_READ_NEEDED,
	    E_PMTINJECTOR_FSM_EVENT_TYPE_LAST
	};
		
	struct PMTINJECTOR_FSM_EVENT
	{
	    PMTINJECTOR_FSM_EVENT_TYPE type;
	    MS_STATUS            ms_status;
	    union
	    {
		const DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info;
		const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
		const MSUTILS::PAT_PMT_INFO *p_pmt_info;
	    } data;
	};
	
	/* fsm funcs */
	void Fsm(
	    _in_ PMTINJECTOR_FSM_EVENT event);
	
	void SetState(
	    PMTINJECTOR_FSM_STATE new_state);
	
	void HandleEventUpdatePatPmtData(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info);
	
	void HandleEventPreparePatPmtData(void);
	
	void HandleEventReadNeeded(
	    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
	
	void HandleEventDataWasRead(
	    _in_ MS_STATUS           			 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info);

	void HandleEventCancelReadNeeded(void);
	
	void ConfigPmtInjector(void);

	void GenerateNewPatPmtPackets(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info);

	MS_STATUS StallReadNeededAndInsertPatPmtdata(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
   
	/* static functions */
	static MS_STATUS LoadConfiguration(void);
	
	/* job handlers */
	static void HandleConfigurePmtInjectorJob(  
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandlePreparePmtInjectorJob(  
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void HandleAcquirePatPmtBufferJob(
	    uint32_t		job_id,
	    JOB_OPERATION	operation,
	    void		   *p_user_data);
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
	static void HandleQueryDestRequirementInfoJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
#endif
	static XBOOL UsePatPmt;
	
	/* Printing functions */
	/* printing functions are not compiled in non_debug version */
	static const char *PmtInjectorFsmEventToString(_in_ PMTINJECTOR_FSM_EVENT_TYPE pmt_injector_fsm_event_type);
	static const char *PmtInjectorFsmStateToString(_in_ PMTINJECTOR_FSM_STATE pmt_injector_fsm_state);
    };
    
};

#endif

#endif /* PMTINJECTOR_HPP */


/*  LocalWords:  PASSTHROUGH
 */
