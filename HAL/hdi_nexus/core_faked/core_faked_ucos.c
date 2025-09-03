
#include <ucos.h>

/* magnum header files */
#include "bstd.h"
#include "bkni.h"
#include "bdbg.h"
#include "type.h"

#include "hditype.h"

#include "ucosdrv.h"
#include "hdievent.h"
#include "bkni_multi.h" 

#ifndef CORE_FAKED_DEBUG_MODULE
#define CORE_FAKED_DEBUG_MODULE
BDBG_MODULE(core_faked);
#endif /* CORE_FAKED_DEBUG_MODULE */

typedef struct OSQEvent_s
{
    ULONG ul_event_id ;
    ULONG ul_event_data_size ;
    UBYTE *pub_event_data ;
    struct OSQEvent_s *pst_osq_event_previous ;
    struct OSQEvent_s *pst_osq_event_next ;

} OSQEvent_st ;

static OSQEvent_st *sg_pst_osq_event_q_head = NULL ;
static OSQEvent_st *sg_pst_osq_event_q_tail = NULL ;
static BKNI_MutexHandle sg_bkni_mutex_handle = NULL ;

OS_STATUS OSQPostToCore(
    ULONG ul_event_id,
    void *pv_event_data,
    USHORT us_event_data_size
    )
{
    OSQEvent_st *pst_osq_event ;

	/* I'm not sure if our OS stub code needs to actually queue up these 
	   requests. I'll add some of the functionality I need here at the
	   beginning
	*/
	switch (ul_event_id) {
		case HDI_EV_HDMI_DVI_HOTPLUG_XT: {
			//HDI_PL_HDMI_DVI_HOTPLUG_XT * pEventData = (HDI_PL_HDMI_DVI_HOTPLUG_XT *)pv_event_data;
			BDBG_MSG(("HDI_EV_HDMI_DVI_HOTPLUG_XT Event"));
			//HDIReserveHDPortXt(pEventData->decoder, pEventData->port, pEventData->hotplug);
			break;
		}
		default:
			break;
	}

    if( !sg_bkni_mutex_handle )
    {
        if( BERR_SUCCESS != BKNI_CreateMutex( &sg_bkni_mutex_handle ) )
        {
            BDBG_ERR( ( "OSQPostToCore: failed to allocate mutex for protection" ) ) ;

            return OS_COULD_NOT_POST ;
        }

        BDBG_MSG( ( "OSQPostToCore: created mutex for protection" ) ) ;
    }

    pst_osq_event = BKNI_Malloc( sizeof( OSQEvent_st ) + us_event_data_size ) ;
    if( 0 == pst_osq_event )
    {
        BDBG_ERR( ( "OSQPostToCore: failed to allocate memory to hold event 0x%x", ul_event_id ) ) ;

        return OS_COULD_NOT_POST ;
    }

    pst_osq_event->ul_event_id = ul_event_id ;
    pst_osq_event->ul_event_data_size = us_event_data_size ;
    pst_osq_event->pub_event_data
        = ( UBYTE * )( ( unsigned int )pst_osq_event + sizeof( OSQEvent_st ) ) ;

    BKNI_Memcpy( pst_osq_event->pub_event_data, pv_event_data, us_event_data_size ) ;

    pst_osq_event->pst_osq_event_next = NULL ;

    BKNI_AcquireMutex( sg_bkni_mutex_handle ) ;

    if( !sg_pst_osq_event_q_tail )
    {
        BDBG_MSG( ( "OSQPostToCore: inserting event id 0x%x as head & end", ul_event_id ) ) ;

        pst_osq_event->pst_osq_event_previous = NULL ;
        sg_pst_osq_event_q_tail = pst_osq_event ;
        sg_pst_osq_event_q_head = pst_osq_event ;
    }
    else
    {
        BDBG_MSG( ( "OSQPostToCore: inserting event id 0x%x as end after id 0x%x", ul_event_id, sg_pst_osq_event_q_tail->ul_event_id ) ) ;

        sg_pst_osq_event_q_tail->pst_osq_event_next = pst_osq_event ;
        pst_osq_event->pst_osq_event_previous = sg_pst_osq_event_q_tail ;
        sg_pst_osq_event_q_tail = pst_osq_event ;
    }

    BKNI_ReleaseMutex( sg_bkni_mutex_handle ) ;

    return OS_NO_ERR ;
}   /* end of OSQPostToCore() */

OS_STATUS _OSQPendFromCoreTimeout(
    ULONG ul_event_id,
    void *pv_event_data,
    ULONG ul_timeout
    )
{
    OSQEvent_st *pst_osq_event_q ;

    if( BKNI_INFINITE != ul_timeout )
    {
        BKNI_Sleep( ul_timeout ) ;

        if( !sg_bkni_mutex_handle )
        {
            /* can't have posted to q without the mutex so nothing to check for */
            BDBG_MSG( ( "_OSQPendFromCoreTimeout: no mutex exists, nothing to pend on" ) ) ;

            return OS_TIMEOUT ;
        }
    }
    else
    {
        unsigned int ui_wait_for_mutex_loop_count ;

        ui_wait_for_mutex_loop_count = 0 ;

        /* since this is an infinite timeout, wait for events to start coming in */
        while( !sg_bkni_mutex_handle )
        {
            if( !ui_wait_for_mutex_loop_count )
            {
                BDBG_MSG( ( "_OSQPendFromCoreTimeout: infinite timeout, wait for mutex to exist" ) ) ;
            }

            /* wait for the first event to arrive! */
            BKNI_Sleep( 10 ) ;

            ui_wait_for_mutex_loop_count += 1 ;
        }
    }

    /**
    BDBG_MSG( ( "_OSQPendFromCoreTimeout: look for event 0x%x...", ul_event_id ) ) ;
    **/

    BKNI_AcquireMutex( sg_bkni_mutex_handle ) ;

    pst_osq_event_q = sg_pst_osq_event_q_head ;

    while( pst_osq_event_q )
    {
        if( pst_osq_event_q->ul_event_id == ul_event_id )
        {
            BKNI_Memcpy( pv_event_data, pst_osq_event_q->pub_event_data, pst_osq_event_q->ul_event_data_size ) ;

            if( pst_osq_event_q->pst_osq_event_previous )
            {
                pst_osq_event_q->pst_osq_event_previous->pst_osq_event_next = pst_osq_event_q->pst_osq_event_next ;
            }
            else
            {
                BDBG_MSG( ( "_OSQPendFromCoreTimeout: updating head to point to next event" ) ) ;

                sg_pst_osq_event_q_head = pst_osq_event_q->pst_osq_event_next ;
            }

            if( pst_osq_event_q->pst_osq_event_next )
            {
                pst_osq_event_q->pst_osq_event_next->pst_osq_event_previous = pst_osq_event_q->pst_osq_event_previous ;
            }
            else
            {
                BDBG_MSG( ( "_OSQPendFromCoreTimeout: updating tail to point to previous event" ) ) ;

                sg_pst_osq_event_q_tail = pst_osq_event_q->pst_osq_event_previous ;
            }

            BKNI_Free( pst_osq_event_q ) ;
            break ;
        }

        /**
        BDBG_MSG( ( "_OSQPendFromCoreTimeout: event 0x%x exists, not event to pend on 0x%x", pst_osq_event_q->ul_event_id, ul_event_id ) ) ;
        **/

        pst_osq_event_q = pst_osq_event_q->pst_osq_event_next ;
    }

    BKNI_ReleaseMutex( sg_bkni_mutex_handle ) ;

    if( pst_osq_event_q )
    {
        BDBG_MSG( ( "_OSQPendFromCoreTimeout: found event 0x%x", ul_event_id ) ) ;

        return OS_NO_ERR ;
    }

    if( BKNI_INFINITE == ul_timeout )
    {
        BKNI_Sleep( 10 ) ;

        return _OSQPendFromCoreTimeout( ul_event_id, pv_event_data, ul_timeout ) ;
    }

    BDBG_MSG( ( "_OSQPendFromCoreTimeout: failed to find event 0x%x in q before timeout %d", ul_event_id, ul_timeout ) ) ;

    return OS_TIMEOUT ;
}

OS_STATUS _OSQPendFromCore(
    ULONG ul_event_id,
    void *pv_event_data
    )
{
    return _OSQPendFromCoreTimeout( ul_event_id, pv_event_data, BKNI_INFINITE ) ;
}   /* end of OSQPendFromCore() */

