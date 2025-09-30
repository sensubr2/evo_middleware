#ifndef XWRAPPER_L_H
#define XWRAPPER_L_H

///////////////////////////Includes//////////////////////////////////////////////////

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xwork.h"
#include "opentvx.h"
#include "xtvtypes.h"
#include "xgeneral.h"

#include "tdate.h"
#include "alarm.h"

#include "otv_port.h"
#include "xt_t048.h"

#include "PSC_MAIN.h"

#include "xmytsl.h"
#include "xplay.h"

#include "fsm.h"
#define _DEF_HERE
#undef _DEF_HERE

#include "xtrec.h"
#include "si_desc.h"
#include "xtvfsapi.h"/*for File system functions*/

///////////////////////////Macros////////////////////////////////////////////////////

/*===================================================================*/
/*		XRT - Xconnection Resource Triangle.						 */
/*-------------------------------------------------------------------*/
/*		MSB		7		6		5		4		3		2	   LSB	 */
/*																	 */
/*		 0		0		0		0		0		0		0		0	 */
/*					  T2_P    T2_A    T1_P    T1_A	   D_P	   D_A	 */
/*===================================================================*/
#define		DECODER_ACTIVE		0x1		/*00000001*/
#define		DECODER_PENDING		0x2		/*00000010*/
#define		TUNER1_ACTIVE		0x4		/*00000100*/
#define		TUNER1_PENDING		0x8		/*00001000*/
#define		TUNER2_ACTIVE		0x10	/*00010000*/
#define		TUNER2_PENDING		0x20	/*00100000*/


#define		XRT				XUCHAR

#define		XRT_IDLE		0

#define		XRT_PLAY_A		0x1		/*00000001*/
#define		XRT_PLAY_P		0x2		/*00000010*/

#define		XRT_REC1_A		0x4		/*00000100*/
#define		XRT_REC1_P		0x8		/*00001000*/
#define		XRT_REC2_A		0x10	/*00010000*/
#define		XRT_REC2_P		0x20	/*00100000*/

#define		XRT_LIVE1_A		0x5		/*00000101*/
#define		XRT_LIVE1_P		0xA		/*00001010*/
#define		XRT_LIVE2_A		0x11	/*00010001*/
#define		XRT_LIVE2_P		0x22	/*00100010*/

/* Reasons for STOPPING recording */
#define TREC_MSG_STOP_OKAY					E_REC_ERR_REASON_OKAY
#define TREC_MSG_STOP_REQUESTED				E_REC_ERR_REASON_REQUESTED
#define TREC_MSG_STOP_DISK					E_REC_ERR_REASON_NO_DISK
#define TREC_MSG_UNREALIZE_FAIL				E_REC_ERR_UNREALIZE_FAIL
#define TREC_MSG_REALIZE_FAIL				E_REC_ERR_REALIZE_FAIL
#define TREC_MSG_SVL_FAIL					E_REC_ERR_SVL_FAIL
#define TREC_MSG_SVL_INDEX_FAIL				E_REC_ERR_SVL_INDEX_FAIL
#define TREC_MSG_TUNER_NOT_RELEASED			E_REC_ERR_REASON_TUNER_NOT_RELEASED
#define TREC_MSG_RETRY_FAILED				E_REC_ERR_RETRY_FAILED
#define TREC_MSG_RECORD_STOPPED				E_REC_WARN_REASON_RECORD_STOPPED
#define	TREC_MSG_CURRENT_EVENT_IS_LATER		E_REC_ERR_CURRENT_EVENT_IS_LATER
#define TREC_MSG_TIMEOUT					E_REC_ERR_REASON_TIMEOUT


//Operations :
//1. Check if resources are avalible.
#define		XRT_TEST_OPERATION(operation,system_status)		((operation) & (system_status))
#define		XRT_TEST_SUCCESS	0
//2. Allocate resources to the xconnection.
#define		XRT_ALLOCATE(resource,system_status)			(system_status |= resource)
//3. Free allocated resources.
#define		XRT_DEALLOCATE(resource,system_status)			(system_status ^= resource)
//4. Convert a pending xconnection to an active xconnection
#define		XRT_PENDING_2_ACTIVE(resource,system_status)	{system_status ^= resource; system_status |= (resource>>1);}

///////////////////////////Structs//////////////////////////////////////////////////
typedef struct {
	XCONNECTION		xconn;
	XCONNECTION		For[2];
	XCONNECTION		decoder_holder;
	XCONNECTION		shared;
}PXCONN;

#define MAX_PENDING_XCONN	3

typedef struct {
	XCONN_EVENT_INFO	pvp_xtrigger_ext_info;
	XCONN_EVENT_INFO	pvp_xtrigger_linked_info;
	XLOCATOR_EVENT		linked_event_xlocator;
}XWL_EIT_INFO;

#define _DEF_HERE
#include "xtrec_p.h"
#undef _DEF_HERE
#include "xtunemsg.h"

typedef enum {
	XCONNECTION_ACT_ADD,
	XCONNECTION_ACT_REMOVE,
	XCONNECTION_ACT_FORCE,
	XCONNECTION_ACT_PFORCE,
	XCONNECTION_ACT_INIT
}XCONNECTION_ACT;


typedef enum	{
	ACTIVE_XCONN_PLAY=0,
	ACTIVE_XCONN_REC1,
	ACTIVE_XCONN_REC2,
	ACTIVE_XCONN_LIVE1,
	ACTIVE_XCONN_LIVE2,
	ACTIVE_XCONN_TUNE1,
	ACTIVE_XCONN_TUNE2,
	ACTIVE_XCONN_INIT
}ACTIVE_XCONN;

typedef struct	{
	XBOOL		full_tuning;
	XUSHORT		param1;
	XUSHORT		param2;
	XUSHORT		param3;
	XUSHORT		param4;
	XUCHAR		type;
}XLOCATOR_EXTRACTOR;

typedef struct {
	XCONNECTION xconn;
    XBOOL       is_active;
	XULONG		prog_id;
	XCONNID		connid;
	XUCHAR*		extra_data;
	o_pipe_tag_t    live_pipe_tag;                   /* pipe tag for live pipe */
	XLOCATOR	src;
	XLOCATOR	dest;
//    XBOOL       IsOverLoaded;
} XCON_LOW_CFG;

///////////////////////////Functions//////////////////////////////////////////////////
XSTATUS Xconnections_Manager  (XCONNECTION_ACT		action ,
							   XCONNECTION			*h_xconnection ,
							   XCONNECTION			*l_xconnection ,
							   XCONNID				conn_id ,
							   XCONN_CONNECT_RESULT *reason);

XSTATUS XMW_ExtractLocator(const XLOCATOR *loc,XDATA *gigo,XCHAR *type);

XSTATUS XWL_LIVE_Stop(XUSHORT i,XSTOP_MODE stop_mode);
XSTATUS XWL_LIVE_Configure (XUSHORT i);

XSTATUS XWL_REC_Configure(XUSHORT i);
XSTATUS XWL_REC_ReConfigure(XUSHORT i);
XSTATUS XWL_REC_Run(XUSHORT i);
XSTATUS XWL_REC_Stop(XUSHORT i);
XSTATUS XWL_REC_GetMWInfo(XUSHORT i,program_h *pr_handle);
XSTATUS XWL_REC_QueryStreamComponent(XUSHORT i, XSTREAM_TYPE stream_type, XBOOL *is_present, XULONG *tag);
XSTATUS XWL_REC_GetStreamComponentInfo(XUSHORT i, XSTREAM_TYPE stream_type,
                                        XBOOL *is_present, XULONG *tag, XSTREAM_COMPONENT_INFO *pComponent_info);
XSTATUS XWL_REC_GetTag(XUSHORT i, XCONN_MW_TAG  *pTag);

XSTATUS XWL_PLAY_Configure(XUSHORT i);
XSTATUS XWL_PLAY_ReConfigure(void);
XSTATUS XWL_PLAY_Run(void);
XSTATUS XWL_PLAY_Stop(void);
XSTATUS XWL_PLAY_GetMWInfo(program_h *pr_handle);
XSTATUS XWL_PLAY_QueryStreamComponent(XSTREAM_TYPE stream_type, XBOOL *is_present, XULONG *tag);
XSTATUS XWL_PLAY_GetStreamComponentInfo(XSTREAM_TYPE stream_type,
                                        XBOOL *is_present, XULONG *tag, XSTREAM_COMPONENT_INFO *pComponent_info);
XSTATUS XWL_PLAY_GetTag(XCONN_MW_TAG  *pTag);


void  XWL_MessageHandler(XMSG *msg);
XSTATUS XWL_CONN_ReConfigure (XCONNECTION xconn);
XSTATUS XWL_CONN_Configure (XUSHORT  index);

void XWL_CopyXlocators(		 XUSHORT		i,
							   const XLOCATOR      *src_cfg,
							   const XLOCATOR      *dest_cfg);

XSTATUS	XWL_GetXconnIndex(XCONNECTION xconn,XUSHORT* index);
XSTATUS XWL_FindActiveXconnByThis (TREC* this,XCONNECTION*	a_xc);
XSTATUS XWL_CONN_ForceActiveConfigure (XCONNECTION pending_connection,XCONNECTION active_connection);

/*NEW_RB*/
/*SARA: Couldn't find a better place.*/
/* Get recording file duration in milli secondds. */

XSTATUS XMW_CONN_IsWaitingSpeedRequest (XCONNECTION connection, /*NEW_RB*/
                               XBOOL *is_speed_request

);
XSTATUS XMW_CONN_IsWaitingOffsetRequest (XCONNECTION connection,  /*NEW_RB*/
                               XBOOL *is_offset_request

) ;
XSTATUS XMW_IsUsingEitFailed (XCONNECTION	connection, XBOOL * IsUsingEitFailed);	/*NEW_RB*/

/////////////////////////////////////////////////////////////////////////////////////
typedef enum XTRIGGER_STATUS_
{
	XTRIGGER_STATUS_STARTED,
	XTRIGGER_STATUS_ERROR_NO_PF_INFO,
	XTRIGGER_STATUS_ERROR_EVENT_NOT_FOUND,
	XTRIGGER_STATUS_STOPPED
}XTRIGGER_STATUS;

XSTATUS X48_TRIGGER_Notify_Status(XCONNECTION	  connection,
								  XTRIGGER_STATUS event_status,
								  XUSHORT         event_id,
								  XUSHORT         channel_key,
								  XUSHORT         service_list_id);

#endif
