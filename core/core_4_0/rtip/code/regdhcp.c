/* DHCP REGRESSION TEST                                                 */
/* ******************************************************************** */

#include "tcreg.h"

#if (defined(INCLUDE_DHCP_CLI) && DO_REG_DHCPC)
#include "dhcp.h"

/* ********************************************************************   */
#define SCREEN_VLINES 22
#define INPBUF_SIZE 50

/* ********************************************************************   */
void  dhcp_reg(void);
void  dhcp_client(void);
void  out_dhcp_source(PFDHCP_conf conf);
void  reg_show_param_list(void);
int   get_choice(int);
int   get_yorn(char*);
dword get_dword(char*);
dword get_ip(char*);
int   reg_promptstring(char*);
void  show_xn_dhcp_result(int);
void  show_xn_extend_result(int result);
void  init_dhcp_client_data(void);
void  display_std_params(void);
void  ip2str(PFCHAR str, PFBYTE ip);

/* ********************************************************************   */
/* The following two functions are only here temporarily                  */
void aos_out_num_line(char *line_start,dword num);
void aos_out_ip_addr(char *line_start,PFBYTE addr);
void test_options_parser(void);

/* ********************************************************************   */
BOOLEAN KS_FAR customconf = FALSE;
BOOLEAN KS_FAR cold_dhcp = TRUE;
BOOLEAN KS_FAR quitreg = FALSE;
dword KS_FAR extended_lease = 0;
char KS_FAR reg_inpbuf[INPBUF_SIZE];
char KS_FAR op_strings[NUM_DHCP_OPS][40] = 
{
    "PAD",
    "SUBNET_MASK",
    "TIME_OFFSET",
    "ROUTER_OPTION",
    "TIME_SERVER_OP",
    "NAME_SERVER_OP",
    "DNS_OP (DNS Server)",
    "LOG_SERVER_OP",
    "COOKIE_SERVER_OP",
    "LPR_SERVER_OPTION",
    "IMPRESS_SERVER_OP",
    "RLS_OP",
    "HOST_NAME_OP",
    "BFS_OP",
    "MERIT_DUMP",
    "DOMAIN_NAME",
    "SWAP_SERVER",
    "ROOT_PATH",
    "EXTENSIONS_PATH",
    "IP_FORWARDING",
    "NLSR",
    "POLICY_FILTER",
    "MDRS",
    "DEFAULT_IP_TTL",
    "PATH_MTU_AT",
    "PATH_MTU_PLATEAU",
    "INTERFACE_MTU",
    "ALL_SUBNETS_LOCAL",
    "BROADCAST_ADDRESS",
    "MASK_DISCOVERY",
    "MASK_SUPPLIER",
    "ROUTER_DISCOVERY",
    "RSA_OP",
    "STATIC_ROUTE_OP (Default Gateway)",
    "TRAILER_ENCAP_OP",
    "ARP_CT_OP",
    "EE_OP",
    "TCP_DEFAULT_TTL",
    "TCP_KA_INTERVAL",
    "TCP_KA_GARBAGE",
    "NISD",
    "NIS_OP",
    "NTPS_OP",
    "VENDOR_SPECIFIC",
    "NET_OVER_TCP_NS",
    "NET_OVER_TCP_DDS",
    "NET_OVER_TCP_NT",
    "NET_OVER_TCP_SCOPE",
    "XWIN_SFS",
    "XWIN_SDM",
    "REQ_IP",
    "IP_LEASE",
    "OP_OVERLOAD",
    "DHCP_MSG_TYPE",
    "SERVER_ID",
    "PARAM_REQ_LST",
    "MESSAGE",
    "MAX_DHCP_MSG_SIZE",
    "RENEWAL_TIME",
    "REBINDING_TIME",
    "CLASS_ID",
    "CLIENT_ID"
};

/* The following two globals are only here temporarily   */
char KS_FAR aos_dump_line[100];
char KS_FAR aos_dump_num[100];

DHCP_packet KS_FAR msg; /* for op parse test */
DHCP_session KS_FAR test_session;
DHCP_conf KS_FAR reg_conf;

/* list of standard options to request   */
DHCP_param KS_FAR reg_params[NUM_DHCP_OPS];
int KS_FAR num_reg_params = 0;

/* ********************************************************************   */
/* default DHCP request (see rtipcons.c) - no options                     */
extern DHCP_conf KS_FAR dhcp_default_conf;
extern dword KS_FAR ip_ttl_val;
extern dword KS_FAR ip_forwarding;
extern dword KS_FAR arpc_res_tmeout;
extern dword KS_FAR ka_interval;
extern BOOLEAN KS_FAR ka_send_garbage;
extern dword KS_FAR max_frag_size;
extern dword KS_FAR server_ip_table[CFG_MAX_DNS_SRV];   

/* ********************************************************************   */
void dhcp_test(void)
{
int choice;

    for (;;)
    {
        choice = 3;
        do
        {
            tm_puts( "1) Run interactive DHCP Client");
            tm_puts( "2) Run DHCP regression test");
            tm_puts( "3) Quit");

            choice = get_choice(4);
        } while (choice == -1);

        if (choice == 2)
            dhcp_reg();
        if (choice == 1)
            dhcp_client();
        if (choice == 3)
            break;
    }
}

/* ********************************************************************   */
/* DHCP CLIENT                                                            */
/* ********************************************************************   */
void dhcp_client(void)
{
int iface;
int result;
int choice;
int yorn;
dword dw;
BOOLEAN donehere;
/*int n;   */

/*  test_options_parser();   */

    /* TBD: find out iface no   */


    init_dhcp_client_data();

    iface = 0;

    xn_init_dhcp_conf(&reg_conf);

    for (; ; )
    {
        do
        {
            tm_puts( "1) Create Custom DHCP session configuration");
            tm_puts( "2) Use default configuration");
            tm_puts( "3) Repeat last request");
            tm_puts( "4) Display RTIP parameters");
            tm_puts( "5) Quit");
            choice = get_choice(5);
        } while (choice == -1);


        if (choice == 5)
            break;

        if (choice == 4)
        {
            display_std_params();
            continue;
        }

        do
        {
            donehere = TRUE;
            yorn = get_yorn("Get ip addr from server? (y or n): ");
            if (yorn == 0)
            {
                dw = get_ip("Enter your ip addr (Q to quit): ");
                if (dw == (dword) -1)
                {
                    donehere = FALSE;
                }
                else
                {

                    tc_movebytes((PFBYTE)(reg_conf.client_ip_addr),
                                (PFBYTE)&dw, 4);
                    cold_dhcp = FALSE;
                }
            }
        } while (donehere == FALSE);

        if (choice == 1)
        {
            tm_puts( "-- Custom Configuration --");
            customconf = TRUE;

            yorn = get_yorn("Request Standard RTIP params? (y or n): ");
            if (yorn == 1)
                reg_conf.request_std_params = TRUE;
            else
                reg_conf.request_std_params = FALSE;
            yorn = get_yorn("Apply Standard RTIP params? (y or n): ");
            if (yorn == 1)
                reg_conf.apply_std_params = TRUE;
            else
                reg_conf.apply_std_params = FALSE;
            dw = get_dword("Enter desired lease time (in seconds): ");
            reg_conf.lease_time = dw;
DEBUG_ERROR("TCREG: lease time ", DINT1, dw, 0);
            if (cold_dhcp == TRUE)
            {
                yorn = get_yorn("Request a specific ip address? (y or n): ");
                if (yorn == 1)
                {
                    dw = get_ip("Enter ip address to request: ");
                    tc_movebytes((PFBYTE)(reg_conf.req_ip_addr),
                        (PFBYTE)&dw,4);
                }
            }
            yorn = get_yorn("Request extra configuration params? (y or n): ");
            if (yorn == 1)
            {
                do
                {
                    do
                    {
                        tm_puts( "1) View param list");
                        tm_puts( "2) Add a param");
                        tm_puts( "3) Done");
                        choice = get_choice(3);
                    } while (choice == -1);
                    if (choice == 1)
                    {
                        reg_show_param_list();
                    }
                    if (choice == 2)
                    {
                        dw = get_dword("Enter param number: ");
                        reg_params[num_reg_params].id = (byte)dw;
                        dw = get_dword("Enter priority (0-99, 100=must have): ");
                        reg_params[num_reg_params].prio = (byte)dw;
                        num_reg_params++;
                    }
                    /*if (choice == 3)
                    {
                        for (n=1; n<50; n++)
                        {
                            reg_params[n-1].id = (byte)n;
                            reg_params[n-1].prio = 50;
                        }
                        num_reg_params = 49;
                    } */
                } while (choice != 3);
                reg_conf.plist = reg_params;
                reg_conf.plist_entries = num_reg_params;
            }
            result = xn_dhcp(iface, &test_session, &reg_conf);
        }
        else if (choice == 2)
        {
            tm_puts( "-- Default Configuration --");
            xn_init_dhcp_conf(&reg_conf);
            result = xn_dhcp(iface, &test_session, &reg_conf);
        }
        else if (choice == 3)
        {
            tm_puts( "-- Repeat Request --");
            result = xn_dhcp(iface, &test_session, &reg_conf);
        }

        /* show results:   */
        show_xn_dhcp_result(result);
/*      if (result == -1)   */
/*          return;         */

        for (;;)
        {
            do
            {
                tm_puts( "1) Extend lease");
                tm_puts( "2) Release ip addr");
                tm_puts( "3) Return to Main Menu");
                choice = get_choice(3);
            } while (choice == -1);
            if (choice == 1)
            {
                extended_lease = get_dword("Enter lease time (in seconds): ");
                aos_out_num_line("extending to ", extended_lease);
                result = xn_extend_dhcp_lease(&test_session, extended_lease);
                show_xn_extend_result(result);
                if (result == -1)
                    break;
            }
            if (choice == 2)
            {
                xn_dhcp_release(&test_session);
                break;
            }
            if (choice == 3)
            {
                break;
            }
        }

        yorn = get_yorn("Output source? (y or n): ");
        if (yorn == 1)
            out_dhcp_source(&reg_conf);
    }
}

/* ********************************************************************   */
void display_std_params(void)
{
PIFACE pi;
byte ip_addr[4];
int i;
char io_buf[10];

    /* assume 0 interface   */
    pi = tc_ino2_iface(0, DONT_SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("display_std_params - interface not open", NOVAR, 0, 0);
    }
    DEBUG_ERROR("LOCAL IP   = ", IPADDR, pi->addr.my_ip_addr, 0);
    DEBUG_ERROR("MASK       = ", IPADDR, pi->addr.my_ip_mask, 0);
#if (INCLUDE_DNS)
    for (i=0; i<CFG_MAX_DNS_SRV; i++)
    {
        if (!server_ip_table[i])
            break;
        tc_mv4(ip_addr, &(server_ip_table[i]), 4);
        DEBUG_ERROR("DNS SERVER   = ", IPADDR, ip_addr, 0);
    }
#endif
    DEBUG_ERROR("ip_forwarding   = ", DINT1, ip_forwarding, 0);
    DEBUG_ERROR("max_frag_size   = ", DINT1, max_frag_size, 0);
    DEBUG_ERROR("ip_ttl_val      = ", DINT1, ip_ttl_val, 0);
    if (pi)
    {
        DEBUG_ERROR("MTU             = ", DINT1, pi->addr.mtu, 0);
    }
    promptstring("--HIT RETURN TO CONTINUE--", io_buf);
    say_rt(SCREEN_TYPE);
    promptstring("--HIT RETURN TO CONTINUE--", io_buf);
    DEBUG_ERROR("arpc_res_tmeout = ", DINT1, arpc_res_tmeout, 0);
    DEBUG_ERROR("ka_interval     = ", DINT1, ka_interval, 0);
    DEBUG_ERROR("ka_send_garbage = ", EBS_INT1, ka_send_garbage, 0);
    DEBUG_ERROR(" ", NOVAR, 0, 0);
}

/* ********************************************************************   */
void dhcp_reg(void)
{
int iface = 0;
int result;

    xn_init_dhcp_conf(&reg_conf);

    tm_puts( "leasing ip addr . . .");
    result = xn_dhcp(iface, &test_session, &reg_conf);
    show_xn_dhcp_result(result);
    if (result == -1)
        return;
    tm_puts( "extending lease . . .");
    result = xn_extend_dhcp_lease(&test_session, 2000);
    show_xn_extend_result(result);
    if (result == -1)
        return;
    tm_puts( "releasing ip addr . . .");
    xn_dhcp_release(&test_session);
}


void init_dhcp_client_data(void)
{
    customconf = FALSE;
    cold_dhcp = TRUE;

    quitreg = FALSE;

    extended_lease = 0;

    num_reg_params = 0;
}


void show_xn_extend_result(int result)
{
    if (result != -1)
    {
        aos_out_num_line("extended lease = ",test_session.lease_time);
    }
    else
    {
        DEBUG_ERROR("xn_dhcp_extend_lease() failed. errno(hex) = ", DINT1, (dword)xn_getlasterror(), 0);
    }
}

void show_xn_dhcp_result(int result)
{
    if (result != -1)
    {
        aos_out_ip_addr("ip addr = ", test_session.client_ip);
        aos_out_num_line("lease time = ", test_session.lease_time);
    }
    else
    {
        DEBUG_ERROR("xn_dhcp() failed. errno = ", DINT1, (dword)xn_getlasterror(), 0);
    }
}

void out_dhcp_source(PFDHCP_conf conf)
{
char linebuf[100];
char strbuf[40];
int n;
BOOLEAN localvars = FALSE;

    tm_puts( "#include \"dhcp.h\"");
    tm_puts( " ");
    tm_puts( "DHCP_session session;");
    if (customconf == TRUE || cold_dhcp == FALSE)
        tm_puts( "DHCP_conf conf;");
    tm_puts( " ");
    tm_puts( "int dhcp_client(int iface)");
    tm_puts( "{");
    if (customconf == TRUE || cold_dhcp == FALSE)
    {
        /* output local vars   */
        if (cold_dhcp == FALSE)
        {
            tc_strcpy(linebuf, "byte my_ip[4] = {");
            ip2str(strbuf, conf->client_ip_addr);
            for (n=0; n<(int)tc_strlen(strbuf); n++)
            {
                if (strbuf[n] == '.')
                    strbuf[n] = ',';
            }
            tc_strcat(linebuf, strbuf);
            tc_strcat(linebuf, "};");
            tm_puts( linebuf);
            localvars = TRUE;
        }
        if (*((dword*)(conf->req_ip_addr)) != 0)
        {
            tc_strcpy(linebuf, "byte req_ip[4] = {");
            ip2str(strbuf, conf->req_ip_addr);
            for (n=0; n<(int)tc_strlen(strbuf); n++)
            {
                if (strbuf[n] == '.')
                    strbuf[n] = ',';
            }
            tc_strcat(linebuf, strbuf);
            tc_strcat(linebuf, "};");
            tm_puts( linebuf);
            localvars = TRUE;
        }
        if (conf->plist_entries != 0)
        {

            tc_strcpy(linebuf, "DHCP_param plist[");
            tc_itoa(conf->plist_entries, strbuf, 10);
            tc_strcat(linebuf, strbuf);
            tc_strcat(linebuf, "]={");
            tm_puts( linebuf);

            for (n=0; n<conf->plist_entries; n++)
            {
                tc_strcpy(linebuf, "    {");
                tc_strcat(linebuf, op_strings[(conf->plist[n].id)]);
                tc_strcat(linebuf, ",");
                tc_itoa(conf->plist[n].prio, strbuf, 10);
                tc_strcat(linebuf, strbuf);
                tc_strcat(linebuf, "}");

                if (n<conf->plist_entries-1)
                    tc_strcat(linebuf, ",");
                else
                    tc_strcat(linebuf, " };");

                tm_puts( linebuf);
            }

            localvars = TRUE;
        }
        if (localvars == TRUE)
            tm_puts( " ");

        /* conf variable initialize   */
        tm_puts( "    xn_init_dhcp_conf(&conf);");
        if (cold_dhcp == FALSE)
        {
            tm_puts( "    tc_movebytes(conf.client_ip_addr, my_ip, 4);");
        }
        if (conf->request_std_params == TRUE)
        {
            tm_puts( "    conf.request_std_params=TRUE;");
        }
        if (conf->request_std_params == FALSE)
        {
            tm_puts( "    conf.request_std_params=FALSE;");
        }
        if (conf->apply_std_params == FALSE)
        {
            tm_puts( "    conf.apply_std_params=FALSE;");
        }
        if (conf->lease_time != dhcp_default_conf.lease_time)
        {
            tc_strcpy(linebuf, "    conf.lease_time = ");
            tc_ultoa(conf->lease_time, strbuf, 10);
            tc_strcat(linebuf, strbuf);
            tc_strcat(linebuf, ";");
            tm_puts( linebuf);
        }
        if (*((dword*)(conf->req_ip_addr)) != 0)
        {
            tm_puts( "    tc_movebytes(conf.req_ip_addr, req_ip, 4);");
        }
        if (conf->plist_entries != 0)
        {
            tm_puts( "    conf.plist = plist;");


            tc_strcpy(linebuf, "    conf.plist_entries = ");
            tc_itoa(conf->plist_entries, strbuf, 10);
            tc_strcat(linebuf, strbuf);
            tc_strcat(linebuf, ";");
            tm_puts( linebuf);
        }

        tm_puts( " ");
        /* call func   */
        tm_puts( "    result = xn_dhcp(iface, &test_session, &conf);");
    }
    else
    {
        tm_puts( "    result = xn_dhcp(iface, &test_session, DHCP_DEFAULT_CONF);");
    }
    if (extended_lease != 0)
    {
        tc_strcpy(linebuf, "    result = xn_extend_dhcp_lease(&test_session,");
        tc_ultoa(extended_lease, strbuf, 10);
        tc_strcat(linebuf, strbuf);
        tc_strcat(linebuf, ");");
        tm_puts( linebuf);
    }
    tm_puts( "    xn_dhcp_release(&test_session);");

    tm_puts( "}");
}

void reg_show_param_list(void)
{
int n;
int total = 0;
char str[100];

    while(total<NUM_DHCP_OPS)
    {
        for (n=0; n<SCREEN_VLINES-1; n++)
        {
            if (total >= NUM_DHCP_OPS)
                break;
            tc_itoa(total, str, 10);
            tc_strcat(str, ") ");
            tc_strcat(str, op_strings[total]);
            tm_puts( str);
            total++;
        }
        if (total<NUM_DHCP_OPS-1)
        {
            tm_puts( "-- More --");
            tm_getch();
        }
    };
}

int reg_promptstring(char *str)
{
    promptstring((PFCHAR)str, (PFCHAR)reg_inpbuf);
    if (tc_strcmp(reg_inpbuf, "Q") == 0)
        return -1;
    else
        return 0;
}

dword get_ip(char* str)
{
BOOLEAN gotone = FALSE;
byte ip_addr[4] = {0, 0, 0, 0};
int n;
int numdots;
int lastdot;
char ippart[4];
int result;

    while(gotone == FALSE)
    {
        numdots = 0;
        lastdot = (-1);
        result = reg_promptstring(str);
        if (result == -1)
            return (dword)-1;
        for (n=0; n<INPBUF_SIZE; n++)
        {
            if (reg_inpbuf[n] == '.')
            {
                if (numdots>=3)
                    break;
                tc_memset(ippart, 0, 4);
                tc_strncpy(ippart, &(reg_inpbuf[lastdot+1]), n-lastdot-1);
                lastdot = n;

                result = (int) tc_atol((PFCHAR) ippart);
                if (result == -1)
                    break;
                ip_addr[numdots] = (char)result;
                numdots++;
            }
            if (reg_inpbuf[n] == '\0')
            {
                tc_memset(ippart, 0, 4);
                tc_strncpy(ippart, &(reg_inpbuf[lastdot+1]), n-lastdot);

                result = (int) tc_atol((PFCHAR) ippart);
                if (result == -1)
                    break;
                ip_addr[numdots] = (char)result;
                if (numdots == 3)
                    gotone = TRUE;
                break;
            }
        }
    };
    return *((dword*)(ip_addr));
}

dword get_dword(char *str)
{
BOOLEAN gotnum = FALSE;
dword num;
    while(gotnum == FALSE)
    {
        promptstring((PFCHAR)str, (PFCHAR)reg_inpbuf);
        num =  tc_atol((PFCHAR) reg_inpbuf);
        aos_out_num_line("num=", num);
        if (num != 0)
            gotnum = TRUE;
    };
    return num;
}

int get_choice(int num_choices)
{
int choice = 1;

    promptstring((PFCHAR)"Enter command: ", (PFCHAR)reg_inpbuf);
    choice = tc_atoi(reg_inpbuf);
    if (choice<1 || choice>num_choices)
        choice = -1;        /* failure */
    return choice;
}

int get_yorn(char* str)
{
char inp = '\0';
    reg_inpbuf[0] = '\0';
    while(inp != 'y' && inp != 'Y' && inp != 'n' && inp != 'N')
    {
        promptstring((PFCHAR)str, (PFCHAR)reg_inpbuf);
        inp = reg_inpbuf[0];
    };
    if (inp == 'y' || inp == 'Y')
        return 1;
    else
        return 0;
}

/* The following two functions are only here temporarily   */
void aos_out_num_line(char *line_start, dword num)
{
    tc_strcpy(aos_dump_line, line_start);
    tc_ultoa(num, aos_dump_num, 10);
    tc_strcat(aos_dump_line, aos_dump_num);
    tm_puts( aos_dump_line);
    aos_dump_line[0] = '\0';
    aos_dump_num[0] = '\0';
}

void aos_out_ip_addr(char *line_start, PFBYTE addr)
{
    /* assumes that num is in network byte order.   */
    tc_strcpy(aos_dump_line, line_start);
    tc_itoa((word)addr[0], aos_dump_num, 10);
    tc_strcat(aos_dump_line, aos_dump_num);
    tc_strcat(aos_dump_line, ".");
    tc_itoa((word)addr[1], aos_dump_num, 10);
    tc_strcat(aos_dump_line, aos_dump_num);
    tc_strcat(aos_dump_line, ".");
    tc_itoa((word)addr[2], aos_dump_num, 10);
    tc_strcat(aos_dump_line, aos_dump_num);
    tc_strcat(aos_dump_line, ".");
    tc_itoa((word)addr[3], aos_dump_num, 10);
    tc_strcat(aos_dump_line, aos_dump_num);

    tm_puts( aos_dump_line);
    aos_dump_line[0] = '\0';
    aos_dump_num[0] = '\0';
}


void test_options_parser(void)
{
byte b;
word w;
dword dw;
char string[80];
byte bl[3];
word wl[3];
dword dwl[80];
int result;

    tm_puts( "testing options parser . . .");

    init_dhcp_packet(&msg);
    /*dhcp_dump_packet_ops(&msg);   */
    DEBUG_LOG("starting test", LEVEL_2, NOVAR, 0, 0);

    tm_puts( "TEST 1: DWORD OP, set/get change/get");
    /* set/get test:   */
    dw = 0;
    result = set_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw);
    /*dhcp_dump_packet_ops(&msg);   */

    dw = (dword)-1;
    result = get_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw);

    if (dw == 0)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
        return;
    }

    /* change/get   */
    dw = 1000;
    set_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw);
    dw = (dword)-1;
    get_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw);
    if (dw == 1000)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    tm_puts( "TEST 2: WORD OP, set/get change/get");
    /* set/get test:   */
    w = 3000;
    result = set_dhcp_op(&msg, MAX_DHCP_MSG_SIZE, sizeof(word), (PFVOID)&w);
    w = (word)-1;
    get_dhcp_op(&msg, MAX_DHCP_MSG_SIZE, sizeof(word), (PFVOID)&w);
    if (w == 3000)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
    }
    /* change/get   */
    w = 1500;
    set_dhcp_op(&msg, MAX_DHCP_MSG_SIZE, sizeof(word), (PFVOID)&w);
    w = (word)-1;
    get_dhcp_op(&msg, MAX_DHCP_MSG_SIZE, sizeof(word), (PFVOID)&w);
    if (w == 1500)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }
    tm_puts( "TEST 3: BYTE OP, set/get change/get");
    /* set/get test:   */
    b = 30;
    result = set_dhcp_op(&msg, TCP_DEFAULT_TTL, sizeof(byte), (PFVOID)&b);
    b = (byte)-1;
    get_dhcp_op(&msg, TCP_DEFAULT_TTL, sizeof(byte), (PFVOID)&b);
    if (b == 30)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
    }
    /* change/get   */
    b = 15;
    set_dhcp_op(&msg, TCP_DEFAULT_TTL, sizeof(byte), (PFVOID)&b);
    b = (byte)-1;
    get_dhcp_op(&msg, TCP_DEFAULT_TTL, sizeof(byte), (PFVOID)&b);
    if (b == 15)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }
    tm_puts( "TEST 4: BOOLEAN OP, set/get change/get");
    /* set/get test:   */
    b = 1;
    result = set_dhcp_op(&msg, MASK_DISCOVERY, sizeof(byte), (PFVOID)&b);
    b = (byte)-1;
    get_dhcp_op(&msg, MASK_DISCOVERY, sizeof(byte), (PFVOID)&b);
    if (b == 1)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
    }
    /* change/get   */
    b = 0;
    set_dhcp_op(&msg, MASK_DISCOVERY, sizeof(byte), (PFVOID)&b);
    b = (byte)-1;
    get_dhcp_op(&msg, MASK_DISCOVERY, sizeof(byte), (PFVOID)&b);
    if (b == 0)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    tm_puts( "TEST 5: STRING OP, set/get change/get");
    /* set/get test:   */
    tc_strcpy(string, "a string");
    result = set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string),
        (PFVOID)&string);

    tc_strcpy(string, "x string");
    get_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    if (tc_strcmp(string, "a string") == 0)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
    }
    /* change/get   */
    tc_strcpy(string, "b string");
    set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    tc_strcpy(string, "x string");
    get_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    if (tc_strcmp(string, "b string") == 0)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    tm_puts( "TEST 6: BYTE LIST (BL) OP, set/get change/get");
    /* set/get test:   */
    bl[0] = 1;
    bl[1] = 2;
    bl[2] = 3;
    result = set_dhcp_op(&msg, CLIENT_ID, sizeof(byte)*3, (PFVOID)bl);
    bl[0] = 0;
    bl[1] = 0;
    bl[2] = 0;
    get_dhcp_op(&msg, CLIENT_ID, sizeof(byte)*3, (PFVOID)bl);
    if (bl[0] == 1 && bl[1] == 2 && bl[2] == 3)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
        tm_getch();
    }
    /* change/get   */
    bl[0] = 4;
    bl[1] = 5;
    bl[2] = 6;
    set_dhcp_op(&msg, CLIENT_ID, sizeof(byte)*3, (PFVOID)bl);
    bl[0] = 0;
    bl[1] = 0;
    bl[2] = 0;
    get_dhcp_op(&msg, CLIENT_ID, sizeof(byte)*3, (PFVOID)bl);
    if (bl[0] == 4 && bl[1] == 5 && bl[2] == 6)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    tm_puts( "TEST 7: WORD LIST (WL) OP, set/get change/get");
    /* set/get test:   */
    wl[0] = 10000;
    wl[1] = 20000;
    wl[2] = 30000;
    result = set_dhcp_op(&msg, PATH_MTU_PLATEAU, sizeof(word)*3, (PFVOID)wl);
    wl[0] = 0;
    wl[1] = 0;
    wl[2] = 0;
    get_dhcp_op(&msg, PATH_MTU_PLATEAU, sizeof(word)*3, (PFVOID)wl);
    if (wl[0] == 10000 && wl[1] == 20000 && wl[2] == 30000)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
    }
    /* change/get   */
    wl[0] = (word)4000;
    wl[1] = (word)5000;
    wl[2] = (word)6000;
    set_dhcp_op(&msg, PATH_MTU_PLATEAU, sizeof(word)*3, (PFVOID)wl);
    wl[0] = 0;
    wl[1] = 0;
    wl[2] = 0;
    get_dhcp_op(&msg, PATH_MTU_PLATEAU, sizeof(word)*3, (PFVOID)wl);
    if (wl[0] == 4000 && wl[1] == 5000 && wl[2] == 6000)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    tm_puts( "TEST 8: DWORD LIST (DWL) OP, set/get change/get");
    /* set/get test:   */
    dwl[0] = 100000L;
    dwl[1] = 200000L;
    dwl[2] = 300000L;
    result = set_dhcp_op(&msg, ROUTER_OPTION, sizeof(dword)*3, (PFVOID)dwl);
    dwl[0] = 0;
    dwl[1] = 0;
    dwl[2] = 0;
    get_dhcp_op(&msg, ROUTER_OPTION, sizeof(dword)*3, (PFVOID)dwl);
    if (dwl[0] == 100000L && dwl[1] == 200000L && dwl[2] == 300000L)
    {
        tm_puts( "set/get: passed");
    }
    else
    {
        tm_puts( "set/get: failed");
    }
    /* change/get   */
    dwl[0] = 4000;
    dwl[1] = 5000;
    dwl[2] = 6000;
    set_dhcp_op(&msg, ROUTER_OPTION, sizeof(dword)*3, (PFVOID)dwl);
    dwl[0] = 0;
    dwl[1] = 0;
    dwl[2] = 0;
    get_dhcp_op(&msg, ROUTER_OPTION, sizeof(dword)*3, (PFVOID)dwl);
    if (dwl[0] == 4000 && dwl[1] == 5000 && dwl[2] == 6000)
    {
        tm_puts( "change/get: passed");
    }
    else
    {
        tm_puts( "change/get: failed");
        tm_getch();
    }

    init_dhcp_packet(&msg);

    tm_puts( "TESTING OPTION RESIZING. enlarge/shrink");

    tc_strcpy(string, "medium size string");
    set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);

    DEBUG_LOG("med op set", LEVEL_2, NOVAR, 0, 0);
    /*dhcp_dump_packet_ops(&msg);   */


    tc_strcpy(string, "a significantly larger string");
    set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);

    DEBUG_LOG("large op set", LEVEL_2, NOVAR, 0, 0);
    /*dhcp_dump_packet_ops(&msg);   */

    w = 12000;
    set_dhcp_op(&msg, BFS_OP, sizeof(word), (PFVOID)&w);

    DEBUG_LOG("bfs op set", LEVEL_2, NOVAR, 0, 0);
    /*dhcp_dump_packet_ops(&msg);   */


    /* make sure both options are still intact   */
    tc_strcpy(string, "x significantly larger string");
    w = (word)-1;
    get_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    get_dhcp_op(&msg, BFS_OP, sizeof(word), (PFVOID)&w);

    if (tc_strcmp(string, "a significantly larger string") == 0 && w == 12000)
    {
        tm_puts( "enlarging: success");
    }
    else
    {
        tm_puts( "enlarging: failed");
    }
    tc_strcpy(string, "small string");
    set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    /* make sure both options are still intact   */
    tc_strcpy(string, "xmall string");
    w = (word)-1;
    get_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)&string);
    get_dhcp_op(&msg, BFS_OP, sizeof(word), (PFVOID)&w);

    if (tc_strcmp(string, "small string") == 0 && w == 12000)
    {
        tm_puts( "shrinking: success");
    }
    else
    {
        tm_puts( "shrinking: failed");
        tm_getch();
    }

    tm_puts( "TEST 9: remove_dhcp_op");
    init_dhcp_packet(&msg);
    dw = 1000;
    set_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw);
    tc_strcpy(string, "a domain name");
    set_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)string);

    remove_dhcp_op(&msg, SERVER_ID);
    /* now make sure SERVER_ID is not there, but DOMAIN_NAME still is   */

    if (get_dhcp_op(&msg, SERVER_ID, sizeof(dword), (PFVOID)&dw) == -1)
    {
        tm_puts( "op removed successfully");
    }
    else
    {
        tm_puts( "op still there after removal");
    }

    tc_strcpy(string, "x domain name");
    get_dhcp_op(&msg, DOMAIN_NAME, (byte)tc_strlen(string), (PFVOID)string);
    if (tc_strcmp(string, "a domain name") == 0)
    {
        tm_puts( "string op intact");
    }
    else
    {
        tm_puts( "string op clobbered.");
    }

    tm_getch();
}

void ip2str(PFCHAR str, PFBYTE ip)
{
char num[40];

    tc_strcpy(str, "");
    tc_itoa(ip[0], num, 10);
    tc_strcat(str, num);
    tc_strcat(str, ".");
    tc_itoa(ip[1], num, 10);
    tc_strcat(str, num);
    tc_strcat(str, ".");
    tc_itoa(ip[2], num, 10);
    tc_strcat(str, num);
    tc_strcat(str, ".");
    tc_itoa(ip[3], num, 10);
    tc_strcat(str, num);
}

#endif      /* INCLUDE_DHCP_CLI */
