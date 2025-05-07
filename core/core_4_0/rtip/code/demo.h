/*
* DEMO.H           
*
* Operating Specific Include file for RTIP demos
*
* Copyright (c) 1993 Etc Bin Systems
*               All Rights Reserved.
*
* Author: Peter Van Oudenaren
*
***********************************************************************/

#ifndef __DEMO__
#define __DEMO__ 1

#include "console.h"

/* ********************************************************************       */
/* the following defines may be use to control which RTIP modules are linked; */
/* NOTE: DO_PPP needs to be modified in ifrtip.c also                         */
#define DO_FTP  1   /* FTP, TFTP and Telnet Server */
#define DO_TNC  1   /* Telnet Client */
#define DO_SNMP 1
#define DO_WEB  1
#define DO_SMTP 1
#define DO_POP3 1
#define DO_PPP  1
#define DO_NFSS 1   /* NFS Server */

#if (defined(KS_SUPPORTS_DOS_CALLS) || INCLUDE_VFS || defined(INCLUDE_DOS_FS) || defined(INCLUDE_ERTFS))
#define SAVE_PARMS_FILE 1       /* save parameters to a file (rtip.cfg) */
#else
#define SAVE_PARMS_FILE 0       /* DO NOT CHANGE */
#endif

#if (INCLUDE_VFS && INCLUDE_MFS && USE_PCVID_OUTPUT)
/* Create a memory file in the root that is mapped to the character 
   screen buffer of the PC. This demonstrates mapping memory regions
   onto files. Set DEMO_MF_BUILD to zero to disable the demo */
#define DEMO_MF_BUILD 1
#else
#define DEMO_MF_BUILD 0     /* DO NOT CHANGE */
#endif

/* length of string to hold acct info (user name, password, pap info etc)   */
#define ACCT_LEN 30

/* number of gateways per interface   */
#define NUM_GW 3

/* the following defines control types of dial modes which are   */
/* compiled in (see rs232_mode in clisrv.c tcreg.c)              */
#define TEST_SCRIPT         0   /* set to 1 to test xn_scriptlogin; */
                                /* NOTE: script1 in ifrtip.c needs to   */
                                /*       be modified                    */
#define NT_WIN95_SCRIPT     1   /* set to 1 to add support for PPP connection */
                                /* to NT and WIN95   */

#define ROUTER_DEFAULT      1   /* set to 1 to use ip_gw_address as a */
                                /* default gateway; set to 0 to use       */
                                /* ip_gw_address as a gateway for         */
                                /* his_ip_address;                        */
                                /* NOTE: recomend leaving as 1; 0 is for  */
                                /*       test purposes since it will      */
                                /*       try to add a routing table entry */
                                /*       every time the user is queried   */
                                /*       for a remote IP address (see     */
                                /*       request_remote_ip_sc() in        */
                                /*       clisrv.c                         */
                                /* NOTE: if set to 1, app_set_ip_one()    */
                                /*       will set ig_gw_address as the    */
                                /*       default gateway address          */

#if (!defined(EBSENV))
#define EBSENV 0
#endif

#if !defined(USE_KEYSCAN)    
#define USE_KEYSCAN 0
#endif

/* rs232 modes    */
#define NO_MODE             0
#define RAW_MODE            1
#define DIAL_MODE           2
#define ANSWER_MODE         3
#if (NT_WIN95_SCRIPT)
#define ACCEPT_NT_MODE      4
#define CONNECT_NT_MODE     5
#define ACCEPT_WIN95_MODE   6
#define CONNECT_WIN95_MODE  7
#endif
#define SCRIPT_MODE         8

#if (NT_WIN95_SCRIPT)
#define NUM_MODEM_MODES     9
#else
#define NUM_MODEM_MODES     4
#endif

/* demos running   */
#define TCREG_DEMO  1
#define NFS_DEMO    2
#define TCDEMO_DEMO 3
#define CLISRV_DEMO 4
#define RTFS_DEMO   5

#define IPDECL(TO, A,B,C,D) (TO)[0] = A; (TO)[1] = B; (TO)[2] = C; (TO)[3] = D;

#define SAY_RADIX 16        /* radix for displaying integers */

/* application uses multiple interfaces (TCDEMO only)   */
#define MAX_IFACE_TASKS 4       /* maximum number of interface using */
                                /* different interfaces   */


/* Console output macro's
   These macros are used by the ftp/tft/telnet suite and the regression
   test to display to a console. If no console is availabe they may
   be defined as nothing */
#if (!defined(TCDEMO))
#define SHOW_STATUS(P) tm_puts(P)
#endif

#define DEMO_ASCII_ESC  27
#define DEMO_ASCII_CR   0x0d
#define DEMO_ASCII_LF   0x0a
#define DEMO_ASCII_BS   0x08        /* backspace */

#define KEY_ENTER_ENTERED   0
#define KEY_UP_ENTERED      VT100_UP_ARROW
#define KEY_DOWN_ENTERED    VT100_DOWN_ARROW
#define KEY_ESC_ENTERED     VT100_ESC

#define KEY_UP      0xf9
#define KEY_DN      0xf8

/* constants to specify window to print   */
#define TOTAL_ROWS              25
#define FIRST_ROW_TO_PRINT       2              /* leave the first lines blank */
#define FIRST_COL_TO_PRINT       2
#define LAST_ROW_TO_PRINT       (TOTAL_ROWS-2)  /* leave the last line blank */
#define LAST_COLUMN_TO_PRINT    80  


/**      ********************************************************** *   */
/**                               External Data                     *   */
/**      ********************************************************** *   */

#if defined(IX86)
extern char  fgcolor;
extern char  bgcolor;
#endif

#if (EBSENV   || USE_KEYSCAN)
/* *****************************************************   */
/* KEYBOARD MAPPINGS                                       */
/* *****************************************************   */

/* Keys, Expand as needed.   */

#define KEY_ENTER   0x0d
#define KEY_ESC     0x1b
#define KEY_BS      0x08
#define KEY_UP      0xf9
#define KEY_DN      0xf8
#define KEY_LEFT    0xf7
#define KEY_RIGHT   0xf6
#define KEY_DEL     0xfc

#define KEY_F1      0xf5
#define KEY_F2      0xf4
#define KEY_F3      0xf3
#define KEY_F4      0xf2
#define KEY_F5      0xf1
#define KEY_F6      0xf0
#define KEY_F7      0xef
#define KEY_F8      0xee
#define KEY_F9      0xed
#define KEY_F10     0xec
#endif

/* *****************************************************   */
/* FORM_STR MAPPINGS TO SPRINTF                            */
/* *****************************************************   */
#define form_str(OUTSTR, STR)                       \
    tc_sprintf(OUTSTR, "%s", STR);
#define form_str_str(OUTSTR, STR, STR1)             \
    tc_sprintf(OUTSTR, "%s %s", STR, STR1);
#define form_str_str_ns(OUTSTR, STR, STR1)          \
    tc_sprintf(OUTSTR, "%s %s", STR, STR1);
#define form_str_str2(OUTSTR, STR, STR1, STR2)      \
    tc_sprintf(OUTSTR, "%s %s %s", STR, STR1, STR2);
#define form_str_int(OUTSTR, STR, VAL1)             \
    tc_sprintf(OUTSTR, "%s %d", STR, VAL1);
#define form_str_int2(OUTSTR, STR, VAL1, VAL2)      \
    tc_sprintf(OUTSTR, "%s %d %d", STR, VAL1, VAL2);
#define form_str_lint(OUTSTR, STR, VAL1)            \
    tc_sprintf(OUTSTR, "%s %ld", STR, VAL1);
#define form_str_lint2(OUTSTR, STR, VAL1, VAL2)     \
    tc_sprintf(OUTSTR, "%s %ld %ld", STR, VAL1, VAL2);
#define form_str_dint(OUTSTR, STR, VAL1)            \
    tc_sprintf(OUTSTR, "%s %ld", STR, VAL1);
#define form_str_dint2(OUTSTR, STR, VAL1, VAL2)     \
    tc_sprintf(OUTSTR, "%s %ld %ld", STR, VAL1, VAL2);
#define form_str_ip_addr(OUTSTR, STR, ADDR)         \
    tc_sprintf(OUTSTR, "%s %d.%d.%d.%d", STR, (unsigned int) ((ADDR)[0]), (unsigned int) ((ADDR)[1]), (unsigned int) ((ADDR)[2]), (unsigned int) ((ADDR)[3]));
#define form_str_ether_addr(OUTSTR, STR, ADDR)      \
    tc_sprintf(OUTSTR, "%s %d.%d.%d.%d %d %d",      \
        STR, ADDR[0], ADDR[1], ADDR[2], ADDR[3], ADDR[4], ADDR[5]);

/**      ********************************************************** *   */
/**                            Routine Declarations                 *   */
/**      ********************************************************** *   */

/* osstart.c   */
void aos_exit(void);
BOOLEAN app_init_parms(void);
void    app_default_iface(void);
void    app_default_parms(void);
BOOLEAN get_parms(BOOLEAN set_init_val);
BOOLEAN get_parms_one(int iface);
BOOLEAN app_inter_init_parms(int iface_task);

/* ifrtip.c   */
void    init_add_ons(void);
void    app_interface_open(void);
void    app_interface_close(void);
BOOLEAN app_interface_one(int iface_task);
BOOLEAN app_open_one(int iface_task);
BOOLEAN resolve_dns(int i);
BOOLEAN do_resolve_dns(PFCHAR dns_name, PFBYTE ip_addr);
void    display_table(void);
void    perform_test(void);
BOOLEAN str_to_bin(int *res, char *string, int max_bin);
void    bin_to_str_hex(PFCHAR string, dword n);
dword   get_data_avail(int sock);

/* ********************************************************************   */
#if (DEMO_MF_BUILD)
void do_demo_mf_build(void);
#endif

/* application routines; i.e. clisrv.c etc   */
void tcd_error(int tasknumber, char *p);
/* box.c   */
BOOLEAN warning_box(char *w1, char *w2, char *w3);
int     get_machine(void);
BOOLEAN setup_device_entry(int iface_task);
int myatoi(PFCHAR s);
void get_num_iface(int *num_iface_task, int *num_parms);
BOOLEAN get_load_parms(void);
BOOLEAN get_save_parms(void);

/* console.c   */
void promptedit(PFCCHAR prompt, PFCHAR string);
void promptstring(PFCCHAR prompt, PFCHAR string);

/* parms.c   */
#if (SAVE_PARMS_FILE)
    void read_app_parms(void);
    void write_app_parms(void);
#endif

#endif
