/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.0
*  Task/Module Name    : IP Interface Handling
*  File Name           : ipiface.c
*  Author              : Will Fookes
*  Originated          : 15 June 2000
*
*  Description         : Functions for configuring opening/closing connections
*                        using a dial-up modem & PPP or cable modem etc.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.21  $$Author:   MARKARIK  $$Date:   Jun 18 2001 13:44:36  $
*
******************************************************************************/


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "osport.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "uart.h"
#include "rtipdbug.h"
#include "circ_buf.h" /* for CB_OVERHEAD */
#include "hdievent.h"
#include "xtype.h"
#include "apitype.h"
#include "apimodem.h"
#include "apiofs.h"
#include "in_modem.h"
#include "ip_util.h"
#include "socket.h"
#if (defined(INCLUDE_PPP))
	#include "ppp.h"
#endif


#ifdef INCLUDE_DHCP_CLI

#include "dhcp.h"

#elif (!defined(INCLUDE_BOOTP))

/* Temporary space within HDI driver where I can read the desired IP address */
extern unsigned char szHdiCableTempIPAddress[];

#endif

/* No RTIP API for reading this list, so we have to do it ourselves! */
extern dword  server_ip_table[CFG_MAX_DNS_SRV]; /* name servers */



#ifndef USE_COMPRESSION  /* Unless specified on command line */
#define USE_COMPRESSION  TRUE  /* set TRUE or FALSE as desired */
#endif



#define PPP_NULL_ACCM 0L /* Async control character map - bit(n) set if 
                            control char n is to be escaped on the wire */

#define BIT(n)  (1UL << n)    /* where 0 <= n <= 31 */

typedef enum if_status
{
  UNCONFIGURED = 0,
  CONFIGURED,
  RUNNING
} IF_STATUS;

typedef struct ipIface_struct
{
  int             ifLoop;     /* interface number of LOOPBACK interface */
  
  IF_STATUS       ifStatus;   /* moves between adjacent states only are allowed */

  ULONG           ifConfigured; /* bitmap of types config'd */
  int             ifNum;
  struct in_addr  myIpAddress;
  struct in_addr  hisIpAddress;
  CONNECTION_SPEEDS connection_speed;
  IP_NETWK_IFACE  *pCfg;
} IP_IFACE;


static const BOOLEAN bUseCompression = USE_COMPRESSION;
static const char *modemSetupCommands = "AT&D0&R1&H0&I0M1L0";


/* Serial interface buffers */
#define IN_BUFFER_SIZE    (CFG_ETHERSIZE * 2 + CB_OVERHEAD)
static UBYTE f_in_buffer[IN_BUFFER_SIZE];
#define OUT_BUFFER_SIZE   (CFG_ETHERSIZE * 3 + CB_OVERHEAD)
static UBYTE f_out_buffer[OUT_BUFFER_SIZE];


/* Interface Configurations saved here */
static IP_NETWK_IFACE f_rs232_cfg;
static IP_NETWK_IFACE f_ext_pstn_cfg;
static IP_NETWK_IFACE f_int_pstn_cfg;
#ifdef INCLUDE_HDICABLEMODEM
static IP_NETWK_IFACE f_cable_modem_cfg;
#endif /* INCLUDE_HDICABLEMODEM */

static IP_IFACE f_ip_interface;


/* Generic script for login to all kinds of PPP hosts.

   Note that modem setup, phone number, user name and password string
   pointers are modified when script is in use.

   WARNING: specific offsets into this script are used - ensure that the
            defined values are updated if the script is changed
*/
#define DIALUP_SETUP_OFFSET     1
#define DIALUP_PHONE_OFFSET     5
#define DIALUP_LOGIN_OFFSET     12
#define DIALUP_USER_OFFSET      19
#define DIALUP_PASS_OFFSET      24

#define DIALUP_SCRIPT_START     (&f_generic_script[0])
#define DIALUP_SCRIPT_LENGTH    (sizeof(f_generic_script)/sizeof(al_command))

#define LOGIN_SCRIPT_START      (&f_generic_script[DIALUP_LOGIN_OFFSET])
#define LOGIN_SCRIPT_LENGTH     (DIALUP_SCRIPT_LENGTH - DIALUP_LOGIN_OFFSET)

#define SET_SCRIPT_SETUP(pStr)  (f_generic_script[DIALUP_SETUP_OFFSET].str_arg = (PFCHAR)(pStr))
#define SET_SCRIPT_PHONE(pStr)  (f_generic_script[DIALUP_PHONE_OFFSET].str_arg = (PFCHAR)(pStr))
#define SET_SCRIPT_USER(pStr)   (f_generic_script[DIALUP_USER_OFFSET].str_arg = (PFCHAR)(pStr))
#define SET_SCRIPT_PASS(pStr)   (f_generic_script[DIALUP_PASS_OFFSET].str_arg = (PFCHAR)(pStr))

static al_command f_generic_script[] = 
{
  {AL_PRINT,    "Dialling...",          0}, /* 00 */
  {AL_SEND,     NULL,                   0}, /* 01   DIALUP_SETUP_OFFSET */
  {AL_WAIT,     "OK",                   5},
  {AL_BRKERR,   "_NoResponse",          0},
  {AL_SEND,     "ATD",                  0},
  {AL_SEND,     NULL,                   0}, /* 05   DIALUP_PHONE_OFFSET */
  {AL_WAITLIST, "CONNECT",             60},
  {AL_WAITLIST, "BUSY",                 0},
  {AL_BRKFND,   "_Busy",                0},
  {AL_WAITLIST, "NO DIAL",              0},
  {AL_BRKFND,   "_NoDial",              0}, /* 10 */
  {AL_BRKERR,   "_NoConnect",           0},

  /* Start here when no dialling required */
  {AL_PRINT,    "Logging in...",        0}, /* 12   DIALUP_LOGIN_OFFSET */
  {AL_WAITLIST, "ogin:",               10},
  {AL_WAITLIST, "sername:",             0},
  {AL_WAITLIST, "}",                    0}, /* 15 */
  {AL_BRKFND,   "_PPP",                 0},
  {AL_BRKERR,   "_NotUnix",             0},

  /* Unix/Linux style login */
  {AL_LABEL,    "_Unix",                0},
  {AL_SEND,     NULL,                   0}, /* 19   DIALUP_USER_OFFSET */
  {AL_WAITLIST, "ssword",               5}, /* 20 */
  {AL_WAITLIST, "}",                    0},
  {AL_BRKFND,   "_PPP",                 0},
  {AL_BRKERR,   "_TryPPP",              0},
  {AL_SEND,     NULL,                   0}, /* 24   DIALUP_PASS_OFFSET */
  {AL_SLEEP,    NULL,                   1},
  {AL_END,      "",                     0},

  /* Windows/NT style startup */
  {AL_LABEL,    "_NotUnix",             0},
  {AL_PRINT,    "Windows Login...",     0},
  {AL_SEND,     "CLIENT",               0}, 
  {AL_WAITLIST, "ERVER",               10}, /* NT returns CLIENTSERVER */
  {AL_WAITLIST, "ogin:",                0},
  {AL_BRKFND,   "_Unix",                0},
  {AL_WAITLIST, "sername:",             0},
  {AL_BRKFND,   "_Unix",                0},
  {AL_WAITLIST, "}",                    0},
  {AL_BRKFND,   "_PPP",                 0},
  {AL_BRKERR,   "_TryPPP",              0},
  {AL_END,      "",                     0},

  /* Exhausted all possibilities- just go straight to PPP */
  {AL_LABEL,    "_TryPPP",              0},
  {AL_PRINT,    "Login incomplete",     0},
  {AL_END,      "",                     0},

  /* "~}" received - looks like PPP is trying to start up */
  {AL_LABEL,    "_PPP",                 0},
  {AL_END,      "",                     0},

  /* Dial-up errors */
  {AL_LABEL,    "_NoResponse",          0},
  {AL_PRINT,    "Modem not responding", 0},
  {AL_ENDERR,   "",                     0},
  
  {AL_LABEL,    "_Busy",                0},
  {AL_PRINT,    "Busy",                 0},
  {AL_ENDERR,   "",                     0},
  
  {AL_LABEL,    "_NoDial",              0},
  {AL_PRINT,    "No Dial Tone",         0},
  {AL_ENDERR,   "",                     0},
  
  {AL_LABEL,    "_NoConnect",           0},
  {AL_PRINT,    "Modem not connected",  0},
  {AL_ENDERR,   "",                     0},
};


#ifdef INCLUDE_DHCP_CLI
static DHCP_conf f_dhcp_conf;  /* DHCP configuration structure */
#endif /* INCLUDE_DHCP_CLI */



/* Forward References */

static STATUS SelectPreferredInterface(void);
static STATUS OpenRs232(void);
#ifdef INCLUDE_HDICABLEMODEM
static STATUS OpenCableModem(void);
#endif
static STATUS ConnectIntPstn(void);
static STATUS ConnectExtPstn(void);
static STATUS HangUpExtPstn(void);

static STATUS CloseCurrentInterface(void);




/*=========================================================================
 * setLoopbackAddress
 *
 * Internal function used to set the Address/Route correctly for the
 * Loopback interface, following the discovery of our own IP address.
 *
 * Inputs:        none
 * Returns:       status       OK if successful, NOT_OK if failed
 * Side effects:  none
 *=======================================================================*/
static STATUS setLoopbackAddress()
{
  UBYTE ip_lbaddr[IP_ALEN]   = {0x7f, 0x00, 0x00, 0x01};
  STATUS ret = NOT_OK;
  
  /* set address of loopback interface */
  if (xn_set_ip(f_ip_interface.ifLoop, ip_lbaddr, ip_ffaddr))
  {
    DEBUG_ERROR("xn_set_ip(LOOP) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* route our own address to the loopback interface */
  else if (xn_rt_add(&f_ip_interface.myIpAddress.s_un.s_un_b.s_b1,
                     ip_ffaddr,        /* All f's for mask */
                     ip_lbaddr,        /* Addr of the gateway */
                     1,                /* Nhops > 0 means gateway */
                     f_ip_interface.ifLoop, RT_INF))
  {
    DEBUG_ERROR("xn_rt_add(LOOP) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else
  {
    /* If we get here, everything worked! */
    ret = OK;
  }
  
  return ret;
}


/*=========================================================================
 * negotiatePpp
 *
 * Internal function used to negotiate a PPP connection over a serial link.
 *
 * Inputs:        p_ppp        configuration parameters including the PAP
 *                               login name and password
 *                closeSecs    timeout allowed for any previous session
 *                               to close
 *                openSecs     timeout allowed for new session to start
 * Returns:       status       OK if successful, NOT_OK if failed
 * Side effects:  none
 *=======================================================================*/
static STATUS negotiatePpp(PPP_IF_CFG *p_ppp, int closeSecs, int openSecs)
{
  IFACE_INFO pi_info;
  STATUS     ret = NOT_OK;


  /* NOTE: The else-if ladder causes execution to stop as soon as an error
  **       is detected (when a condition evaluates TRUE)
  */

  
  /* Set up the negotiation options that we require
     ----------------------------------------------
  */
  if (xn_ppp_init(f_ip_interface.ifNum, TRUE))   /* reset default values */
  {
    DEBUG_ERROR("xn_ppp_init failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request Magic Number   */
  else if (xn_lcp_want_magic(f_ip_interface.ifNum, ks_get_ticks(), ks_get_ticks()))
  {
    DEBUG_ERROR("xn_lcp_want_magic failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
#if 0  
  /* request MRU */
  else if (xn_lcp_want_mru(f_ip_interface.ifNum, LOCAL_HOST, 576, TRUE))
  {
    DEBUG_ERROR("xn_lcp_want_mru failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request MRU */
  else if (xn_lcp_want_mru(f_ip_interface.ifNum, REMOTE_HOST, 576, TRUE))
  {
    DEBUG_ERROR("xn_lcp_want_mru failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
#endif
  /* set Character Map: no byte-stuffing necessary */
  else if (xn_lcp_want_accm(f_ip_interface.ifNum, LOCAL_HOST, PPP_NULL_ACCM))
  {
    DEBUG_ERROR("xn_lcp_want_accm (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* set Character Map: no byte-stuffing necessary */
  else if (xn_lcp_want_accm(f_ip_interface.ifNum, REMOTE_HOST, PPP_NULL_ACCM))
  {
    DEBUG_ERROR("xn_lcp_want_accm (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request Address-and-Control-Field-Compression   */
  else if (xn_lcp_want_option(f_ip_interface.ifNum, LOCAL_HOST, LCP_ACFC, bUseCompression))
  {
    DEBUG_ERROR("xn_lcp_want_option: LCP_ACFC (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request Address-and-Control-Field-Compression   */
  else if (xn_lcp_want_option(f_ip_interface.ifNum, REMOTE_HOST, LCP_ACFC, bUseCompression))
  {
    DEBUG_ERROR("xn_lcp_want_option: LCP_ACFC (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request Protocol-Field-Compression   */
  else if (xn_lcp_want_option(f_ip_interface.ifNum, LOCAL_HOST, LCP_PFC, bUseCompression))
  {
    DEBUG_ERROR("xn_lcp_want_option: LCP_PFC (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* request Protocol-Field-Compression   */
  else if (xn_lcp_want_option(f_ip_interface.ifNum, REMOTE_HOST, LCP_PFC, bUseCompression))
  {
    DEBUG_ERROR("xn_lcp_want_option: LCP_PFC (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (xn_lcp_want_pap(f_ip_interface.ifNum, REMOTE_HOST))
  {
    DEBUG_ERROR("xn_lcp_want_pap (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (xn_pap_user(f_ip_interface.ifNum,
                       (PFCHAR)(p_ppp->user_name),
                       (PFCHAR)(p_ppp->user_password)))
  {
    DEBUG_ERROR("xn_pap_user failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* We need to be given an IP address and to find out that of the peer */
  else if (xn_ipcp_want_address(f_ip_interface.ifNum, LOCAL_HOST, ip_nulladdr, TRUE))
  {
    DEBUG_ERROR("xn_ipcp_want_address (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (xn_ipcp_want_address(f_ip_interface.ifNum, REMOTE_HOST, ip_nulladdr, TRUE))
  {
    DEBUG_ERROR("xn_ipcp_want_address (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* We want to discover the DNS addresses from the peer */
  else if (xn_ipcp_want_dns_address(f_ip_interface.ifNum, LOCAL_HOST, ip_nulladdr, ip_nulladdr, TRUE))
  {
    DEBUG_ERROR("xn_ipcp_want_dns_address (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* Say whether we want to use VJ compression in both directions */
  else if (bUseCompression && xn_ipcp_want_compress(f_ip_interface.ifNum, LOCAL_HOST, CFG_MAX_VJC_SLOTS))
  {
    DEBUG_ERROR("xn_ipcp_want_compress (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (bUseCompression && xn_ipcp_want_compress(f_ip_interface.ifNum, REMOTE_HOST, CFG_MAX_VJC_SLOTS))
  {
    DEBUG_ERROR("xn_ipcp_want_compress (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  /* Say whether we want to allow compression-type negotiation */
  else if (xn_ipcp_set_option(f_ip_interface.ifNum, LOCAL_HOST, IPCP_COMPRESS, bUseCompression))
  {
    DEBUG_ERROR("xn_ipcp_set_option (LOCAL) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (xn_ipcp_set_option(f_ip_interface.ifNum, REMOTE_HOST, IPCP_COMPRESS, bUseCompression))
  {
    DEBUG_ERROR("xn_ipcp_set_option (REMOTE) failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  
  /* Now open IPCP and LCP (data starts flowing only when we open LCP)
     ---------------------
  */

  else if (xn_ipcp_open(f_ip_interface.ifNum))
  {
    DEBUG_ERROR("doipcp_open failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else if (xn_lcp_open(f_ip_interface.ifNum, 
                       ACTIVE, 
                       closeSecs * ks_ticks_p_sec(), 
                       openSecs * ks_ticks_p_sec()))
  {
    DEBUG_ERROR("xn_lcp_open failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }

  /* Now sort out IP Addresses
     -------------------------
  */
  /* PPP negotiation might have changed ip addresses (during IPCP phase),
     so get interface information so application knows new values.
     NOTE: PPP will do a xn_set_ip()if either address changes
  */
  else if (xn_interface_info(f_ip_interface.ifNum, (PIFACE_INFO)&pi_info))
  {
    DEBUG_ERROR("xn_interface_info failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else
  {
    tc_movebytes(&f_ip_interface.myIpAddress.s_un.s_un_b, &pi_info.my_ip_address[0], IP_ALEN);
    tc_movebytes(&f_ip_interface.hisIpAddress.s_un.s_un_b, &pi_info.his_ip_address[0], IP_ALEN);

    DEBUG_ERROR("Our  IP address:", IPADDR, &f_ip_interface.myIpAddress.s_un.s_addr, 0);
    DEBUG_ERROR("Peer IP address:", IPADDR, &f_ip_interface.hisIpAddress.s_un.s_addr, 0);

    /* for PPP, add remote address as default gateway   */
    if (xn_rt_add(RT_DEFAULT,       /* default */
                  ip_ffaddr,        /* All f's for mask. Not used for default */
                  (PFCBYTE)&f_ip_interface.hisIpAddress.s_un.s_un_b,  /* Addr of the gateway */
                  1,                /* Nhops > 0 means gateway */
                  f_ip_interface.ifNum, RT_INF))
    {
      DEBUG_ERROR("xn_rt_add failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      f_ip_interface.myIpAddress.s_un.s_addr = 0;
      f_ip_interface.hisIpAddress.s_un.s_addr = 0;
    }
    else
    {
      /* If we get here, everything has worked! */
      ret = setLoopbackAddress();
    }
  }
  
  return ret;  
}


/*=========================================================================
 * ipIfaceInit
 *
 * Module initialisation - must be called before any other functions here.
 *
 * Inputs:        none
 * Returns:       status       OK if successful
 *                             NOT_OK if Loopback interface not opened
 * Side effects:  opens the Loopback interface
 *=======================================================================*/
STATUS ipIfaceInit(void)
{
  STATUS ret = OK;
  
  f_ip_interface.ifLoop = -1;
  f_ip_interface.ifStatus = UNCONFIGURED;
  f_ip_interface.ifConfigured = 0;
  f_ip_interface.ifNum = -1;
  f_ip_interface.pCfg = 0;
  
  memset(&f_rs232_cfg, 0, sizeof(f_rs232_cfg));
  f_rs232_cfg.ifType = IP_IF_RS232;
  
  memset(&f_ext_pstn_cfg, 0, sizeof(f_ext_pstn_cfg));
  f_ext_pstn_cfg.ifType = IP_IF_EXT_PSTN;
  
  memset(&f_int_pstn_cfg, 0, sizeof(f_int_pstn_cfg));
  f_int_pstn_cfg.ifType = IP_IF_INT_PSTN;
  
#ifdef INCLUDE_HDICABLEMODEM
  memset(&f_cable_modem_cfg, 0, sizeof(f_cable_modem_cfg));
  f_cable_modem_cfg.ifType = IP_IF_CABLE;
#endif /* INCLUDE_HDICABLEMODEM */

  if ((f_ip_interface.ifLoop = xn_interface_open(LOOP_DEVICE, MINOR_0)) < 0)
  {
    DEBUG_ERROR("open of LOOP_DEVICE failed", NOVAR, 0, 0);
    ret = NOT_OK;
  }
  
  return ret;
}

/*=========================================================================
 * ipIfaceInfo
 *
 * This function is called by the HTTPC task to find out whether we have
 * an open IP connection. It is also called by the ipMainTask at startup
 * to discover the interface number (when it is opened/attached)
 *
 * Inputs:        pIpIfInfo   structure to receive result
 * Outputs:       pIpIfInfo   contains interface type:
 *                             RS232    direct serial connection (not implemented)
 *                             EXT_PSTN external PSTN modem
 *                             INT_PSTN internal (HDI) modem
 *                             CABLE    (internal) cable modem
 *                            and operational status:
 *                             UP       IP interface is ready
 *                             DOWN     IP interface is not connected
 *                            and interface number (as used in RTIP calls)
 * Returns:       OK if successful or NOT_OK if no interface exists (yet)
 * Side effects:  none
 *=======================================================================*/
STATUS ipIfaceInfo(IP_IF_INFO *pIpIfInfo)
{
  STATUS ret = NOT_OK;
  
  if (f_ip_interface.ifStatus != UNCONFIGURED)
  {
    IP_NETWK_IFACE *pCfg;

    pCfg = f_ip_interface.pCfg;
    
    if (pCfg)
    {
      pIpIfInfo->ifNum = f_ip_interface.ifNum;
      pIpIfInfo->ifType = pCfg->ifType;
      pIpIfInfo->operStatus = (f_ip_interface.ifStatus == RUNNING) ? IP_IF_UP : IP_IF_DOWN;
      ret = OK;
    }
  }

  return ret;
}

/*=========================================================================
 * ipIfaceConfig
 *
 * This function saves a copy of the configuration info for the interface.
 * It may be called more than once if there are alternative interfaces.
 *
 * On exit, the preferred interface (of those configured) is open/attached.
 *
 * If the interface to be configured is currently open, it will be closed,
 * reconfigured and reopened.
 *
 * Inputs:        pConfig         configuration parameters
 * Returns:       status          OK if successful, NOT_OK if failed
 * Side effects:  If an interface is open on entry, and this call 
 *                configures that interface, then any open TCP connections
 *                will be terminated..
 *=======================================================================*/
STATUS ipIfaceConfig(IP_NETWK_IFACE *pConfig)
{
  STATUS     ret = OK;
  
  /* If current selected interface is of same or lower 'priority' as/than
     the one we are now (re)configuring, close it before setting the
     configuration and then open the highest priority interface available */
  if (f_ip_interface.ifStatus == RUNNING && 
      f_ip_interface.pCfg->ifType >= pConfig->ifType)
  {
    CloseCurrentInterface();
  }

  /* Update the configuration for the appropriate interface */
  switch (pConfig->ifType)
  {
  case IP_IF_RS232:
    memcpy(&f_rs232_cfg, pConfig, sizeof(IP_NETWK_IFACE));
    f_ip_interface.ifConfigured |= BIT(IP_IF_RS232);
    f_ip_interface.ifStatus = CONFIGURED;
    break;
    
#ifdef INCLUDE_HDICABLEMODEM
  case IP_IF_CABLE:
    memcpy(&f_cable_modem_cfg, pConfig, sizeof(IP_NETWK_IFACE));
    f_ip_interface.ifConfigured |= BIT(IP_IF_CABLE);
    f_ip_interface.ifStatus = CONFIGURED;
    hdicm_config(&f_cable_modem_cfg.un_cfg.cable); /* pass on to glue layer, ready for open */
    break;
#endif /* INCLUDE_HDICABLEMODEM */
    
  case IP_IF_EXT_PSTN:
    memcpy(&f_ext_pstn_cfg, pConfig, sizeof(IP_NETWK_IFACE));
    f_ip_interface.ifConfigured |= BIT(IP_IF_EXT_PSTN);
    f_ip_interface.ifStatus = CONFIGURED;
    break;
    
  case IP_IF_INT_PSTN:
    memcpy(&f_int_pstn_cfg, pConfig, sizeof(IP_NETWK_IFACE));
    f_ip_interface.ifConfigured |= BIT(IP_IF_INT_PSTN);
    f_ip_interface.ifStatus = CONFIGURED;
    break;
    
  default:
    ret = NOT_OK;
    break;
  }

  if (ret == OK)
  {
    ret = SelectPreferredInterface();
  }
  
  return ret;
}

/*=========================================================================
 * SelectPreferredInterface
 *
 * Selects the 'preferred' interface type from those available.
 *
 * With combinations of the 4 interface types there are 16 combinations
 * to consider, but we simplify things by selecting the first we can 
 * in the priority order defined by the actual values of the interface type
 * enum (lowest value is highest priority). 
 *
 * Assumes no interface is currently open. Some interfaces are opened on
 * selection (these are 'always on' interfaces) others require a separate
 * 'dial' operation.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
static STATUS SelectPreferredInterface(void)
{
  USHORT if_type;
  STATUS ret = NOT_OK;   /* default */

  for (if_type = 0; if_type < 32; ++if_type) /* break out on success */
  {
    if (f_ip_interface.ifConfigured & BIT(if_type))
    {
      switch (if_type)
      {
      case IP_IF_RS232:
        f_ip_interface.pCfg = &f_rs232_cfg;
        ret = OpenRs232();
        break;
    
#ifdef INCLUDE_HDICABLEMODEM
      case IP_IF_CABLE:
        f_ip_interface.pCfg = &f_cable_modem_cfg;
        ret = OpenCableModem();
        break;
#endif /* INCLUDE_HDICABLEMODEM */

      case IP_IF_EXT_PSTN:
        f_ip_interface.pCfg = &f_ext_pstn_cfg;
        f_ip_interface.ifNum = -1;  /* Interface is NOT yet open */
        ret = OK;
        break;
    
      case IP_IF_INT_PSTN:
        f_ip_interface.pCfg = &f_int_pstn_cfg;
        f_ip_interface.ifNum = -1;  /* Interface is NOT yet open */
        ret = OK;
        break;
    
      default:
        ret = NOT_OK;
        break;
      }

      if (ret == OK)
      {
        break;              /* interface is open/selected */
      }
    }
  }

  return ret;
}



/*=========================================================================
 * OpenRs232
 *
 * Opens the RS-232 interface.  This interface is 'always on' and a PPP
 * session to the RAS host is established so that IP traffic can be 
 * conveyed without further ado.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
static STATUS OpenRs232(void)
{
  STATUS ret = OK;
  RS232_IF_CFG *pRs232;

  pRs232 = &f_rs232_cfg.un_cfg.rs232;

  /* TODO: at some point, we need to ensure that we have sole use of the
           HDI RS-232 interface. It is probably simplest to do this before
           attaching the interface.  For an External Modem, we delay this
           until dial-up time. */
           
  /* Attach and Open RS-232 */
  f_ip_interface.ifNum = xn_attach(PPP_DEVICE,
                                   MINOR_0,
                                   (PFBYTE)ip_nulladdr, 
                                   RS_232_PORT,   /* commPort */
                                   pRs232->baudrate, 
                                   'N',        /* handshakeType */
                                   f_in_buffer, IN_BUFFER_SIZE,
                                   f_out_buffer, OUT_BUFFER_SIZE);
  if (f_ip_interface.ifNum >= 0)
  {
    /* RS-232 interface attached */

    /* Now run Chat script to log in prior to
       starting PPP (for NT this is the "CLIENT"/"CLIENTSERVER"
       exchange, for Win95 it's "CLIENT"/"SERVER") */
    SET_SCRIPT_USER(pRs232->ppp.user_name);
    SET_SCRIPT_PASS(pRs232->ppp.user_password);
    
    while (xn_scriptlogin(f_ip_interface.ifNum, LOGIN_SCRIPT_START, LOGIN_SCRIPT_LENGTH, (PFCHAR)"\r\n"))
    {
      DEBUG_ERROR("xn_scriptlogin failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      ks_sleep((word)(2 * ks_ticks_p_sec())); /* delay 2 seconds and retry */
      /* NB. keep trying until successful! */
    }
    ret = negotiatePpp(&pRs232->ppp, 5, 5);

    if (ret == OK)
    {
      f_ip_interface.ifStatus = RUNNING;
    }
  }
  else
  {
    ret = NOT_OK; /* We should always be able to attach this interface */
  }
  
  return ret;
}


/*=========================================================================
 * OpenCableModem
 *
 * Opens the Cable Modem interface.  This interface is 'always on' and is
 * made ready for use, so that IP traffic can be conveyed without further
 * ado.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
#ifdef INCLUDE_HDICABLEMODEM
static STATUS OpenCableModem(void)
{
  STATUS ret = OK;
#ifdef INCLUDE_DHCP_CLI
  DHCP_session dhcp_session; /* DHCP response */
#endif

  /* Open Cable */
  f_ip_interface.ifNum = xn_interface_open(HDICM_DEVICE, MINOR_0);
  
  if (f_ip_interface.ifNum >= 0)
  {
    /* Cable interface opened */
    
    /* Now get an IP address */

#ifdef INCLUDE_DHCP_CLI

    /* TODO: Get IP address using DHCP */
    xn_init_dhcp_conf(&f_dhcp_conf);
    if (xn_dhcp(f_ip_interface.ifNum, &dhcp_session, &f_dhcp_conf))
    {
      DEBUG_ERROR("xn_dhcp failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      ret = NOT_OK;
    }
    else
    {
      memcpy(&f_ip_interface.myIpAddress.s_un.s_addr, dhcp_session.client_ip, IP_ALEN);
    }
    
#elif (defined(INCLUDE_BOOTP))

    /* Get IP address using BOOTP */
    if (xn_bootp(f_ip_interface.ifNum))
    {
      DEBUG_ERROR("xn_bootp failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      ret = NOT_OK;
    }
    
#else

    /* TEMPORARY! Set the IP address specified in the HDI Driver */
    DEBUG_ERROR("IP address szHdiCableTempIPAddress: ", STR1, szHdiCableTempIPAddress, 0);
    f_ip_interface.myIpAddress.s_un.s_addr = inet_addr((PFCCHAR)szHdiCableTempIPAddress);
    DEBUG_ERROR("Setting IP address: ", IPADDR, &f_ip_interface.myIpAddress.s_un.s_addr, 0);
    
    if (xn_set_ip(f_ip_interface.ifNum, &f_ip_interface.myIpAddress.s_un.s_un_b.s_b1, NULL))
    {
      DEBUG_ERROR("xn_set_ip failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      ret = NOT_OK;
    }

#endif /* INCLUDE_DHCP_CLI / INCLUDE_BOOTP */

    if (ret == OK)
    {
      IFACE_INFO pi_info;
      
      if (xn_interface_info(f_ip_interface.ifNum, (PIFACE_INFO)&pi_info))
      {
        DEBUG_ERROR("xn_interface_info failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        /* leave ret == OK and carry on */
      }
      else
      {
        tc_movebytes(&f_ip_interface.myIpAddress.s_un.s_un_b, &pi_info.my_ip_address[0], IP_ALEN);
        DEBUG_ERROR("Our IP address: ", IPADDR, &f_ip_interface.myIpAddress.s_un.s_addr, 0);
        ret = setLoopbackAddress();  /* set up routes for loopback interface */
      }

      f_ip_interface.ifStatus = RUNNING;
    }
  }
  else
  {
    ret = NOT_OK;
  }
  
  return ret;
}
#endif /* INCLUDE_HDICABLEMODEM */


/*=========================================================================
 * ipIfaceDial
 *
 * This function is called by the HTTP task to connect a configured PSTN
 * interface.
 *
 * It checks that the interface is configured and of the correct type,
 * then calls the appropriate function to make the connection.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
STATUS ipIfaceDial(void)
{
  STATUS ret = NOT_OK;

  
  if (f_ip_interface.ifStatus == CONFIGURED)
  {
    switch (f_ip_interface.pCfg->ifType)
    {
    case IP_IF_INT_PSTN:
      ret = ConnectIntPstn();
      break;
    case IP_IF_EXT_PSTN:
      ret = ConnectExtPstn();
      break;
    default:
      ret = NOT_OK;
      break;
    }
  }

  return ret;
}

/*=========================================================================
 * ipIfaceHangUp
 *
 * This function provides a simplification of the RTIP API to terminate a 
 * PPP connection using a PSTN modem.
 *
 * The call will be successful only if a PSTN modem is in use and a 
 * previous call to ipIfaceDial() has been successful.
 *
 * Inputs:        none
 * Returns:       status      OK if successful, NOT_OK if failed
 * Side effects:  none
 *=======================================================================*/
STATUS ipIfaceHangUp(void)
{
  STATUS ret = NOT_OK;

  if (f_ip_interface.ifStatus == RUNNING)
  {
    /* Just DOWN it! (This is called even if call is dropped from far end) */
    if (xn_ppp_down(f_ip_interface.ifNum) != 0)
    {
      DEBUG_ERROR("xn_ppp_down failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
    }
    
    switch (f_ip_interface.pCfg->ifType)
    {
    case IP_IF_EXT_PSTN:
      ret = HangUpExtPstn();
      /* Now FALL THROUGH and close the interface (regardless) */
    case IP_IF_INT_PSTN:
      ret = CloseCurrentInterface();
      /* Select the preferred interface (eg. maybe Cable is now available) */
      ret = SelectPreferredInterface();
      break;
      
    default:
      ret = NOT_OK;
      break;
    }
  }

  return ret;
}

/*=========================================================================
 * ConnectIntPstn
 *
 * Sets up the Internal PSTN Modem interface and Connects it by dialling
 * up and logging on to a PPP 'server'.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  acquires sole use of the Internal PSTN Modem.
 *=======================================================================*/
static STATUS ConnectIntPstn(void)
{
  STATUS ret = NOT_OK;
  int retries;
  PUART_INFO uinfo;
  INT_PSTN_IF_CFG *pIntPstn;

  /* Attach the Internal PSTN Modem */
  f_ip_interface.pCfg = &f_int_pstn_cfg;
  pIntPstn = &f_int_pstn_cfg.un_cfg.i_pstn;
  
  f_ip_interface.ifNum = xn_attach(PPP_DEVICE,
                                   MINOR_0,
                                   (PFBYTE)ip_nulladdr, 
                                   INTERNAL_MODEM_PORT,    /* commPort */
                                   24,         /* baudRate/100 */
                                   'N',        /* handshakeType */
                                   f_in_buffer, IN_BUFFER_SIZE,
                                   f_out_buffer, OUT_BUFFER_SIZE);
  if (f_ip_interface.ifNum >= 0)
  {
    /* Internal Modem interface opened */
    ret = OK;
  }
  else
  {
    DEBUG_ERROR("ConnectIntPstn: xn_attach failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }

  if (ret == OK)
  {
    uinfo = get_uinfo_struct(MINOR_0);
    if (uinfo)
    {
      retries = pIntPstn->retries;
      
      do
      {
        if (ret != OK)
        {
          /* Delay here when retrying */
          ks_sleep((word)(pIntPstn->retry_delay * ks_ticks_p_sec()));
        }

        /* This call blocks until the modem has connected/failed */
        ret = NewModemDialNumber(uinfo->modem_tag,
                                 pIntPstn->remote_dial_num,
                                 USE_AUTO_MODE,
                                 &f_ip_interface.connection_speed);
        if (ret != OK)
        {
          DEBUG_ERROR("NewModemDialNumber failed ", EBS_INT1, ret, 0);
        }
      }
      while (ret != OK && retries--);
    }
    else
    {
      DEBUG_ERROR("ConnectIntPstn: get_uinfo_struct(x) failed, x = ", EBS_INT1, MINOR_0, 0);
      ret = NOT_OK;
    }
  }
  
  if (ret == OK)
  {
    /* Now run Chat script to log in prior to
       starting PPP (for NT this is the "CLIENT"/"CLIENTSERVER"
       exchange, for Win95 it's "CLIENT"/"SERVER") */
    retries = 10;
    
    do
    {
      if (ret != OK)
      {
        /* Delay here when retrying */
        ks_sleep((word)(ks_ticks_p_sec())); /* delay 1 second */
      }

      SET_SCRIPT_USER(pIntPstn->ppp.user_name);
      SET_SCRIPT_PASS(pIntPstn->ppp.user_password);

      if (xn_scriptlogin(f_ip_interface.ifNum, LOGIN_SCRIPT_START, LOGIN_SCRIPT_LENGTH, (PFCHAR)"\r\n") == 0)
      {
        ret = OK;
      }
      else
      {
        ret = NOT_OK;
        DEBUG_ERROR("xn_scriptlogin failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      }
    }
    while (ret != OK && retries--);
  }
  
  if (ret == OK)
  {
    ret = negotiatePpp(&pIntPstn->ppp, 30, 30);
  }

  if (ret == OK)
  {
    f_ip_interface.ifStatus = RUNNING;
  }
  else if (f_ip_interface.ifNum >= 0)
  {
    /* If we opened the interface, but failed to dial or login, we must
       close it again to release the modem */
    CloseCurrentInterface();
  }

  return ret;
}


/*=========================================================================
 * ConnectExtPstn
 *
 * Sets up the External PSTN Modem interface and Connects it by dialling
 * up and logging on to a PPP 'server'.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
static STATUS ConnectExtPstn(void)
{
  STATUS ret = NOT_OK;
  int retries;
  EXT_PSTN_IF_CFG *pExtPstn;
  
  /* Attach the External PSTN Modem */
  f_ip_interface.pCfg = &f_ext_pstn_cfg;
  pExtPstn = &f_ext_pstn_cfg.un_cfg.x_pstn;

  f_ip_interface.ifNum = xn_attach(PPP_DEVICE,
                                   MINOR_0,
                                   (PFBYTE)ip_nulladdr, 
                                   RS_232_PORT,  /* commPort */
                                   pExtPstn->baudrate, 
                                   'N',        /* handshakeType */
                                   f_in_buffer, IN_BUFFER_SIZE,
                                   f_out_buffer, OUT_BUFFER_SIZE);
  if (f_ip_interface.ifNum >= 0)
  {
    /* External Modem interface opened */
    ret = OK;
  }
  else
  {
    DEBUG_ERROR("ConnectIntPstn: xn_attach failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  
  if (ret == OK)
  {
    retries = pExtPstn->retries;
  
    do
    {
      if (ret != OK)
      {
        /* Delay here when retrying */
        ks_sleep((word)(pExtPstn->retry_delay * ks_ticks_p_sec()));
      }
    
      SET_SCRIPT_SETUP(modemSetupCommands);
      SET_SCRIPT_PHONE(pExtPstn->remote_dial_num);
      SET_SCRIPT_USER(pExtPstn->ppp.user_name);
      SET_SCRIPT_PASS(pExtPstn->ppp.user_password);

      if (xn_scriptlogin(f_ip_interface.ifNum, DIALUP_SCRIPT_START, DIALUP_SCRIPT_LENGTH, (PFCHAR)"\r\n") == 0)
      {
        ret = OK;
      }
      else
      {
        ret = NOT_OK;
        DEBUG_ERROR("xn_scriptlogin failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
      }
    }
    while (ret == NOT_OK && retries--);
  }
  
  if (ret == OK)
  {
    ret = negotiatePpp(&pExtPstn->ppp, 30, 30);
  }
 
  if (ret == OK)
  {
    f_ip_interface.ifStatus = RUNNING;
  }
  else if (f_ip_interface.ifNum >= 0)
  {
    /* If we opened the interface, but failed to dial or login, we must
       close it again to release the serial port/modem */
    CloseCurrentInterface();
  }

  return ret;
}



/*=========================================================================
 * HangUpExtPstn
 *
 * This function hangs up the external modem.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
static STATUS HangUpExtPstn(void)
{
  STATUS ret = NOT_OK;

  if (xn_hangup(f_ip_interface.ifNum, "\r\n"))
  {
    DEBUG_ERROR("xn_hangup failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
  }
  else
  {
    ret = OK;
  }
  
  return ret;
}


/*=========================================================================
 * CloseCurrentInterface
 *
 * Closes the current interface.
 *
 * Inputs:        none
 * Returns:       OK if successful, 
 *                NOT_OK if no interface open, or closure unsuccessful
 * Side effects:  none
 *=======================================================================*/
static STATUS CloseCurrentInterface(void)
{
  STATUS ret = NOT_OK;

  if (f_ip_interface.ifNum >= 0 &&
      xn_interface_close(f_ip_interface.ifNum) == 0)
  {
    ret = OK;
    f_ip_interface.ifNum = -1;
    f_ip_interface.myIpAddress.s_un.s_addr = 0;
    f_ip_interface.hisIpAddress.s_un.s_addr = 0;
    f_ip_interface.ifStatus = CONFIGURED;
  }

  return ret;
}

/*=========================================================================
 * IpGetDns
 *
 * This function extracts a list of the current DNS server addresses,
 * and may be called from the API.  It is declared in sockets.h
 *
 * The information is returned as a null-terminated list of pointers to
 * null-terminated strings.  The list is placed at the start of the buffer,
 * while the strings are inserted at the end of the buffer.
 *
 * NB. There is no proper RTIP API for examining this list, so we must
 *     examine the underlying data structure directly.
 *
 * Inputs:        pBuff       points to a buffer in which the list will
 *                            be returned
 *                buffsize    size in bytes of the buffer provided
 * Returns:        0 if successful, 
 *                -1 if buffer too small
 * Side effects:  uses inet_ntoa() which returns a dotted-decimal IP address
 *                string in an UNSAFE global buffer.
 *=======================================================================*/
int IpGetDns(void *pBuff, USHORT buffsize)
{
  char **pPointer = (char **)pBuff;
  USHORT nEntry;
  struct in_addr dnsAddr;
  char *pStr;
  int ret = 0;

  *pPointer = (char *)pBuff + buffsize;
  
  /* Scan entire list - allowing for unused entries */
  for (nEntry = 0; nEntry < CFG_MAX_DNS_SRV; ++nEntry)
  {
    if (server_ip_table[nEntry] != 0) 
    {
      dnsAddr.s_un.s_addr = server_ip_table[nEntry];
      pStr = inet_ntoa(dnsAddr);  /* BEWARE: this returns an UNSAFE global buffer */

      if (pStr)
      {
        *pPointer -= (strlen(pStr) + 1);
        if ((int)*pPointer <= (int)pPointer)
        {
          ret = -1;
          break;
        }

        strcpy(*pPointer, (const char *)pStr);   /* Let's hope the address is still there (see note above) */
        *(pPointer + 1) = *pPointer;
        ++pPointer;
      }
    }
  }

  *pPointer = NULL;  /* terminate the list */
  
  return ret;
}

/*=========================================================================
 * IpSetDns
 *
 * This function sets the list of DNS server addresses,
 * and may be called from the API.  It is declared in sockets.h
 *
 * Inputs:        pDnsAddrList   points to a null-terminated list of pointers
 *                               to null-terminated dotted-decimal IP address 
 *                               strings
 * Returns:       0 if successful,
 *                -1 if failed (use IpGetLastError to find out why).
 * Side effects:  none
 *=======================================================================*/
int IpSetDns(char **pDnsAddrList)
{
  dword  dnsServers[CFG_MAX_DNS_SRV];
  char **pPointer;
  USHORT nEntry = 0;
  int ret = 0;

  for (pPointer = pDnsAddrList; *pPointer; ++pPointer)
  {
    if (**pPointer)
    {
      if (nEntry < CFG_MAX_DNS_SRV)
      {
        dnsServers[nEntry++] = inet_addr(*pPointer);
      }
      else
      {
        ret = -1;
        break;
      }
    }
  }

  if (ret == 0)
  {
    ret = xn_set_server_list(dnsServers, nEntry);
  }
  
  return ret;
}


/*=========================================================================
 * IpGetLastError
 *
 * This function provides a wrapper for the RTIP xn_getlasterror() function,
 * and may be called from the API.  It is declared in sockets.h
 *
 * The error code returned is typically identical to the RTIP error code,
 * but if an offset is added by RTIP, it will be removed here.
 *
 * Inputs:        none
 * Returns:       error code      (0 if no error)
 * Side effects:  none
 *=======================================================================*/
int IpGetLastError(void)
{
  int errno;

  errno = xn_getlasterror();

#if (RTIP_ERRNO != 0)
  if (errno)
  {
    errno -= RTIP_ERRNO; /* remove the offset */
  }
#endif

  return errno;
}

