#include    "rtip.h" 
#include    "socket.h"
#include    "demo.h"
#include    "tcreg.h"

/* ********************************************************************   */
/* TCP/IP PPP REGRESSION TEST                                             */
/* ********************************************************************   */

#if (defined(INCLUDE_PPP) && DO_REG_PPP)    
#define CHAP_LOOPS 10       /* make chap test run longer so can verify */
                            /* challenges during network phase   */

byte secret[10] = {1,2,3,4,5,6,7,8,9,10};

#if (INCLUDE_PPP_DNS)
byte dns1_addr[4] = {205, 161, 8, 44};
byte dns2_addr[4] = {205, 161, 8, 45};
byte dns3_addr[4] = {205, 161, 8, 46};
byte dns4_addr[4] = {205, 161, 8, 47};
#endif

#define PPP_WAIT_TIME_SHORT 10      /* used when error expected */
#define PPP_WAIT_TIME_LONG  60

/* from pppapi.c   */
struct lcp_side_s KS_FAR *get_side_p_lcp(int iface_no, int host);

/* ********************************************************************   */
/* PPP SERVER                                                             */
/* ********************************************************************   */
void  ppp_srv_test(void)                             /* __fn__*/
{
struct sockaddr_in sin;
int  sin_len;
int  options;
byte temp_ip_min[IP_ALEN];
byte temp_ip_max[IP_ALEN];
byte orig_remote_ip[4];
dword dtemp_ip_min, dtemp_ip_max;
dword dtemp_ip_curr, dtemp_ip, dtemp_ip_x;
int i;
PIFACE pi;

#if (INCLUDE_CHAP)
struct lcp_side_s KS_FAR *side_p;                       
#endif

    DEBUG_LOG("start PPP server test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

    /* ---------------------------------------------------------------   */
    group_num = 1;

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - no options negotiated, no PAP, no IPCP address      */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 2: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - no options negotiated, no PAP, no IPCP address;     */
    /*               tests open done on an already open connection       */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 2;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* redo the open - let the server do it */
                                    /* since it will send the sync message and   */
                                    /* we need to make sure the reopen is done   */
                                    /* before that happens                       */

#        if (!NT)
        options = DO_NO_OPTIONS;
        ts_sock_m = tcp_sbla(1050, MY_IP, &ts_sock_s, 
                             (struct sockaddr_in KS_FAR *)&sin, (int KS_FAR *)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        send_gt_sync(); 

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1:                                                              */
    /* TEST 3: server binds to 1050, connects to 100;  recv; send            */
    /*         client binds to 100,  connects to 1050; send; recv            */
    /*         PPP - no options negotiated, no PAP, no IPCP address;         */
    /*               tests server closes then opens when client never closes */
    /*         NOTE: PPP commands done by rtip_ppp_open                      */
    test_num = 3;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG); /* start PPP */
        close_ppp();            /* close then */
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG); /* redo the open - let the server do it */
                                /* since it will send the sync message and   */
                                /* we need to make sure the reopen is done   */
                                /* before that happens                       */

#        if (!NT)
        options = DO_NO_OPTIONS;
        ts_sock_m = tcp_sbla(1050, MY_IP, &ts_sock_s, 
                             (struct sockaddr_in KS_FAR *)&sin, (int KS_FAR *)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        send_gt_sync(); 

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------       */
    /* GROUP 1:                                                              */
    /* TEST 4: server binds to 1050, connects to 100;  recv; send            */
    /*         client binds to 100,  connects to 1050; send; recv            */
    /*         PPP - no options negotiated, no PAP, no IPCP address;         */
    /*               tests server closes then opens when client never closes */
    /*         NOTE: PPP commands done by rtip_ppp_open                      */
    test_num = 4;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG); /* start PPP */
        close_ppp();            /* close then */
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG); /* redo the open - let the server do it */
                                /* since it will send the sync message and   */
                                /* we need to make sure the reopen is done   */
                                /* before that happens                       */

#        if (!NT)
        options = DO_NO_OPTIONS;
        ts_sock_m = tcp_sbla(1050, MY_IP, &ts_sock_s, 
                             (struct sockaddr_in KS_FAR *)&sin, (int KS_FAR *)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        send_gt_sync(); 

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        /* *******************************   */
        /* STEP 2                            */
        check_general();

        options = DO_NO_OPTIONS;
        ts_sock_m = tcp_sbla(1050, MY_IP, &ts_sock_s, 
                             (struct sockaddr_in KS_FAR *)&sin, (int KS_FAR *)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        send_gt_sync(); 

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* PAP/CHAP tests                                                    */
    group_num = 2;

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 1: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client logs on to server with good user/password    */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;
    
    if (run_this_test())
    {
        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client logs on to server with bad user/password     */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 2;
    
    if (run_this_test())
    {
        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 3: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client will reject PAP, lcp open should fail        */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;
    
    if (run_this_test())
    {
        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        /* open should fail   */
        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

#if (INCLUDE_CHAP)
    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 4: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS*CHAP_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 5: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*               server CHAP or PAP, client PAP => PAP               */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 5;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS*CHAP_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 6: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*               server CHAP or PAP, client CHAP => CHAP             */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 6;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS*CHAP_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------      */
    /* GROUP 2:                                                             */
    /* TEST 7: server binds to 1040; recvf;  sendto                         */
    /*         client                sendto; recvf                          */
    /*         NOTE: forces sendto to bind for client                       */
    /*         PPP - server: CHAP bad algorithm; client CHAP MD5 and PAP => */
    /*               open fails                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                     */
    test_num = 7;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* hack to force MSChap (this is not supported but we want   */
        /* to see how the client tries to negotiate)                 */
        side_p = get_side_p_lcp(interface_no, LOCAL_HOST);
        if (side_p)
            side_p->want.chap_algorithm = 0x80;
        else
            tm_puts( "regppp.c: OOPS: get_side_p_lcp failed");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;
    
        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 2:                                                            */
    /* TEST 8: server binds to 1040; recvf;  sendto                        */
    /*         client                sendto; recvf                         */
    /*         NOTE: forces sendto to bind for client                      */
    /*         PPP - server: CHAP bad algorithm; client CHAP => open fails */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 8;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* hack to force MSChap (this is not supported but we want   */
        /* to see how the client tries to negotiate)                 */
        side_p = get_side_p_lcp(interface_no, LOCAL_HOST);
        if (side_p)
            side_p->want.chap_algorithm = 0x80;
        else
            tm_puts( "regppp.c: OOPS: get_side_p_lcp failed");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;
    
        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 2:                                                           */
    /* TEST 9: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - server: CHAP bad algorithm; client PAP => open fails */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* hack to force MSChap (this is not supported but we want   */
        /* to see how the client tries to negotiate)                 */
        side_p = get_side_p_lcp(interface_no, LOCAL_HOST);
        if (side_p)
            side_p->want.chap_algorithm = 0x80;
        else
            tm_puts( "regppp.c: OOPS: get_side_p_lcp failed");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;
    
        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }
#endif      /* INCLUDE_CHAP */

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 10: server binds to 1040; recvf;  sendto                     */
    /*          client                sendto; recvf                      */
    /*          NOTE: forces sendto to bind for client                   */
    /*          PPP - PAP negotiated, no IPCP address                    */
    /*                server PAP, client PAP and CHAP=>PAP               */
    /*                client logs on to server with good user/password   */
    /*          NOTE: PPP commands done by rtip_ppp_open                 */
    test_num = 10;
    
    if (run_this_test())
    {
        /* add account and mandate PAP   */
        xn_pap_add_user("MARY\\erin", "greg");
        xn_lcp_want_pap(interface_no, LOCAL_HOST);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

#if (INCLUDE_CHAP)
    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 11: server binds to 1040; recvf;  sendto                     */
    /*          client                sendto; recvf                      */
    /*          NOTE: forces sendto to bind for client                   */
    /*          PPP - CHAP negotiated, no IPCP address                   */
    /*                server CHAP, client PAP and CHAP=>CHAP             */
    /*          NOTE: PPP commands done by rtip_ppp_open                 */
    test_num = 11;
    
    if (run_this_test())
    {
        /* mandate CHAP   */
        if (xn_lcp_want_chap(interface_no, LOCAL_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.srv.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.cli.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS*CHAP_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }
#endif      /* INCLUDE_CHAP */


    /* ---------------------------------------------------------------   */
    /* IPCP ADDRESS tests                                                */
    group_num = 3;

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 1: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server only sends REQ                               */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's, does not send address in IPCP req, or any other     */
        /* address that does not match  his_ip_address;                  */
        /* this will cause the server to NAK the initial IPCP Config-Req */
        /* it recieves and send his_ip_address in the NAK since client   */
        /* does not send address in its initial IPCP Config-Req,         */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client send REQ; both address requested  */
    /*               are good                                            */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 2;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req        */
        /* with 0's or any other address that does not match                  */
        /* his_ip_address) -                                                  */
        /* this ensures Config-Req to be acceptable (NOTE: test 1 client      */
        /* tests the same scenerio without calling this routine but this test */
        /* will take a slightly different path in the code since              */
        /* xn_ipcp_want_address is called)                                    */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 3:                                                            */
    /* TEST 3: server binds to 1040; recvf;  sendto                        */
    /*         client                sendto; recvf                         */
    /*         NOTE: forces sendto to bind for client                      */
    /*         PPP - no PAP negotiated, IPCP address negotiated where      */
    /*               server and client sends REQ, server sends bad IP      */
    /*               address for its local address and accepts NAK address */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 3;
    
    if (run_this_test())
    {
        if (undo_set_ip())
            tm_puts( "GROUP 3, TEST 3: PPP SERVER - undo_set_ip failed-OOPS");

        /* Set local IP and mask   */
        if (xn_set_ip(interface_no, (PFBYTE)bad_ip_address, ip_mask_address))
        {
            form_str(display_str, "Set IP Failed");
            check_error();
        }

        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, 
                             (PFBYTE)bad_ip_address, TRUE);

        /* set what to pass back in a NAK (i.e. if otherside sends req      */
        /* with 0's, sends no address or sends any other address that does  */
        /* not match his_ip_address)                                        */
        /* tbd - this is not necessary for the test                         */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, 
                             his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 4: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client sends REQ, servers sends null IP  */
    /*               address for its local address, client NAKS it with  */
    /*               correct IP address                                  */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;
    
    if (run_this_test())
    {
        if (undo_set_ip())
            tm_puts( "GROUP 3, TEST 4: PPP SERVER - undo_set_ip failed-OOPS");

        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, ip_nulladdr, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* tbd - this is not necessary for the test                      */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 5: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server REQ, server does not know remote so NAKS     */
    /*               clients REQ                                         */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 5;
    
    if (run_this_test())
    {
        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address, or in this case client sends req with no      */
        /* address)                                                      */
        if (undo_attach())
            tm_puts( "GROUP 3, TEST 5: PPP SERVER - undo_attach failed-OOPS");
        xn_ipcp_want_address(interface_no, REMOTE_HOST, ip_nulladdr, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 6: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client sends REQ, servers sends bad IP   */
    /*               address for its local address and does not accept   */
    /*               NAK address - LCP open fails                        */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 6;
    
    if (run_this_test())
    {
        if (undo_set_ip())
            tm_puts( "GROUP 3, TEST 6: PPP SERVER - undo_set_ip failed-OOPS");

        /* Set local IP and mask   */
        if (xn_set_ip(interface_no, (PFBYTE)bad_ip_address, ip_mask_address))
        {
            form_str(display_str, "Set IP Failed");
            check_error();
        }

        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, (PFBYTE)bad_ip_address, FALSE);

        /* set receipt of NAK to be unacceptable   */
        xn_ipcp_set_option(interface_no, LOCAL_HOST, IPCP_ADDRESS, FALSE);          

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

/*      if (!check_ipcp_addresses(TRUE))   */
/*          check_error();                 */

        /* Set local IP and mask - set back to correct value   */
        if (xn_set_ip(interface_no, my_ip_address, ip_mask_address))
        {
            form_str(display_str, "Set IP Failed");
            check_error();
        }

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 3:                                                               */
    /* TEST 7: server binds to 1040; recvf;  sendto                           */
    /*         client                sendto; recvf                            */
    /*         NOTE: forces sendto to bind for client                         */
    /*         PPP - no PAP negotiated, IPCP address negotiated where         */
    /*               server and client sends REQ, servers sends bad IP        */
    /*               address for its local address and accepts NAK address    */
    /*               NOTE: same as test 3 except client gets remote addr from */
    /*               iface structure                                          */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 7;
    
    if (run_this_test())
    {
        if (undo_set_ip())
            tm_puts( "GROUP 3, TEST 3: PPP SERVER - undo_set_ip failed-OOPS");

        /* Set local IP and mask   */
        if (xn_set_ip(interface_no, (PFBYTE)bad_ip_address, ip_mask_address))
        {
            form_str(display_str, "Set IP Failed");
            check_error();
        }

        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, (PFBYTE)bad_ip_address, TRUE);

        /* set what to pass back in a NAK (i.e. if otherside sends req      */
        /* with 0's, sends no address or sends any other address that does  */
        /* not match his_ip_address)                                        */
        /* tbd - this is not necessary for the test                         */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------        */
    /* GROUP 3:                                                               */
    /* TEST 8: server binds to 1040; recvf;  sendto                           */
    /*         client                sendto; recvf                            */
    /*         NOTE: forces sendto to bind for client                         */
    /*         PPP - no PAP negotiated, IPCP address negotiated where         */
    /*               server and client sends REQ, servers sends null IP       */
    /*               address for its local address, client NAKS it with       */
    /*               correct IP address                                       */
    /*               NOTE: same as test 4 except client gets remote addr from */
    /*               iface structure                                          */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 8;
    
    if (run_this_test())
    {
        if (undo_set_ip())
            tm_puts( "GROUP 3, TEST 8: PPP SERVER - undo_set_ip failed-OOPS");

        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, ip_nulladdr, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* tbd - this is not necessary for the test                      */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 9: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client sends REQ, client sends null IP   */
    /*               address for its local address, server NAKS it with  */
    /*               correct IP address from pool                        */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 9;
    
    if (run_this_test())
    {
        /* set up minimum pool address   */
        tc_mv4(&dtemp_ip_curr, his_ip_address, 4);  
        dtemp_ip_curr = dtemp_ip_min = net2hl(dtemp_ip_curr) + 10;
        dtemp_ip_x = hl2net(dtemp_ip_min);
        tc_mv4(temp_ip_min, &dtemp_ip_x,  4);

        /* set up maximum pool address   */
        dtemp_ip_max = dtemp_ip_curr + 15;
        dtemp_ip_x = hl2net(dtemp_ip_max);
        tc_mv4(temp_ip_max,  &dtemp_ip_x,  4);

DEBUG_ERROR("min pool:", IPADDR, temp_ip_min, 0);
DEBUG_ERROR("max pool:", IPADDR, temp_ip_max, 0);

        /* need to restore remote IP address when done with test   */
        tc_mv4(orig_remote_ip, his_ip_address, 4);

        /* set up address pool   */
        xn_ipcp_want_pool(interface_no, temp_ip_min,
                          temp_ip_max);

        for (i=0; i<10; i++)
        {
            DEBUG_ERROR("START NEW LOOP - i = ", EBS_INT1, i, 0);
            if (undo_set_ip())
                tm_puts( "GROUP 3, TEST 9: PPP SERVER - undo_set_ip failed-OOPS");

            /* set what to send in REQ   */
            xn_ipcp_want_address(interface_no, LOCAL_HOST, 
                                 my_ip_address, FALSE);

            rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

            /* set up expected remote IP address for check_ipcp_addresses(TRUE)   */
            if (dtemp_ip_curr > dtemp_ip_max)
                dtemp_ip_curr = dtemp_ip_min;
            dtemp_ip = hl2net(dtemp_ip_curr);
            tc_mv4(his_ip_address, &dtemp_ip, 4);
            dtemp_ip_curr += 1;

            /* check IPCP addresses; give it 2 tries; this is          */
            /* expected in case negotiation LCP phase starts over      */
            /* again when IPCP phase is already in progress, then      */
            /* this test would have doled out one IP addresses then    */
            /* when it starts over the IPCP will dole out the          */
            /* next address;                                           */
            /* NOTE: all addresses in range are tried by pool code in  */
            /*       IPCP so the first address won't be doled out and  */
            /*       lost, i.e. it will be free to dole out again      */
            /* This restarting can happen due to the timing of the     */
            /* regression test, i.e. each test opens a PPP connection, */
            /* terminates it then on the next test opens it again;     */
            /* for example, if the client starts the open again before */
            /* the server has called xn_lcp_open the negotiation will  */
            /* proceed (as defined by RFC); now the server calls       */
            /* xn_lcp_open and starts the negotiation again            */
            if (!check_ipcp_addresses(FALSE))   /* might fail */
            {
                /* set up expected remote IP address for check_ipcp_addresses(TRUE)   */
                if (dtemp_ip_curr > dtemp_ip_max)
                    dtemp_ip_curr = dtemp_ip_min;
                dtemp_ip = hl2net(dtemp_ip_curr);
                tc_mv4(his_ip_address, &dtemp_ip, 4);
                dtemp_ip_curr += 1;
                if (!check_ipcp_addresses(TRUE))
                    check_error();
            }

#            if (!NT)
            us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
            us_rs(us_sock, 17, 17, RCVF|SNDTO, 2, MAX_LEN, 0); 
    
            closesocket(us_sock);
#            endif

            /* close PPP (send terminate-do not call ppp_close since it   */
            /* will reset options)                                        */
            if (i != 9)
                xn_ppp_close(interface_no, FALSE);
            else
                close_ppp();

            check_general();
            ks_sleep((word)(2*ks_ticks_p_sec()));
        }

DEBUG_ERROR("done with loop", NOVAR, 0, 0);
        /* fix up remote address and routing table back to orig remote address   */
        tc_mv4(his_ip_address, orig_remote_ip, 4);
        pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
        if (pi)
            tc_mv4(pi->addr.his_ip_addr, his_ip_address, 4);
        else
        {
            DEBUG_ERROR("GROUP 3, TEST 9 - wrong interface", NOVAR, 0, 0);
        }
        xn_set_ip(interface_no, my_ip_address, (PFBYTE)ip_ffaddr);

        /* close PPP   */
        close_ppp();
DEBUG_ERROR("done with close_ppp", NOVAR, 0, 0);

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* Address-and-Control-Field-Compression, ACFC, tests (LCP OPTION)   */
    group_num = 4;

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests ACFC, no PAP, no IPCP address       */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 4:                                                            */
    /* TEST 2: server binds to 1050, connects to 100;  recv; send          */
    /*         client binds to 100,  connects to 1050; send; recv          */
    /*         PPP - server requests ACFC via NAK, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 2;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression via NAK   */
        xn_lcp_want_option(interface_no, REMOTE_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - both sides request ACFC, no PAP, no IPCP address    */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 4: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests ACFC which is not accepted          */
    /*               (i.e. rejected->dropped),                           */
    /*               no PAP, no IPCP address                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 5: server binds to 1050, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to 1050; send; recv         */
    /*         PPP - server requests ACFC via NAK which is not accepted,  */
    /*               (i.e. retries->dropped),                             */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression via NAK   */
        xn_lcp_want_option(interface_no, REMOTE_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 6: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests ACCM, no PAP, no IPCP address       */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 6;

    if (run_this_test())
    {
        /* request ACCM   */
        xn_lcp_want_accm(interface_no, LOCAL_HOST, 0);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 4:                                                               */
    /* TEST 7: server binds to 1050, connects to 100;  recv; send             */
    /*         client binds to 100,  connects to 1050; send; recv             */
    /*         PPP - server and client request MAGIC, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 7;

    if (run_this_test())
    {
        /* request MAGIC number    */
        xn_lcp_want_magic(interface_no, 5034, 1943);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------             */
    /* GROUP 4:                                                                    */
    /* TEST 8: server binds to 1050, connects to 100;  recv; send                  */
    /*         client binds to 100,  connects to 1050; send; recv                  */
    /*         PPP - server requests MAGIC client rejects, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                            */
    test_num = 8;

    if (run_this_test())
    {
        /* request MAGIC number    */
        xn_lcp_want_magic(interface_no, 1034, 2943);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------                 */
    /* GROUP 4:                                                                        */
    /* TEST 9: server binds to 1050, connects to 100;  recv; send                      */
    /*         client binds to 100,  connects to 1050; send; recv                      */
    /*         PPP - server requests MAGIC, client accepts it, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                                */
    test_num = 9;

    if (run_this_test())
    {
        /* request MAGIC number    */
        xn_lcp_want_magic(interface_no, 5034, 2943);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* Protocol-Field-Compression, PFC, tests (LCP OPTION)               */
    group_num = 5;

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests PFC, no PAP, no IPCP address        */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 2: server binds to 1050, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to 1050; send; recv         */
    /*         PPP - server requests PFC via NAK, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression via NAK   */
        xn_lcp_want_option(interface_no, REMOTE_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - both sides request PFC, no PAP, no IPCP address     */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 4: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests PFC which is not accepted           */
    /*               (i.e. rejected->dropped),                           */
    /*               no PAP, no IPCP address                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 5: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server requests PFC via NAK which is not accepted,  */
    /*               (i.e. retries->dropped),                            */
    /*               no PAP, no IPCP address                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 5;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression via NAK   */
        xn_lcp_want_option(interface_no, REMOTE_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* IPCP COMPRESSIONS tests                                           */
    group_num = 6;

    /* ---------------------------------------------------------------    */
    /* GROUP 6:                                                           */
    /* TEST 1: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP compression negotiated where */
    /*               server only sends REQ                                */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_compress(interface_no, LOCAL_HOST, 16);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP compress negotiated where   */
    /*               server and client send REQ; both address requested  */
    /*               are good                                            */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 2;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_compress(interface_no, LOCAL_HOST, 16);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (!check_ipcp_addresses(TRUE))
            check_error();

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 6:                                                           */
    /* TEST 3: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP compression negotiated where */
    /*               server only sends REQ; client rejects compression;   */
    /*               server accepts the reject                            */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_compress(interface_no, LOCAL_HOST, 16);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* MRU tests (LCP OPTION)                                            */
    group_num = 7;

    /* TEST 1: server request MRU 1480; client NAKS 750; server requests 750   */
    /*         server negotiable, client negotiable                            */
    /* TEST 2: server request MRU 1480; client NAKS 750; server accepts        */
    /*         server not negotiable, client not negotiable                    */
    /* TEST 3: server request MRU 1480; client NAKS 750; server                */
    /*         requests 750 (since mru 750 < 1400 even though not negotiable)  */
    /*         server not negotiable, client negotiable                        */
    /* TEST 4: server request MRU 750; client NAKS 1480; server                */
    /*         requests 750; client accepts 750 since 750 < 1480               */
    /*         server not negotiable, client negotiable                        */
    /*                                                                         */
    /* ---------------------------------------------------------------         */
    /* GROUP 7:                                                                */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send              */
    /*         client binds to 100,  connects to 1050; send; recv              */
    /*         PPP - server request MRU 1480; client NAKS 750; server accepts  */
    /*         NOTE: PPP commands done by rtip_ppp_open                        */
    test_num = 1;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, LOCAL_HOST, 1480, TRUE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 750, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 7:                                                               */
    /* TEST 2: server binds to 1050, connects to 100;  recv; send             */
    /*         client binds to 100,  connects to 1050; send; recv             */
    /*         PPP - server request MRU 1480; client NAKS 750; server accepts */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 2;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, LOCAL_HOST, 1480, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 750, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server request MRU 1480; client NAKS 750; server    */
    /*               requests 750 (since mru 750 < 1400 even though not  */
    /*               neg)                                                */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;

    if (run_this_test())
    {
        /* request MRU; server not negotiable but will accept since remote   */
        /* mru of 750 is less than 1500                                      */
        xn_lcp_want_mru(interface_no, LOCAL_HOST, 1480, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 750, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 4: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server request MRU 750; client NAKS 1480; server    */
    /*               requests 750; client accepts 750 since negotiable   */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, LOCAL_HOST, 750, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 750, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 5: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         PPP - server request MRU 750; client NAKS 1480; server    */
    /*               requests 750; client accepts 750 since negotiable   */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 5;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, LOCAL_HOST, 750, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 750, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

#if (INCLUDE_PPP_DNS)
    /* ---------------------------------------------------------------   */
    /* IPCP ADDRESS tests                                                */
    group_num = 8;

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 1: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server only sends REQ                                */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's, does not send address in IPCP req, or any other     */
        /* address that does not match  his_ip_address;                  */
        /* this will cause the server to NAK the initial IPCP Config-Req */
        /* it recieves and send his_ip_address in the NAK since client   */
        /* does not send address in its initial IPCP Config-Req,         */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns2_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns1_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 2: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ; both address requested   */
    /*               are good                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns4_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req        */
        /* with 0's or any other address that does not match                  */
        /* his_ip_address) -                                                  */
        /* this ensures Config-Req to be acceptable (NOTE: test 1 client      */
        /* tests the same scenerio without calling this routine but this test */
        /* will take a slightly different path in the code since              */
        /* xn_ipcp_want_dns_address is called)                                */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns3_addr, dns1_addr, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns4_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 8:                                                            */
    /* TEST 3: server binds to 1040; recvf;  sendto                        */
    /*         client                sendto; recvf                         */
    /*         NOTE: forces sendto to bind for client                      */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where  */
    /*               server and client sends REQ, server sends bad IP      */
    /*               address for its local address and accepts NAK address */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 3;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            (PFBYTE)bad_ip_address, (PFCBYTE)0, TRUE);

        /* set what to pass back in a NAK (i.e. if otherside sends req      */
        /* with 0's, sends no address or sends any other address that does  */
        /* not match his_ip_address)                                        */
        /* tbd - this is not necessary for the test                         */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns2_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 4: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client sends REQ, servers sends null IP   */
    /*               address for its local address, client NAKS it with   */
    /*               correct IP address                                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;
    
    if (run_this_test())
    {
        /* set what to send in REQ - i.e request DNS address from otherside   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            ip_nulladdr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* tbd - this is not necessary for the test                      */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns3_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns4_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 5: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server REQ, server does not know remote so NAKS      */
    /*               clients REQ                                          */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;
    
    if (run_this_test())
    {
        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address, or in this case client sends req with no      */
        /* address)                                                      */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            ip_nulladdr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns1_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 6: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client sends REQ, servers sends bad IP    */
    /*               address for its local address and does not accept    */
    /*               NAK address - LCP open fails                         */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 6;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            (PFBYTE)bad_ip_address, (PFCBYTE)0, FALSE);

        /* set receipt of NAK to be unacceptable   */
        xn_ipcp_set_option(interface_no, LOCAL_HOST, IPCP_DNS_PRIMARY_SH,
            FALSE);             

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 8:                                                               */
    /* TEST 7: server binds to 1040; recvf;  sendto                           */
    /*         client                sendto; recvf                            */
    /*         NOTE: forces sendto to bind for client                         */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where     */
    /*               server and client sends REQ, servers sends bad IP        */
    /*               address for its local address and accepts NAK address    */
    /*               NOTE: same as test 3 except client gets remote addr from */
    /*               iface structure                                          */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 7;
    
    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            (PFBYTE)dns4_addr, (PFCBYTE)0, TRUE);

        /* set what to pass back in a NAK (i.e. if otherside sends req      */
        /* with 0's, sends no address or sends any other address that does  */
        /* not match his_ip_address)                                        */
        /* tbd - this is not necessary for the test                         */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns3_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns4_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------        */
    /* GROUP 8:                                                               */
    /* TEST 8: server binds to 1040; recvf;  sendto                           */
    /*         client                sendto; recvf                            */
    /*         NOTE: forces sendto to bind for client                         */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where     */
    /*               server and client sends REQ, servers sends null IP       */
    /*               address for its DNS address, client REJECTS it since     */
    /*               it doesn't know it                                       */
    /*               NOTE: same as test 4 except client gets remote addr from */
    /*               iface structure                                          */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 8;
    
    if (run_this_test())
    {
        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            ip_nulladdr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* tbd - this is not necessary for the test                      */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(0, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0); 
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 9: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               servers sends null IP but client does not know       */
    /*               DNS address, server not negotiable                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;
    
    if (run_this_test())
    {
        /* set what to send in REQ - i.e request DNS address from otherside   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            ip_nulladdr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(0, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(us_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

#endif      /* INCLUDE_PPP_DNS */
    
}

    
/* ********************************************************************   */
/* PPP CLIENT                                                             */
/* ********************************************************************   */
void  ppp_cli_test(void)                             /* __fn__*/
{
int tc_sock;
int options;
IFACE_INFO interface_info;
int i;
PFBYTE orig_local_ip[4];
PIFACE pi;

    DEBUG_LOG("start PPP client test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

    /* ---------------------------------------------------------------   */
    group_num = 1;

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - no options negotiated, no PAP, no IPCP address       */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - no options negotiated, no PAP, no IPCP address;      */
    /*               tests open done on an already open connection        */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        options = DO_NO_OPTIONS;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside         */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset */
        do_reg_write_select(tc_sock);

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        wait_gt_sync(); 

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1:                                                              */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv; pkt send    */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv    */
    /*         PPP - no options negotiated, no PAP, no IPCP address;         */
    /*               tests server closes then opens when client never closes */
    /*         NOTE: PPP commands done by rtip_ppp_open                      */
    test_num = 3;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        options = DO_NO_OPTIONS;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside         */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset */
        do_reg_write_select(tc_sock);

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        wait_gt_sync(); 

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 4: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - no options negotiated, no PAP, no IPCP address;      */
    /*               tests server and client interface_close without      */
    /*               ppp_close                                            */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        options = DO_NO_OPTIONS;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside         */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset */
        do_reg_write_select(tc_sock);

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        wait_gt_sync(); 

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();

        /* *******************************                 */
        /* STEP 2                                          */
        /* close the interface (i.e. don't send terminate) */
        xn_interface_close(interface_no);
        app_open_one(0); 
        if (xn_set_ip(interface_no, 
                      my_ip_address, 
                      ip_mask_address))
            tm_puts("GROUP 1, TEST 4: xn_set_ip failed");
        xn_ppp_init(interface_no, FALSE);   
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */
/*      app_set_ip_one(0);   */

        check_general();

        options = DO_NO_OPTIONS;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (struct sockaddr_in KS_FAR *)0, (int KS_FAR *)0, 17, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside         */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset */
        do_reg_write_select(tc_sock);

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        wait_gt_sync(); 

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
#        endif
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* PAP tests                                                         */
    group_num = 2;

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 1: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client logs on to server with good user/password    */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "greg");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client logs on to server with bad user/password     */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 2;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "geg");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 3: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - PAP negotiated, no IPCP address                     */
    /*               client will reject PAP, lcp open should fail        */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;

    if (run_this_test())
    {
        /* set so CONFIG-REQ for authentication from otherside is   */
        /* unacceptable                                             */
        xn_lcp_set_option(interface_no, REMOTE_HOST, LCP_AUTHENT, FALSE);

        /* lcp open should fail   */
        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }

#if (INCLUDE_CHAP)
    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 4: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*               client logs on to server with good user/password    */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 4;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS*CHAP_LOOPS, 
              MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 5: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*               server CHAP or PAP, client PAP => PAP               */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 5;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "greg");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS*CHAP_LOOPS, 
              MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 6: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - CHAP negotiated, no IPCP address                    */
    /*               server CHAP or PAP, client CHAP => CHAP             */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 6;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS*CHAP_LOOPS, 
              MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------      */
    /* GROUP 2:                                                             */
    /* TEST 7: server binds to 1040; recvf;  sendto                         */
    /*         client                sendto; recvf                          */
    /*         NOTE: forces sendto to bind for client                       */
    /*         PPP - server: CHAP bad algorithm; client CHAP MD5 and PAP => */
    /*               open fails                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                     */
    test_num = 7;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        /* set info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "geg");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 2:                                                            */
    /* TEST 8: server binds to 1040; recvf;  sendto                        */
    /*         client                sendto; recvf                         */
    /*         NOTE: forces sendto to bind for client                      */
    /*         PPP - server: CHAP bad algorithm; client CHAP => open fails */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 8;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 2:                                                           */
    /* TEST 9: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - server: CHAP bad algorithm; client PAP => open fails */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;

    if (run_this_test())
    {
        /* set info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "geg");

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }

#endif /* INCLUDE_CHAP */

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 10: server binds to 1040; recvf;  sendto                     */
    /*          client                sendto; recvf                      */
    /*          NOTE: forces sendto to bind for client                   */
    /*          PPP - PAP negotiated, no IPCP address                    */
    /*                server PAP, client PAP and CHAP=>PAP               */
    /*                client logs on to server with good user/password   */
    /*          NOTE: PPP commands done by rtip_ppp_open                 */
    test_num = 10;

    if (run_this_test())
    {
        /* set PAP info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "greg");

#if (INCLUDE_CHAP)
        /* set CHAP info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");
#endif /* INCLUDE_CHAP */

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

#if (INCLUDE_CHAP)
    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 11: server binds to 1040; recvf;  sendto                     */
    /*          client                sendto; recvf                      */
    /*          NOTE: forces sendto to bind for client                   */
    /*          PPP - CHAP negotiated, no IPCP address                   */
    /*                server CHAP, client PAP and CHAP=>CHAP             */
    /*          NOTE: PPP commands done by rtip_ppp_open                 */
    test_num = 11;

    if (run_this_test())
    {
        /* set PAP info used to log onto remote   */
        xn_lcp_want_pap(interface_no, REMOTE_HOST);
        xn_pap_user(interface_no, "MARY\\erin", "greg");

        /* set CHAP info used to log onto remote   */
        if (xn_lcp_want_chap(interface_no, REMOTE_HOST))
            tm_puts( "xn_lcp_want_chap failed");
        if (xn_chap_machine_name("etcbin.cli.com"))
            tm_puts( "xn_chap_machine_name failed");
        if (xn_chap_add_secret("etcbin.srv.com", secret, 10))
            tm_puts( "xn_chap_add_secret failed");

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS*CHAP_LOOPS, 
              MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

#endif      /* INCLUDE_CHAP */

    /* ---------------------------------------------------------------   */
    /* IPCP ADDRESS tests                                                */
    group_num = 3;

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 1: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server only sends REQ                               */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 2: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP address negotiated where     */
    /*               server and client send REQ, both addresses requested */
    /*               are good                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* this is not necessary for this test but does not hurt         */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 3: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client send REQ, server sends bad local  */
    /*               address in its REQ                                  */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 3;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* this forces client to send a valid address back to the server */
        /* since an invalid address is received                          */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 4: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP address negotiated where     */
    /*               server and client send REQ, server sends 0s for its  */
    /*               address in its REQ; client will NAK the REQ and send */
    /*               servers address back                                 */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 5: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP address negotiated where     */
    /*               server sends REQ with address, server does not know  */
    /*               remote so NAKS clients REQ                           */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address) - tbd not necessary for this test?            */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 6: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client send REQ, server sends bad local  */
    /*               address in its REQ, clients NAKs but server does    */
    /*               not accept the NAK - lcp open fails                 */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 6;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req               */
        /* with 0's or REQ with no address or any other address that does not match  */
        /* his_ip_address) - this causes servers request to be NAKed even            */
        /* after server tries to send no address after client finially               */
        /* rejects                                                                   */
        xn_ipcp_want_address(interface_no, REMOTE_HOST, his_ip_address, FALSE);

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 7: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    /*         PPP - no PAP negotiated, IPCP address negotiated where    */
    /*               server and client send REQ, server sends bad local  */
    /*               address in its REQ                                  */
    /*         NOTE: PPP commands done by rtip_ppp_open                  */
    test_num = 7;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* NOTE: xn_ipcp_want_address()  for REMOTE is not called -   */
        /*       will it accept the bad address or NAK it with        */
        /*       address from iface structure                         */

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 8: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP address negotiated where     */
    /*               server and client send REQ, server sends 0s for its  */
    /*               address in its REQ; client will NAK the REQ and send */
    /*               servers address back                                 */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 8;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, my_ip_address, FALSE);

        /* NOTE: xn_ipcp_want_address()  for REMOTE is not called -   */
        /*       will use  remote IP address from iface structure     */
        /*       when sends NAK in response to REQ with 0's           */

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 9: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP address negotiated where     */
    /*               server and client send REQ, client sends 0s for its  */
    /*               address in its REQ; server will NAK the REQ and send */
    /*               servers address back from pool                       */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;

    if (run_this_test())
    {
        /* need to restore local IP address when done with test   */
        tc_mv4(orig_local_ip, my_ip_address, 4);

        for (i=0; i<10; i++)
        {
        tm_puts( "START NEW LOOP");

        /* set what to send in REQ - i.e request my IP address from otherside   */
        xn_ipcp_want_address(interface_no, LOCAL_HOST, ip_nulladdr, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        if (xn_interface_info(interface_no, (PIFACE_INFO)&interface_info))
            check_error();

        tc_mv4(my_ip_address, interface_info.my_ip_address, 4);

        DEBUG_ERROR("LOCAL IP ADDRESS = ", IPADDR, interface_info.my_ip_address, 
            0);
        /* my_ip_address   */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, 2, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        check_general();
        ks_sleep((word)(2*ks_ticks_p_sec()));
        }

/*      close_ppp();   */

        /* fix up my address and routing table back to orig remote address   */
        tc_mv4(my_ip_address, orig_local_ip, 4);
        pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
        if (pi)
            tc_mv4(pi->addr.my_ip_addr, my_ip_address, 4);
        else
        {
            DEBUG_ERROR("GROUP 3, TEST 9 - wrong interface", NOVAR, 0, 0);
        }
        xn_set_ip(interface_no, my_ip_address, (PFBYTE)ip_ffaddr);


        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* Address-and-Control-Field-Compression, ACFC, tests (LCP OPTION)   */
    group_num = 4;

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests ACFC, no PAP, no IPCP address        */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------     */
    /* GROUP 4:                                                            */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send  */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv  */
    /*         PPP - server requests ACFC via NAK, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                    */
    test_num = 2;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - both sides request ACFC, no PAP, no IPCP address     */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_ACFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 4: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests ACFC which is not accepted           */
    /*               (i.e. rejected->dropped),                            */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        /* do not accept the ACFC in the Configuration-Request   */
        xn_lcp_set_option(interface_no, REMOTE_HOST, LCP_ACFC, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 5: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests ACFC via NAK which is not accepted   */
    /*               (i.e. retried->dropped),                             */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        /* do not accept the ACFC in the Configuration-NAK   */
        xn_lcp_set_option(interface_no, LOCAL_HOST, LCP_ACFC, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 6: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests ACCM, no PAP, no IPCP address        */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 6;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------        */
    /* GROUP 4:                                                               */
    /* TEST 7: server binds to 1050, connects to 100;  pkt recv; pkt send     */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv     */
    /*         PPP - server and client request MAGIC, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 7;

    if (run_this_test())
    {
        /* request MAGIC number    */
        xn_lcp_want_magic(interface_no, 3544, 3643);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 8: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests MAGIC, client rejects MAGIC,         */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 8;

    if (run_this_test())
    {
        /* reject the MAGIC in the Configuration-Request   */
        xn_lcp_set_option(interface_no, REMOTE_HOST, LCP_MAGIC, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 9: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests MAGIC, client accepts MAGIC,         */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;

    if (run_this_test())
    {
        /* accept MAGIC but do not request MAGIC number    */
        xn_lcp_want_magic(interface_no, 0, 0);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* Protocol-Field-Compression, PFC, tests (LCP OPTION)               */
    group_num = 5;

    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests PFC, no PAP, no IPCP address         */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests PFC via NAK, no PAP, no IPCP address */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - both sides request PFC, no PAP, no IPCP address      */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;

    if (run_this_test())
    {
        /* request Address-and-Control-Field-Compression   */
        xn_lcp_want_option(interface_no, LOCAL_HOST, LCP_PFC, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 4: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests PFC which is not accepted            */
    /*               (i.e. rejected->dropped),                            */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        /* do not accept the PFC in the Configuration-Request   */
        xn_lcp_set_option(interface_no, REMOTE_HOST, LCP_PFC, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 5: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests PFC via NAK which is not accepted    */
    /*               (i.e. retried->dropped),                             */
    /*               no PAP, no IPCP address                              */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        /* do not accept the PFC in the Configuration-NAK   */
        xn_lcp_set_option(interface_no, LOCAL_HOST, LCP_PFC, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* IPCP COMPRESSION tests                                            */
    group_num = 6;

    /* ---------------------------------------------------------------    */
    /* GROUP 6:                                                           */
    /* TEST 1: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP compression negotiated where */
    /*               server only sends REQ                                */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 6:                                                           */
    /* TEST 2: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP compression negotiated where */
    /*               server and client send REQ, both addresses requested */
    /*               are good                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_compress(interface_no, LOCAL_HOST, 16);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 6:                                                           */
    /* TEST 3: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP compression negotiated where */
    /*               server only sends REQ; client rejects the request;   */
    /*               server accepts the reject                            */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;

    if (run_this_test())
    {
        /* reject compression requested by server   */
        xn_ipcp_set_option(interface_no, LOCAL_HOST, IPCP_COMPRESS, FALSE);             

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* MRU tests (LCP OPTION)                                            */
    group_num = 7;

    /* ---------------------------------------------------------------        */
    /* GROUP 7:                                                               */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send     */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv     */
    /*         PPP - server request MRU 1480; client NAKS 750; server accepts */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 1;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, REMOTE_HOST, 750, TRUE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 750, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 7:                                                               */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send     */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv     */
    /*         PPP - server request MRU 1480; client NAKS 750; server accepts */
    /*         NOTE: PPP commands done by rtip_ppp_open                       */
    test_num = 2;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, REMOTE_HOST, 750, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 750, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 7:                                                           */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server requests MRU 1480; client NAKS 750; server    */
    /*               requests even though not negotiable since 750 < 1500 */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, REMOTE_HOST, 750, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 750, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 7:                                                           */
    /* TEST 4: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server request MRU 750; client NAKS 1480; server     */
    /*               requests 750; clients accepts since negotiable       */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, REMOTE_HOST, 1480, FALSE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 750, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 7:                                                           */
    /* TEST 5: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         PPP - server request MRU 750; client NAKS 1480; server     */
    /*               requests 750; clients accepts since 750 < 1480       */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        /* request MRU   */
        xn_lcp_want_mru(interface_no, REMOTE_HOST, 1480, TRUE);

        rtip_ppp_open(-1, PPP_WAIT_TIME_LONG);      /* start PPP */

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 750, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();

        display_test_res(TRUE);
    }

#if (INCLUDE_PPP_DNS)
    /* ---------------------------------------------------------------   */
    /* IPCP ADDRESS tests                                                */
    group_num = 8;

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 1: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server only sends REQ                                */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 1;

    if (run_this_test())
    {
        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns2_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 2: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, both addresses requested */
    /*               are good                                             */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 2;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns3_addr, dns1_addr, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* this is not necessary for this test but does not hurt         */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns4_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns3_addr, dns1_addr);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 3: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, server sends bad local   */
    /*               address in its REQ                                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 3;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        /* this forces client to send a valid address back to the server */
        /* since an invalid address is received                          */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns2_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns1_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 4: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, server sends 0s for its  */
    /*               address in its REQ; client will NAK the REQ and send */
    /*               servers address back                                 */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 4;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns3_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req   */
        /* with 0's or any other address that does not match             */
        /* his_ip_address)                                               */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns4_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns3_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 5: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server sends REQ with address, server does not know  */
    /*               remote so NAKS clients REQ                           */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 5;

    if (run_this_test())
    {
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns4_addr, (PFCBYTE)0, FALSE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns4_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 6: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, server sends bad local   */
    /*               address in its REQ, clients NAKs but server does     */
    /*               not accept the NAK - lcp open fails                  */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 6;

    if (run_this_test())
    {
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        /* set what to pass back in a NAK (i.e. if otherside sends req               */
        /* with 0's or REQ with no address or any other address that does not match  */
        /* his_ip_address) - this causes servers request to be NAKed even            */
        /* after server tries to send no address after client finially               */
        /* rejects                                                                   */
        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        exp_errno = EPPPTIMEDOUT;
        rtip_ppp_open(256, PPP_WAIT_TIME_SHORT);        /* start PPP */
        exp_errno = 0;

        /* set options back to default for next test                */
        /* NOTE: this is normally done by ppp_close() but this test */
        /*       does not call ppp_close since open fails           */
        if (xn_ppp_init(interface_no, FALSE))
        {
            form_str(display_str, "xn_ppp_init failed");
            check_error();
        }

        check_general();
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 7: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, server sends bad local   */
    /*               address in its REQ                                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 7;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns3_addr, (PFCBYTE)0, FALSE);

        xn_ipcp_want_dns_address(interface_no, REMOTE_HOST, 
            bad_ip_address, (PFCBYTE)0, TRUE);

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns3_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 8: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               server and client send REQ, server sends 0s for its  */
    /*               address for its DNS address, client REJECTS it since */
    /*               it doesn't know it                                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 8;

    if (run_this_test())
    {
        /* set what to send in REQ   */
        xn_ipcp_want_dns_address(interface_no, LOCAL_HOST, 
            dns1_addr, (PFCBYTE)0, FALSE);

        /* NOTE: xn_ipcp_want_dns_address()  for REMOTE is not called -   */
        /*       will use remote IP address from iface structure          */
        /*       when sends NAK in response to REQ with 0's               */

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(dns1_addr, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 9: server binds to 1040; recvf;  sendto                       */
    /*         client                sendto; recvf                        */
    /*         NOTE: forces sendto to bind for client                     */
    /*         PPP - no PAP negotiated, IPCP DNS address negotiated where */
    /*               servers sends null IP but client does not know       */
    /*               DNS address, server not negotiable                   */
    /*         NOTE: PPP commands done by rtip_ppp_open                   */
    test_num = 9;

    if (run_this_test())
    {
        /* client does not know DNS address   */

        rtip_ppp_open(256, PPP_WAIT_TIME_LONG);     /* start PPP */

        check_dns_addresses(0, 0);
        xn_set_server_list(0, 0);

#        if (!NT)
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        closesocket(uc_sock);
#        endif

        /* close PPP   */
        close_ppp();

        check_general();
    
        display_test_res(TRUE);
    }

#endif          /* INCLUDE_PPP_DNS */
}
#endif
