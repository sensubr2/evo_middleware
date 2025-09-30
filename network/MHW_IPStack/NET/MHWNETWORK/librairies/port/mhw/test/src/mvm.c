/* 
 * Copyright (c) CANAL+ Technologies. All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

#ifdef __cplusplus
extern "C" {
#endif

#include <MhwTypes.h>
#include <MhwDebug.h>
#include <MhwDebugF.h>
#include <MhwSysThread.h>
#include <MhwScheduler.h>
#include <MhwJavaDebug.h>
#include <MhwFileSystemF.h>
#include <MhwNFSRpcTraceSend.h>
#include <MhwInit.h>
#include <MhwMain.h>
#include <MhwGTF.h>
#include <MhwDli.h>

#ifdef __cplusplus
}
#endif

/* main */
#ifdef __cplusplus
#ifdef target_st40
struct _reent *_impure_ptr;
#endif
#endif

#include "modem.h"
static char buffer [1024];
static char trace_buffer [2048];
static int total_count = 0;
static int trace_start = 0;
static void *modem_test (void *args) {
  int error;
  char *data = buffer, c;
  int length, i = 0;
  int j = 0, last = 6 /* "ascend%" */;
  char *pattern = "ascend%";

  error = (int/*!? ;-)*/)mdm_open (UNIMODEM_DEVICE_ID, 1, "ATE0M0", 60 /* idle time in sec*/, 0 /* use defaults rate */, void (*args) (int));
  if (error < 0) {
	PMESSAGE(0, ("\n mvm.c : opendevice Error\n"));
	return (void*)-1;/*!!*/
  }

  error = mdm_connect ("ATDT00171710800", 60);
  if (error != 0) {
	PMESSAGE(0, ("\n mvm.c : connect Error\n"));
	return (void*)-1;/*!!*/
  }

  length = mdm_read (data, 10, 0/* attente infinie*/);
  if (length < 0) {
	PMESSAGE(0, ("\n mvm.c : mdm_read Error\n"));
	return (void*)-1;/*!!*/
  }
  length = length & 0x0000FFFF; /* remove pattern index if any*/
  data [length] = 0;
  PMESSAGE(0, ("\n modem_test (mdm_read1) : [%s]\n", data));

  error = mdm_write ("g2cnx", 5);
  if (error < 0) {
	PMESSAGE(0, ("\n mvm.c : mdm_write Error\n"));
	return (void*)-1;/*!!*/
  }

  length = mdm_read (data, 10, 0);
  if (length < 0) {
	PMESSAGE(0, ("\n mvm.c : mdm_read Error\n"));
	return (void*)-1;/*!!*/
  }
  length = length & 0x0000FFFF; /* remove pattern index if any*/
  data [length] = 0;
  PMESSAGE(0, ("\n modem_test (mdm_read2) : [%s]\n", data));

  error = mdm_write ("g2cnx", 5);
  if (error < 0) {
	PMESSAGE(0, ("\n mvm.c : mdm_write Error\n"));
	return (void*)-1;/*!!*/
  }

  for (;;) {
	error = mdm_write ("help", 4);
	if (error < 0) {
	  PMESSAGE(0, ("\n mvm.c : mdm_write Error\n"));
	  return (void*)-1;/*!!*/
	}
	
	for (;;) {
	  length = mdm_read (data, 1, 0);
	  if (length < 0) {
		PMESSAGE(0, ("\n mvm.c : mdm_read Error\n"));
		return (void*)-1;/*!!*/
	  }
	  data [length] = 0;
	  trace_buffer [total_count++] = c = *data;
	  trace_buffer [total_count] = 0;
	  if (c == '\n') {
		trace_buffer [total_count-1] = 0;
		PMESSAGE(0, ("%s", &trace_buffer[trace_start]));
		trace_start = total_count;
	  }
	  if (c == pattern [j]) {
		if (j < last)
		  j++;
		else 
		  if (j == last)
			break;
	  } else 
		j = 0;
	}
	PMESSAGE(0, ("\n %d) count = %d / [%s]\n", i++, total_count, &trace_buffer[trace_start]));
	trace_start = total_count = 0;
  }

#ifndef CAN_USE_MHOK_FUNCS
  /* attente d'evenement */
  MhwSchThreadWaitEvent(NET_FALSE); /* wait other events */
#endif

  return 0;/*!!*/
}

static int Mvm(Void)
{
    Int32 error;
    MhwArguments *mvmArgs = MhwGetMvmArgs();
    Char *ClassFile;
    
#ifdef __cplusplus
#ifdef target_st40
    _impure_ptr=NET_NULL;
#endif
#endif

/* code temporaire en attendant que le passage d'argument fonctionne sur board
 * (MVM_ARG1...)
 */

#ifdef FORCE_JAVADEBUG
    mvmArgs->JavaDebugUsed = 1;
#endif
#ifdef FORCE_EMACSFORM
    mvmArgs->JavaDebugUsed = 1;
    mvmArgs->JavaDebugEmacsFormUsed = 1;
#endif
#if (defined(NFSTRACES))
    mvmArgs->useNfsTraces = 1;
#endif

/* fin temporaire */

    /* 
     * redirection des traces mvm !!!!
     */
    if (
#ifndef TARGET_SIMULATION
        (mvmArgs->JavaDebugUsed) ||
        (mvmArgs->JavaDebugEmacsFormUsed) ||
#endif
        (mvmArgs->useNfsTraces)) {

      /*
       * In MHPTF framework, we prefer traces to be in 
       * serial traces port.
       */
      if (!(mvmArgs->bUseMHPTFOrgDVBTest))
	NFSRpcTraceSendInit();

        MhwDbgSetWriteFunction(wftOtherWithoutSerialPort,(MhwDbgWriteFct)MhwNFSRpcSendTrace);
   }
     
#ifdef TARGET_SIMULATION
    PrintERROR(("Running Java "MHW_VERSION"\n"));
    PrintERROR(("(C) Copyright 1998 - 2003 CANAL+ Technologies\n"));
#endif

    ClassFile = mvmArgs->ClassFile;
#if ( TARGET == target_win32)
    ClassFile = retrieveClassPath((char *)(Card32)ClassFile);
#endif

    if (mvmArgs->bUseMHPTFOrgDVBTest)
    {
      if (MhwGTFInit()!=ERR_NONE)
	{
	  PERROR(0, error, ("unable to initialize GTF module"));
	  return -1;
	}
    }
    
/*      error = MhwSysBootstrap(mvmArgs->argc-mvmArgs->scanned,  */
/*                              mvmArgs->argv+mvmArgs->scanned,  */
/*                              (char *)(Card32)ClassFile,  */
/*                              mvmArgs->JavaDebugUsed); */
/*      if (MHW_DBG_IS_ERROR(error)) */
/*      { */
/*          PERROR(0, error, ("unable to initialize Bootstrap module")); */
/*          return error; */
/*      } */

    /* 
     * java debugger initialisation 
     */

#ifndef RELEASE
#ifndef TARGET_SIMULATION
/*      if ( */
/*          (mvmArgs->JavaDebugUsed) || */
/*          (mvmArgs->JavaDebugEmacsFormUsed) || */
/*          (mvmArgs->useNfsTraces))  */
#endif
/*  	  { */
/*  		error = MhwJdbgInit(0,(Bool)mvmArgs->JavaDebugEmacsFormUsed,mvmArgs->JavaDebugUsed); */
/*  		if (MHW_DBG_IS_ERROR(error)) */
/*  		  { */
/*  			PERROR(0, error, ("unable to initialize JavaDebug module")); */
/*  			return error; */
/*  		  } */
/*  	  } */
#endif

	/* test du modem */
	{
#ifdef CAN_USE_MHOK_FUNCS
	/* creation du thread natif pour faire le test du modem */
	  int stack_size = 0; /* prendre la valeur par defaut */
	  MHOK_pthread_t	      threadID = (MHOK_pthread_t) -1;
	  MHOK_pthread_attr_t     Attr;
	  struct MHOK_sched_param SchedParam;
			
	  MHOK_pthread_attr_init (&Attr);
						
	  SchedParam.preemption_type = MHOK_PREEMPTION_ENABLED;
	  SchedParam.sched_priority  = NETWORK_BASE_PRIORITY;
	  if (stack_size > 0) MHOK_pthread_attr_setstacksize(&Attr, stack_size);
	  MHOK_pthread_attr_setschedparam(&Attr, &SchedParam);

	  if (MHOK_pthread_create(&threadID,
							  (MHOK_pthread_attr_t *) &Attr,
							  (Void* (*)(Void*))modem_test,
							  (Void *) NET_NULL) != 0)
		{
		  PERROR(0, 0, ("MHOK_pthread_create error\n"));
		  return -1;
		}
#else
	/* creation du thread cooperatif pour faire le test du modem */
	  
	  MhwSchThread *mdm_tst = MhwSchThreadCreate("modem test", MHW_SCH_THREAD_DAEMON, modem_test, NET_NULL);
	  if (mdm_tst == NET_NULL) {
		PERROR(0, 0, ("mvm.c : MhwSchThreadCreate failed\n"));
		return -1;
	  }
	  MhwSchThreadResume(mdm_tst);
#endif
	}

    MhwSchThreadSchedule();

    PERROR(0, 0, ("Goodbye!"));
    MhwStop();

    return 0;
}

/* Declarations differentes entre win32 et le reste */
#if (TARGET == target_win32)
int run(int, char **);
#else
#ifdef __cplusplus
extern "C" {
#endif
extern void run(void);
#ifdef __cplusplus
}
#endif   /* _cplusplus */
#endif

MhwMain(Mvm)
