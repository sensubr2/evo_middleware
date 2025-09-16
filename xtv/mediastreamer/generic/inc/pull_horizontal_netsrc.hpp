/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Pull Net Src header file

  ===========================================================================
  VSS file:    $Workfile: pull_netsrc.h $    $Revision: 1 $
  VSS last change:    $Author: akatz $    $Date: 7/7/2010 9:39a $    $Modtime:  $

\*****************************************************************************/

#ifndef PULL_HORIZONTAL_NETSRC_H
#define PULL_HORIZONTAL_NETSRC_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
#include "net_layer.hpp"

extern "C" {
#endif

#include "ms_utils.hpp"
#include "ms_system_defs.h"
/* project include files */

#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"

#ifdef __cplusplus
namespace MSCPP
{
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* states for the netsrc state-machine */
typedef enum _NET_SRC_STATE
{
    E_NET_SRC_STATE_INVALID = 0,
    E_NET_SRC_STATE_CLOSED,            /* initial state before opening */
    E_NET_SRC_STATE_OPENING_CLOSING, /* either opening or closing regularly*/

    E_NET_SRC_STATE_IDLE,              /* No work to do.. vacation.. */
    E_NET_SRC_STATE_WAITING_READ_DONE, /* Waiting for the network object
					  to read the file */

    E_NET_SRC_STATE_TEMPORARILY_CLOSED, /* during transition, closed */
    E_NET_SRC_STATE_TRANSITIONING, /* during transition, either opening or closing */

    E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE, /* waiting to read headers */
    
    E_NET_SRC_STATE_EOF, /* EOF has been seen, ignore further reads */
    
    E_NET_SRC_STATE_LAST
} NET_SRC_STATE;


/*typedefof pointer to item function that deals with net reset[runs transition graph]   */
typedef void(*ITEM_NFY_NET_RST_CB)(ITEM *p_item);


#ifdef __cplusplus

/* pull_netsrc object */
class PULL_HORIZONTAL_NETSRC_FILTER : public MS_FILTER, public MS_SRC_PULL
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
    virtual void Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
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
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    PULL_HORIZONTAL_NETSRC_FILTER(_in_ ITEM             *p_item);
    ~PULL_HORIZONTAL_NETSRC_FILTER();
    XLONG SetSpeed();
    XLONG GetSpeed();
    void SetItemNotifyNetResetCallback(ITEM_NFY_NET_RST_CB p_func);

    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
protected:
    MS_DEST_PULL            *m_p_attached_dest;

    ITEM                    *m_p_item;          /* A pointer to our item */

    NET_SRC_STATE            m_state;           /* The state of the filter */

    XLONG                    m_speed;           /* last set speed */
        
    /* Buffer large enough to contain largest possible NETWORK_LAYER we will use */
    void		    *m_p_net_layer_inplace;

    /* Pointer to constructed NET_LAYER */
    NET_LAYER               *m_p_net_layer;

    SRC_PULL_READ_INFO      m_pending_read_info;  /* current read info */

    unsigned int            m_pending_bytes_read;

    char                    m_url[MS_MAX_HTTP_URL_LEN];
    
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER>   m_network_headers;
    NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>   m_network_chunks;
    
    ITEM_NFY_NET_RST_CB     m_item_nfy_net_rst;


private:

    /* events for the netsrc state-machine */
    typedef enum _FSM_EVENT
    {
        E_FSM_EVENT_INVALID = 0,
	E_FSM_EVENT_OPEN,
	E_FSM_EVENT_OPEN_DONE,
	E_FSM_EVENT_CLOSE,
	E_FSM_EVENT_CLOSE_DONE,
	E_FSM_EVENT_TEMPORARY_CLOSE,
	E_FSM_EVENT_TEMPORARY_OPEN,
        E_FSM_EVENT_READ,       /* received a src pull read request */
        E_FSM_EVENT_READ_DONE,  /* network object finished reading */
	E_FSM_EVENT_READ_RESPONSE_DONE, /* finished reading the HTTP response */
	E_FSM_EVENT_NETWORK_ERROR, /* unsolicited error */
        E_FSM_EVENT_LAST
    } FSM_EVENT;

    typedef union
    {
        NET_LAYER::NET_NFY_INFO         *p_net_layer_response;
        const SRC_PULL_READ_INFO        *p_read_info;
	MS_STATUS 			 ms_status;
    } FSM_DATA;

    /* FSM functions */
    void Fsm(_in_ FSM_EVENT      event,
	     _in_ FSM_DATA      *p_data);

    void SetState(_in_ NET_SRC_STATE state);

    void HandleOpenEvent(_in_ XBOOL use_speed );

    void HandleCloseEvent(void);

    void HandleReadEvent();

    void HandleReadAfterEofEvent();

    void HandleReadDoneEvent(_in_ MS_STATUS 	response_status,
			     _in_ unsigned int 	rounded_size,
			     _in_ XBOOL     	is_eof);

    void FillDefaultHeader(DEST_CONTENT_HEADER 	*p_header,
			   unsigned int 	 actual_bytes_read,
			   XBOOL 		 is_eof,
			   XBOOL                 is_bof);
    
    void FillEdgeInformation(XBOOL *is_BOF, XBOOL *is_EOF);

    static void NetLayerCallback(NET_LAYER::NET_NFY_INFO *p_info);

    /* jobs */
    static void HandleOpenNetworkConnectionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);
    static void HandleSendSpeedCmdJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);


    static void HandleTemporarilyCloseNetworkConnectionJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);

    static MS_STATUS LoadConfiguration(void);
    
    /* other private functions */

    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *NetSrcFsmEventToString(_in_ FSM_EVENT net_src_fsm_event);

    static const char *NetSrcFsmStateToString(_in_ NET_SRC_STATE net_src_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};

#endif

#endif  /* PULL_HORIZONTAL_NETSRC_H */
