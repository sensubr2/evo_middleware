
#include <ucos.h>

#include "bstd.h"
#include "bkni.h"
#include "b_ucos.h"
#include "bkni_multi.h"

#include "hditype.h"
#include "hdimodem.h"

#define DBGBUFSIZE	256
struct MDMDBGMSG{
	unsigned char buf[1024];
	int len;
}MDMDBGMSG;

static struct MDMDBGMSG dbgmsg[DBGBUFSIZE];
static int dbgin = 0;
static int dbgout = 0;
static int dbgwrap = 0;
static BKNI_EventHandle  dbgmsgEvt = NULL;
static BKNI_TaskHandle dbgTask = NULL;

static void DbgMsgTask(void); 
static void DBGMSGINIT(void);


HDI_STATUS CORERequestModemRxDataBuffer (
		UBYTE length,
		PACKET_TRANSFER_PARAMS *buffer_params_p)
{

	if ((dbgmsgEvt == NULL) && (dbgTask == NULL)){
		DBGMSGINIT();
	}
	if (dbgwrap){
		/* message buffers overflow */
		if (dbgin >= dbgout){
//BKNI_Printf("DBG buf overflow!!!\n");	
			return NOT_OK;
		}
	}

	buffer_params_p->additional_transfer_size = 0;
	buffer_params_p->buffer_start_p = NULL;
	buffer_params_p->write_p = dbgmsg[dbgin].buf;
	buffer_params_p->main_transfer_size = length;

	return OK;
}

HDI_STATUS COREModemRxDataTransferred (
		USHORT num_bytes_transferred)
{
	dbgmsg[dbgin].len = num_bytes_transferred;
	
	dbgin++;
	if (dbgin >= DBGBUFSIZE){
		dbgin = 0;
		dbgwrap = 1;
	}

	BKNI_SetEvent(dbgmsgEvt);

	return OK;
}

static void DBGMSGINIT(void)
{
	BKNI_Printf("DBG MSG task init \n");
	BKNI_CreateEvent(&dbgmsgEvt);
	BKNI_AddTask(&dbgTask, (void *)DbgMsgTask, 238, NULL); 
}

static void DbgMsgTask(void)
{
	int i;
	BKNI_Printf("DbgMSG task running\n");	
	while (1){
		BKNI_WaitForEvent(dbgmsgEvt, BKNI_INFINITE);
		while ((dbgout != dbgin) || dbgwrap){
			for (i=0;i<dbgmsg[dbgout].len;i++)
				BKNI_Printf("%c", dbgmsg[dbgout].buf[i]);

			dbgout++;
			if (dbgout >= DBGBUFSIZE){
				dbgout = 0;
				dbgwrap = 0;
			}
		}
	}
}

