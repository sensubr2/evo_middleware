/*general xvod need h file*/
#include "xdebug_ng.h"
#include "xvod_p.h"


DEBUG_STR debug_str_list []={
	{E_CRID_INVALID					,"E_CRID_INVALID"				},
	{W_CRIDDB_NO_ITEM				,"W_CRIDDB_NO_ITEM"				},
	{E_CRIDDB_BAD_PARAM				,"E_CRIDDB_BAD_PARAM"			},
	{E_CRIDDB_FATAL					,"E_CRIDDB_FATAL"				},
	{W_SERCRIDRES_BREAK_RECURSION		,"W_SERCRIDRES_BREAK_RECURSION"	},
	{W_SERCRIDRES_WAITING_FOR_MODULE	,"W_SERCRIDRES_WAITING_FOR_MODULE"	},
	{W_SERCRIDRES_FINISHED_DOC			,"W_SERCRIDRES_FINISHED_DOC"		},
	{W_SERCRIDRES_FAILURE_MSG			,"W_SERCRIDRES_FAILURE_MSG"		},
	{W_SERCRIDRES_CRID_EXIST			,"W_SERCRIDRES_CRID_EXIST"			},
	{CRID_TABLE_LOADED				,"CRID_TABLE_LOADED"			},
	{CRID_TABLE_DATA_LOADED			,"CRID_TABLE_DATA_LOADED"		},
	{CRID_TABLE_CLOSED				,"CRID_TABLE_CLOSED"			},
	{CRID_TABLE_FAILED				,"CRID_TABLE_FAILED"			},
	{CRID_TABLE_DATA_FAILED			,"CRID_TABLE_DATA_FAILED"		},
	{CRID_TABLE_ABORTED				,"CRID_TABLE_ABORTED"			},
	{CRID_TABLE_RECOVERY			,"CRID_TABLE_RECOVERY"			},
	{CRID_TABLE_MANUAL_CLOSE		,"CRID_TABLE_MANUAL_CLOSE"		},
	{CRID_TABLE_MANUAL_OPEN			,"CRID_TABLE_MANUAL_OPEN"		},
	{E_SEQ_SEND_MSG_FAILED			,"E_SEQ_SEND_MSG_FAILED"		},
	{E_SER_NO_PROGRAM				,"E_SER_NO_PROGRAM"				}
};

/*---------------------------------------------------------*/

/*======================================*/
PKGFUNC XSTATUS XVOD_Init (void){
	return SEQ_Init ();
}
PKGFUNC XSTATUS XVOD_Run (void){
    /*return SEQ_Run ();*/
    return XSTATUS_OK;
}
PKGFUNC XSTATUS XVOD_Term (void){
	return SEQ_Term ();
}
/*==================================
needed functions else where:
================================*/
/*compare locators-work currentlly just for event locators in sky*/
XLONG XLOCATOR_Cmp (XLOCATOR loc1,XLOCATOR loc2){

	XLONG dif=0;
	if (dif ==0)
		dif =(XLONG)(loc1.type.event.event_id[0])-(XLONG)(loc2.type.event.event_id[0]);
	if (dif ==0)
		dif =(XLONG)(loc1.type.event.event_id[1])-(XLONG)(loc2.type.event.event_id[1]);
	if (dif ==0)
		dif =(XLONG)(loc1.type.event.channel_key[0])-(XLONG)(loc2.type.event.channel_key[0]);
	if (dif ==0)
		dif =(XLONG)(loc1.type.event.channel_key[1])-(XLONG)(loc2.type.event.channel_key[1]);
	if (dif ==0)
		dif =(XLONG)(loc1.type.event.service_list_id[0])-(XLONG)(loc2.type.event.service_list_id[0]);
	return dif;
}
/*--------------------------------------
return debug string of types, errors, etc
--------------------------------------------*/
XCHAR * XVOD_GetDebugStr (XULONG val){

	int i=0;
	for (i=0;i<XELEMENTS (debug_str_list);i++){
		if (debug_str_list[i].val==val)
			return ((XCHAR *)debug_str_list[i].str);
	}
	return ((XCHAR *)"no string");
}
/*===========================================================================*/
/*								EOF:xvod								 */
/*===========================================================================*/

