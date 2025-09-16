/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Buffer Dest filter header file
  \Description: 
 
  ===========================================================================
  file:    $Workfile: buff_dest.h $    $Revision: 1 $
  last change:    $Author: akatz $    $Date: 17-January-2010 $    $Modtime: $
 
\*****************************************************************************/
#ifndef BUFF_DEST_HPP
#define BUFF_DEST_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_utils.hpp"
#include "buffer_mgr.hpp"
#include "destpull.hpp"

/* system include files */
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_types.h"
#include "ms_export_internal.h" 
#ifdef __cplusplus
}    
#endif /*__cplusplus  */

/*****************************************************************************\
  \Definitions
 
\*****************************************************************************/


/* Buffer dest reading fsm states */
enum BUFF_DEST_READING_FSM_STATE
{
    E_BUFF_DEST_READ_ST_INVALID,
    E_BUFF_DEST_READ_ST_IDLE, 
    E_BUFF_DEST_READ_ST_WAIT_READ_DONE,
    E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE,
    E_BUFF_DEST_READ_ST_LAST
};

struct BUFF_DEST_READING_FSM_READ
{
    MS_EXPORT_OFFSET      offset;
    MS_EXPORT_LENGTH      amount;
};

struct BUFF_DEST_READING_FSM_READ_NULL_PACKETS
{
    MS_EXPORT_LENGTH      amount;
};


/* stream export reading fsm event */
enum BUFF_DEST_READING_FSM_EVENT_TYPE
{
    E_BUFF_DEST_READ_EV_INVALID,
    E_BUFF_DEST_READ_EV_READ,
    E_BUFF_DEST_READ_EV_READ_NULL_PACKETS,
    E_BUFF_DEST_READ_EV_READ_DONE,
    E_BUFF_DEST_READ_EV_RELEASE_BUFFER,
    E_BUFF_DEST_READ_EV_LAST
};


struct BUFF_DEST_READING_FSM_READ_DONE
{
    const DEST_PULL_READ_DONE_INFO 	*p_info;
    MS_STATUS 				 ms_status;
};


struct BUFF_DEST_READING_FSM_RELEASE_BUFFER
{
    uint32_t  buffer_id;
};


struct BUFF_DEST_READING_FSM_EVENT
{
    BUFF_DEST_READING_FSM_EVENT_TYPE type;
    union
    {
	BUFF_DEST_READING_FSM_READ        	    read_info;
	BUFF_DEST_READING_FSM_READ_NULL_PACKETS read_null_packets;
	BUFF_DEST_READING_FSM_READ_DONE 	    read_done;
	BUFF_DEST_READING_FSM_RELEASE_BUFFER  	release_buffer;
    } u;
};


#ifdef __cplusplus
namespace MSCPP {
/* buff_dest class */

class BUFF_DEST_FILTER : public MS_FILTER,MS_DEST_PULL
{
public:
   /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/ 
    virtual void AttachFilter(_in_ ITEM 		*p_item,
			      _in_ ATTACH_FILTER_TYPE  	 type,
			      _in_ void        		*p_filter);
    virtual void DetachFilter(_in_ ITEM  		*p_item,
			      _in_ ATTACH_FILTER_TYPE  	 type);
    virtual MS_FILTER *GetSource(_in_ ITEM	*p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM    	*p_item);
    virtual void Command(_in_ CMD       *p_cmd);
   /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(_in_ ITEM           *p_item,
			      _in_ MS_SRC_PULL    *p_src);

    virtual void DetachSource(_in_ ITEM           *p_item);

    virtual void Command(_in_ MS_SRC_PULL    *p_caller,
			 _in_ const DEST_CMD *p_command);

    virtual void ReadDone (_in_ MS_SRC_PULL                    *p_caller,
			   _in_ MS_STATUS                       ms_status,
			   _in_ const DEST_PULL_READ_DONE_INFO *p_info);

    virtual void QueryProp(_in_ MS_SRC_PULL              *p_caller,
			   _in_out_   DEST_QUERY        *p_query);

    virtual MS_FILTER *DestPullCast2Filter();
   /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/    
    static MS_STATUS Init(void);
    static MS_STATUS DeclareMemory(int num_of_instacnes);
    static void Term(void);
    BUFF_DEST_FILTER(_in_ ITEM	*p_item);
    ~BUFF_DEST_FILTER();

    void ReadOp(
	MS_EXPORT_OFFSET     offset,
	MS_EXPORT_LENGTH     amount,
	MS_EXPORT_READ_DONE  cb);
    
    void ReadNullPacketsOp(
            MS_EXPORT_LENGTH     amount,
            MS_EXPORT_READ_DONE  cb);

    void ReleaseBufferOp(
	uint32_t  buffer_id);
    
protected:
    /* Pointers to item and source */
    ITEM        		*m_p_item;
    MS_SRC_PULL 		*m_p_attached_src;
    
    /* fsm states */
    BUFF_DEST_READING_FSM_STATE  m_reading_fsm_state;
    uint32_t 			 m_buffer_id;
    BUFFER_MGR 			 m_buffer;
    /* pointer to user space buffer's allocated memory.
       saved so it could be freed
    */
    char*                        m_p_allocated_memory;
    XULONG                       m_source_quantum_size;	
    MS_EXPORT_READ_DONE 	 m_read_done_cb;

    /* hold read info until buffer is released */
    BUFF_DEST_READING_FSM_READ 	 m_pending_request_info;
    /* 
        bytes_waiting_released - counts the number of bytes that
        were already pushed to the client but not yet acked
    */
    XULONG      		 m_bytes_waiting_released;
    
private:
    /* alignment is calculated at init and used at preparation jobs */
    static XULONG   UserSpaceBufferAlignment;
/* 
   the size of the userspace buffer is calculated at init time
   and used in preparation jobs. The value is a function of values from
   the config mgr and the UserSpaceBufferAlignment 
*/
    static XULONG 	CalculatedMaxBufferSizeStreamExport;
    static XLONG 	MaxServersStreamExport;
    static XULONG       UserSpaceBufferSizeStreamExport;
    
    
/* Reading fsm fonctions */
    void ReadingFsm(
	_in_ const BUFF_DEST_READING_FSM_EVENT 	*p_event);
    
    void ReadingFsmSetState(
	_in_ BUFF_DEST_READING_FSM_STATE  	 new_state);
    
    void HandleReadEvent(
	_in_ const BUFF_DEST_READING_FSM_READ 	*p_read_info);

    void HandleReadNullPacketsEvent(
    _in_ const BUFF_DEST_READING_FSM_READ_NULL_PACKETS *p_read_null_info);
    
    void IssueReadRequest();
    
    void HandleReleaseBufferEvent(
	_in_ const BUFF_DEST_READING_FSM_RELEASE_BUFFER 	*p_release_buffer);
    
    void HandleReadDoneEvent(    
	_in_ MS_STATUS         		 ms_status,
	_in_ const DEST_PULL_READ_DONE_INFO *p_read_done_info);
    
    void ProcessReadDone(
	_in_ MS_STATUS         		 ms_status,
	_in_ const DEST_PULL_READ_DONE_INFO *p_read_done_info);
    
    static MS_STATUS InitUserSpaceBuffers(void);
    
    /*jobs  */
    void DoPrepareBufferForStreamExportJob();
    
    void UndoPrepareBufferForStreamExportJob();

    void DoQuerySrcFilterQuantumJob();

    /* job handler */
    static void HandlePrepareBufferForStreamExportJob(
	uint32_t        job_id, 
	JOB_OPERATION   operation,
	void           *p_user_data);   
    
    static void HandleQuerySrcFilterQuantumJob(
	uint32_t        job_id, 
	JOB_OPERATION   operation,
	void           *p_user_data);
        
    static void HandleRegisterAtMsExportJob(    
	uint32_t        job_id, 
	JOB_OPERATION   operation,
	void           *p_user_data);
    
    static MS_STATUS LoadConfiguration(void);

    static void Read(
	MS_FILTER        *p_filter,
	MS_EXPORT_OFFSET     offset,
	MS_EXPORT_LENGTH     amount,
	MS_EXPORT_READ_DONE  cb);

    static void ReadNullPackets(
	MS_FILTER        *p_filter,
	MS_EXPORT_LENGTH     amount,
	MS_EXPORT_READ_DONE  cb);

    static void ReleaseBuffer(
	BUFF_DEST_FILTER    *p_this,
	uint32_t              buffer_id);

    
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *BuffDestReadingFsmEventToString(
	_in_ BUFF_DEST_READING_FSM_EVENT_TYPE buff_dest_reading_fsm_event_type);
    static const char *BuffDestReadingFsmStateToString(
	_in_ BUFF_DEST_READING_FSM_STATE buff_dest_reading_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */    

};

};/*namespace */

#endif // __cplusplus

#endif /* BUFF_DEST_HPP */

