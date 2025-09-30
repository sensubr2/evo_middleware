/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : MhwNetApi.h
**  VERSION      : 
**
**  IDENTIFIER   : MhwNetApi.h,v 1.11 2005/11/22 15:38:23 lelalem Exp
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 09 Novembre 2006 (17:35) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _MHWNETAPI_H_
#define _MHWNETAPI_H_

/* passage d'argument */
struct Args {
  int argc;
  char **argv;
};

/**
 * API d'accès / d'init/ .. de la pile TCP/IP
 */
/**
 * max_socket : nombre maximum de socket
 * max_device : nombre maximum de device (réseaux physiques)
 */
extern int  NetStartUp (int max_socket, int max_device);
extern void NetShutdown (void);
extern int  mhwAddRoute (int dst, int gateway, int mask, int cmd, int flags, int addrs);
extern int  mhwSetIfAddr (char* name, unsigned int o, unsigned int h, unsigned int m);
extern unsigned long getLocalHostAddr (void); /* cette méthode retourne l'adresse IP du host local.
												cette adresse n'est pas à confondre avec l'adresse de la loopback (127.0.0.1)
												dans le cas ou le host local possède plusieurs interfaces réseaux
												l'adresse IP de la première interface réseau est retournée.
												Si pas d'interface dans l'état UP cette méthode retourne 0.
											 */
/**
 * flags for openPPP :
 */
/* windows specific : lorsqu'on utilise le serveur PPP de windows et que la connection entre le client et ce PC
                      est réalisée avec un cable direct (no modem), il faut positionner ce flag => WIN_PPP*/
#define WIN_PPP 1
/*  #define XXX 2 */
/*  #define XXX 4 */
/*  #define XXX 8 */
/*  #define XXX 16 */
/*  #define XXX 32 */
/*  #define XXX 64 */

/**
 * open / close PPP Interface.
 */
extern int  openPPP (struct Args *args, char* user, char* target, char* devname/*  , int flags */, void (*notify)(int));
extern int  closePPP (int id);
extern void debugPPP (int id, int flags); /* 0 : desactivate - 1 : activate*/
extern void openCCP(int id); /* Try to (re)negotiate compression. */
extern void flow_control_activation (int state); /* flow control : [state==1 => active / state==0 => not active] */

/**
 * cette méthode n'a de sens que dans le cas de PPP : elle joue le rôle de getLocalHostAddr
 */
extern unsigned long getPPPLocalAddr (void); /* dans le cas de PPP cette méthode joue le même rôle 
											   que getLocalHostAddr */
/**
 * cette méthode n'a de sens que dans le cas de PPP  : c'est l'adresse du serveur PPP)
 */
extern unsigned long getPPPRemoteAddr (void);

/**
 * Cette méthode permet de récupérer les adresses du serveur DNS négocier par PPP.
 * ppp_unit : est la valeur retourner par l'appel à openPPP
 * addr     : est un emplacement mémoire, réserver par l'appelant, de {2 * sizeof (struct in_addr)}
 *            le résultat y sera copié : { addr[0] = primary address / addr[1] = secodary address }
 */
struct in_addr;
extern void getDNSAddresses (struct in_addr *addr, int *count);

/**
 * open / close Ethernet interface
 * OpenEthernet = attach_ethernet_interface + startup_ethernet_interface
 */
int attach_ethernet_interface  (unsigned char *mac_addr);
int startup_ethernet_interface (char *myip, char *brcast, char *mask, char *gw);
int disconnect_ethernet_interface (char *myip, char *brcast, char *mask, char *gw);
void net_delete_route (char *address);
void net_add_route  (char *address);
int CloseEthernet (void);

/* old API */
int OpenEthernet (char *mac_addr, char* myip, char* broadcast, char* mask, char* gw);

/**
 * open / close LOOP interface
 */
int OpenLoop (char *mac_addr, char* myip, char* broadcast, char* mask, char* gw);
int CloseLoop (void);

#endif /* _MHWNETAPI_H_ */

