/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : test
**
**  COMPOSANT    : decon_in_con.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: decon_in_conn.c,v 1.5 2006/11/16 18:18:55 lelalem Exp $
**
**  CREATION     : 20 Juin 2003 (15:15) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 14 Novembre 2006 (11:34) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <util/util.h>
#include <util/net/MhwInet.h>
#include <port/MhwNetApi.h>
#include <port/netfile.h>
#include <port/rt_api.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>
#include <port/os_dep.h>

#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sockio.h>

void tst_notify(int sig);

#ifdef MHW_NET_PORT
#undef __FreeBSD__
#undef _KERNEL 
#undef __BSD_VISIBLE 
#undef INET
#ifdef MHEDLI_NET_TRACES
#include <stdio.h>
#include <dbug/dbug.h>
#endif /* MHEDLI_NET_TRACES */
#include <MhwEdliDefs.h>
#include <MhwEdliTypes.h>
#include <MhwEdliProto.h>
#include <MHOK.h>
int MHOK_init (void);
#define __FreeBSD__
#define _KERNEL 
#define __BSD_VISIBLE 
#define INET

#ifdef WITHOUT_MEMORY_MANAGER
/* memoire pour l'allocator de mhedli*/
#define MEMORY_SIZE 1*1024*1024
static char mhedli_memory [MEMORY_SIZE];
#else
#include <MhwMemory.h>
#endif

/* CB pour la DLI */
int MhwEdliDeviceEvt        (short prio, long code_id, long client_id, long param1, short param2);
int MhwEdliDeviceEvtReady (long Code_Id, long Client_Id);
int MhwEdliKeyboardEvt      (int keypress, int keycode);
int MhwEdliKeyboardEvtReady (int keypress, int keycode);
extern int InitTrace ( char *Buffer_Option, long *Error_Code );

#ifdef BREAKPOINT
void _stdcall DebugBreak(void);
#endif

#endif /* MHW_NET_PORT */

static void myusage (char* prg_name);

extern int net_client (struct in_addr server, unsigned short port);
extern int net_client_http (struct in_addr server, unsigned short port);
extern int net_server (struct in_addr server, unsigned short port);
extern int dgm_client  (struct in_addr server, int port, int conn_mode);
extern int dgm_server  (struct in_addr server, int port);
extern int net_server_rx_bench (struct in_addr server, unsigned short port);

void *main_thread(void *args);
void *discon_thread (void *arg);

struct main_args {
  int  argc;
  char **argv;
} main_args;

#ifdef MHW_NET_PORT
/*
 * test entry point.
 */
#if	((defined (SOLARIS)) || (defined (LINUX)))
#define RETURN(n) return (n);
extern int MhwSidMainWithoutGraph (int argc, char **argv, int run(int, char**));
int  run(int argc, char *argv[]);
int main(int argc, char *argv[]) {
  RETURN ( MhwSidMainWithoutGraph (argc, argv, run));
}
int  run(int argc, char *argv[]) {
#elif (defined (WIN32))
#define RETURN(n) return (n);
int ChangeControlWords(char TAE, char *MICP, char *MICI, long *Error_Code);
int ChangeControlWords(char TAE, char *MICP, char *MICI, long *Error_Code) {
    *Error_Code = 1;
	(void)(TAE);
    (void)(MICP);
    (void)(MICI);
    return 0;
}
int run(int argc, char **argv);
int run(int argc, char **argv) {

#elif	((defined (MCF5407)) || (defined (MCF5407_3G)))
#define RETURN(n) return;
void Write_UTC_Time(void) {return;}
void Read_UTC_Time(void) {return ;}
int ChangeControlWords(char TAE, char *MICP, char *MICI, long *Error_Code) {
    *Error_Code = 1;
    (void)(TAE);
    (void)(MICP);
    (void)(MICI);
    return 0;
}
void main(int argc, char **argv) {

#else /* all others target ... os21 ... */
#define RETURN(n) return;
void run(void);
int ChangeControlWords(char TAE, char *MICP, char *MICI, long *Error_Code);
int ChangeControlWords(char TAE, char *MICP, char *MICI, long *Error_Code) {
    *Error_Code = 1;
    (void)(TAE);
    (void)(MICP);
    (void)(MICI);
    return 0;
}
void run(void) {
/*   char* argv [] = {"TEST", "ATDT00146625735", "MHP", "NO NAME"}; */
/*   char* argv [] = {"TEST", "ATDT6236", "g2cnx", "NO NAME"};  */
  char* argv [] = {"TEST", "ATDT000390392037858", "edttrainews", "NO NAME"};

  int argc = 4;
#endif	/* TARGET == ... */

#else /* MHW_NET_PORT */
#define RETURN(n) return(n);
int  main(int argc, char *argv[]) {
#endif /* ! MHW_NET_PORT */
  unsigned long main_id;
  int error = 0;

#ifdef MHW_NET_PORT
  char tmode = 1;

  InitTrace(&tmode, &error);

#if defined (BREAKPOINT)
	DebugBreak();
#endif

    error = MHOK_init();/* MHOK initialization */
  if (error == -1) {
	MhwTraces (0, "unable to initialize MHOK module\n");
#ifndef ST20TP4
	RETURN(error);
#endif
  }

  if (error != -1) MhwTraces (0, "\nInitialisation de MHOK -> OK\n");

#endif /* MHW_NET_PORT */

  main_args.argc = argc;
  main_args.argv = argv;
  main_id = net_thread_create("MAIN NET TASK", 0, main_thread, (void*)(&main_args));
  if (main_id == 0) {
	MhwTraces (0, "unable to create the main thread : MHOK module isn't OK :-)) \n");
	RETURN(error);
  }

  MhwTraces (0, "\nLe \"main\" fait DoDo ...\n");
  {

#if defined (MHW_NET_PORT)

	MHOK_sem_t wait_forever;
	MHOK_sem_init (&wait_forever, 0, 0);
	MHOK_sem_wait (&wait_forever);
	MHOK_sem_destroy (&wait_forever);

#else /* ((defined (SOLARIS)) || (defined (LINUX))) */

	unsigned int wait_forever = net_sem_create (0);
	net_sem_wait (wait_forever);
	net_sem_destroy (wait_forever);

#endif
  }
  MhwTraces (0, "\nFIN du \"main\" ...\n");
  RETURN (0);
}

void *test_thread(void *arg) {
  int i;
  MhwTraces (0, "TEST N=%d\n", *(int*)arg);
  for (i = 0; ; i++)
	 MhwNetSleep (5);	
}

 void *main_thread(void *args) {
   struct Args ppp_args;
   int ppp_id = 0, i = 0, j = 0;
   int  argc   = (*(struct main_args*)args).argc;
   char **argv = (*(struct main_args*)args).argv;
   char *if_name;
   unsigned int synch;
   unsigned long discon_id;
   
#ifdef IFNET_PPP
   char *target, *user, *port_name;
   if_name = "PPP";
#endif /* IFNET_PPP */
   MhwTraces (0, "\t===========================\n");
   MhwTraces (0, "\n\t|Démarage du Net Big Test |\n");
   MhwTraces (0, "\t===========================\n");

   if (argc < 4) {
	 myusage (argv[0]);
	 return NET_NULL;
   }

   target    = argv[1];
   user      = argv[2];
   port_name = argv[3];

#ifdef MHW_NET_PORT
   {
	 int error;
#ifdef WITHOUT_MEMORY_MANAGER
	 /* init de la DLI (device buffer)*/
	 {
	   char *base;
	   long memSize, x;
	   int buffer_partition [8];
	   x = 512 * (512 + 32) + 128 * (2048 + 32);
	   MhwEdliSet_Memref (x, &base, &memSize, (long*)&error);
	   if (error != 0) {
		 MhwTraces (0, "MhwEdliSet_Memref returned 0x%04x", error);
		 return NET_NULL;
	   }
	   MhwTraces (0, "MhwEdliSet_Memref initial base : 0x%08x / size = %d,%d Koctets\n", base, memSize / 1024, memSize % 1024);
	   buffer_partition [0] = htonl (2);
	   buffer_partition [1] = htonl (512);
	   buffer_partition [2] = htonl (128);
	   buffer_partition [3] = htonl (128);
	   buffer_partition [4] = htonl (2048);
	   MhwEdliSet_Buffer_outline ((char*)buffer_partition, (long*)&error);
	   if (error != 0) {
		 MhwTraces (0, "MhwEdliSet_Buffer_outline returned 0x%04x", error);
		 return NET_NULL;
	   }

	   MhwEdliGet_Dynamic_Mem (&base, &memSize, (long*)&error);
	   if (error != 0) {
		 MhwTraces (0, "Get_Dynamic_Mem returned 0x%04x", error);
		 return NET_NULL;
	   }
	   /* init de mhedli */
	   MhwTraces (0, "\nInitialisation de MHEDLI ...\n");
	   /*    MhwEdliAllocInit((char *)malloc  *//* juste pour les tests *//*  (3*1024*1024), 3*1024*1024); */
	   MhwEdliAllocInit(base+512, ((2 * MEMORY_SIZE) < memSize ? (2 * MEMORY_SIZE) : memSize));
	   if (MhwEdliEventManagerInit() == -1) {
		 MhwTraces (0, "unable to initialize Mhedli event manager\n");
		 return NET_NULL;
	   }
	 }
	 MhwEdliPolicyInit(MHEDLI_POLICY_REQUEST_CLIENTID);
#else /* Memory manager is used */
	 error = MhwMemInit(0.05, 0);
	 if (error != 0) {
	   MhwTraces (0, "unable to initialize Memory Manager module : %x", error);
	   return NET_NULL;
	 }

	 MhwEdliAllocUseUniformAllocator();
	 if (MhwEdliEventManagerInit() == -1) {
	   MhwTraces (0, "unable to initialize Mhedli event manager ");
	   return NET_NULL;
	 }
	 MhwEdliPolicyInit(MHEDLI_POLICY_REQUEST_CLIENTID);
#endif /* WITHOUT_MEMORY_MANAGER */

#ifdef MHEDLI_NET_TRACES
	 DbugStbInit ();
	 DBUG_PUSH ("d:t");
#endif /* MHEDLI_NET_TRACES */
   }
#endif /* MHW_NET_PORT */
/*    for (i = 0;;  i++) { */
/* 	 unsigned long id; */
/* 	 MhwTraces (0, "creation thread de test => %d", i); */
/* 	 id = net_thread_create("test thread", 0, test_thread, (void*)(&i)); */
/* 	 if (id == 0) */
/* 	   MhwTraces (0, "creation thread de test => E R R O R"); */
/* 	 MhwNetSleep (2); */
/*    } */

   for (i = 1;; i++) {
	 MhwTraces (0, "\n TEST N=%4d", i);
	 MhwTraces (0, " ===========");
	 /* les inits du Network */
	 ppp_args.argc = 1 /*argc*/;
	 ppp_args.argv = argv;

	 /* initialisation du schmilblique */
	 MhwTraces (0, "Initialisation IP ...");
	 NetStartUp (32, 8); /* 32 sockets au maximum et 8 réseaux physiques possibles */
	 MhwTraces (0, "\nFin Initialisation IP ...");

	 /* lancement de la négoce PPP*/
#if defined (SOLARIS)
	 port_name = "/dev/ttyb";
#endif
#if defined (LINUX)
	 port_name = "/dev/ttyS1";
#endif
	 synch = net_sem_create (0);
	 if (synch == -1) {
	   MhwTraces (0, "unable to create semaphore :-)) \n");
	   return NET_NULL;
	 }

	 discon_id = net_thread_create("disconnect thread", 0, discon_thread, (void*)synch);
	 if (discon_id == 0) {
	   MhwTraces (0, "unable to create the disconnect thread : :-)) \n");
	   return NET_NULL;
	 }
	 MhwTraces (0, "target = %s\nuser = %s\n port name = %s", target, user, port_name);
	 MhwNetSleep (1);
	 for (j=1;;j++) {
#ifdef IFNET_PPP
	   MhwTraces (0, "APP CONNECTION : ========= Opening the PPP negociation : %d ================\n", j);
	   if (j == 9)
		 MhwTraces (0, "APP CONNECTION : XXXXXXXXXXXXXXXXXXXXX\n", j);
	   net_sem_post (synch);
	   ppp_id = openPPP(&ppp_args, user, target, port_name, tst_notify);
	   if (ppp_id < 0) {
		 MhwTraces (0, "APP CONNECTION : connection failed <%d>\n", j);
	   } else
		 MhwTraces (0, "APP CONNECTION : connection ok     <%d>\n", j);

	   MhwTraces (0, "APP CONNECTION : waiting signal ...\n");
	   net_sem_wait (synch);

#endif /* IFNET_PPP */

	 }
   test_end_1:
	 NetShutdown ();
	 MhwTraces (0, "\n\n");
	 MhwNetSleep (3);
   }
   return NET_NULL;
}
 
static unsigned int shared_ppp_id = 0;
 static int disconn_period = 10;
void * discon_thread (void *arg) {
  unsigned int sem = (unsigned int)arg;
  for (;;) {
	MhwTraces (0, "APP DECONNECTION : waiting signal ...\n", disconn_period);
	net_sem_wait (sem);
	if (disconn_period > 40)
	  disconn_period = 1;
	MhwTraces (0, "APP DECONNECTION : sleeping %d sec ...\n", disconn_period);
	MhwNetSleep (disconn_period++);
	MhwTraces (0, "APP DECONNECTION : closing ppp connection after %d sec\n", disconn_period);
	closePPP (shared_ppp_id);
	MhwNetSleep (5);
	net_sem_post (sem);
  }
}

void tst_notify(int sig) {
  MhwTraces(1, "\n\tperte de porteuse <%d>!!\n", sig);
}


#ifdef MHW_NET_PORT

int MhwEdliDeviceEvt        (short prio, long code_id, long client_id, long param1, short param2) {
	return 0;
}

int MhwEdliDeviceEvtReady (long Code_Id, long Client_Id) {
	return 0;
}

int MhwEdliKeyboardEvt      (int keypress, int keycode) {
	return 0;
}

int MhwEdliKeyboardEvtReady (int keypress, int keycode) {
	return 0;
}

/*  int Get_Extended_Memory (long max_bytes, long *mem_struct, long *error_code) { */
/*    return 0; */
/*  } */


#endif /* MHW_NET_PORT */

void myusage (char* prg_name) {
  MhwTraces (0, "\n\t usage :\n\t %s <target> <user name> <port name>\n", prg_name);
  MhwTraces (0, "\n\t <target>  : atdtXXXXXXXX (XXXXXXXX is the server phone number)\n");
  MhwTraces (0, "\n\t user name : name used for PPP Authentication\n");
  MhwTraces (0, "\n\t <port name> : /dev/ttyb or /dev/ttyS0 ...\n");
}
