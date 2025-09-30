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
**  IDENTIFIER   : $Id: mytest.c,v 1.35 2006/12/15 08:42:06 lelalem Exp $
**
**  CREATION     : 20 Juin 2003 (15:15) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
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
#else  /* WITHOUT_MEMORY_MANAGER */
#include <MhwMemory.h>
#endif /* WITHOUT_MEMORY_MANAGER */

#ifdef USE_IP_NATIF_ZAPPER
extern int initZapper      (void);
void MhwChunkProcessInjectionONOFF(int mode);
#else
int /* la spec => short */ mhwDeviceEvt          (short prio,   long code_id, long client_id, long param1, short param2);
int /* la spec => short */  mhwDeviceEvtReady     (long Code_Id, long Client_Id);
int /* la spec => short */  mhwKeyboardEvt        (int keypress, int keycode);
int /* la spec => short */  mhwKeyboardEvtReady   (int keypress, int keycode);
#endif /* USE_IP_NATIF_ZAPPER */

extern int  InitTrace(char* buffer_option, int* error_code);
extern int dhcp_renew (unsigned short port);

#ifdef BREAKPOINT
void _stdcall DebugBreak(void);
#endif

#endif /* MHW_NET_PORT */
#ifdef ETHERNET_TEST
#include <../../librairies/port/mhw/src/eth_device.h>
void ethernet_test (void);
#endif /* ETHERNET_TEST */

#ifdef MHW_SERIAL_TEST

/* for serial test */
static void serial_test (void);
#endif /* MHW_SERIAL_TEST */

static void myusage (char* prg_name);
static void *Server (void* args);

extern int net_client (struct in_addr server, unsigned short port);
extern int net_client_rate (struct in_addr server, unsigned short port);
extern int net_server (struct in_addr server, unsigned short port);
extern int dgm_client  (struct in_addr server, int port, int conn_mode);
extern int dgm_server  (struct in_addr server, int port);
extern int net_server_rx_bench (struct in_addr server, unsigned short port);
int client_multicast(char *group, unsigned short port);

#ifdef ST40_CC5_1_0
/* #include <os21/profile.h> */
#endif/* ST40_CC5_1_0 */

void *main_thread(void *args);

static unsigned short local_port = 8888;

struct args_server {
  struct in_addr addr;
  int sock_type;
} server_args;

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

#ifdef IFNET_ETHERNET
extern unsigned short mhw_dhcp_port;
extern unsigned char *p_mhw_mac_address;
extern unsigned char mhw_mac_address [];
extern char *mhw_ird_ip_address;
extern char *mhw_remote_server_address;
extern char *mhw_ip_host_mask;
extern char *mhw_ip_net_mask;
extern char *mhw_ip_gateway;
#endif


static MHOK_sem_t wait_forever;

void run(void) {
#if 0
  char* argv [] = {"TEST", "172.21.107.214"/*nux2836*/, "8888", "2", "1", "1"}; /* server */
  char* argv [] = {"TEST", "172.21.107.214"/*nux2836*/, "8888", "1", "1", "1"}; /* client */
#endif /* 0 */

#ifdef MANUFACTURER_ETH_TEST
  char* argv [] = {"TEST", "XXX.XXX.XXX.XXX", "8888", "2", "1", "1"}; /* server */
#else
  char* argv [] = {"TEST", "172.21.107.214", "8888", "2", "1", "1"}; /* server tcp*/
  /* char* argv [] = {"TEST", "172.21.119.186", "5554", "1", "1", "1"}; */ /* client tcp*/
  /* char* argv [] = {"TEST", "172.21.107.214", "8888", "1", "2", "2"}; */ /* client dgm non connecté*/ /* gh */
#endif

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
	/* MhwTraces */ proc ("unable to initialize MHOK module\n");
#ifndef ST20TP4
	RETURN(error);
#endif
  }

  if (error != -1) /* MhwTraces */ proc ("\nMHOK Initialization -> OK\n");

#endif /* MHW_NET_PORT */

  main_args.argc = argc;
  main_args.argv = argv;
  main_id = net_thread_create("MAIN NET TASK", 0, main_thread, (void*)(&main_args));
  if (main_id == 0) {
	/* MhwTraces */ proc ("unable to create the main thread : MHOK module isn't OK :-)) \n");
	RETURN(error);
  }

  /* MhwTraces */ proc ("The main thread is created ...\n");
/*   MhwTraces(1, "\nLe \"main\" fait DoDo ...\n"); */
  MHOK_sem_init (&wait_forever, 0, 0);
  MHOK_sem_wait (&wait_forever);
  MHOK_sem_destroy (&wait_forever);
  /*  MhwTraces */ proc ("\nFIN du \"main\" ...\n");
  RETURN (0);
}

 extern int get_all_dhcp_options(void);

void *main_thread(void *args) {
  int start_server = 0, start_client = 0, whattodo;
  struct in_addr remote_server, local_server;
  unsigned short remote_port = 0;
  struct Args ppp_args;
#ifdef  IFNET_PPP
  int ppp_id;
#endif
  unsigned long serveur_id = 0; /* thread id */
/*   int server_de_test; */
  int client_sock_type;
  int server_sock_type;
  int conn_mode = 0; /* par défaut la connexion n'est pas réalisée (l'appel à mhw_connect n'est pas fait) */
  int  i, argc   = (*(struct main_args*)args).argc;
  char **argv = (*(struct main_args*)args).argv;
  char * port_name = "UNKNOWN";
  char* ifnet_name = "";

  MhwNetSleep (5);
  MhwTraces (1, "\t===========================\n\t|    START OF THE TEST    |\n\t===========================\n");
  MhwTraces (1, "### >>> MAIN thread ID = 0x%x <<< ###\n", net_thread_id () );

#if (defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER))
 {
   int err;
  err = profile_init (50, 1000);
  if (err < 0) {
	MhwTraces (1, "### >>> the profiler is not initialized <<< ###\n");
	return NULL;
  }
 }
#endif /* defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER) */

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
#ifdef MANUFACTURER_ETH_TEST
  argv[1] = remote_server_address;
#endif

  if (whattodo & 1) { /* lancer un client */
	if (inet_aton (argv[1], &remote_server) == 0) {
	  MhwTraces(1, "\ninet_aton error <%s>\n", argv[1]);
	  return NET_NULL;
	}
	if (remote_server.s_addr == 0) {
	  MhwTraces(1, "\ninet_aton error <%s>\n", argv[1]);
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
	  MhwTraces(1, "\nkind of socket is Unknown !! \n");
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
		MhwTraces(1, "set_memref => returned value 0x%04x", error);
		return NET_NULL;
	  }
	  MhwTraces(1, "set_memref initial base : 0x%08x / size = %d,%d Koctets\n", base, memSize / 1024, memSize % 1024);
	  buffer_partition [0] = htonl (2);
	  buffer_partition [1] = htonl (512);
	  buffer_partition [2] = htonl (128);
	  buffer_partition [3] = htonl (128);
	  buffer_partition [4] = htonl (2048);
	  MhwEdliSet_Buffer_outline ((char*)buffer_partition, (long*)&error);
	  if (error != 0) {
		MhwTraces(1, "MhwEdliSet_Buffer_outline returned 0x%04x", error);
		return NET_NULL;
	  }

	  MhwEdliGet_Dynamic_Mem (&base, &memSize, (long*)&error);
		  if (error != 0) {
		MhwTraces(1, "Get_Dynamic_Mem returned 0x%04x", error);
		return NET_NULL;
	  }

  /* init de mhedli */
	  MhwTraces(1, "\nMHEDLI Initialisation ...\n");
	  /*    MhwEdliAllocInit((char *)malloc  *//* juste pour les tests *//*  (3*1024*1024), 3*1024*1024); */
	  MhwEdliAllocInit(base+512, ((2 * MEMORY_SIZE) < memSize ? (2 * MEMORY_SIZE) : memSize));
	  if (MhwEdliEventManagerInit() == -1) {
		MhwTraces(1, "unable to initialize Mhedli event manager\n");
		return NET_NULL;
	  }
	}
	MhwEdliPolicyInit(MHEDLI_POLICY_REQUEST_CLIENTID);
#else /* Memory manager is used */
	error = MhwMemInit(0.05, 0);
	if (error != 0) {
	  MhwTraces(1, "unable to initialize Memory Manager module : %x", error);
	  return NET_NULL;
	}
	MhwTraces(1, "The Memory allocator is initialized\n");
#ifdef NET_USE_MHEDLI
	MhwEdliAllocUseUniformAllocator();
	if (MhwEdliEventManagerInit() == -1) {
	  MhwTraces(1, "unable to initialize Mhedli event manager ");
	  return NET_NULL;
	}
	MhwEdliPolicyInit(MHEDLI_POLICY_REQUEST_CLIENTID);
#endif /* NET_USE_MHEDLI */
#endif /* WITHOUT_MEMORY_MANAGER */

#ifdef MHEDLI_NET_TRACES
	DbugStbInit ();
	DBUG_PUSH ("d:t");1
#endif /* MHEDLI_NET_TRACES */
  }
#endif /* MHW_NET_PORT */
#ifdef AMINET_STB
  memcpy (mhw_mac_address, p_mhw_mac_address, 6);
#endif /* AMINET_STB */

  for (i = 1;; i++) {
	MhwTraces(1, "\n TEST N=%4d\n", i);
	MhwTraces(1, "\n ===========\n");
 	/* les inits du Network */
	ppp_args.argc = 1 /*argc*/;
	ppp_args.argv = argv;

	/* initialisation du schmilblique */
 	MhwTraces(1, "\nIP Stack Initialisation ...\n");
	NetStartUp (32, 8); /* 32 sockets au maximum et 8 réseaux physiques possibles */
	MhwTraces(1, "\nThe IP Stack is now initialized /  WARNING : network interfece not yet initialized\n");

	/* à revoir après les test SES AMERICOM */
# if 0
#ifdef USE_IP_NATIF_ZAPPER
	MhwTraces(1, "=================================\n");
	MhwTraces(1, ">>> TRP Injection is disabled <<<\n");
	MhwTraces(1, "=================================\n");
	MhwChunkProcessInjectionONOFF(0);
	MhwTraces(1, "\nStarting the test ...\n");
#ifdef LOOP_USE_TCPIP_STACK
	if (OpenLoop (mac_address, 0, 0, 0, 0) < 0) {
	  MhwTraces(1, "\nERROR : OpenLoop failedStarting the test ...\n");
	  goto test_end_1;
	}
#endif /* LOOP_USE_TCPIP_STACK */
	initZapper ();
#endif /* USE_IP_NATIF_ZAPPER */
#endif /* 0 */

#ifdef IFNET_PPP
	/* lancement de la négoce PPP*/
#if defined (SOLARIS)
	port_name = "/dev/ttyb";
#endif
#if defined (LINUX)
	port_name = "/dev/ttyS1";
#endif

	MhwTraces(1, "\nOpening the PPP negociation ...: %d\n", i);
	if (server_de_test == 1)
	  ppp_id = openPPP(&ppp_args, "g2cnx", "ATDT6236", port_name, tst_notify);
	else
	  ppp_id = openPPP(&ppp_args, "canalplus", "00171715718", port_name, tst_notify);
	if (ppp_id < 0) {
	  goto test_end_1;
	}
	ifnet_name = "PPP"; /* pour l'instant on ne lance qu'une seule interface à la fois */
	MhwTraces(1, "\nPPP network Interface is now ready\nThe ID of the PPP daemon is %d\n", ppp_id);
#endif /* IFNET_PPP */

#ifdef IFNET_ETHERNET
#ifndef TSTU_RUN
	{
	  int error;
#if !defined(AMINET_STB)
	  unsigned char *p = &mhw_mac_address;
#else /* AMINET_STB */
	  unsigned char *p = NET_NULL;
	  unsigned char *p_mac = (unsigned char*)0xA0003D40;
	  unsigned char *p_mac_tab = mhw_mac_address;
/* 	  unsigned char * */
	  MhwTraces(1, "MAC from flash direct =%02x.%02x.%02x.%02x.%02x.%02x]\n", 
				  mhw_mac_address[0], mhw_mac_address[1], mhw_mac_address[2], mhw_mac_address[3], mhw_mac_address[4], mhw_mac_address[5]);

	  MhwTraces(1, "MAC from flash=%02x.%02x.%02x.%02x.%02x.%02x]\n", 
				  p_mac[0], p_mac[1], p_mac[2], p_mac[3], p_mac[4], p_mac[5]);

	  MhwTraces(1, "MAC from flash (tab)=%02x.%02x.%02x.%02x.%02x.%02x]\n", 
				  p_mac_tab[0], p_mac_tab[1], p_mac_tab[2], p_mac_tab[3], p_mac_tab[4], p_mac_tab[5]);

#endif /* AMINET_STB */
	  if (p != NET_NULL) {
		MhwTraces(1, "Ethernet Network Interface attach [ Proposed MAC address = %02x.%02x.%02x.%02x.%02x.%02x]\n", 
				  p[0], p[1], p[2], p[3], p[4], p[5]);
	  } else {
		MhwTraces(1, "Ethernet Network Interface attach with null mac address\n");
	  }
	  error = attach_ethernet_interface (p);
	  if (error < 0) {
		goto test_end_1;
	  }
	  if (p) MhwTraces(1, "\nEthernet Network Interface => new mac addr [real MAC=%02x.%02x.%02x.%02x.%02x.%02x]\n",
				p[0], p[1], p[2], p[3], p[4], p[5]);
	}
	ifnet_name = "Ethernet"; /* pour l'instant on ne lance qu'une seule interface à la fois */
#endif /* TSTU_RUN */
#endif /* IFNET_ETHERNET */

	/* ################################################ */

/* #define USE_MHW_DHCP */

/* #define MULTICAST_TEST */

#ifdef MULTICAST_TEST
	{
	  typedef struct _Serveur_Multi {
		char            name[16];
		unsigned short  port;
		unsigned short  pid_v;
		unsigned short  pid_a;
	  };

	  struct _Serveur_Multi _serveur_multi [] = {
		{"237.1.19.11",  10001, 162, 1910},
		{"237.1.19.12",  10002, 163, 1921},
		{"237.1.19.13",  10003, 164, 1941},
		{"237.1.19.14",  10004, 300, 301},
		{"237.1.19.15",  10005, 200, 201},
		{"237.1.19.16",  10006,  200, 203}
	  };

	  dhcp_renew (mhw_dhcp_port);
	  {
		extern int _start_ip_service (char *group, unsigned short port);
		extern int _stop_ip_service (char *group, unsigned short port);
		extern void* simu_inj (void* args);
		extern void _ip_tuner_init (void);

		_ip_tuner_init ();
		net_thread_create("injector_simu", 0, simu_inj, NET_NULL);
		
#if 0
		for (i=0;;i++) {
		  MhwTraces (0, "_start_ip_service : <%s / %d>, \n", _serveur_multi [i].name, _serveur_multi [i].port);
		  _start_ip_service (_serveur_multi [i].name, _serveur_multi [i].port);
		  MhwNetSleep (10);
		  MhwTraces (0, "_stop_ip_service : <%s / %d>, \n", _serveur_multi [i].name, _serveur_multi [i].port);
		  _stop_ip_service (_serveur_multi [i].name, _serveur_multi [i].port);
		  i %= 6; 
		}
#else /* 0 */
		_start_ip_service ("239.1.19.17", 10017);
		for (;;) {
		  MhwNetSleep (10);
		  MhwTraces (0, "alive\n");
		}
#endif /* 0 */
	  }
	}
#endif /* MULTICAST_TEST */

#ifdef USE_MHW_DHCP
/* #define DHCP_TEST */
#ifdef DHCP_TEST
/* 	for (;;) { */
/* 	  display_date ("date:", MhwTime(NULL)); */
/* 	  MhwNetSleep (1); */
/* 	} */

	MhwNetSleep (3);
	MhwTraces(1, "###########################################\n");
	MhwTraces(1, "\nstart dhcp client test ...\n");
	MhwTraces(1, "###########################################\n");
/* 	dhcp_main (dhcp_argc, dhcp_argv, 0); */
	{
	  extern void *dhcp_test(void* _args);
	  MhwTraces (1, "\ndhcp_test : dhcp test ...\n");
	  dhcp_test(0);
	}
#else /* DHCP_TEST */

	/**
	 * TSTU_RUN ?
	 * l'appel à dhcp_renew est integré dans "initZapper ()"
	 * dans le cas du RUN
	 */
#ifndef TSTU_RUN
#ifndef INJ_LOCAL_STREAM
	dhcp_renew (mhw_dhcp_port);
	
	get_all_dhcp_options();
#endif
#endif /*  TSTU_RUN*/

#endif /* DHCP_TEST */
#else /* USE_MHW_DHCP */
	{
	  int error;
	  error = startup_ethernet_interface (mhw_ird_ip_address, mhw_ip_host_mask, mhw_ip_net_mask, mhw_ip_gateway);
	  if (error < 0) {
		goto test_end_1;
	  }
	  MhwTraces(1, "\n Ethernet Network interface is now ready (manually configured)\n\rour ip address:%s - host-mask:%s - net-mask:%s - gateway:%s\n",
				mhw_ird_ip_address, mhw_ip_host_mask, mhw_ip_net_mask, mhw_ip_gateway);
	}
#endif /* USE_MHW_DHCP */

#ifdef USE_IP_NATIF_ZAPPER
	MhwTraces(1, "\nStarting the ip zapper test ...\n");
#ifdef TSTU_RUN
	IPINJ_Init();
#else /*  TSTU_RUN*/
	initZapper ();
#endif /*  TSTU_RUN*/
	for (;;) {
	  int iii = 1;
	  MhwNetSleep (60);
	  MhwTraces(1, "always alive ... <%d>\n", iii++);
	}
#endif /* USE_IP_NATIF_ZAPPER */

	/* ################################################ */

#ifndef IFNET_ETHERNET
	local_server.s_addr = getLocalHostAddr ();
#else	
	if (inet_aton (mhw_ird_ip_address, &local_server) == 0) /* error case */
	  local_server.s_addr = 0;
#endif

	MhwTraces(1, "\nThe %s Network Interface is now Ready <Local IP Address = %s>\n", ifnet_name, inet_ntoa(local_server));
	MhwNetSleep (1);

  if (start_server) {
	server_args.addr      = local_server;
	server_args.sock_type = server_sock_type;
	MhwTraces (1, "\nThe server is started : [%s / %d]\n", inet_ntoa(local_server), local_port);
	serveur_id = net_thread_create("server", 0, Server, (void*)(&server_args));
  }

  MhwNetSleep (3);

  if (start_client) {
	MhwTraces(1, "\nstarting the Client : connecting to [%s / %d] / ", inet_ntoa(remote_server), remote_port);
	if (client_sock_type == SOCK_STREAM) {
	  MhwTraces(1, "STREAM SOCKET\n");
	  net_client (remote_server, htons(remote_port));
	} else {
	  MhwTraces(1, "DGM SOCKET\n");
	  dgm_client (remote_server, htons(remote_port), conn_mode);
	}
	MhwTraces(1, "\nAPPLICATION END\n");
  } else
	MhwTraces(1, "\nThe client is not started\n");

  if ((start_server) && !(start_client))
	goto test_ok;

#ifdef  IFNET_PPP
	closePPP (ppp_id);
#endif
#ifdef  IFNET_ETHERNET_mac
	CloseEthernet ();
#endif
  test_end_1:
	NetShutdown ();
	MhwTraces(1, "\n SHUTDOWN \n");
	MhwNetSleep (3);
  }
 test_ok:
  return NET_NULL;
}

void *Server (void* args) {
  struct args_server* info = (struct args_server*)args;
  MhwTraces (1, "### >>> TEST Server thread ID = 0x%x <<< ###\n", net_thread_id () );
  if (info->sock_type == SOCK_STREAM)
#ifdef NET_BENCH
	net_server_rx_bench (info->addr, htons(local_port));
#else
	net_server (info->addr, htons(local_port));
#endif
  else
	dgm_server (info->addr, htons(local_port));
  return 0;
}

void tst_notify(int sig) {
  MhwTraces(1, "\n\tperte de porteuse <%d>!!\n", sig);
}

#ifdef MHW_NET_PORT

#if (!defined (USE_IP_NATIF_ZAPPER))
/* int MhwEdliDeviceEvt        (short prio, long code_id, long client_id, long param1, short param2) { */
/*   (void) prio;  */
/*   (void) code_id;  */
/*   (void) client_id;  */
/*   (void) param1;  */
/*   (void) param2; */
/* 	return 0; */
/* } */

/* int MhwEdliDeviceEvtReady (long code_id, long client_id) { */
/*   (void) code_id;  */
/*   (void) client_id;  */
/* 	return 0; */
/* } */

/* int MhwEdliKeyboardEvt      (int keypress, int keycode) { */
/*   (void)keypress; */
/*   (void)keycode; */
/* 	return 0; */
/* } */

/* int MhwEdliKeyboardEvtReady (int keypress, int keycode) { */
/*   (void)keypress; */
/*   (void)keycode; */
/* 	return 0; */
/* } */

int /* la spec => short */ mhwDeviceEvt        (short prio, long code_id, long client_id, long param1, short param2) {
  (void) prio;
  (void) code_id;
  (void) client_id;
  (void) param1;
  (void) param2;
/*   IPINJ_Init  (); */
/*   IPINJ_Start ("x.x.x.x", 1054, &param1); */
/*   IPINJ_Stop  (25); */
  return 0;
}

int /* la spec => short */  mhwDeviceEvtReady (long code_id, long client_id) {
  (void) code_id;
  (void) client_id;

  return 0;
}

int /* la spec => short */  mhwKeyboardEvt(int keypress, int keycode) {
  (void) keypress;
  (void) keycode;
  
  return 0;
}

int /* la spec => short */  mhwKeyboardEvtReady (int keypress, int keycode) {
  (void) keypress;
  (void) keycode;

  return 0;
}

#endif /* USE_IP_NATIF_ZAPPER */
#endif /* MHW_NET_PORT */

void myusage (char* prg_name) {
  MhwTraces(1, "\n\t usage :\n\t %s <appli serveur name> <port> <appli> <client type>  <server type>\n", prg_name);
  MhwTraces(1, "\n\t <appli>              : \n\t 1 => client\n\t 2 => serveur\n\t 3 => serveur et client\n");
  MhwTraces(1, "\n\t <client socket type> : \n\t 1 => tcp (SOCK_STREAM) - 2 => udp (SOCK_DGRAM) - 3 => udp mode connecté \n");
  MhwTraces(1, "\n\t <server socket type> : \n\t 1 => tcp (SOCK_STREAM) - 2 => udp (SOCK_DGRAM)\n");
}

/* extern long mhwGetTaskId (void); */

/* long mhwGetTaskId () { */
/*   return task_id (); */
/* } */
