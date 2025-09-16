/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Data_Sync filter header file
  \Description:

  ===========================================================================
  file:    $Workfile: data_sync.h $    $Revision: 1 $
  last change:    $Author: gmoshitc $    $Date: 10/13/04 5:00p $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/
#ifndef DECODER_SYNC_HPP
#define DECODER_SYNC_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef __cplusplus
extern "C" {
#include "ms_types.h"    /* All below srcpull, srcpush , filter are forward declared in this .h file. */
#endif
#ifdef __cplusplus
}
#endif
#include "ms_utils.hpp"
#include "item.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus
namespace MSCPP {

/* Data_Sync object */
class DECODER_SYNC_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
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
    
    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
			 _in_ const SRC_CMD        *p_command);
    
    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);
    
    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
		      _in_ const SRC_PULL_READ_INFO *p_info);
    
    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);
    
    virtual MS_FILTER *SrcPullCast2Filter();
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM           *p_item,
        _in_ MS_SRC_PULL    *p_src);
    
    virtual void DetachSource(
        _in_ ITEM           *p_item);
    
    virtual void Command(
        _in_ MS_SRC_PULL    *p_caller,
        _in_ const DEST_CMD *p_command);
    
    virtual void ReadDone (
        _in_ MS_SRC_PULL                    *p_caller,
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_info);
    
    virtual void QueryProp(   _in_ MS_SRC_PULL              *p_caller,
			      _in_out_   DEST_QUERY        *p_query);
    
    virtual MS_FILTER *DestPullCast2Filter();
    
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);

    static void Term(void);

    static MS_STATUS DeclareMemory(int num_instances);

    /*Ctor and Dtor*/
    DECODER_SYNC_FILTER(_in_ ITEM   *p_item);
    ~DECODER_SYNC_FILTER();
    
protected:
private:
    /*************        DEFINTIONS         *************/    
    enum DECODER_SYNC_EVENT_TYPE
    {
	E_DECODER_SYNC_EVENT_TYPE_INVALID,
	E_DECODER_SYNC_EVENT_TYPE_READ_DONE,
	E_DECODER_SYNC_EVENT_TYPE_COMMAND,  
	E_DECODER_SYNC_EVENT_TYPE_LAST
    };
    
    
    struct DECODER_SYNC_EVENT
    {
	DECODER_SYNC_EVENT_TYPE type;
	MS_STATUS status;
	union u
	{
	    const DEST_PULL_READ_DONE_INFO *p_read_done;
            const DEST_CMD  *p_dest_command;
	};
	u data;	
    };

    enum DECODER_SYNC_STATE
    {
	E_DECODER_SYNC_STATE_INVALID,
	E_DECODER_SYNC_STATE_IDLE,
	E_DECODER_SYNC_STATE_PASS_THROUGH,
	E_DECODER_SYNC_STATE_STALLING_SPEED,
	E_DECODER_SYNC_STATE_LAST
    }; 
    /************      VIRTUAL METHODS       *************/
    
    /*************         METHODS           *************/
    
    void Fsm(_in_ DECODER_SYNC_EVENT 	*p_event);
    
    void FsmChangeState(_in_ DECODER_SYNC_STATE  new_state);
    
    /* data sync fsm's events handlers */
    void HandleReadDoneEvent(const DEST_PULL_READ_DONE_INFO 	*p_read_done,
			     MS_STATUS                 		 status);
    void HandleCommandEvent(_in_  const DEST_CMD *p_command); 
    void CacheSpeedChangeRequest(const DEST_CMD *i_command) ; 
    const char *EventToString(DECODER_SYNC_EVENT_TYPE type); 

    /** 
     * @brief print indexing sync state 
     */
    const char *StateToString(DECODER_SYNC_STATE state); 
    
    /************          MEMBERS           *************/
	
    ITEM        	*m_p_item;
    MS_SRC_PULL         *m_p_attached_src;
    MS_DEST_PULL        *m_p_attached_dest;
    
    DECODER_SYNC_STATE 	m_state; 
    DEST_CMD            m_dest_cmd; 
};  /*End of class. */
};  /* End of namespace. */

#endif // __cplusplus

#endif /* _DECODER_SYNC_ */

