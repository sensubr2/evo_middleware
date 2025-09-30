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
**  COMPOSANT    : mytest.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: socket_html.c,v 1.9 2006/11/16 18:18:55 lelalem Exp $
**
**  CREATION     : 20 Juin 2003 (15:15) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 10 Novembre 2006 (16:43) 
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
    /*  char* argv [] = {"TEST", "172.21.101.14", "8888", "1", "1", "1"}; */ /* server */
    /*  char* argv [] = {"TEST", "172.21.106.11", "8888", "1", "1", "1"}; */ /* server */
  /*    char* argv [] = {"TEST", "172.21.106.11",   "8888", "1", "1", "1"}; */ /* client */
  /*  char* argv [] = {"TEST", "195.110.125.100", "8081", "1", "1", "1"}; */ /* italie */
/*   char* argv [] = {"TEST", "195.110.125.100", "80", "1", "1", "1"}; /\* italie raisondagio *\/ */
  char* argv [] = {"TEST", "213.92.0.51", "80", "1", "1", "1"}; /* italie raisondagio */
 /*   char* argv [] = {"TEST", "81.74.239.60", "80", "1", "1", "1"}; */ /* italie TrProc/main?.... */
  /*  char* argv [] = {"TEST", "81.74.239.61", "8081", "1", "1", "1"}; */ /* italie provisionSTB/testRC */
  /*  char* argv [] = {"TEST", "172.21.105.58", "8080", "1", "1", "1"}; */ /* local */
  /*  char* argv [] = {"TEST", "172.21.104.222", "8083", "1", "1", "1"}; */ /* hugo */
  /*  char* argv [] = {"TEST", "172.21.253.191", "80", "1", "1", "1"}; */ /* client */

  /*  char* argv [] = {"TEST", "172.21.104.106", "80", "1", "1", "1"}; */ /* pc1085 */
  /*  char* argv [] = {"TEST", "216.239.59.104", "80", "1", "1", "1"}; */ /* www.google.fr*/
  /*  char* argv [] = {"TEST", "81.56.66.45", "80", "1", "1", "1"}; */ /* hugo MA*/

  int argc = 6;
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

void *main_thread(void *args) {
  int start_server = 0, start_client = 0, whattodo;
  struct in_addr remote_server, local_server;
  struct in_addr dns_addr [2];
  unsigned short remote_port = 0;
  struct Args ppp_args;
  int ppp_id = 0, i = 0, j = 0;
  int server_de_test;
  int client_sock_type;
  int server_sock_type;
  int conn_mode = 0; /* par défaut la connexion n'est pas réalisée (l'appel à mhw_connect n'est pas fait) */
  int  argc   = (*(struct main_args*)args).argc;
  char **argv = (*(struct main_args*)args).argv;
  long start_time = 0, end_time = 0;
  char *if_name;
#ifdef IFNET_PPP
  char * port_name = "UNKNOWN";
  if_name = "PPP";
#endif /* IFNET_PPP */
  MhwTraces (0, "\t===========================\n");
  MhwTraces (0, "\n\t|Démarage du Net Big Test |\n");
  MhwTraces (0, "\t===========================\n");

  if (argc < 6) {
	myusage (argv[0]);
	return NET_NULL;
  }

  client_sock_type = net_atoi (argv[4]);
  server_sock_type = net_atoi (argv[5]);

  whattodo = net_atoi (argv[3]);

  if ((whattodo & 3) == 0) {
	myusage (argv[0]);
	return NET_NULL;
  }

  if (whattodo & 1) { /* lancer un client */
	if (inet_aton (argv[1], &remote_server) == 0) {
	  MhwTraces (0, "\ninet_aton error <%s>\n", argv[1]);
	  return NET_NULL;
	}
	if (remote_server.s_addr == 0) {
	  MhwTraces (0, "\ninet_aton error <%s>\n", argv[1]);
	  return NET_NULL;
	}
	remote_port = net_atoi (argv[2]);
	start_client = 1;
  }

  if (whattodo & 2) /* install server */
	start_server = 1;

  if ((start_client && (client_sock_type != SOCK_DGRAM && client_sock_type != SOCK_STREAM && client_sock_type != 3))
	  || (start_server && (server_sock_type != SOCK_DGRAM && server_sock_type != SOCK_STREAM))
  ) {
	  MhwTraces (0, "\nle type de socket est inconu !! \n");
	  return NET_NULL;
  }

  if (client_sock_type == 3) {
	client_sock_type = 2;
	conn_mode = 1; /* pour tester le mode connecter */
  }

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
/* 	MhwMemAddIdTask ("0"); */
/* 	MhwMemAddIdTask ("1"); */
/* 	MhwMemAddIdTask ("2"); */
/* 	MhwMemAddIdTask ("3"); */
/* 	MhwMemAddIdTask ("4"); */
/* 	MhwMemAddIdTask ("5"); */

	MhwEdliAllocUseUniformAllocator();
	if (MhwEdliEventManagerInit() == -1) {
	  MhwTraces (0, "unable to initialize Mhedli event manager ");
	  return NET_NULL;
	}
	MhwEdliPolicyInit(MHEDLI_POLICY_REQUEST_CLIENTID);
#endif /* WITHOUT_MEMORY_MANAGER */

#ifdef MHEDLI_NET_TRACES
	DbugStbInit ();
	DBUG_PUSH ("d:t");1
#endif /* MHEDLI_NET_TRACES */
  }
#endif /* MHW_NET_PORT */
  for (i = 1;; i++) {
	MhwTraces (0, "\n TEST N=%4d\n", i);
	MhwTraces (0, "\n ===========\n");
	/* les inits du Network */
	ppp_args.argc = 1 /*argc*/;
	ppp_args.argv = argv;

	/* initialisation du schmilblique */
	MhwTraces (0, "\n\n\tInitialisation IP ...\n");
	NetStartUp (32, 8); /* 32 sockets au maximum et 8 réseaux physiques possibles */
	MhwTraces (0, "\n\tFin Initialisation IP ...\n\n");

	/* lancement de la négoce PPP*/
#if defined (SOLARIS)
	port_name = "/dev/ttyb";
#endif
#if defined (LINUX)
	port_name = "/dev/ttyS1";
#endif
	for (j=1;;j++) {
#ifdef IFNET_PPP
	MhwTraces (0, "\n\tOpening the PPP negociation ...: %d\n", i);
	MhwEdliGetTickTime (&start_time); 
/* 	  ppp_id = openPPP(&ppp_args, "MHP", "ATDT00146625735", port_name, tst_notify); */
/*    ppp_id = openPPP(&ppp_args, "g2cnx", "ATDT6236", port_name, tst_notify); */
/*  	  ppp_id = openPPP(&ppp_args, "edttrainews", "ATDT000390392037858", port_name, tst_notify); */

 	  ppp_id = openPPP(&ppp_args, "raitestdtt@rai", "ATDT000390392037858", port_name, tst_notify);
/* url=http://213.92.0.51/regadm/raisondaggio/sondaggio_rcconn.jsp?type=rai-digitale&idr=1 */
/* (idr peut etre 1, 2 ou 3) */


	if (ppp_id < 0) {
	  goto test_end_1;
	}
#endif /* IFNET_PPP */

#ifdef IFNET_ETHERNET
 {
   int error;
	unsigned char mac_address [] = {0, 78, 25, 26, 18, 35};
	if_name = "ETHERNET";
	MhwTraces (0, "\n\tOpening the Ethernet Network Interface [MAC=%2x.%2x.%2x.%2x.%2x.%2x] / [IP = 172.21.107.21]\n", mac_address [0], mac_address [1], mac_address [2], mac_address [3], mac_address [4], mac_address [5]);
    error = OpenEthernet (mac_address, "172.21.107.21", "172.21.107.255", "255.255.252.0", "172.21.107.254");
	if (error < 0) {
	  goto test_end_1;
	}
  }
#endif /* IFNET_ETHERNET */
	getDNSAddresses (ppp_id, dns_addr);
	local_server.s_addr = getLocalHostAddr ();
	if (local_server.s_addr == 0)
	  local_server.s_addr = 0;

	MhwTraces (0, "\nThe network {%s} Interface is now Ready\n", if_name);
	MhwTraces (0, "<Local IP Address         = %s>\n", inet_ntoa(local_server));
	MhwTraces (0, "<Primary DNS IP Address   = %s>\n", inet_ntoa(dns_addr[0]));
	MhwTraces (0, "<Secondary DNS IP Address = %s>\n", inet_ntoa(dns_addr[1]));

	MhwNetSleep (1);

	if (start_client) {
	  MhwTraces (0, "\nDémarrage du client : connection à [%s / %d] / ", inet_ntoa(remote_server), remote_port);
	  if (client_sock_type == SOCK_STREAM) {
		MhwTraces (0, "mode STREAM\n");
		net_client_http (remote_server, htons(remote_port));
	  } else {
		MhwTraces (0, "mode DGM\n");
		dgm_client (remote_server, htons(remote_port), conn_mode);
	  }
	  MhwTraces (0, "\nFIN de l'Application ...\n");
	} else
	  MhwTraces (0, "\nPAS D'APPLI !!!\n");

#ifdef  IFNET_PPP
	closePPP (ppp_id);
#endif
#ifdef  IFNET_ETHERNET
	CloseEthernet ();
#endif
	MhwEdliGetTickTime (&end_time); 
	MhwTraces (0, "\n(%d)> ouverture / fermeture PPP + echanges applicatif = <%8d sec %8d ticks> (1 ticks = 10 msec)\n", j, (end_time - start_time) / 100,  (end_time - start_time) % 100);
	MhwNetSleep (5);
	}
  test_end_1:
	NetShutdown ();
	MhwTraces (0, "\n\n");
	MhwNetSleep (3);
  }
  return NET_NULL;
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
  MhwTraces (0, "\n\t usage :\n\t %s <appli serveur name> <port> <appli> <client type>  <server type> <ppp server>\n", prg_name);
  MhwTraces (0, "\n\t <appli>              : \n\t 1 => client\n\t 2 => serveur\n\t 3 => serveur et client\n");
  MhwTraces (0, "\n\t <client socket type> : \n\t 1 => tcp (SOCK_STREAM) - 2 => udp (SOCK_DGRAM) - 3 => udp mode connecté \n");
  MhwTraces (0, "\n\t <server socket type> : \n\t 1 => tcp (SOCK_STREAM) - 2 => udp (SOCK_DGRAM)\n");
  MhwTraces (0, "\n\t <ppp server>        : \n\t\t 1 => G2\n\t\t 2 => TU DLI\n");
}

