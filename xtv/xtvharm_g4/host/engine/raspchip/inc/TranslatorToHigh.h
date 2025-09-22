#ifndef _translator
#define _translator

#define TR_TRUE        1
#define TR_FALSE	   0

/********************************LOCAL FUNC.****************************************/
int 	XTVTR_SetEvents(RASP_EVENT structure[XL_MAX_PIDS]);
int     XTVTR_SetPCRinfile(XUSHORT TR_pid);
int     XTVTR_SetPIDinIRD(XUSHORT TR_pid);
/********************************GLOBAL FUNC.***************************************/
//int XTVTR_RunRaspHigh(RASP_EVENT structure[MAX_PIDS]);
int	XTVTR_RunRaspHigh(XUCHAR *metaDirName, XUCHAR *mpegFileName, XUCHAR *F2p, XUCHAR *ElU,XUCHAR *PlU, RASP_EVENT EventStructure[XL_MAX_PIDS], XUSHORT runchoice);
int	XTVTR_RunRaspHighMultiple(MULTIPLE_RASP_INF *multipleRaspInf/*, int howManyRecords*/, XUSHORT runchoice);


#endif /*_translator*/

