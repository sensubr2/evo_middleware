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

/** @addtogroup pull_pacer pull_pacer
 * @{
 */
/**
 * 
 * @file   pull_pacer.h
 * @author Keren Tal
 * @date   Sun Jan 31 14:36:48 2010
 * 
 * @brief  Pacer filter with Pull API
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/pull_pacer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef PULL_PACER_H
#define PULL_PACER_H

#ifdef __cplusplus
extern "C" {
#endif
/* project include files */
#include "ms_types.h"
#include "bit_pacer_obj.hpp"

#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
/*****************************************************************************\
\Definitions
\*****************************************************************************/


#ifdef __cplusplus
namespace MSCPP
{

/* pull pacer filter object */
class PULL_PACER_FILTER: public MS_FILTER, public MS_SRC_PULL , public MS_DEST_PULL
{
public:
    /* Ctor*/
    PULL_PACER_FILTER(_in_ ITEM  *p_item);
    /* Dtor*/
    virtual ~PULL_PACER_FILTER();


    /* MS FILTER inherited methods*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
                              _in_ ATTACH_FILTER_TYPE    type,
                              _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
                              _in_ ATTACH_FILTER_TYPE    type);

    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

    virtual void Command(_in_ CMD          *p_cmd);

    /*SRCPULL inherited methods. */
    virtual void AttachDest(_in_ ITEM           *p_item,
                            _in_ MS_DEST_PULL   *p_dest);
    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual MS_FILTER  *SrcPullCast2Filter();
    virtual void Command(_in_ MS_DEST_PULL              *p_caller,
                         _in_ const SRC_CMD             *p_command);

    virtual void QueryProp(
        _in_     MS_DEST_PULL                           *p_caller,
        _in_out_ SRC_PULL_QUERY                         *p_query);

    virtual void Read(_in_ MS_DEST_PULL                 *p_caller,
                      _in_ const SRC_PULL_READ_INFO     *p_info);

    virtual void CancelRead(
        _in_ MS_DEST_PULL                               *p_caller);

    /*DESTPULL inherited methods */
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

    /*class methods. */
    


    static MS_STATUS    Init(void);

    static void         Term(void);

    static MS_STATUS    DeclareMemory(int num_instances);

    MS_STATUS SetBitRate( _in_ XULONG   pull_pacer_interval_milli,
                          _in_ XULONG   bps_bitrate,
                          _in_ XULONG   granularity_quantum,
                          _out_ XULONG *p_actual_bps_bitrate_set);
    MS_STATUS GetBitRate( _out_ XULONG *p_actual_bps_bitrate);

protected:
/* Pull_Pacer reading fsm states */
    enum PULL_PACER_READING_FSM_STATE
        {
            E_PULL_PACER_READING_ST_INVALID,
            E_PULL_PACER_READING_ST_IDLE,
            E_PULL_PACER_READING_ST_WAIT_READ,
            E_PULL_PACER_READING_ST_WAIT_TO_ENABLE,
            E_PULL_PACER_READING_ST_WAIT_READ_DONE,
            E_PULL_PACER_READING_ST_LAST
        } ;


    ITEM                                *m_p_item;
    MS_SRC_PULL                         *m_p_attached_src;
    MS_DEST_PULL                        *m_p_attached_dest;

    /*Reading fsm state */
    PULL_PACER_READING_FSM_STATE  m_reading_fsm_state;

    /* store read request until we get enable from the pacer object to init read request */
    SRC_PULL_READ_INFO            m_pending_read_info;

    /*bit_pcer object and memebers*/
    BIT_PACER                     m_bit_pacer;
    XULONG                        m_read_granularity;
    XULONG                        m_min_sleep_threshold_milli;
    /* the Pull Pacer can work in pass through mode */
    XBOOL                         m_is_pacing_started;


private:
/* Pull_Pacer reading fsm event */
    enum PULL_PACER_READING_FSM_EVENT_TYPE
        {
            E_PULL_PACER_READING_EV_INVALID,
            E_PULL_PACER_READING_EV_READ,
            E_PULL_PACER_READING_EV_ENABLE_READ,
            E_PULL_PACER_READING_EV_READ_DONE,
            E_PULL_PACER_READING_EV_CANCEL_READ,
            E_PULL_PACER_READING_EV_LAST
        } ;

/* READING FSM event */
    struct PULL_PACER_READING_FSM_EVENT
    {
        PULL_PACER_READING_FSM_EVENT_TYPE     type;
        MS_STATUS                             ms_status;
        union
        {
            const SRC_PULL_READ_INFO         *p_read_info;
            const DEST_PULL_READ_DONE_INFO   *p_read_done_info;
        } data;
    };

    void ReadingFsm(_in_ PULL_PACER_READING_FSM_EVENT  *p_event);

    void ReadingFsmSetState(_in_ PULL_PACER_READING_FSM_STATE  new_state);

    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info);

    void HandleEnableReadEvent();

    void HandleReadDoneEvent(_in_ MS_STATUS                    ms_status,
                             _in_ const DEST_PULL_READ_DONE_INFO  *p_read_done_info);
    void HandleCancelReadEvent();


    static void ResumeStreamingClbk(_in_ XBOOL is_bit_rate_fix_needed,
                                    _in_ void  *p_user_data);

    static MS_STATUS LoadConfiguration(void);
    static XULONG BitPacingIntervalMilli;
    static XULONG BitPacingAllowedBytesInInterval;
    static XBOOL IsPacerEnabledForPDL;
    static XBOOL IsPacerEnabledForTransferToNet;
    static XULONG PacerMinSleepThresholdMilli ;

	XBOOL m_is_pacer_enabled;
	
/* ToString functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
    const char * PullPacerReadingFsmEventToString(
	_in_ PULL_PACER_READING_FSM_EVENT_TYPE pull_pacer_reading_fsm_event_type);
    
    const char *PullPacerReadingFsmStateToString(
	_in_ PULL_PACER_READING_FSM_STATE pull_pacer_reading_fsm_state);
    
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};      /*end of class */

};
#endif /* else __cplusplus*/
#endif /* PULL_PACER_H */
