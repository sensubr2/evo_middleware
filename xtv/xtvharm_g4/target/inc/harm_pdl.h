#include "xtvtypes.h"
#include "ms.h"

#define PACKET_SIZE         188
#define PDL_TEST_TASK_SIZE		HARM_TASK_STACK_SIZE /*6000 *(HARM_TASK_STACK_SIZE/3)*/
#define TASK_QUEUE_LENGTH		0x10
#define MAX_FSM_INSTANCES    1  



typedef enum _PDL_FSM_STATE
{
	SM_IDLE_STATE=0,	
	WAITING_4_OPENED_STATE,	
	WAITING_4_PREPARED_STATE,	
	WAITING_4_RUNNING_STATE,
	WAITING_4_EOF_REACHED_STATE,
	WAITING_4_USER_STOP_DL_STATE,
	WAITING_4_STOPPED_STATE,
	WAITING_4_CLOSED_STATE
}PDL_FSM_STATE;

typedef enum _PDL_EVENT
{
	PDL_EVENT_IDLE,
	PDL_EVENT_USER_START_DOWNLOAD ,
	PDL_EVENT_USER_STOP_DOWNLOAD,
	PDL_EVENT_USER_CLOSE_DOWNLOAD,
	PDL_EVENT_MS_OPENED,
	PDL_EVENT_MS_PREPARED,
	PDL_EVENT_MS_RUNNING,
	PDL_EVENT_MS_EOF,
	PDL_EVENT_MS_STOPPED,
	PDL_EVENT_MS_CLOSED,
	PDL_EVENT_MS_ERROR,
	PDL_EVENT_MS_UNSOLICITED_ERROR,
	PDL_EVENT_PDL_LAST
}PDL_EVENT;
typedef void (*FSM_NFY_RUNNING)(XCONNECTION	       xcon,
			    XBOOL      isRunning);

typedef void (*FSM_NFY_ERROR)(XCONNECTION	       xcon,
			    PDL_EVENT	       error_state_status,
				PDL_FSM_STATE      newState);

typedef void (*FSM_NFY_EOF)(XCONNECTION	       xcon,
			  XBOOL		       isEof);

typedef void (*FSM_NFY_FINISHED)(XCONNECTION	       xcon,
			  XBOOL		       isFinished);

//within FSM
typedef struct _FSM_EVENT_DATA_START {
     char ms_string[500]; 
} FSM_EVENT_DATA_START;

typedef union _FSM_EVENT_DATA {
  FSM_EVENT_DATA_START start;
} FSM_EVENT_DATA;
typedef struct _PDL_FSM {
	XCONNECTION xcon;
	int sec2Wait;
	FSM_NFY_RUNNING  running_cb;
	FSM_NFY_ERROR  error_cb;
	FSM_NFY_EOF  eof_cb;
	FSM_NFY_FINISHED  finished_cb;
	PDL_FSM_STATE current_state;
	FSM_EVENT_DATA   pdl_event_data;
} PDL_FSM;



typedef struct _PDL_FSM_MSG {
  PDL_FSM*         fsm;
  PDL_EVENT        pdl_fsm_event; 
  MS_STATUS	       error_state_status;
} PDL_FSM_MSG;

unsigned long				PdlTestTaskHandle;
int RUNNING_FLAG;
char gDestFileTemp[50];
//int EOF_FLAG;
//int FINISHED_FLAG;
//PDL_EVENT       ERROR_FLAG/*=PDL_EVENT_IDLE*/;
//PDL_FSM_STATE   STATE_FLAG/*=SM_IDLE_STATE*/;
/*****************************************************************************
  Functions prototypes
*****************************************************************************/

XSTATUS PDL_API_Start_Complete_DL(char *itemExtInfo,XCONNECTION xcon);
void TEST_TASK(void);
XSTATUS InitPdlTestTask(void);
XSTATUS InitPdlTestParam(char *itemExtInfo,
				  char*dirDestinationPath,
				  char *download_src_url,
				  char *dest_file,									 
				  char *data_file,
				  char *append_to_file,
				  char *download_source_offset,
				  char *download_source_length);

XSTATUS PDL_OF_TOC_Test(void);
XSTATUS PDL_OF_indexobj_Test(void);
void resetXcon(XCONNECTION xcon);
XSTATUS PDL_API_Stop_DL(XCONNECTION xcon);
XSTATUS HARM_TEST_PDL_RegisterNfyRunning(XCONNECTION  xcon,FSM_NFY_RUNNING   func);
XSTATUS HARM_TEST_PDL_RegisterNfyEOF(XCONNECTION  xcon,FSM_NFY_EOF   func);
XSTATUS HARM_TEST_PDL_RegisterNfyError(XCONNECTION  xcon,FSM_NFY_ERROR   func);
XSTATUS HARM_TEST_PDL_RegisterNfyFinished(XCONNECTION  xcon,FSM_NFY_FINISHED   func);
XSTATUS PDL_HARM_FSM(PDL_FSM_MSG/***/ message);
void InitXconArray(void);
XSTATUS FSM_PDL_InitFSM(XCONNECTION *xcon,int sec2Wait);
void fsm_nfy_error(XCONNECTION	       xcon,PDL_EVENT      error_state_status,PDL_FSM_STATE State);
void fsm_nfy_running(XCONNECTION	       xcon,XBOOL      isRunning);
void fsm_nfy_eof(XCONNECTION	       xcon,XBOOL      eof);
void fsm_nfy_finished(XCONNECTION	       xcon,XBOOL      isFINISHED);
void Monitor_Nty(XCONNECTION          xcon,
				   XULONG               monitorId,
				   MS_STATUS            status,
				   const MS_ITEM_EVENT *p_event);

