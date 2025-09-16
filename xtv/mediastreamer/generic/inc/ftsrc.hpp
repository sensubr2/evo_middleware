/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: FtSrc header file

===========================================================================

\*****************************************************************************/

#ifndef FTSRC_HPP
#define FTSRC_HPP


/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */

#include "ms_utils.hpp"

#ifdef __cplusplus
extern "C" {
#endif
/* project include files */
#include "ms_types.h"
#include "ms_pdl.h"
#include "FLM.h" /* external API, needed for types: FLM_OPTION_VALUE(_LIST)
	    FLM_INFO_VALUE(_VALUE) */
#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define MAX_FLM_OPT_SIZE 8
#define MAX_FLM_INFO_SIZE 8
#define MAX_RANGE_LENGTH 64 /* 2^64 => 21 digits in decimal, thus 21+1+21=43,*/
							/* but we reserve 64 in any case */


#ifdef __cplusplus
namespace MSCPP {
class  FTSRC_FILTER :public MS_FILTER , public MS_SRC_PULL
{

public:
    /* FTSRC Ctor*/
    FTSRC_FILTER(_in_ ITEM *p_item); 
    /* FTSRC Dtor*/
    virtual ~FTSRC_FILTER();

    /* MS FILTER inherited methods*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
    virtual void Command(_in_ CMD          *p_cmd);

    /*SRC_PULL inherited methods. */
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PULL *p_dest);
				
    virtual void DetachDest(_in_ ITEM        *p_item);
	
    virtual MS_FILTER *SrcPullCast2Filter();
	
    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
			 _in_ const SRC_CMD        *p_command);
			 
    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);
		
    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
                                      _in_ const SRC_PULL_READ_INFO *p_info);
    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);



    /* Class methods      */

    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);

    MS_STATUS FTSRC_GetFileTransferInfo(_in_out_ MS_FILE_TRANSFER_INFO *p_ft_info); 

protected:
    enum SRC_FT_STATE
	{
	    E_SRC_FT_STATE_INVALID = 0,
	    E_SRC_FT_STATE_INITIAL,	/* Initial state */
	    E_SRC_FT_STATE_WAITING_OPEN_DONE,	/* Wait for the transfer open notification */
	    E_SRC_FT_STATE_WAITING_SETOPT_DONE,	/* Wait for the transfer set opt notification */
	    E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED,/*After set opt failed we close the FLM session and need to wait for callback  */
	    E_SRC_FT_STATE_WAITING_READ_HEADER_DONE,	/* Wait for the read header notification */
	    E_SRC_FT_STATE_IDLE,	/* No work to do.. vacation.. */
	    E_SRC_FT_STATE_WAITING_FIRST_READ_DONE,	/* Waiting for the file trasfer system
							   to read the file into the first chunk */
	    E_SRC_FT_STATE_WAITING_SECOND_READ_DONE,	/* Waiting for the file trasfer system
							   to read the file into the second chunk */
	    E_SRC_FT_STATE_WAITING_ABORT_DONE,	/* wait for abort notification to arrive */
	    E_SRC_FT_STATE_ABORTED,	/* Last transfer aborted, reads are not allowed */
	    E_SRC_FT_STATE_WAITING_CLOSE_DONE,	/* Wait for the transfer close notification */
	    E_SRC_FT_STATE_CLOSED,	/* Transfer is closed */
	    E_SRC_FT_STATE_ERROR,	/* Transfer error occurs */
	    E_SRC_FT_STATE_LAST
	} ;
    
	
    MS_DEST_PULL        *m_p_attached_dest;

    ITEM                *m_p_item;      /* A pointer to our item */

    SRC_FT_STATE	m_state;	/* The state of the filter */

    FLM_CallbackObject	m_flmObj;

    FLM_OPTION_VALUE		 m_flmOptValue[MAX_FLM_OPT_SIZE];

    FLM_OPTION_VALUE_LIST	 m_flmOptList;

    FLM_INFO_VALUE		 m_flmInfoValue[MAX_FLM_INFO_SIZE];

    FLM_INFO_VALUE_LIST		 m_flmInfoList;

    char			 m_flmRangeRequest[MAX_RANGE_LENGTH];

    DEST_CONTENT_HEADER     	 m_current_header;

    SRC_PULL_READ_INFO 		 m_srcPullInfo;

    XULONG			 m_numBytesToBeRead;

    XI64                         m_current_packet_num64; /* store the current
							    packet number */
    FLM_SESSION_TYPE             m_flm_session_type;
private:
    enum FSM_EVENT
	{
	    E_FSM_EVENT_INVALID = 0,
	    E_FSM_EVENT_OPEN,       /* received an open request */
	    E_FSM_EVENT_OPEN_DONE,  /* FLM finished opening */
	    E_FSM_EVENT_SETOPT_DONE,/* FLM finished setopt */
	    E_FSM_EVENT_GETINFO_DONE,/* FLM finished getinfo */
	    E_FSM_EVENT_READ_HEADER_DONE,  /* FLM finished reading */
	    E_FSM_EVENT_READ,       /* received a src pull read request */
	    E_FSM_EVENT_READ_DONE,  /* FLM finished reading */
	    E_FSM_EVENT_CANCEL_READ,  /* recieved a src pull cancel read request */
	    E_FSM_EVENT_CANCEL_READ_DONE, /* FLM finished aborting read */
	    E_FSM_EVENT_CLOSE,       /* received an close request */
	    E_FSM_EVENT_CLOSE_DONE,  /* FLM finished closing */
	    E_FSM_EVENT_ERROR,		/* FLM general error */
	    E_FSM_EVENT_LAST
	};
    
    struct FLM_RESPONSE {
	FLM_size_t  size;
	FLM_STATUS  status;
    } ;
    
    union FSM_DATA{
	const SRC_PULL_READ_INFO	*p_read_info;
	FLM_RESPONSE     		*p_flm_response;
    } ;
    
    struct EVENT_MGR_FTSRC_ARGS {
	FTSRC_FILTER		*p_this;
	FLM_RESPONSE		response;
    } ;
    static XULONG              FtNetQuantumSizeBytes;
    static int                 flm_watchdog_handle;
    
    static FLM_CallbackVft            FTSRCFLM_FLMVft;

    void Fsm( _in_ FSM_EVENT        	 event,
	      _in_ FSM_DATA         	*p_data);

    void SetState(_in_ SRC_FT_STATE  state);
    
    XBOOL IsSecondReadNeeded(_in_ FLM_RESPONSE 	*p_flm_response);

    void HandleOpenEvent();
    void HandleOpenDoneEvent(_in_ const FLM_RESPONSE 	*p_params);
    void HandleSetOptEvent();
    void HandleCloseEvent();
    void HandleCloseDoneEvent(_in_ const FLM_RESPONSE 	*p_params);
    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO 	*p_params);
    void HandleCancelReadEvent();
    void HandleReadDoneEvent(_in_ const FLM_RESPONSE 	*p_params);
    
    void SendZeroBytesReadDone();

    void HandleFirstReadDoneEvent(_in_ FLM_RESPONSE 	*p_flm_response);

/* jobs */
    static void HandleOpenStreamFileJob(uint32_t 		 job_id,
					JOB_OPERATION   	 operation,
					void           	*p_job_owner);

    static void SendToFsm(EVENTMGR_NFY_DATA* data, FSM_EVENT event);
/* FLM notifiers */
    static void FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS stat);
    static void FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS stat);
    static void FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS stat);
    static void FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS stat);
    static void FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat);
    static void FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size,  FLM_STATUS stat);
    static void FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS stat);
    static void FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS stat);
    
/* ft notifiers servant */
    static void FlmNotifyOpenServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyCloseServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifySetOptServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyGetInfoServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyReadHeaderServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyReadDataServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyAbortServant(_in_ EVENTMGR_NFY_DATA data);
    static void FlmNotifyErrorServant(_in_ EVENTMGR_NFY_DATA data);
    
    MS_STATUS ConvertFLMStatusToMSStatus( FLM_STATUS    flm_stat);
    static MS_STATUS ConvertXStatusToMSStatus(XSTATUS status);

    static MS_FILE_TRANSFER_INFO_TYPE ConvertFlmInfoTypeToMsFileTransferType(
	FLM_INFO flm_type);

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *FtSrcFsmEventToString(_in_ FSM_EVENT src_ft_fsm_event);
    
    static const char *FtSrcFsmStateToString(_in_ SRC_FT_STATE src_ft_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    
    
} ;

} /* namespace */

#endif /* __cplusplus */

#endif  /* FTSRC_HPP */

