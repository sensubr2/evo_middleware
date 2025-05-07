/*
* IFRTIP.C
*
*
* Copyright (c) 1993, 1994, 1995 Etc Bin Systems
*               All Rights Reserved.
*
* Author: Peter Van Oudenaren
*
* Function which call the network stack to perform initialization,
* opening the interface etc.
*
***********************************************************************/

#include "rtip.h"
#include "terminal.h"
#include "socket.h"
#include "demo.h"
/* #include "servers.h" */
#if (defined(INCLUDE_DHCP_CLI))
    #include "dhcp.h"
#endif
#if (defined(INCLUDE_DHCP_SRV))
    #include "dhcps.h"
#endif
#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
    #include "ftpsrv.h"
#endif
#if (defined(INCLUDE_TELNET_SRV))
    #include "telnet.h"
#endif
#if (defined(INCLUDE_BGET) && INCLUDE_DEBUG_MALLOC)
    #include "bget.h"
#endif

/* ********************************************************************   */
/* ENABLE OPTIONS for 'z' at main menu                                    */
/* enable code to display mount lists when NFS SERVER is on;              */
/* mount lists will be displayed when 'z' then 'n' is entered at main     */
/* menu                                                                   */
#define DEBUG_NFS_LISTS   1 /* DEBUG_LISTS in nsmount.c must also be on */

#define TEST_RESTART      0 /* enter 'z', 'r' to test xn_restart */
#define TEST_GRAT_ARP     0 /* enter 'z', 'a' from main menu to test gratutitous */
                            /* arp   */

/* ********************************************************************   */
#define DISPLAY_OPEN      1 /* display info when opening interface */

#define SPAWN_PPP_TASK 0    /* set to 1 to spawn a task which will */
                            /* continually connect via PPP   */
#define TEST_MODEM  0       /* set to 1 if using direct modem to modem connection;
                               needs to be same value as in rtipapi.c */
#define DEBUG_DIAL  0       /* turn on diagnostics to track when */
                            /* modem and xn_lcp_open execute   */

#define WIN_95_PPP 1    /* set if running against Windows 95 (used for */
                        /* PPP to set up IPCP negotiation which will   */
                        /* converge for Windows 95)                    */

#define UTILS   0               /* enable some useful utilities */

#define LCP_CLOSE_TMO 30    /* wait 30 seconds for prev close to finish */

/* ********************************************************************   */
/* EXTERNAL                                                               */

extern int KS_FAR interface_no;
extern int KS_FAR device_id;
extern int KS_FAR iface_type;
extern int KS_FAR minor_number;
extern BOOLEAN KS_FAR use_rarp;
extern BOOLEAN KS_FAR use_bootp;
extern BOOLEAN KS_FAR use_dhcp;
extern byte KS_FAR my_ip_address[4];
extern byte KS_FAR his_ip_address[4];
extern byte KS_FAR ip_gw_address[NUM_GW][4];
extern byte KS_FAR dns_ip_address[4];
extern char KS_FAR dns_same_interface[4];
extern byte KS_FAR ip_trap_address[4];
extern char KS_FAR dns_name[CFG_DNS_NAME_LEN];
extern byte KS_FAR ip_mask_address[4];
extern word KS_FAR ed_io_add;
extern int  KS_FAR ed_irq;
extern word KS_FAR ed_mem_add;
extern word KS_FAR mtu;         /* MTU: 0 defaults to what is specified */

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
extern int  KS_FAR comm_port;
extern int  KS_FAR baud_rate;
extern char KS_FAR handshake_type;  
#endif
#if (defined(INCLUDE_PPP) && DO_PPP)
extern int  KS_FAR ppp_open_type;       
extern char KS_FAR remote_ppp_user[20];
extern char KS_FAR remote_ppp_pwd[20];
extern char KS_FAR local_ppp_user[20];
extern char KS_FAR local_ppp_pwd[20];
extern int  KS_FAR want_compression; 
#endif
#if (INCLUDE_MODEM)
extern char KS_FAR *phone_number;
extern char KS_FAR *user;
extern char KS_FAR *pass;
#endif      /* INCLUDE_MODEM */
extern int KS_FAR rs232_mode;

extern int KS_FAR tot_iface_tasks;
#if (INCLUDE_DNS)
extern dword KS_FAR server_ip_table[CFG_MAX_DNS_SRV]; /* name servers */
#endif
extern int test_fast_retrans;   /* tbd */
#if (DISPLAY_OPEN)
extern EDEVTABLE KS_FAR *devices_ptr;
#endif

/* ********************************************************************   */
/* GLOBAL DATA                                                            */
/* ********************************************************************   */
/* flags used for !SPAWN_FTP for keeping track if ftp server daemon       */
/* has been initialized; this method of testing is done by                */
/* process_special_key() when typing 't','f'                              */
BOOLEAN ftp_daemon_started = FALSE;
BOOLEAN web_daemon_started = FALSE;
BOOLEAN telnet_daemon_started = FALSE;

word KS_FAR lcp_open_tmo;
int KS_FAR which_demo_running;
int KS_FAR machine = 1;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
#define ATTACH_SIZE (CFG_ETHERSIZE*2+1)
char KS_FAR attach_buffer[ATTACH_SIZE];
/*#define CIRCULAR_OUT_SIZE (CFG_ETHERSIZE*3+1)   */
#define CIRCULAR_OUT_SIZE 0
#if (CIRCULAR_OUT_SIZE)
    char KS_FAR circ_out_buffer[CIRCULAR_OUT_SIZE];
#endif
#endif
#if (INCLUDE_LOOP && (CFG_NIFACES > 1))
int KS_FAR loop_iface = -1;
#endif

#if (INCLUDE_MODEM && TEST_SCRIPT)
    struct al_command script1[] =
    { 
        {AL_PRINT, "AL: Logging in . . .",     0},
        {AL_SEND,  "ATM1L1\r\n",               0},
        {AL_WAIT,  "OK",                       5},
        {AL_BRKERR,"error1",                   0},
        {AL_SEND,  "ATDT9526100\r\n",          0},
        {AL_WAIT,  "ogin:",                   45},
        {AL_BRKERR,"error2",                   0},
        {AL_SEND,  "peter\r\n",                0},
        {AL_WAIT,  "ssword",                  10},
        {AL_BRKERR,"error3",                   0},
        {AL_SEND,  "password\r\n",             0},
        {AL_END,   "",                         0},
        {AL_LABEL, "error1",                   0},
        {AL_PRINT, "AL: Modem not responding", 0},
        {AL_END,   "",                         0},
        {AL_LABEL, "error2",                   0},
        {AL_PRINT, "AL: Login failed.\r\n",    0},
        {AL_END,   "",                         0},
        {AL_LABEL, "error3",                   0},
        {AL_PRINT, "AL: No passwd prompt",     0}
    };
#endif  /* INCLUDE_MODEM && TEST_SCRIPT */

#if (INCLUDE_MODEM && NT_WIN95_SCRIPT)
/* NT will logon to RTIP   */
struct al_command KS_FAR script_nt_rcv_login[] = 
{
    {AL_WAIT,       "CLIENT",           RTIP_INF},
    {AL_BRKERR,     "error1",                  0},
    {AL_SEND,       "CLIENTSERVER",            0}, 
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: CLIENT not received", 0},
    {AL_END,        "",                        0}
};

/* RTIP will logon to NT   */
struct al_command KS_FAR script_nt_snd_login[] = 
{
    {AL_SEND,       "CLIENT",                  0}, 
    {AL_WAIT,       "CLIENTSERVER",           20},
    {AL_BRKERR,     "error1",                  0},
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: CLIENTSERVER not received", 0},
    {AL_END,        "",                        0}
};

/* WIN 95 will logon to RTIP   */
struct al_command KS_FAR script_win95_rcv_login[] = 
{
    {AL_WAIT,       "CLIENT",           RTIP_INF},
    {AL_BRKERR,     "error1",                  0},
    {AL_SEND,       "SERVER",                  0}, 
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: CLIENT not received", 0},
    {AL_END,        "",                        0}
};

/* RTIP will logon to WIN 95   */
struct al_command KS_FAR script_win95_snd_login[] = 
{
    {AL_SEND,       "CLIENT",                  0}, 
    {AL_WAIT,       "SERVER",                  20},
    {AL_BRKERR,     "error1",                  0},
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: CLIENTSERVER not received", 0},
    {AL_END,        "",                        0}
};
#endif  /* INCLUDE_MODEM && NT_WIN95_SCRIPT */

#if (defined(INCLUDE_DHCP_CLI))
struct DHCP_session KS_FAR session;
#endif

BOOLEAN KS_FAR entry_assigned[CFG_NIFACES];
BOOLEAN KS_FAR setup_init = FALSE;
int KS_FAR iface_distinct[CFG_NIFACES];
BOOLEAN KS_FAR ppp_is_open[CFG_COMM_NUM];   /* tracks whether PPP has been opened */
                                        /* on the comm port   */
BOOLEAN KS_FAR interface_is_open[CFG_NIFACES];  
                /* tracks whether interface has been opened to avoid   */
                /* redialing                                           */

/* ********************************************************************   */
#if (DEMO_MF_BUILD)
#include "mfapi.h"

/* Create a static MFBLOCK structure that we will hand to mf_build()   */
MFBLOCK vmfblock;
/* Import the address of the video buffer   */
extern PFBYTE pvideo;
#endif

/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */
BOOLEAN app_set_ip_one(int iface_task);
BOOLEAN ppp_open_one(int iface_task);
BOOLEAN ppp_do_open_one(int iface_task);
#if (SPAWN_PPP_TASK)
void ppp_main(void);
#endif
void raw_mode_send(int iface_task);
void modem_screen(void);
void finish_modem_screen(void);
#if (defined(INCLUDE_NFS_SRV) && DEBUG_NFS_LISTS) 
void display_handles(int is_dir);
#endif

#if (INCLUDE_DNS)
/* ********************************************************************   */
/* DNS ROUTINES                                                           */
/* ********************************************************************   */
BOOLEAN resolve_dns(int i)
{
byte ip_addr[4];

    ARGSUSED_INT(i);
    
    if (do_resolve_dns(dns_name, ip_addr))
    {
        tc_mv4(his_ip_address, ip_addr, IP_ALEN);
        return(TRUE);
    }
    return(FALSE);
}

BOOLEAN do_resolve_dns(PFCHAR dnsName, PFBYTE ip_addr)
{
dword srv_list[CFG_MAX_DNS_SRV];
PFHOSTENT hostresult;
dword ipaddr;

    /* if DNS address and a DNS address is not already set up   */
    /* (possibly by PPP) then set up the DNS server             */
    if (!tc_cmp4(dns_ip_address, ip_ffaddr, 4) &&
        tc_cmp4(ip_nulladdr, (PFBYTE)&(server_ip_table[0]), IP_ALEN) )
    {
        SETIPADDR( (PFBYTE) &ipaddr, dns_ip_address[0],
                    dns_ip_address[1], dns_ip_address[2],
                    dns_ip_address[3] )

        srv_list[0] = ipaddr;
        if (xn_set_server_list(srv_list, 1) != 0)
        {
            tm_puts("xn_set_server_list failed");
        }
    }

    /* if a DNS name was entered, find the associated IP address   */
    if (dnsName[0] != '\0') 
    {
        hostresult = gethostbyname(dnsName);
        if (!hostresult)
            return(FALSE);
        else
        {
            tc_mv4(ip_addr, (PFBYTE)&(hostresult->ip_addr.s_un.s_un_b.s_b1), 
                   IP_ALEN);
            return(TRUE);
        }
    }
    return(TRUE);
}

#endif      /* INCLUDE_DNS */

/* ********************************************************************   */
/* NETWORK OPEN ROUTINES                                                  */
/* ********************************************************************   */
#if (INCLUDE_MODEM)
BOOLEAN process_modem(int iface_task)
{
PIFACE pi;
BOOLEAN ret_val;

    ret_val = TRUE;

    if (rs232_mode == RAW_MODE)
    {
#if (INCLUDE_MODEM)
        pi = tc_ino2_iface(interface_no, 
                            DONT_SET_ERRNO);
        if (pi)
            rs232_raw_mode(pi, TRUE);
        else
        {
            DEBUG_ERROR("process_modem: interface not open", 
                NOVAR, 0, 0);
        }
        raw_mode_send(iface_task);
#endif
    }
    else if (rs232_mode == DIAL_MODE)
    {
#if (DEBUG_DIAL)
        DEBUG_ERROR("call xn_autologin", NOVAR, 0, 0);
#endif
        modem_screen();
#if (TEST_MODEM)
        if (xn_autologin(interface_no, "AT&D0&R1&H0&I0L0M1X1",
#else
        if (xn_autologin(interface_no, "AT&D0&R1&H0&I0L0M1",
#endif
                            phone_number,
                            user, 
                            pass,
                            "\r\n") < 0)
        {
            tm_puts("Auto Login Failed");
            ret_val = FALSE;
        }
#if (DEBUG_DIAL)
        DEBUG_ERROR("xn_autologin done", NOVAR, 0, 0);
#endif
    }
    else if (rs232_mode == ANSWER_MODE)
    {
        modem_screen();
#if (TEST_MODEM)
        if (xn_autoanswer(interface_no, "AT&D0&R1&H0&I0L0M1S0=2X1", RTIP_INF, "\r\n") < 0)
#else
        if (xn_autoanswer(interface_no, "AT&D0&R1&H0&I0L0M1S0=2", RTIP_INF, "\r\n") < 0)
#endif
        {
            DEBUG_ERROR("Auto Answer Failed", NOVAR, 0, 0);
            ret_val = FALSE;
        }
    }
#if (TEST_SCRIPT)
    else if (rs232_mode == SCRIPT_MODE)
    {
        modem_screen();
        if (xn_scriptlogin(iface_task, script1, 20, "\r\n") < 0)
        {
            tm_puts("Script Dial Failed");
            ret_val = FALSE;
        }
    }
#endif      /* TEST_SCRIPT */
#if (NT_WIN95_SCRIPT)
    else if (rs232_mode == ACCEPT_NT_MODE)
    {
        modem_screen();
        if (xn_scriptlogin(iface_task, script_nt_rcv_login, 7, "\r") < 0)
        {
            tm_puts("Script Dial Failed");
            ret_val = FALSE;
        }
    }
    else if (rs232_mode == CONNECT_NT_MODE)
    {
        modem_screen();
        if (xn_scriptlogin(iface_task, script_nt_snd_login, 7, "\r") < 0)
        {
            tm_puts("Script Dial Failed");
            ret_val = FALSE;
        }
    }
    else if (rs232_mode == ACCEPT_WIN95_MODE)
    {
        modem_screen();
        if (xn_scriptlogin(iface_task, script_win95_rcv_login, 7, "\r") < 0)
        {
            tm_puts("Script Dial Failed");
            ret_val = FALSE;
        }
    }
    else if (rs232_mode == CONNECT_WIN95_MODE)
    {
        modem_screen();
        if (xn_scriptlogin(iface_task, script_win95_snd_login, 7, "\r") < 0)
        {
            tm_puts("Script Dial Failed");
            ret_val = FALSE;
        }
    }
#endif      /* NT_WIN95_SCRIPT */
    finish_modem_screen();
    return(ret_val);
}
#endif      /* INCLUDE_MODEM */

/* RTIP initialization routine    */
void  app_interface_open(void)                             /* __fn__ */
{
int i;
int num_iface_task;
int num_parms;

    for (i=0; i < CFG_COMM_NUM; i++)
        ppp_is_open[i] = FALSE;
    for (i=0; i < CFG_NIFACES; i++)
        interface_is_open[i] = FALSE;

    get_num_iface(&num_iface_task, &num_parms);

    /* open all the interfaces;                                         */
    /* NOTE: if num_parms is 2, task 0 interface = task 1 interface and */
    /*       task 2 interface = task 3 interface, therefore, open only  */
    /*       0 and 2                                                    */
    for (i=0; i < num_iface_task; i++)
    {
        /* open interface, open PPP, set IP   */
        if (!app_interface_one(i))
            aos_exit();

        /* TCDEMO only allowed 1, 2 or 4   */
        if (which_demo_running == TCDEMO_DEMO)
        {
            if (num_parms == 2)
                i++;
        }
    }

#if (INCLUDE_DNS)
    /* if there is a DNS Server, open the interface associated with it   */
    if (!tc_cmp4(dns_ip_address, ip_ffaddr, 4)) 
    {
        if (tc_strcmp(dns_same_interface, "YES"))
        {
            if (!app_open_one(4))
                aos_exit();

            /* for PPP interface, open the PPP connection   */
#if (defined(INCLUDE_PPP) && DO_PPP)
            if (device_id == PPP_DEVICE)
            {
                ppp_open_one(4);
            }
#endif

            app_set_ip_one(4);
        }

        for (i=0; i < num_iface_task; i++)
        {
            if (!tc_cmp4(dns_ip_address, ip_ffaddr, 4)) 
            {
                if (!resolve_dns(i))
                {
                    tm_puts("gethostbyname() Failed");
                }
            }
        }       /* end of loop thru tasks */

    }           /* end of if DNS */
#endif
#if (INCLUDE_LOOP && (CFG_NIFACES > 1))
    /* open loopback if not already open   */
    if ( (which_demo_running == CLISRV_DEMO) &&
         (device_id != LOOP_DEVICE) )
    {
        if ((loop_iface = xn_interface_open(LOOP_DEVICE, MINOR_0)) >= 0)
        {
            if (xn_set_ip(loop_iface, my_ip_address, ip_ffaddr))
            {
                DEBUG_ERROR("xn_set_ip of LOOP_DEVICE failed", NOVAR, 0, 0);
            }
        }
        else
        {
            DEBUG_ERROR("open of LOOP_DEVICE failed", NOVAR, 0, 0);
        }
    }
#endif
}

BOOLEAN app_interface_one(int iface_task)                       /*__fn__*/
{
#if (DISPLAY_OPEN)
int    i;
char   io_buf[10];
#endif

#if (DISPLAY_OPEN)
    i = tc_find_device_minor(device_id, 
                             minor_number);
    if (i >= 0)
    {
        tc_strcpy(io_buf, "MINOR_");
        tc_itoa(devices_ptr[i].minor_number, io_buf+tc_strlen(io_buf), 10);
        DEBUG_ERROR("OPENING INTERFACE: ", STR2, 
            devices_ptr[i].device_name, io_buf);
    }
#endif

    if (!app_open_one(iface_task))
        return(FALSE);

    /* for PPP interface, open the PPP connection   */
#if (defined(INCLUDE_PPP) && DO_PPP)
    if (device_id == PPP_DEVICE)
    {
        if (!ppp_open_one(iface_task))
            return(FALSE);
    }
#endif

    if (!app_set_ip_one(iface_task))
        return(FALSE);

    return(TRUE);
}

BOOLEAN app_open_one(int iface_task)                        /*__fn__*/
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
    /* Open the interface   */
    if ( (device_id == SLIP_DEVICE) || 
         (device_id == CSLIP_DEVICE) ||
         (device_id == PPP_DEVICE) )
    {
        /* if not a gw, attach to his_ip_address   */
        if (tc_cmp4(&(ip_gw_address[0][0]), ip_ffaddr, 4)) 
        {
            interface_no = 
                xn_attach(device_id,
                          minor_number,
                          his_ip_address, 
                          comm_port, 
                          baud_rate, 
                          handshake_type,
                          (PFBYTE)attach_buffer, ATTACH_SIZE,
#if (CIRCULAR_OUT_SIZE)
                          (PFBYTE)circ_out_buffer, CIRCULAR_OUT_SIZE);
#else
                          (PFBYTE)0, 0);
#endif
            if (interface_no == -1)
            {
                tm_puts("Interface Attach Failed");
                return(FALSE);
            }
        }

        /* if a gw, attach to ip_gw_address                            */
        /* NOTE: in this case, his_ip_address is the remote IP address */
        else
        {
            interface_no = 
                xn_attach(device_id,
                          minor_number,
                          &(ip_gw_address[0][0]), 
                          comm_port, 
                          baud_rate, 
                          handshake_type,
                          (PFBYTE)attach_buffer, ATTACH_SIZE,
#if (CIRCULAR_OUT_SIZE)
                          (PFBYTE)circ_out_buffer, CIRCULAR_OUT_SIZE);
#else
                          (PFBYTE)0, 0);
#endif
            if (interface_no == -1)
            {
                tm_puts("Interface Attach Failed");
                return(FALSE);
            }
        }

        /* perform DIAL/RAW/ANSWER modes; should be for rs232 interfaces   */
        /* only                                                            */
        /* NOTE: avoids redialing if interface already open                */
        if (!interface_is_open[interface_no])
        {
#if (INCLUDE_MODEM)
            if ( (device_id == SLIP_DEVICE) || 
                 (device_id == CSLIP_DEVICE) )
            {
                if (!process_modem(iface_task))
                {
                    rs232_mode = NO_MODE;  /* make sure tcd_error does */
                                                            /* not try hangup   */
                    return(FALSE);
                }
            }
#endif
        }       /* end of if interface is already opened */
    }
    else
#endif
    {
        if ( (iface_type == ETHER_IFACE) &&
             (device_id != PKT_DEVICE) )
        {
            /* set global values for ED and SMC91Cx drivers etc   */
            ed_io_address = ed_io_add;
            ed_mem_address = ed_mem_add;
            ed_irq_val = ed_irq;
        }

        interface_no = 
            xn_interface_open(device_id,
                              minor_number);
        if (interface_no == -1)
        {
            tm_puts("Interface Open Failed");
            return(FALSE);
        }

        if (mtu != 0)
        {
            xn_interface_opt(interface_no, IO_MTU,
                             (PFCHAR)&(mtu), sizeof(int));
        }
    }
#if (CONSOLE_DEVICE==CONDEV_TELNET)
    /* Tell the console device that the stack is running   */
    tm_stack_is_up();
#endif

    return(TRUE);
}

BOOLEAN app_set_ip_one(int iface_task)                      /*__fn__*/
{
IFACE_INFO interface_info;
#if (defined(INCLUDE_DHCP_CLI))
struct DHCP_conf reg_conf;
#endif
int i;

    ARGSUSED_INT(iface_task);
    
    /* Set the IP address                               */
    /* NOTE: regression test will not set rarp or bootp */
    if (use_rarp)
    {
#if (INCLUDE_RARP)
            SHOW_STATUS("RARP: Determining IP address");
            if (xn_rarp(interface_no))
            {
                tm_puts("Rarp Failed");
            }
#endif
    }
    else if (use_bootp)
    {
#if (INCLUDE_BOOTP)
            SHOW_STATUS("BOOTP: Determining IP address");
            if (xn_bootp(interface_no))
            {
                tm_puts("Bootp Failed");
            }
#endif
    }
    else if (use_dhcp)
    {
#if (defined(INCLUDE_DHCP_CLI))
            SHOW_STATUS("DHCP: Determining IP address");
            xn_init_dhcp_conf(&reg_conf);
            if (xn_dhcp(interface_no, &session, &reg_conf))
            {
                tm_puts("DHCP Failed");
            }
#endif
    }

    else if (device_id != PPP_DEVICE)
    {
        if (xn_set_ip(interface_no, 
                      my_ip_address, 
                      ip_mask_address))
        {
            tm_puts("app_set_ip_one: xn_set_ip Failed");
            return(FALSE);
        }
    }

    if (device_id != PPP_DEVICE)
    {
        for (i=0; i<NUM_GW; i++)
        {
            if (!tc_cmp4(&(ip_gw_address[i][0]), ip_ffaddr, 4)) 
            {
#if (ROUTER_DEFAULT)
                /* add gateway to routing table as default gateway    */
                if (xn_rt_add(RT_DEFAULT,       /* default */
                              ip_ffaddr,        /* All f's for mask. Not used for default */
                              &(ip_gw_address[i][0]),  
                              RT_USEIFACEMETRIC, 
                              interface_no, RT_INF))
                {
                    tm_puts("xn_rt_add Failed");
                }
#endif
            }
        }           /* end of for loop */
    }

    /* for PPP automatically add default gateway   */
    if (device_id == PPP_DEVICE)
    {
        /* for PPP, add remote address as default gateway   */
        if (xn_rt_add(RT_DEFAULT,       /* default */
                      ip_ffaddr,        /* All f's for mask. Not used for default */
                      his_ip_address,  /* Addr of the gateway */
                      RT_USEIFACEMETRIC,       
                      interface_no, RT_INF))
        {
            tm_puts("xn_rt_add Failed");
        }
    }

    /* let app know IP addr incase RARP or BOOTP was called   */
    if (use_rarp || use_bootp ||
        use_dhcp)
    {
        if (xn_interface_info(interface_no, 
                              (PIFACE_INFO)&interface_info))
        {
            tm_puts("xn_interface_info Failed");
        }

        tc_movebytes(my_ip_address, 
                     interface_info.my_ip_address, 4);
    }

    /* save fact that interface is open to avoid redialing;            */
    /* NOTE: still could reopen an interface but that is not a problem */
    interface_is_open[interface_no] = TRUE;

    return(TRUE);
}

/* RTIP interface close routine    */
void  app_interface_close(void)                             /* __fn__ */
{
int i;
int num_iface_task;
int num_parms;

#if (defined(INCLUDE_DHCP_CLI))
    /* release the DHCP address   */
    if (use_dhcp)
        xn_dhcp_release(&session);
#endif

    get_num_iface(&num_iface_task, &num_parms);

#if (INCLUDE_MODEM)
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
    if ( (rs232_mode == RAW_MODE) || (rs232_mode == DIAL_MODE) ||
         (rs232_mode == ANSWER_MODE) || (rs232_mode == SCRIPT_MODE) )
    {
        if (xn_hangup(interface_no, "\r\n"))
        {
            DEBUG_ERROR("app_interface_closed: xn_hangup failed", NOVAR, 0, 0);
        }
    }
#endif
#endif

    /* close all the interfaces;                                            */
    /* NOTE: if num_parms is 2 open task 0 interface = task 1 interface and */
    /*       task 2 interface = task 3 interface, therefore, open only      */
    /*       0 and 2                                                        */
    for (i=0; i < num_iface_task; i++)
    {
        xn_interface_close(interface_no);
        /* TCDEMO only allowed 1, 2 or 4   */
        if (which_demo_running == TCDEMO_DEMO)
        {
            if (num_parms == 2)
                i++;
        }
    }

#if (INCLUDE_LOOP && (CFG_NIFACES > 1))
    /* open loopback if not already open   */
    if (loop_iface != -1)
        xn_interface_close(loop_iface);
#endif
}

#if (defined(INCLUDE_PPP) && DO_PPP)
BOOLEAN ppp_open_one(int iface_task)        /*__fn__*/
{
#if (SPAWN_PPP_TASK)
    /* spawn an PPP server task   */
    if (!os_spawn_task(TASKCLASS_DEMO_APPTASK,ppp_main, 
                       (PFVOID)(long)iface_task,0,0,0))
    {
        tm_puts("spawn of PPP task failed");
        return(FALSE);
    }
#else
#if (INCLUDE_MODEM)
    if (process_modem(iface_task))
    {
        if (!ppp_do_open_one(iface_task))
            return(FALSE);
    }
    else
    {
        tm_puts("process_modem failed");
    }
#endif

    if (!ppp_do_open_one(iface_task))
        return(FALSE);
#endif
    return(TRUE);
}

#if (SPAWN_PPP_TASK)
#define NUM_MODEM_TRIES 10
void ppp_main(void)
{
int iface_task;
PSYSTEM_USER puser;
int i;

    puser = get_system_user();
    iface_task = (int)(long)puser->udata0;  /* get parameter from os_spawn_task */
    for (;;)
    {   
#if (DEBUG_DIAL)
        DEBUG_ERROR("call modem stuff again", NOVAR, 0, 0);
#endif
        for (i=0; i<NUM_MODEM_TRIES; i++)
        {
            ks_sleep(ks_ticks_p_sec()*2);
            if (process_modem(iface_task))
            {
#if (DEBUG_DIAL)
                DEBUG_ERROR("modem stuff worked", NOVAR, 0, 0);
#endif
                break;
            }
#if (DEBUG_DIAL)
            DEBUG_ERROR("modem stuff failed", NOVAR, 0, 0);
#endif
        }
        if (i == NUM_MODEM_TRIES)
        {
            DEBUG_ERROR("MODEM FAILED: give up", NOVAR, 0, 0);
            return;
        }

        if (ppp_do_open_one(iface_task))        
        {
            /* wait for the PPP connection to go down via terminate   */
            /* request from remote or from modem drop                 */
#if (DEBUG_DIAL)
            DEBUG_ERROR("call xn_ppp_wait_down", NOVAR, 0, 0);
#endif

            xn_ppp_wait_down(interface_no, KS_INF);

#if (DEBUG_DIAL)
            DEBUG_ERROR("returned xn_ppp_wait_down", NOVAR, 0, 0);
#endif

            /* perform a down event (in case modem drop)   */
            xn_ppp_down(interface_no);

            xn_hangup(interface_no, "\r\n");

            /* let ppp_do_open_one know that it can try to connect again   */
            ppp_is_open[comm_port] = FALSE;
        }
    }
}
#endif

BOOLEAN ppp_do_open_one(int iface_task)     /*__fn__*/
{
IFACE_INFO pi_info;
#if (SUPPORTS_CONSOLE_OUT)
char display_buffer[40];
#endif
int option_value;

    /* only do one PPP OPEN on comm port   */
    if (ppp_is_open[comm_port])
        return(TRUE);

    /* set local IP address; might be changed by xn_lcp_open()   */
    if (xn_set_ip(interface_no, my_ip_address, ip_mask_address))
    {
        tm_puts("ppp_open_one: xn_set_ip Failed");
        return(FALSE);
    }

    ppp_is_open[comm_port] = TRUE; 

    /* set options back to default for async link   */
    xn_ppp_init(interface_no, TRUE);   

    if (xn_lcp_want_mru(interface_no, LOCAL_HOST, 1500, TRUE))
    {
        DEBUG_ERROR("xn_lcp_want_mru failed", NOVAR, 0, 0);
        return(FALSE);
    }

    /* detect loop-back links with magic number option   */
    /* NOTE: seeds are arbitrary numbers                 */
    if (xn_lcp_want_magic(interface_no, 345, 1554))
    {
        DEBUG_ERROR("xn_lcp_want_magic failed", NOVAR, 0, 0);
        return(FALSE);
    }

#if (1)
    /* request Address-and-Control-Field-Compression   */
    if (xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_ACFC, TRUE))
    {
        DEBUG_ERROR("xn_lcp_want_option: LCP_ACFC failed", NOVAR, 0, 0);
        return(FALSE);
    }

    /* request Address-and-Control-Field-Compression   */
    if (xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_PFC, TRUE))
    {
        DEBUG_ERROR("xn_lcp_want_option: LCP_PFC failed", NOVAR, 0, 0);
        return(FALSE);
    }
#endif

    /* probably no need to map control characters on input;   */
    /* will be dropped if rejected by remote host;            */
    /* we will still accept any char remote wants to escape   */
    if (xn_lcp_want_accm(interface_no, LOCAL_HOST, 0))
    {
        DEBUG_ERROR("xn_lcp_want_accm failed", NOVAR, 0, 0);
        return(FALSE);
    }

    /* no need to map control characters on send;           */
    /* we will still accept any char remote wants to escape */
    if (xn_lcp_want_accm(interface_no, REMOTE_HOST, 0))
    {
        DEBUG_ERROR("xn_lcp_want_accm failed", NOVAR, 0, 0);
        return(FALSE);
    }

    /* set up PAP info   */
    if (tc_strlen(local_ppp_user) > 0)
    {
        /* add account   */
        xn_pap_add_user(local_ppp_user, 
                        local_ppp_pwd);
        xn_lcp_want_pap(interface_no, LOCAL_HOST);
    }
    
    if (tc_strlen(remote_ppp_user) > 0)
    {
        xn_lcp_want_pap(interface_no, REMOTE_HOST);

        /* set info used to log onto remote   */
        xn_pap_user(interface_no, 
                    remote_ppp_user, 
                    remote_ppp_pwd);
    }

#if defined(WANT_CHAP)
{
char secret[10] = {'s','a','r','a','h'};
    if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
        tm_puts("xn_lcp_want_chap failed");
    if (xn_chap_machine_name("chapppp"))
        tm_puts("xn_chap_machine_name failed");
    if (xn_chap_add_secret("chapppp", (PFBYTE)secret, 5))
        tm_puts("xn_chap_add_secret failed");
}
#endif

    /* ******                  */
    /* set up IPCP info        */
    /* set what to send in REQ */
#if (1)
    xn_ipcp_want_address(interface_no, LOCAL_HOST, 
                         my_ip_address, TRUE);
#else
    xn_ipcp_want_address(interface_no, LOCAL_HOST, 
                         ip_nulladdr, TRUE);
#endif

    /* set what to pass back in a NAK (i.e. if otherside sends req    */
    /* with 0's or any other address that does not match              */
    /* his_ip_address) etc                                            */
    /* NOTE: if use his_ip_address, and will work for                 */
    /*       case otherside sends 0s for his ip address; if remote    */
    /*       side sends a different address we will accept it since   */
    /*       negotiable parmeter is TRUE                              */
    /*       if use 0s then we will use what the otherside says he is */
#if (WIN_95_PPP)
    xn_ipcp_want_address(interface_no, REMOTE_HOST, 
                         his_ip_address, TRUE);
#else
    xn_ipcp_want_address(interface_no, REMOTE_HOST, 
                         ip_nulladdr, TRUE);
#endif

#if (INCLUDE_PPP_DNS)
    /* set what to send in REQ - i.e request DNS address from otherside   */
    if (which_demo_running == CLISRV_DEMO)
    {
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
                ip_nulladdr, (PFCBYTE)0, TRUE);
    }
#endif

    if (want_compression == 0) /* YES */
    {
        /* request VanJacobian Compression   */
        if (xn_ipcp_want_compress(interface_no, LOCAL_HOST, 16))
        {
            tm_puts("xn_ipcp_want_compress failed");
            return(FALSE);
        }

        /* accept compression request from remote side   */
        if (xn_ipcp_set_option(interface_no, REMOTE_HOST, 
            IPCP_COMPRESS, TRUE))
        {
            tm_puts("xn_ipcp_set_option - compress failed");
            return(FALSE);
        }
    }

    if ( xn_ipcp_open(interface_no) )
    {
        tm_puts("xn_ipcp_open Failed");
        return(FALSE);
    }

    /* ******                                                         */
    /* LCP OPEN (which will open PAP and IPCP also) - NOTE: this call */
    /* will block until the connection has been established           */
    /* NOTE: do not call tcd_error else the task will stop and none   */
    /*       of the other tasks will be started                       */
    DEBUG_LOG("call xn_lcp_open", LEVEL_2, NOVAR, 0, 0);
#if (DEBUG_DIAL)
    DEBUG_ERROR("call xn_lcp_open", NOVAR, 0, 0);
#endif
    if ( xn_lcp_open(interface_no, 
                     ppp_open_type, 
                     LCP_CLOSE_TMO, lcp_open_tmo) )
    {
        tm_puts("xn_lcp_open Failed");
        return(FALSE);
    }
#if (DEBUG_DIAL)
    DEBUG_ERROR("xn_lcp_open succeeded", NOVAR, 0, 0);
#endif
    DEBUG_LOG("xn_lcp_open succeeded", LEVEL_2, NOVAR, 0, 0);

    /* ******                                                           */
    /* PPP negotiation might has changed ip addresses, so get interface */
    /* information so app knows it                                      */
    /* NOTE: PPP will do a xn_set_ip() if either address changes        */
    if (xn_interface_info(interface_no, 
                          (PIFACE_INFO)&pi_info) == 0)
    {
        tc_mv4(my_ip_address, pi_info.my_ip_address, 4);
        tc_mv4(his_ip_address, pi_info.his_ip_address, 4);
        option_value = (pi_info.remote_mtu - TCP_TLEN_BYTES) * 4;    
        if (xn_interface_opt(interface_no, IO_OUTPUT_WINDOW,
                             (PFCHAR)&option_value, sizeof(int)) < 0)
        {
            tm_puts("ppp_do_open_one: xn_interface_opt failed");
        }

        if (iface_task == 4)        /* if DNS */
            tc_mv4(dns_ip_address, pi_info.his_ip_address, 4);
        DEBUG_ERROR("MY IP ", IPADDR, my_ip_address, 0);
        DEBUG_ERROR("HIS IP ", IPADDR, his_ip_address, 0);
/*DEBUG_ERROR("remote MTU = ", EBS_INT1, pi_info.remote_mtu, 0);   */
    }
    else
    {
        tm_puts("ppp_do_open_one: xn_interface_info failed");
    }
    if (iface_task == 4)        /* if DNS */
    {
        DEBUG_ERROR("DNS IP = ", IPADDR, dns_ip_address, 0);
    }

    /* For FTP, let user know the remote IP address for CONNECT command   */
    /* NOTE: IPCP negotiation can change remote user (see above)          */
#if (SUPPORTS_CONSOLE_OUT)
#if (!defined(TCDEMO))
    tc_strcpy(display_buffer, "REMOTE IP ADDRESS = ");
    ip_bin_to_str(display_buffer+tc_strlen(display_buffer),
                    his_ip_address);
    tm_puts(display_buffer);
#endif
#endif
    return(TRUE);
}
#endif  /* INCLUDE_PPP && DO_PPP */


#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
#if (INCLUDE_MODEM)
/* ********************************************************************   */
/* RAW MODE SEND                                                          */
/* ********************************************************************   */

void raw_mode_send(int iface_task)
{
char buf[3];    /* use a string to use tm_cputs */
PIFACE pi;
int nout;

    ARGSUSED_INT(iface_task);
    
    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("raw_mode_send: interface is not open", NOVAR, 0, 0);
        return;
    }

#if defined(INCLUDE_VT100)
    tm_cls();
    tm_gotoxy(1,tm_get_height());
#endif
    tm_cputs("RAW MODE: enter ESC to exit raw mode");
    for (;;)
    {
        nout = 0;

        /* block waiting for character   */
        buf[nout++] = (char)tm_getch();
        buf[1] = '\0';

        /* process the input character   */
        if (buf[0] == DEMO_ASCII_ESC)
        {
            tm_putc('\n');
#if defined(INCLUDE_VT100)
            tm_cls();
#endif
            rs232_raw_mode(pi, FALSE);
            return;
        }
        /* on UNIX ENTER = LF (\n); on DOS ENTER = CRLF (\r\n); so for simplicity   */
        /* when CR is entered we send CRLF (i.e. UNIX will get an extra             */
        /* LF)                                                                      */
        if (buf[0] != DEMO_ASCII_LF)
        {
            /* MODEM will echo, therefore, not needed;    */
            /* tbd it is needed if not sending to a modem */
            /* tm_cputs(buf);                             */

            if (buf[0] == DEMO_ASCII_CR)
            {
                buf[0] = DEMO_ASCII_CR;
                buf[1] = DEMO_ASCII_LF;
                nout = 2;
            }
            uart_send(pi->minor_number, (PFBYTE)buf, nout);
        }
    }               /* end of while forever loop */
}
#endif      /* INCLUDE_MODEM */
#endif      /* INCLUDE_SLIP || INCLUDE_CSLIP || INCLUDE_PPP */

void modem_screen(void)
{
#if (SUPPORTS_CONSOLE_OUT) 
#if defined(INCLUDE_VT100)
    tm_cls();
    tm_gotoxy(1,tm_get_height());
#endif
    switch (rs232_mode)
    {
    case RAW_MODE:
        tm_cputs("MODEM MODE");
        break;
    case DIAL_MODE:
        tm_cputs("DIALING");
        break;
    case ANSWER_MODE:
        tm_cputs("ANSWER MODE");
        break;
    case SCRIPT_MODE:
        tm_cputs("SCRIPT MODE");
        break;
    default:
        break;
    }
#endif  /* SUPPORTS_CONSOLE_OUT */
}

void finish_modem_screen(void)
{
#if (SUPPORTS_CONSOLE_OUT)
    tm_putc('\n');
#if defined(INCLUDE_VT100)
    tm_cls();
#endif
/*  in_screen_mode = FALSE;   */
#endif  /* SUPPORTS_CONSOLE_OUT */
}

/* ********************************************************************   */
/* UTILITIES CALLED FROM PROCESS_KEY                                      */
/* ********************************************************************   */

/* queries user then displays requested RTIP internal information   */
void display_table(void)
{
char io_buf[10];
PIFACE pi;
#if (INCLUDE_ROUTING_TABLE)
/* extern ROUTE KS_FAR rt_table[CFG_RTSIZE]; */  /* routing table */
extern POS_LIST root_rt_default;
PROUTE prt;
#endif
#if (INCLUDE_DNS)
extern struct hostentext KS_FAR host_cache[CFG_MAX_HC_ENT]; /* host cache */
#endif
int loop_cnt;
#if (defined(INCLUDE_DHCP_SRV))
extern struct dhcps_context _dhcps_ctx;
int n;
struct dhcps_context *ctx;
#endif
#if (INCLUDE_ARP)
int i;
#endif

    tm_puts("Enter Table to display");
    tm_puts("d) DCUs");
    tm_puts("p) TCP, UDP, PING ports");
    tm_puts("i) PPP traffic");
    tm_puts("r) Routing Table");
    tm_puts("h) DNS host cache");
    tm_puts("x) XMIT information");
#if (INCLUDE_ARP)
    tm_puts("a) ARP table");
#endif
#if (defined(INCLUDE_DHCP_SRV))
    tm_puts("l) DHCP lease information");
#endif
#if (defined(INCLUDE_BGET) && INCLUDE_DEBUG_MALLOC)
    tm_puts("m) MALLOC information");
#endif
#if (defined(INCLUDE_NFS_SRV) && DEBUG_NFS_LISTS) 
    tm_puts("n) NFS server mounts");
#endif
    promptstring("Enter choice:", io_buf);

    switch (io_buf[0])
    {
#if (INCLUDE_TRK_PKTS)
    case 'd':
        /* display track info   */
        track_packet_info(TRUE);
        break;
#endif

#if (INCLUDE_ARP)
    case 'a':
        for (i=0; i<CFG_ARPCLEN; i++)
        {
            DEBUG_ERROR("ARP CACHE", ARPC_ENTRY, i, 0);
        }
        break;
#endif

#if (!USE_DB_L0)
    case 'p':
        DEBUG_ERROR("TCP PORTS",  PORTS_TCP,  0, 0);
        DEBUG_ERROR("UDP PORTS",  PORTS_UDP,  0, 0);
/*      DEBUG_ERROR("RAW PORTS",  PORTS_RAW,  0, 0);   */
        DEBUG_ERROR("PING PORTS", PORTS_PING, 0, 0);
        break;
#endif

#if (defined(INCLUDE_PPP) && INCLUDE_TRK_PPP)
    case 'i':
        /* display track info   */
        display_track_ppp_info();
        break;
#endif

#if (INCLUDE_ROUTING_TABLE)
    case 'r':
        DEBUG_ERROR("ROUTING TABLE", RT, 0, 0);
        prt = (PROUTE)root_rt_default;
        while (prt)
        {
            DEBUG_ERROR("DEFAULT ROUTE (BEFORE): ", IPADDR, prt->rt_gw, 0);
            prt = (PROUTE)os_list_next_entry_off(root_rt_default,
                                                 (POS_LIST)prt, ROUTE_OFFSET);
        }
        break;
#endif

    case 'x':
        PI_FROM_OFF(pi, 0)
#if (INCLUDE_XMIT_QUE)
        DEBUG_ERROR("pi->xmit_done, ctrl.list_xmit = ", DINT2, 
            pi->xmit_done, pi->ctrl.list_xmit);
#else
        DEBUG_ERROR("pi->xmit_done, xmit_dcu = ", DINT2, 
            pi->xmit_done, pi->xmit_dcu);
#endif
        DEBUG_ERROR("pi->xmit_status, xmit_done_timer = ", DINT2, 
            pi->xmit_status, pi->xmit_done_timer);
        break;

#if (INCLUDE_DNS)
    case 'h':
        DEBUG_ERROR("DNS HOST CACHE", NOVAR, 0, 0);
        for (loop_cnt=0; loop_cnt < CFG_MAX_HC_ENT; loop_cnt++)
        {
            if (host_cache[loop_cnt].h_name[0] == '\0')
                continue;
            DEBUG_ERROR("NAME = ", STR1, host_cache[loop_cnt].h_name, 0);
            DEBUG_ERROR("ADDR = ", IPADDR, host_cache[loop_cnt].h_addr, 0);
            DEBUG_ERROR("TTL  = ", DINT1, host_cache[loop_cnt].h_ttl, 0);
        }
        break;
#endif
#if (defined(INCLUDE_DHCP_SRV))
    case 'l':
        DEBUG_ERROR("DNCP ACTIVE LEASES", NOVAR, 0, 0);
        ctx = &_dhcps_ctx;  /* context from servers.c */
        for (n=0; n < CFG_DHCPS_MAX_ACTIVE_LEASES; n++)
        {
            if (ctx->active_leases[n].lease_time)
            {
                DEBUG_ERROR("IP ADDRESS = ", IPADDR, 
                    ctx->active_leases[n].ip_addr, 0);
                DEBUG_ERROR("LEASE TIME = ", DINT1,  
                    ctx->active_leases[n].lease_time, 0);
                DEBUG_ERROR("CLIENT_ID  = ", PKT,    
                    ctx->active_leases[n].client_id, 16);   
            }
        }
#endif
#if (defined(INCLUDE_BGET) && INCLUDE_DEBUG_MALLOC)
    case 'm':
        display_bget();
#endif

#if (defined(INCLUDE_NFS_SRV) && DEBUG_NFS_LISTS) 
    case 'n':
        display_handles(1);
        display_handles(0);
#endif
    }       /* end of switch */
}

/* ********************************************************************   */
/* queries user then displays requested action; actions are various       */
/* RTIP tests such as sending a SNMP trap etc                             */
void perform_test(void)
{
char io_buf[10];

    /* **************************************************   */
    /* **************************************************   */
    tm_puts("Enter Test to run");
    tm_puts("t) Send SNMP TRAP");
#if (TEST_RESTART)
    tm_puts("r) RTIP restart");
#endif
#if (defined(INCLUDE_GRAT_ARP) && INCLUDE_ARP && TEST_GRAT_ARP)
    tm_puts("a) Send GRATUITOUS ARP");
#endif
    tm_puts("c) cycle gateway");
    tm_puts("m) test FAST RETRANSMIT");
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
#if (INCLUDE_MODEM)
    tm_puts("h) hangup the modem");
#endif
#endif
#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV && !SPAWN_FTP)
    tm_puts("f) spawn FTP");
#endif
#if (defined(INCLUDE_WEB) && !SPAWN_WEB)
    tm_puts("w) spawn WEB");
#endif
#if (defined(INCLUDE_TELNET_SRV) && !SPAWN_TELNET)
    tm_puts("n) spawn TELNET");
#endif
    tm_puts("k) kill FTP, WEB, TELNET daemon");
#if (INCLUDE_RIP)
    tm_puts("u) fake RIP response");
    tm_puts("b) Broadcast ROUTING TABLE (RIP)");
#endif
    tm_puts("x) Socket, Bind");
    tm_puts("y) Invalidate Sockets");

    /* **************************************************   */
    promptstring("Enter choice:", io_buf);

    /* **************************************************   */
    /* **************************************************   */
    switch (io_buf[0])
    {
#if (defined(INCLUDE_SNMP) && INCLUDE_TRAPS && DO_SNMP && defined(TEST_TRAP))
    /* **************************************************   */
    case 't':
        /* send a trap   */
        example_trap();
        break;
#endif

#if (TEST_RESTART)
    /* **************************************************   */
    case 'r':
        app_interface_close();
        xn_rtip_exit();

        xn_rtip_restart();
        DEBUG_ERROR("rtip restarted", NOVAR, 0, 0);

        /* Open the interface - i.e. do xn_interface_open or xn_attach          */
        /* depending upon the interface; possibly do xn_rarp or xn_bootp()      */
        /* then do xn_set_ip()                                                  */
        /* for PPP interface, open the PPP connection                           */
        /* NOTE: this should not be done until after app_init_parms() is called */
        app_interface_open();
        break;
#endif

#if (defined(INCLUDE_GRAT_ARP) && INCLUDE_ARP && TEST_GRAT_ARP)
    /* **************************************************   */
    case 'a':
        /* send a gratuitious arp   */
        xn_arp_send(interface_no);  
        pi = tc_locate_pi_by_ip((PFBYTE)my_ip_address);
        DEBUG_ERROR("my ip addr grat = ", IPADDR, pi->addr.my_ip_addr,0);
        DEBUG_ERROR("my hw addr grat = ", ETHERADDR, pi->addr.my_hw_addr,0);
        break;
#endif
#if (INCLUDE_ROUTING_TABLE)
    case 'c':
        xn_rt_cycle_gw();
        break;
#endif
    /* **************************************************   */
    case 'm':
        test_fast_retrans = 1;  /* tbd */
        break;

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
#if (INCLUDE_MODEM)
    /* **************************************************   */
    case 'h':
        if (xn_hangup(interface_no, "\r"))
        {
            DEBUG_ERROR("process_special_key: xn_hangup failed", NOVAR, 0, 0);
        }
        else
        {
            DEBUG_ERROR("hangup worked", NOVAR, 0, 0);
        }
        break;
#endif
#endif

#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV && !SPAWN_FTP)
    /* **************************************************   */
    case 'f':
        if (!ftp_daemon_started)
        {
            if (ftp_server_init() != 0)
            {
                DEBUG_ERROR("ftp_server_init failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("ftp server daemon started", NOVAR, 0, 0);
                ftp_daemon_started = TRUE;      /* will be reset if */
                                                /* daemon kill via 'k'   */
            }       
        }
        else
        {
            if (ftp_server_process_one() != 0)
            {
                DEBUG_ERROR("ftp_server_process_one failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("ftp server daemon processed one session", NOVAR, 0, 0);
            }       
        }
        break;
#endif

#if (defined(INCLUDE_WEB) && !SPAWN_WEB)
    /* **************************************************   */
    case 'w':
        if (!web_daemon_started)
        {
            if (http_server_init() != 0)
            {
                DEBUG_ERROR("http_server_init failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("http server daemon started", NOVAR, 0, 0);
                web_daemon_started = TRUE;      /* will be reset if */
                                                /* daemon kill via 'k'   */
            }       
        }
        else
        {
            if (http_server_process_one() != 0)
            {
                DEBUG_ERROR("http_server_process_one failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("http server daemon processed one session", NOVAR, 0, 0);
            }       
        }
        break;
#endif

#if (defined(INCLUDE_TELNET_SRV) && !SPAWN_TELNET)
    /* **************************************************   */
    case 'n':
        if (!telnet_daemon_started)
        {
            if (telnet_server_init() != 0)
            {
                DEBUG_ERROR("telnet_server_init failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("telnet server daemon started", NOVAR, 0, 0);
                telnet_daemon_started = TRUE;       /* will be reset if */
                                                /* daemon kill via 'k'   */
            }       
        }
        else
        {
            if (telnet_server_process_one() != 0)
            {
                DEBUG_ERROR("telnet_server_process_one failed", NOVAR, 0, 0);
            }
            else
            {
                DEBUG_ERROR("telnet server daemon processed one session", NOVAR, 0, 0);
            }       
        }
        break;
#endif

    /* **************************************************   */
    case 'k':
#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
            /* kill ftp server for SPAWN_FTP   */
            kill_ftp();

            /* kill ftp server for !SPAWN_FTP   */
            if (ftp_daemon_started)
            {
                ftp_daemon_started = FALSE;
                ftp_kill_server_daemon();
            }
#endif
#if (defined(INCLUDE_WEB))
            kill_web();

            /* kill web server for !SPAWN_WEB   */
            if (web_daemon_started)
            {
                web_daemon_started = FALSE;
                http_kill_server_daemon();
            }
#endif
#if (defined(INCLUDE_TELNET_SRV))
            kill_telnet();

            /* kill telnet server for !SPAWN_TELNET   */
            if (telnet_daemon_started)
            {
                telnet_daemon_started = FALSE;
                telnet_kill_server_daemon();
            }
#endif
        break;

#if (INCLUDE_RIP)
    /* **************************************************   */
    case 'u':
        do_fake_rip_response_test();
        break;

    /* **************************************************   */
    case 'b':
#if (INCLUDE_RIPV2)
        _rip_broadcast_rt_table(0,2);
#else
        _rip_broadcast_rt_table(0,1);
#endif
        break;
#endif      /* INCLUDE_RIP */

    /* **************************************************   */
    case 'x':
    {   
    int socket_no;
    struct sockaddr_in sin;
    byte ip_addr[IP_ALEN];
    byte io_buf2[30];
    int type;
    int port_no;

        type = 1;
        request_int("Enter socket type (SOCK_STREAM=1,SOCK_DGRAM=2): ", &type);
        request_int("Enter port number: ", &port_no);

        if ( (socket_no = socket(AF_INET, type, 0)) < 0 ) 
        {
            tm_puts("Can\'t Allocate Socket");
            break;
        }

        do
        {
            ip_bin_to_str((PFCHAR)io_buf2, his_ip_address);
            promptedit("Enter local IP address: ", (PFCHAR)io_buf2);
        } while (!ip_str_to_bin(ip_addr, (PFCHAR)io_buf2));

        sin.sin_family = AF_INET;
        tc_mv4((PFBYTE)&sin.sin_addr, ip_addr, IP_ALEN);
        sin.sin_port = hs2net(port_no);
        if (bind(socket_no, (PSOCKADDR)&sin, sizeof(sin)) < 0)
        {
            tm_puts("Bind Failed");
        }
        break;
    }

    /* **************************************************   */
    case 'y':
    {   
    byte ip_addr[IP_ALEN];
    byte io_buf2[30];
    int type;

        type = 1;
        request_int("Enter socket type (SOCK_STREAM=1,SOCK_DGRAM=2): ", &type);
        do
        {
            ip_bin_to_str((PFCHAR)io_buf2, his_ip_address);
            promptedit("Enter IP address: ", (PFCHAR)io_buf2);
        } while (!ip_str_to_bin(ip_addr, (PFCHAR)io_buf2));

        if (type == SOCK_DGRAM)
            udp_invalidate_sockets(ip_addr);
        else if (type == SOCK_STREAM)
            tcp_invalidate_sockets(ip_addr);
        
        break;
    }

    }       /* end of switch */
}

/* ********************************************************************   */
/* UTILITIES                                                              */
/* ********************************************************************   */
/* sets num_parms to the number of distinct interfaces (1, 2 or 4)        */
/* and sets num_iface_task to the number of interfaces                    */
void get_num_iface(int *num_iface_task, int *num_parms)  /*__fn__*/
{
    *num_iface_task = 1;
    *num_parms = 1; 
}

/* ltoa - convert n to a hex string    */
void bin_to_str_hex(PFCHAR string, dword n)                 /*__fn__*/
{
    *string++ = '0';
    *string++ = 'x';
    tc_ultoa(n, string, 16);
}

BOOLEAN str_to_bin(int *res, char *string, int max_bin)     /*__fn__*/
{
int j;
int temp;

    /* Strip leading 0s   */
    for (j = 0; j < 3; j++)
    {
        if (string[j] != '0')
        {
            temp = tc_atoi(&string[j]);
            if ( (temp >= 1) && (temp <= max_bin) )
            {
                *res = temp;
                return(TRUE);
            }
            else
                return(FALSE);
        }
    }
    return(FALSE);
}

#if (UTILS)
/* ********************************************************************    */
/* USEFUL UTILITIES                                                        */
/* ********************************************************************    */

#if (defined(INCLUDE_PPP) && DO_PPP)
BOOLEAN ppp_is_connected(int iface_no)
{
PIFACE pi;
PFSMS fsm_p;

    pi = tc_ino2_iface(iface_no, DONT_SET_ERRNO);
    if (!pi || !pi->edv)
        return(FALSE);

    fsm_p = (PFSMS)&(pi->edv->fsm[IPcp]);
    if (fsm_p->state != fsmOPENED)
        return(FALSE);
    fsm_p = (PFSMS)&(pi->edv->fsm[Lcp]);
    if (fsm_p->state != fsmOPENED)
        return(FALSE);
    return(TRUE);
}

#endif      /* INCLUDE_PPP && DO_PPP */
#endif      /* UTILS */


/* utilitly routine to get number of bytes available on a socket   */
dword get_data_avail(int sock)
{
unsigned long arg;

    if (ioctlsocket(sock, FIONREAD, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
    {
        DEBUG_ERROR("ioctlsocket (FIONREAD) Failed", NOVAR, 0, 0);
        return(0);
    }
    return(arg);
}

#if (DEMO_MF_BUILD)
/* ********************************************************************   */
/* This function maps the video buffer onto a file called video.buf. 
   This file can be downloaded to grab the current video screen. It 
   can be uploaded to load the video buffer.*/
void do_demo_mf_build(void)
{
int fd;

    /* First create a directory entry by creating a file   */
    fd = mf_open("video.buf", VO_CREAT, 0);

    /* Now assign the video buffer (it is 4000 bytes long) to the file   */
    /* Note in this example we are assigning only one extent to the file.
       it is possible to assign multiple extents to a file using multiple
       MFBLOCK structures. In a segmented architecture such as in real
       mode PC's you can make use of this feature to assign large contiguous
       regions of memory to a file. Call mf_build() multiple times with 
       each subseqant call containing a FAR data pointer to the next 
       contiguous region of ram.
    */

    vmfblock.data = pvideo;
    vmfblock.blsize = 4000;
    mf_build(fd, &vmfblock, 4000);
    /* Now close the file. Later we can ftp to and from the file   */
    mf_close(fd);
}

#endif      /* DEMO_MF_BUILD */
