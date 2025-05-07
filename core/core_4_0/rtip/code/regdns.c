/* ********************************************************************       */
/* DNS REGRESSION TEST -                                                      */
/*                                                                            */
/* NOTE: in order to run the DNS regression test or gethostbyname() or        */
/*       gethostbyaddr(), you must be networked to a DNS server               */
/* NOTE: test_dns_addrs[] and init_regress() specify address the DNS          */
/*       server must beable to resolve                                        */
/* NOTE: on EBSs linix machine, inorder to add a domain name edit the file    */
/*       /etc/named.d/db.etcbin.com; add a new machine under the              */
/*       comment ;Our machines (for gethostbyname())                          */
/* NOTE: on EBSs linix machine, inorder to add a domain address edit the file */
/*       /etc/named.d/db.205.161.8; add a new machine under the               */
/*       comment ;Our machines (for gethostbyaddr())                          */
/* NOTE: on linix machine, use nslookup to resolve address or name            */
/* ********************************************************************       */

#include "socket.h"
#include "demo.h"
#include "tcreg.h"

#if (INCLUDE_DNS && DO_REG_DNS)

/* ********************************************************************   */
void display_errno(BOOLEAN error);
BOOLEAN check_errno(void);
BOOLEAN check_wait_on_error(void);
void check_exit_dns(void);
BOOLEAN check_hostent(PFHOSTENT hostresult, int index, int which_test);
void outprotoent(struct protoent *p);
void outservent(struct servent *s);
void  process_key(unsigned int key);

void init_regress(void);
void dns_regress(void);

RTIP_CDECL(int rand(void);)

/* ********************************************************************   */
#define MAX_TEST_DNS_ADDRS 9
#define HOSTBYNAME  0        /* Means the request is from gethostbyname */
#define HOSTBYADDR  1        /* Means the request is from gethostbyaddr */


/* ********************************************************************   */
/* addresses to use for regression test                                   */
/* NOTE: the routine init_regress() will assign expected IP addresses     */
/*       for these DNS addresses                                          */
char KS_FAR *test_dns_addrs[MAX_TEST_DNS_ADDRS]=
{
    "ns.BSDI.COM",
    "zork.tiac.net",
    "A17-254-3-183.apple.com",
    "MIT.MIT.EDU",
    "joe.etcbin.com",       /* added to host table by test */
    "moe.etcbin.com",       /* added to host table by test */
    "jon.etcbin.com",       /* added to host table by test */
    "doesnotexist.com",
    "invalidname1"
};

/* expected ip address corresponding to test_dns_addrs; in network    */
/* byte order; initialized by init_regress                            */
dword KS_FAR test_ip_addrs[MAX_TEST_DNS_ADDRS];

int NUM_SERVERS = 1;
BOOLEAN dns_quit;
BOOLEAN wait_on_error;
BOOLEAN wait_every_test;
static char KS_FAR io_buffer[20]; /* made static to restrict scope and avoid conflict */
int delay_between_tests;
int dns_num_loop;

/* ********************************************************************   */
void dns_test(void)
{
char option;
#if (INCLUDE_DB)
    int number;
#endif
#if (INCLUDE_DNS)
    char dns_name1[100];
    char dns_name2[100];
    char address[4];
    struct protoent *protoresult;
    struct servent *servresult;
    PFHOSTENT hostresult;
#endif

    init_regress();

#if (INCLUDE_DNS)
    xn_add_host_table_entry("joe.etcbin.com", hl2net(0x35363738ul));
    xn_add_host_table_entry("no1.etcbin.com", hl2net(0x35363738ul));
    xn_add_host_table_entry("no2.etcbin.com", hl2net(0x35363738ul));
    xn_add_host_table_entry("moe.etcbin.com", hl2net(0x15363738ul));
    xn_add_host_table_entry("jon.etcbin.com", hl2net(0x25363738ul));
    xn_delete_host_table_entry("no1.etcbin.com");
    xn_delete_host_table_entry("no2.etcbin.com");
#endif

    for (;;)
    {
#if (INCLUDE_DNS)
        tm_puts( "1) Test gethostbyname()");
        tm_puts( "2) Test gethostbyaddr()");
#endif
#if (INCLUDE_DB)
        tm_puts( "3) Test getprotobyname()");
        tm_puts( "4) Test getprotobynumber()");
        tm_puts( "5) Test getservbyname()");
        tm_puts( "6) Test getservbyport()");
#endif
#if (INCLUDE_DNS)
        tm_puts( "7) Clear Host Cache");
#endif
        tm_puts( "R) Regression Test");
        tm_puts( "Q) Quit");

        promptstring((PFCCHAR)"Enter choice: ", (PFCHAR)io_buffer);
        option = io_buffer[0];

        switch(option)
        { 
#if (INCLUDE_DNS)
        case '1':       /* gethostbyname */
            promptstring((PFCCHAR)"Enter name: ", (PFCHAR)dns_name1);

            hostresult = gethostbyname(dns_name1);
        
            if (hostresult != 0)
            {
                tm_puts( "");
                tm_puts( "TEST PASSED");
                form_str_ip_addr(display_str, "Returned host ip: ",
                    (PFBYTE)hostresult->h_addr);
                tm_puts( display_str);
            }
            else
            {
                tm_puts( "");
                form_str_str(display_str, "TEST FAILED: Host not found; host : ", 
                    dns_name1);
                tm_puts( display_str);
                display_errno(FALSE);
            }

            break;

        case '2':   /* gethostbyaddr */
            promptstring((PFCCHAR)"Enter address: ", (PFCHAR)io_buffer);
            ip_str_to_bin((PFBYTE)address, (PFCHAR)io_buffer);

            hostresult = gethostbyaddr(address, 0, 0);
            if (hostresult != 0)
            {
                tm_puts( "");
                tm_puts( "TEST PASSED");
                form_str_str(display_str, "Domain name = ", hostresult->h_name);
                tm_puts( display_str);
            }
            else
            {
                tm_puts( "");
                tm_puts( "TEST FAILED: address not found.");
                display_errno(FALSE);
            }
    
            break;
#endif

#if (INCLUDE_DB)
        case '3':
            promptstring((PFCCHAR)"Enter protocol name: ", (PFCHAR)dns_name1);

            protoresult = getprotobyname(dns_name1);
            if (protoresult != 0)
            {
                outprotoent(protoresult);
            }
            else
            {           
                tm_puts( "");
                tm_puts( "TEST FAILED: Protocol information not found.");
                display_errno(FALSE);
            }
            break;

        case '4':
            promptstring((PFCCHAR)"Enter protocol number in decimal: ", 
                (PFCHAR)io_buffer);
            number = tc_atoi((PFCHAR)io_buffer);

            protoresult = getprotobynumber(number);
            if (protoresult != 0)
            {
                outprotoent(protoresult);
            }
            else
            {           
                tm_puts( "");
                tm_puts( "TEST FAILED: Protocol information not found.");
                display_errno(FALSE);
            }
            break;

        case '5':
            promptstring((PFCCHAR)"Enter service name: ", (PFCHAR)dns_name1);
            promptstring((PFCCHAR)"Enter protocol name: ", (PFCHAR)dns_name2);

            servresult = getservbyname(dns_name1, dns_name2);
            if (servresult != 0)
            {
                outservent(servresult);
            }
            else
            {           
                tm_puts( "");
                tm_puts( "TEST FAILED: Service information not found.");
                display_errno(FALSE);
            }
            
            break;

        case '6':
            promptstring((PFCCHAR)"Enter port number in decimal: ", (PFCHAR)io_buffer);
            number = tc_atoi((PFCHAR)io_buffer);
            promptstring((PFCCHAR)"Enter protocol name: ", (PFCHAR)dns_name2);

            servresult = getservbyport(number, dns_name2);
            if (servresult != 0)
            {
                outservent(servresult);
            }
            else
            {           
                tm_puts( "");
                tm_puts( "TEST FAILED: Service information not found.");
                display_errno(FALSE);
            }

            break;
#endif
    
#if (INCLUDE_DNS && INCLUDE_DNS_CACHE)
        case '7':
            if (xn_clear_host_cache())
                tm_puts( "TEST FAILED: xn_clear_host_cache failed");

            break;
#endif

        case 'r':
        case 'R':
            promptstring((PFCCHAR)"Wait? (e=error, t=every test or n=no) ", 
                (PFCHAR)io_buffer);
            wait_on_error = FALSE;
            wait_every_test = FALSE;
            if (io_buffer[0] == 'e')
                wait_on_error = TRUE;
            if (io_buffer[0] == 't')
                wait_every_test = TRUE;

            request_int("Enter delay in seconds between requests (0=flood mode): ", 
                &delay_between_tests);

            request_int("Enter number of times to run test (-1 = forever): ", 
                &dns_num_loop);
            dns_regress();    
            break;          

        case 'Q':
        case 'q':
            return;

       default:
            process_key(option);
        }

        tm_puts( "");
        tm_puts( "");
     }
}



void dns_regress(void)
{
int index;
int loop_cnt;
long int successes, failures;               
dword start_time, end_time;
int   hours, minutes, seconds;
dword totaltime;
#if (INCLUDE_DNS)
    int   randclear;
    int   which_test;
    PFHOSTENT hostresult;
    PFBYTE ip_addr;
#endif
    
    successes = 0;
    failures = 0;
    start_time = ks_get_ticks();

    tm_puts( "");
    tm_puts( "Press Q to quit.");
    tm_puts( "");
    dns_quit = FALSE;   /* set to TRUE by process key when q or Q hit */
    loop_cnt = 0;
    while (!dns_quit)
    {
        if (dns_num_loop != -1)
        {
            loop_cnt++;
            if (loop_cnt >= dns_num_loop)
                break;
        }
#if (INCLUDE_DNS)
#if (INCLUDE_DNS_CACHE)
        /* ---------------------------------------------------------------   */
        randclear = rand() % 20;
        if (randclear == 0)
        {
            tm_puts( "");
            tm_puts( "---------------------------------");

            tm_puts( "Clearing cache . . .");
            xn_clear_host_cache();
        }
#endif  /* INCLUDE_DNS_CACHE */

        /* ---------------------------------------------------------------   */
        index = rand() % (MAX_TEST_DNS_ADDRS);
        which_test = rand() % 2;

        tm_puts( "");
        tm_puts( "---------------------------------");
        
        if (index == (MAX_TEST_DNS_ADDRS-2))
        {
            exp_errno = ENODATA;
        }
        else if (index == (MAX_TEST_DNS_ADDRS-1))
        {
            exp_errno = ENODATA;
        }
        else
            exp_errno = 0;

        if (which_test == HOSTBYNAME)
        {
            form_str_str(display_str, "Requesting host : ", 
                         test_dns_addrs[index]);
            tm_puts( display_str);
            hostresult = gethostbyname(test_dns_addrs[index]);
        }
        else
        {
            ip_addr = (PFBYTE)&test_ip_addrs[index];
            form_str_ip_addr(display_str, "Requesting addr ", ip_addr);
            tm_puts( display_str);
            hostresult = gethostbyaddr((PFCHAR)(&test_ip_addrs[index]), 0, 0);
        }

        if (check_hostent(hostresult, index, which_test))
            successes++;
        else
        {
            failures++;
            if (!check_wait_on_error())
                return;
        }

        check_exit_dns();

        /* ---------------------------------------------------------------   */
        if (delay_between_tests > 0)
            ks_sleep((word)(delay_between_tests * ks_ticks_p_sec()));
#endif    /* end of if INCLUDE_DNS */
    }

    end_time = ks_get_ticks();

    form_str_lint(display_str, "Total successes: ", successes);
    tm_puts( display_str);
    form_str_lint(display_str, "Total failures: ", failures);
    tm_puts( display_str);

    if (failures+successes > 0)
    {
        form_str_lint(display_str, "Success percentage: %d", (100*successes)/
            (failures+successes) );
        tm_puts( display_str);
    }
    else
    {
        tm_puts( "Success percentage: Indeterminate.");
    }

    tm_puts( "Total test time: ");
    totaltime = ((unsigned long)end_time-(unsigned long)start_time) /
                (unsigned long)ks_ticks_p_sec();
    form_str_dint(display_str, "totaltime =", totaltime);
    tm_puts( display_str);

    seconds = (int)((totaltime)%60);
    minutes = (int)(((totaltime)/60)%60);
    hours = (int)((totaltime)/3600);

    if (hours>1)
    {
        form_str_int(display_str, "%d Hours",hours);
        tm_puts( display_str);
    }
    if (hours == 1)
        tm_puts( "1 Hour");
    if (minutes>1)
    {
        form_str_int(display_str, "%d Minutes ",minutes);
        tm_puts( display_str);
    }
    if (minutes == 1)
        tm_puts( "1 Minute");
    if (seconds>1)
    {
        form_str_int(display_str, "%d Seconds",seconds);
        tm_puts( display_str);
    }
    if (seconds == 1)
        tm_puts( "1 Second");
}

    


/* initialize IP address for each DNS address in test_dns_addrs   */
/* NOTE: these values might need to be modified                   */
void init_regress(void)
{
    /* ns.BSDI.COM,   */
    SETIPADDR((PFBYTE)&test_ip_addrs[0],  205,  230,  225,   16);

    /* zork.tiac.net,   */
    SETIPADDR((PFBYTE)&test_ip_addrs[1],  199,    0,   65,    2);

    /* apple.com,   */
    SETIPADDR((PFBYTE)&test_ip_addrs[2],  17,   254,    3,  183);

    /* MIT.MIT.EDU,   */
    SETIPADDR((PFBYTE)&test_ip_addrs[3],   18,   72,    0,  100);

    /* joe.etcbin.com, added to host table by test   */
    SETIPADDR((PFBYTE)&test_ip_addrs[4], 0x35, 0x36, 0x37, 0x38);

    /* moe.etcbin.com, added to host table by test   */
    SETIPADDR((PFBYTE)&test_ip_addrs[5], 0x15, 0x36, 0x37, 0x38);

    /* jon.etcbin.com, added to host table by test   */
    SETIPADDR((PFBYTE)&test_ip_addrs[6], 0x25, 0x36, 0x37, 0x38);

    /* doesnotexist.com,   */
    SETIPADDR((PFBYTE)&test_ip_addrs[7],    0,    0,    0,    0);

    /* invalidname1   */
    SETIPADDR((PFBYTE)&test_ip_addrs[8],    0,    0,    0,    0);
}

void display_errno(BOOLEAN error)
{
int act_errno;

    act_errno = xn_getlasterror();
    if (error)
    {
        form_str_str2(display_str, "ERROR: ACTUAL ERRNO, EXP ERRNO = ",
            xn_geterror_string(act_errno), xn_geterror_string(exp_errno));
        tm_puts( display_str);
    }
    else
    {
        form_str_str2(display_str, "ACTUAL ERRNO, EXP ERRNO = ",
            xn_geterror_string(act_errno), xn_geterror_string(exp_errno));
        tm_puts( display_str);
    }
}

BOOLEAN check_errno(void)
{
int act_errno;

    act_errno = xn_getlasterror();
    if (act_errno != exp_errno)
    {
        display_errno(TRUE);
        return(FALSE);
    }
    else
        display_errno(FALSE);
    return(TRUE);
}

/* return TRUE if should continue   */
BOOLEAN check_wait_on_error(void)
{
char c;

    if (wait_on_error)
    {
        tm_puts("Enter q to quit or newline to continue");
        c = (char)tm_getch();  /* pause the test so failure is seen */
        if (c == 'q')
            return(FALSE);
    }
    return(TRUE);
}

void check_exit_dns(void)
{
char c;

    if (wait_every_test)
    {
        c = (char)tm_getch();  /* pause the test so failure is seen */
        if ( (c == 'q') || (c == 'x') )
            aos_exit();
    }
}

BOOLEAN check_hostent_vals(PFHOSTENT hostresult, int index, int which_test)
{
byte ip_addr[4];
BOOLEAN ret_val;
PFDWORD addr_ptr;

    ARGSUSED_INT(which_test);

    ret_val = TRUE;

    addr_ptr = (PFDWORD)hostresult->h_addr;
    if ( ((dword)hostresult->ip_addr.s_un.s_addr !=
         (dword)test_ip_addrs[index]) ||
         ((dword)(*addr_ptr) !=
         (dword)test_ip_addrs[index]) )
    {
        tm_puts( "");
        tm_puts( "TEST FAILURE!!!!!");
        form_str_ip_addr(display_str, "Returned host ip: ",
            (PFBYTE)hostresult->h_addr);
        tm_puts( display_str);
        ip_addr[0] = (byte)test_ip_addrs[index];
        ip_addr[1] = (byte)(test_ip_addrs[index] >> 8);
        ip_addr[2] = (byte)(test_ip_addrs[index] >> 16);
        ip_addr[3] = (byte)(test_ip_addrs[index] >> 24);
        form_str_ip_addr(display_str, "Expected host ip: ", ip_addr);
        tm_puts( display_str);
        if (hostresult->h_addr != (PFCHAR)&(hostresult->ip_addr.s_un.s_addr))
        {
            form_str_dint2(display_str, "host address != ip_addr",
                (dword)(hostresult->h_addr), 
                (dword)(&hostresult->ip_addr.s_un.s_addr));
            tm_puts( display_str);
        }

        ret_val = FALSE;
    }

    if ( tc_strcmp(hostresult->sz_name, test_dns_addrs[index]) ||
         tc_strcmp(hostresult->sz_name, test_dns_addrs[index]) )
    {
        tm_puts( "");
        tm_puts( "TEST FAILURE!!!!!");
        form_str_str(display_str, "Returned host name: ", hostresult->sz_name);
        tm_puts( display_str);
        form_str_str(display_str, "Expected host name: ", test_dns_addrs[index]);
        tm_puts( display_str);
        if (hostresult->sz_name != hostresult->h_name)
        {
            form_str_dint2(display_str, "host name address != sz_name",
                (dword)hostresult->sz_name, (dword)hostresult->h_name);
            tm_puts( display_str);
        }

        ret_val = FALSE;
    }

    if (hostresult->h_length != 4)
    {
        form_str_int(display_str, "h_length != 4, it = ",   hostresult->h_length);
        tm_puts( display_str);
        ret_val = FALSE;
    }

    return(ret_val);
}


BOOLEAN check_hostent(PFHOSTENT hostresult, int index, int which_test)
{
BOOLEAN ret_val;

    ARGSUSED_INT(which_test);
    ret_val = TRUE;

    if (hostresult != 0)
    {
        tm_puts( "");
        form_str_str(display_str, "Returned DNS addr: ", hostresult->h_name);
        tm_puts( display_str);
        form_str_ip_addr(display_str, "Returned IP  addr: ", 
            (PFBYTE)hostresult->h_addr);
        tm_puts( display_str);

        /* if not expecting an error then check result              */
        /* tbd - check more fields + check the hostent part of the  */
        /*       structure and not the extended part of the address */
        /*       and name                                           */
        if (!exp_errno)
        {   
            ret_val = check_hostent_vals(hostresult, index, which_test);
        }
        else
        {
            form_str_int(display_str, "TEST FAILURE: no error but exp errno = ",
                exp_errno);
            tm_puts( display_str);
            ret_val = FALSE;
        }
    }

    /* gethostbyname() failed; check if we were expecting the error   */
    else
    {
        if (!exp_errno)
        {
            tm_puts( "");
            if (which_test == HOSTBYNAME)
                tm_puts( "TEST FAILURE: gethostbyname failed!!!");
            else
                tm_puts( "TEST FAILURE: gethostbyaddr failed!!!");

            check_errno();
            ret_val = FALSE;
        }
        else
        {
            if (!check_errno())
                ret_val = FALSE;
        }
    }

    return(ret_val);
}

void outprotoent(struct protoent *p)
{
    tm_puts( "");
    tm_puts( "Test Succeeded");
    tm_puts( "Protocol information: ");
    form_str_str(display_str, "p_name = ", p->p_name);
    tm_puts( display_str);
    form_str_int(display_str, "p_proto = ", p->p_proto);
    tm_puts( display_str);
}

void outservent(struct servent *s)
{
    tm_puts( "");
    tm_puts( "Test Succeeded");
    tm_puts( "Server information: ");
    form_str_str(display_str, "s_name = ", s->s_name);
    tm_puts( display_str);
    form_str_int(display_str, "s_port = ", s->s_port);
    tm_puts( display_str);
    form_str_str(display_str, "s_proto = ", s->s_proto);
    tm_puts( display_str);
}

#endif   /* INCLUDE_DNS && DO_REG_DNS */
