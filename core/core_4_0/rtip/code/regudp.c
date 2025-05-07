#include    "rtip.h" 
#include    "socket.h"
#include    "demo.h"
#include    "tcreg.h"

/* ********************************************************************   */
/* TCP/IP REGRESSION TEST                                                 */
/* ********************************************************************   */

#if (INCLUDE_UDP && DO_REG_UDP)

#define RUN_87    1 /* RUN Group 8, Test 7 (not debugged yet) */
#define TEST_LOOP 1 /* turns on loop back part of multicast tests */

/* defines to control GROUP 2, TEST 7, variable sized packet   */
/* sent for fragmentation; each time run data size is one      */
/* larger                                                      */
#define NUM_VARIABLE_FRAG_TEST 100      /* number of times to run */
                                        /* variable frag test   */
#define VARIABLE_FRAG_TEST_SIZE 1472    /* 1472 is largest non-frag size */

extern word KS_FAR pkt_wait_cnt;
extern byte KS_FAR mc_bad_ip_address[4];
extern byte KS_FAR mc1_ip_address[4];

dword get_data_avail(int sock);
void display_mcasts(int iface_no);

/* ********************************************************************   */
/* UDP SERVER                                                             */
/* ********************************************************************   */
void  udsrv_test(void)                             /* __fn__ */
{
#if (INCLUDE_PKT_API)
	word old_pkt_wait_cnt;
#endif

int i;

    DEBUG_LOG("start UDP server test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

#if (INCLUDE_PKT_API)
    /* ---------------------------------------------------------------   */
    /* PKT SEND/SENDTO and RCV/RCVFROM tests (i.e. xn api)               */

    group_num = 1;

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 2: server binds to 1040; pkt recvf;  pkt sendto              */
    /*         client                pkt sendto; pkt recvf               */
    /*         NOTE: forces sendto to bind for client                    */
    test_num = 2;
    
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_pkt_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------            */
    /* GROUP 1:                                                                   */
    /* TEST 3: server binds to 1050,wild ip; connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv         */
    test_num = 3;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 4: server binds to 1050;    pkt recvf; pkt sendto            */
    /*         client connects to 1050; pkt send; pkt recv               */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 4;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 5: server binds to 1050;    pkt recvf; pkt sendto            */
    /*         client connects to 1050; pkt send; pkt recv even # bytes  */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 5;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, 100);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 6: server binds to 1050;    pkt recvf; pkt sendto            */
    /*         client connects to 1050; pkt send; pkt recv odd # bytes   */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 6;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, 101);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 7: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         fragment                                                   */
    test_num = 7;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_pkt_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 2000);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }
#endif /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests (i.e. socket)                   */

    group_num = 2;

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    /*         NOTE: forces sendto to bind for client                    */
    test_num = 2;
    
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1040, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);       /* NOTE: his ip/port set */
                                                  /* to his_ip_address etc   */
                                                  /* by uc_sr                */
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 2:                                                           */
    /* TEST 3: server binds to 1050,wild ip; connects to 100;  recv; send */
    /*         client binds to 100,  connects to 1050; send; recv         */
    test_num = 3;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 4: server binds to 1050;    recvf; sendto                    */
    /*         client connects to 1050; send;  recv                      */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 4;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 5: server binds to 1050;    recvf; sendto even # bytes       */
    /*         client connects to 1050; send;  recv even # bytes         */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 5;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, 200, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 6: server binds to 1050;    recvf; sendto odd # bytes        */
    /*         client connects to 1050; send;  recv odd # bytes          */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 6;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, 201, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 7: server binds to 1050;    recvf; sendto frag even # bytes  */
    /*         client connects to 1050; send;  recv frag even # bytes    */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 7;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, FRAG_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 8: server binds to 1050;    recvf; sendto frag odd # bytes   */
    /*         client connects to 1050; send;  recv frag odd # bytes     */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 8;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, FRAG_LEN+1, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------      */
    /* GROUP 2:                                                             */
    /* TEST 9: server binds to 1050;    recvf; sendto frag variable # bytes */
    /*         client connects to 1050; send;  recv frag variable # bytes   */
    /*         NOTE: forces connect to bind for client                      */
    test_num = 9;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        for (i=0; i<NUM_VARIABLE_FRAG_TEST; i++)
        {
            us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, 
                                  DO_NO_OPTIONS);
        
            us_rs(us_sock, 17, 8, RCVF|SNDTO, NUM_LOOPS, 
                  VARIABLE_FRAG_TEST_SIZE+i, 0);
    
            if (closesocket(us_sock) < 0)
            {
                DEBUG_ERROR("closesocket failed: errno = ", STR1,
                    xn_geterror_string(xn_getlasterror()), 0);
            }
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 10: server binds to 1050, connects to 100;  recv; send       */
    /*          client binds to 100,  connects to 1050; send; recv       */
    /*          client sends IP option                                   */
    test_num = 10;

#if (INCLUDE_IP_OPTIONS)
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN_OPTION, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 11: server binds to 1050, connects to 100;  recv; send       */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         client sends fragment, IP option                          */
    test_num = 11;

#if (INCLUDE_IP_OPTIONS)
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, 2000, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* BROADCAST SEND/SENDTO and RCV/RCVFROM tests (i.e. socket)         */

    group_num = 3;

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 1: server binds to 1050,wild IP;  recvf; sendto              */
    /*         client binds to 100,  connects to 1050; sendto bc; recv   */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 2: server binds to 1050,BC_IP; connects to 100;  recv; send  */
    /*         client binds to 100,  connects to bc; send; recv          */
    test_num = 2;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, BROADCAST_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


#if (INCLUDE_PKT_API)
    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 3: server binds to 1050,MY_IP; connects to 100;  recv; send  */
    /*         client binds to 100,  connects to 1050; sendto bc; recv   */
    /*         server fails to receive                                   */
    test_num = 3;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        form_str(display_str, "****** EXPECT NO PORT FOUND ******");
        tm_puts( display_str);
        form_str(display_str, "****** EXPECT RECEIVE TIMEOUT ******");
        tm_puts( display_str);

        exp_errno = ETIMEDOUT;
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */
        us_pkt_rs(us_sock, 17, 17, RCV|NOSND, 1, MAX_LEN);
        pkt_wait_cnt = old_pkt_wait_cnt;
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        send_gt_sync();
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 4: server binds to wild IP,1050; recvf; sendto               */
    /*         client binds to 100,MY_IP; pkt sendto BC; pkt recv        */
    test_num = 4;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------                      */
    /* GROUP 3:                                                                             */
    /* TEST 5: server binds to 1050,WILD IP; connects to 100,HIS_IP;  pkt recv; pkt send    */
    /*         client binds to 100,MY_IP;  connects to 1050,HIS_IP; pkt sendto MC; pkt recv */
    test_num = 5;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 100, HIS_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 6: server binds to 1050,wild IP; connects to 100;  recv; send */
    /*         client binds to 100,  connects to NET BC IP; send; recv    */
    test_num = 6;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------      */
    /* GROUP 3:                                                             */
    /* TEST 7: server binds to 1050,NET BC IP; connects to 100;  recv; send */
    /*         client binds to 100,  connects to NET BC IP; send; recv      */
    test_num = 7;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, NET_BROADCAST_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        us_rs(us_sock, 17, 17, RCV|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* ERROR TESTS - PKT                                                 */

    group_num = 4;

#if (INCLUDE_PKT_API)
    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 1: server binds to 1050;    pkt recv; pkt sendto             */
    /*         client does nothing except syncs                          */
    /*         server: xn_pkt_recv() called but not connected            */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        
        exp_errno = ENOTCONN;
        us_pkt_rs(us_sock, 17, 8, RCV|SNDTO, NUM_LOOPS, MAX_LEN);   /* will bail after 1st error */
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1040; pkt send; pkt recv */
    /*                i.e. sends to nonexistant port => ICMP              */
    test_num = 2;

    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT NO PORT FOUND ******");
        tm_puts( display_str);

        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);
        
        /* do not do sends or receives but still call for sync   */
        us_pkt_rs(us_sock, 17, 17, NORCV|NOSND, 1, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_gt_sync();

        display_test_res(TRUE);
    }
#endif /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------   */
    /* ERROR TESTS - NON PKT                                             */

    group_num = 5;

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 1: server binds to 1050;    pkt recv; pkt sendto             */
    /*         client does nothing except syncs                          */
    /*         server: recv() called but not connected                   */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 0, NO_IP, DO_NO_OPTIONS);

        exp_errno = ENOTCONN;
        us_rs(us_sock, 17, 8, RCV, NUM_LOOPS, MAX_LEN, 0);  
                                    /* will bail after 1st error   */
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN pkt tests                                                */
    group_num = 6;

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown sends                                    */
    /*         client shutsdown receives                                 */
    /*         i.e. still should beable to transfer data from client to  */
    /*              server but not from server to client                 */
    test_num = 1;

#if (INCLUDE_PKT_API)
    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_S);
        
        /* NOTE: client is blasting data to server so do not send    */
        /*       to much data or driver will not beable to handle it */
        us_pkt_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS_SHORT, MAX_LEN);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown recieves                                 */
    /*         client shutsdown sends                                    */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server                                               */
    test_num = 2;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_R);
        
        exp_errno = ESHUTDOWN;
        us_pkt_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS, MAX_LEN);
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown both sends and recieves                  */
    /*         client shutsdown both sends and recieves                  */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server (or the other direction)                      */
    test_num = 3;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_B);
        
        exp_errno = ESHUTDOWN;
        us_pkt_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS, MAX_LEN);
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }
#endif  /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN tests                                                    */
    group_num = 7;

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv              */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown sends                                    */
    /*         client shutsdown receives                                 */
    /*         i.e. still should beable to transfer data from client to  */
    /*              server but not from server to client                 */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_S);
        
        us_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS_SHORT, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 2: server binds to 1050, connects to 100;  recv              */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown recieves                                 */
    /*         client shutsdown sends                                    */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server                                               */
    test_num = 2;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_R);
        
        exp_errno = ESHUTDOWN;
        us_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS, MAX_LEN, 0);
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  recv              */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown both sends and recieves                  */
    /*         client shutsdown both sends and recieves                  */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server (or the other direction)                      */
    test_num = 3;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MY_IP, 100, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(us_sock, SD_B);
        
        exp_errno = ESHUTDOWN;
        us_rs(us_sock, 17, 17, RCV|NOSND, NUM_LOOPS, MAX_LEN, 0);
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    
    }

    /* ---------------------------------------------------------------   */
    /* MULTICASTING TESTS - SERVER IS LISTENING ON MULTICAST ADDR        */

    group_num = 8;

#if (INCLUDE_PKT_API)
    /* set up multicast address - if fails print warning and continue -    */
    /* fails due to either table full or multicast not supported by driver */
    if (run_this_group() && set_multicasts())
    {

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 1: server binds to MC1, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to MC1; send; recv         */
    test_num = 1;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 2: server binds to MC2, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to MC2; send; recv         */
    test_num = 2;

    if (run_this_test())
    {

        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC2_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 3: server binds to MC2, connects to 100;  recv               */
    /*         client binds to 100,  connects to bad MC; send            */
    test_num = 3;

    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT TIMEOUT ERROR ******");
        tm_puts( display_str);

        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC2_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        exp_errno = ETIMEDOUT;
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */

        us_pkt_rs(us_sock, 17, 17, RCVF|NOSND, NUM_LOOPS, MAX_LEN);

        pkt_wait_cnt = old_pkt_wait_cnt;
        exp_errno = 0;
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 4: server binds to wild IP,1050; recvf; sendto               */
    /*         client binds to 100,MY_IP; pkt sendto MC; pkt recv        */
    test_num = 4;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------                */
    /* GROUP 8:                                                                       */
    /* TEST 5: server binds to wild IP,1050; recvf; sendto                            */
    /*         client binds to 100,MY_IP;  connects to 1050, HIS_IP; sendto MC1; recv */
    test_num = 5;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------                      */
    /* GROUP 8:                                                                             */
    /* TEST 6: server binds to 1050,WILD IP; connects to 100,HIS_IP;  pkt recv; pkt send    */
    /*         client binds to 100,MY_IP;  connects to 1050,HIS_IP; pkt sendto MC; pkt recv */
    test_num = 6;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, WILD_IP, 100, HIS_IP, 
                              DO_NO_OPTIONS);
    
        us_rs(us_sock, 17, 17, RCVF|SND, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

#if (INCLUDE_LOOP && RUN_87 && (CFG_NIFACES > 1))
    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 7: server binds to MC1, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to MC1; send; recv         */
    /*         client binds to MC1, loop mcast enabled                   */
    test_num = 7;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        sync_send_wait();   

        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
/*ks_sleep(5*ks_ticks_p_sec());   */
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 8: server binds to MC1, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to MC1; send; recv         */
    /*         client binds to MC1, loop mcast disabled                  */
    test_num = 8;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        sync_send_wait();   

        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 9: server binds to MC1, connects to 100;  recv; send         */
    /*         client binds to 100,  connects to MC1; send; recv         */
    /*         client binds to MC1, not mcast listening on loop          */
    test_num = 9;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        sync_send_wait();   

        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 10: server binds to MC1, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to MC1; send; recv         */
    /*         client binds to MC1, loop not opened                      */
    test_num = 10;

    if (run_this_test())
    {
        us_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                              DO_NO_OPTIONS);
    
        sync_send_wait();   

        us_rs(us_sock, 17, 17, RCVF|SNDTO, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(us_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    }   /* end of if set multicast worked */
#endif  /* INCLUDE_PKT_API */

}
    
/* ********************************************************************   */
/* UDP CLIENT                                                             */
/* ********************************************************************   */
void  udcli_test(void)                             /* __fn__*/
{
#if (INCLUDE_PKT_API)
	word old_pkt_wait_cnt;
#if (TEST_LOOP)
	int  uc2_sock;
	int  iface;
#endif
#endif

int i;

    DEBUG_LOG("start UDP client test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

    /* ---------------------------------------------------------------   */
    /* PKT SEND/SENDTO and RCV/RCVFROM tests (i.e. xn api)               */
    group_num = 1;

#if (INCLUDE_PKT_API)
    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    test_num = 1;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 2: server binds to 1040; pkt recvf;  pkt sendto              */
    /*         client                pkt sendto; pkt recvf               */
    /*         NOTE: forces sendto to bind for client                    */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_pkt_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------            */
    /* GROUP 1:                                                                   */
    /* TEST 3: server binds to 1050,wild ip; connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,          connects to 1050; pkt send; pkt recv */
    test_num = 3;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 4: server binds to 1050;    pkt recvf; pkt sendto            */
    /*         client connects to 1050; pkt send; pkt recv               */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 4;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1:                                                          */
    /* TEST 5: server binds to 1050;    pkt recvf; pkt sendto            */
    /*         client connects to 1050; pkt send; pkt recv even # bytes  */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 5;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 100);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------      */
    /* GROUP 1:                                                             */
    /* TEST 6 server binds to 1050;    pkt recvf; pkt sendto                */
    /*         client connects to 1050; pkt send; pkt recv odd number bytes */
    /*         NOTE: forces connect to bind for client                      */
    test_num = 6;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 101);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 1:                                                           */
    /* TEST 7: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1050; pkt send; pkt recv */
    /*         fragment                                                   */
    test_num = 7;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 2000);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests (i.e. socket)                   */
    group_num = 2;

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  recv; send        */
    /*         client binds to 100,  connects to 1050; send; recv        */
    test_num = 1;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 2: server binds to 1040; recvf;  sendto                      */
    /*         client                sendto; recvf                       */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 0, NO_IP, DO_NO_OPTIONS);   
    
        uc_sr(uc_sock, 17, 17, 1040, HIS_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------    */
    /* GROUP 2:                                                           */
    /* TEST 3: server binds to 1050,wild ip; connects to 100;  recv; send */
    /*         client binds to 100,          connects to 1050; send; recv */
    test_num = 3;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 4: server binds to 1050;    recvf; sendto                    */
    /*         client connects to 1050; send; recv                       */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 4;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 5: server binds to 1050;    recvf; sendto xfer even # bytes  */
    /*         client connects to 1050; send; recv xfer even # bytes     */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 5;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 200, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 6: server binds to 1050;    recvf; sendto xfer odd # bytes   */
    /*         client connects to 1050; send; recv xfer odd # bytes      */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 6;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 201, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 7: server binds to 1050;    recvf; sendto frag even # bytes  */
    /*         client connects to 1050; send; recv frag even # bytes     */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 7;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, FRAG_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif


    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 8: server binds to 1050;    recvf; sendto frag odd # bytes   */
    /*         client connects to 1050; send; recv frag odd # bytes      */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 8;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, FRAG_LEN+1, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------      */
    /* GROUP 2:                                                             */
    /* TEST 9: server binds to 1050;    recvf; sendto frag variable # bytes */
    /*         client connects to 1050; send; recv frag variable # bytes    */
    /*         NOTE: forces connect to bind for client                      */
    test_num = 9;

#if (INCLUDE_FRAG)
    if (run_this_test())
    {
        for (i=0; i<NUM_VARIABLE_FRAG_TEST; i++)
        {
            uc_sock = tcp_udp_sbc(SOCK_DGRAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
            uc_sr(uc_sock, 8, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 
                  VARIABLE_FRAG_TEST_SIZE+i, 0);
    
            if (closesocket(uc_sock) < 0)
            {
                DEBUG_ERROR("closesocket failed: errno = ", STR1,
                    xn_geterror_string(xn_getlasterror()), 0);
            }
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 10: server binds to 1050, connects to 100;  recv; send       */
    /*         client binds to 100,  connects to 1050; send; recv        */
    /*         client sends IP option                                    */
    test_num = 10;

#if (INCLUDE_IP_OPTIONS)
    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, 
                              DO_LOOSE_ROUTE_OPTION);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 2:                                                          */
    /* TEST 11: server binds to 1050, connects to 100;  recv; send       */
    /*          client binds to 100,  connects to 1050; send; recv       */
    /*          client sends fragment, IP option                         */
    test_num = 11;

#if (INCLUDE_IP_OPTIONS)
    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, 
                              DO_LOOSE_ROUTE_OPTION);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, 2000, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* BROADCAST SEND/SENDTO and RCV/RCVFROM tests (i.e. socket)         */
    group_num = 3;

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 1: server binds to 1050,WILD IP; connects to 100;  recv; send */
    /*         client binds to 100,  connects to 1050; sendto bc; recv    */
    test_num = 1;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 1050, BROADCAST_IP, SNDTO|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 2: server binds to 1050,BC IP; connects to 100;  recv; send  */
    /*         client binds to 100,  connects to bc; send; recv          */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, BROADCAST_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 3: server binds to 1050,MY_IP; connects to 100;  recv; send  */
    /*         client binds to 100,  connects to 1050; sendto bc; recv   */
    /*         client fails to receive packet                            */
    test_num = 3;

#if (INCLUDE_PKT_API)
    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT ICMP (ERROR_REPORT)- DESTINATION UNREACHABLE,NO PORT ******");
        tm_puts( display_str);

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 1050, BROADCAST_IP, SNDTO|NORCV, 1, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        wait_gt_sync();
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 4: server binds to wild IP,1050; recvf; sendto               */
    /*         client binds to 100,MY_IP; pkt sendto BC; pkt recvf       */
    test_num = 4;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 1050, BROADCAST_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------                      */
    /* GROUP 3:                                                                             */
    /* TEST 5: server binds to 1050,WILD IP; connects to 100,HIS_IP;  pkt recv; pkt send    */
    /*         client binds to 100,MY_IP;  connects to 1050,HIS_IP; pkt sendto BC; pkt recv */
    test_num = 5;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 1050, BROADCAST_IP, SNDTO|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------    */
    /* GROUP 3:                                                           */
    /* TEST 6: server binds to 1050,wild IP; connects to 100;  recv; send */
    /*         client binds to 100,  connects to NET BC IP; send; recv    */
    test_num = 6;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, NET_BROADCAST_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------      */
    /* GROUP 3:                                                             */
    /* TEST 7: server binds to 1050,NET BC IP; connects to 100;  recv; send */
    /*         client binds to 100,  connects to NET BC IP; send; recv      */
    test_num = 7;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, NET_BROADCAST_IP, DO_NO_OPTIONS);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* ERROR TESTS - PKT                                                 */

    group_num = 4;

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 1: server binds to 1050;    pkt recv; pkt sendto             */
    /*         client does nothing except syncs                          */
    /*         server: xn_pkt_recv() called but not connected            */

    test_num = 1;
#if (INCLUDE_PKT_API)
    if (run_this_test())
    {
        wait_gt_sync();   /* error test will still send the sync */
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 4:                                                           */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100,  connects to 1040; pkt send; pkt recv */
    /*                i.e. sends to nonexistant port => ICMP              */
    test_num = 2;

    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT ICMP (ERROR_REPORT)- DESTINATION UNREACHABLE,NO PORT ******");
        tm_puts( display_str);
        form_str(display_str, "****** EXPECT RECEIVE TIMEOUT ******");
        tm_puts( display_str);

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1040, HIS_IP, DO_NO_OPTIONS);

        exp_errno = ETIMEDOUT;  /* recv should time out giving time to process */
                                /* the ICMP msg   */
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, 1, MAX_LEN);
        exp_errno = 0;
        pkt_wait_cnt = old_pkt_wait_cnt;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        send_gt_sync();
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_PKT_API */


    /* ---------------------------------------------------------------   */
    /* ERROR TESTS - NON PKT                                             */

    group_num = 5;

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 1: server binds to 1050;    recv; sendto                     */
    /*         client does nothing except syncs                          */
    /*         server: recv() called but not connected                   */

    test_num = 1;
    if (run_this_test())
    {
        wait_gt_sync();   /* error test will still send the sync */
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN pkt tests                                                */
    group_num = 6;

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown sends                                    */
    /*         client shutsdown receives                                 */
    /*         i.e. still should beable to transfer data from client to  */
    /*              server but not from server to client                 */
    test_num = 1;

#if (INCLUDE_PKT_API)
    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_R);
       
        /* NOTE: client is blasting data to server so do not send to much   */
        /*       or driver will not beable to handle it;                    */
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS_SHORT, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 2: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown recieves                                 */
    /*         client shutsdown sends                                    */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server                                               */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_S);

        exp_errno = ESHUTDOWN;
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS, MAX_LEN);
        exp_errno = 0;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; pkt send          */
    /*         server shutsdown both sends and recieves                  */
    /*         client shutsdown both sends and recieves                  */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server (or in other direction)                       */
    test_num = 3;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_B);

        exp_errno = ESHUTDOWN;
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS, MAX_LEN);
        exp_errno = 0;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_PKT_API */

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN tests                                                    */
    group_num = 7;

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 1: server binds to 1050, connects to 100;  pkt recv          */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown sends                                    */
    /*         client shutsdown receives                                 */
    /*         i.e. still should beable to transfer data from client to  */
    /*              server but not from server to client                 */
    test_num = 1;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_R);
        
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS_SHORT, MAX_LEN, 0);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 2: server binds to 1050, connects to 100;  recv              */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown recieves                                 */
    /*         client shutsdown sends                                    */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server                                               */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_S);

        exp_errno = ESHUTDOWN;
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS, MAX_LEN, 0);
        exp_errno = 0;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 7:                                                          */
    /* TEST 3: server binds to 1050, connects to 100;  recv              */
    /*         client binds to 100,  connects to 1050; send              */
    /*         server shutsdown both sends and recieves                  */
    /*         client shutsdown both sends and recieves                  */
    /*         i.e. should not beable to transfer data from client to    */
    /*              server (or in other direction)                       */
    test_num = 3;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_udp_shutdown(uc_sock, SD_B);

        exp_errno = ESHUTDOWN;
        uc_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS, MAX_LEN, 0);
        exp_errno = 0;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* MULTICASTING TESTS - SERVER IS LISTENING ON MULTICAST ADDR        */
    group_num = 8;

#if (INCLUDE_PKT_API)
    /* if setting of multicast address worked on other machine than     */
    /* run the multicast tests, otherwise skip them but print a warning */
    /* message                                                          */
    if (run_this_group() && wait_multicasts())
    {

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 1: server binds to MC1, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100, connect to MC1; pkt send; pkt recvf  */
    test_num = 1;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------              */
    /* GROUP 8:                                                                     */
    /* TEST 2: server binds to 1050,MC2;   connects to 100;      pkt recv; pkt send */
    /*         client binds to 100,MY_IP;  connects to 1050,MC2; pkt send; pkt recv */
    test_num = 2;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC2_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 3: server binds to MC2, connects to 100;  pkt recv           */
    /*         client binds to 100,  connects to bad MC; pkt send        */
    test_num = 3;

    if (run_this_test())
    {
        /* ensure we can send to the bad address (it is bad since the   */
        /* server is not listening on this address)                     */
        /* NOTE: 0 means not gateway, -1 means use metric for interface */
        if (xn_rt_add(mc_bad_ip_address, ip_ffaddr, 
                      0, -1,
                      interface_no, RT_INF))
        {
            tm_puts( "Add rt table - Group 8, Test 3");
        }

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC_BAD_IP, DO_NO_OPTIONS);

        /* send to bad IP (don't wait for a response since there will not   */
        /* be one)                                                          */
        /* exp_errno = ETIMEDOUT;                                           */
        /* old_pkt_wait_cnt = pkt_wait_cnt;                                 */
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|NORCV, NUM_LOOPS, MAX_LEN);
        /* exp_errno = 0;   */
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        /* ensure we can send to the bad address (it is bad since the   */
        /* server is not listening on this address)                     */
        /* NOTE: 0 means not gateway, -1 means use metric for interface */
        if (xn_rt_del(mc_bad_ip_address, ip_ffaddr))
        {
            tm_puts( "xn_rt_del failed - Group 8, Test 3");
        }

        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 4: server binds to wild IP,1050; recvf; sendto               */
    /*         client binds to 100,MY_IP; pkt sendto MC; pkt recvf       */
    test_num = 4;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 1050, MC1_IP, SNDTO|RCVF, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------                */
    /* GROUP 8:                                                                       */
    /* TEST 5: server binds to wild IP,1050; recvf; sendto                            */
    /*         client binds to 100,MY_IP;  connects to 1050, HIS_IP; sendto MC1; recv */
    test_num = 5;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 1050, MC1_IP, SNDTO|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------                      */
    /* GROUP 8:                                                                             */
    /* TEST 6: server binds to 1050,WILD IP; connects to 100,HIS_IP;  pkt recv; pkt send    */
    /*         client binds to 100,MY_IP;  connects to 1050,HIS_IP; pkt sendto MC; pkt recv */
    test_num = 6;

    if (run_this_test())
    {
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, HIS_IP, DO_NO_OPTIONS);
    
        uc_pkt_sr(uc_sock, 17, 17, 1050, MC1_IP, SNDTO|RCV, NUM_LOOPS, MAX_LEN);
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
    
        display_test_res(TRUE);
    }

#if (INCLUDE_LOOP && RUN_87 && (CFG_NIFACES > 1))
    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 7: server binds to MC1, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100, connect to MC1; pkt send; pkt recvf  */
    /*         client binds to MC1, loop mcast enabled                   */
    test_num = 7;

    if (run_this_test())
    {
        /* open the loopback interface   */
#if (TEST_LOOP)
        iface = xn_interface_open(LOOP_DEVICE, 0);
        if (iface == -1)
        {
            tm_puts( "GROUP 8, TEST 7 - open LOOPBACK interface FAILED!!!!");
        }
#endif

        /* set up the client as listening on the address    */
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 1, 
                                ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 7 - add multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
            display_mcasts(interface_no);
        }

#if (TEST_LOOP)
        /* set up the client as listening on the address on loopback as well   */
        if (!xn_interface_mcast(iface, mc1_ip_address, 1, ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 7 - add multicast LOOP device FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }
#endif

/*      uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP,    */
/*                            DO_MCAST_LOOP);                          */
        /* default is MCAST_LOOP enabled                               */
        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP, 
                              DO_NO_OPTIONS);

#if (TEST_LOOP)
        /* set up to receive the packet on the loopback interface also   */
        uc2_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, DO_NO_OPTIONS);
#endif

        sync_wait_send();

        /* send and receive to server machine, also will send to loopback   */
        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);

#if (TEST_LOOP)
        /* receive over loopback   */
        us_pkt_rs_no_sync(uc2_sock, 17, 17, RCVF|NOSND, NUM_LOOPS, 
                          MAX_LEN);
#endif
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#if (TEST_LOOP)
        if (closesocket(uc2_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* clean up specical stuff for this test   */
        xn_interface_close(iface);  
#endif
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                                CLEAR_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 7 - clear multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        display_test_res(TRUE);
    }
/*ks_sleep(5*ks_ticks_p_sec());   */
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 8: server binds to MC1, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100, connect to MC1; pkt send; pkt recvf  */
    /*         client binds to MC1, loop mcast disabled                  */
    test_num = 8;

    if (run_this_test())
    {
        tm_puts( "****** EXPECT RECEIVE TIMEOUT ******");

#if (TEST_LOOP)
        /* open the loopback interface   */
        iface = xn_interface_open(LOOP_DEVICE, 0);
        if (iface == -1)
        {
            tm_puts( "GROUP 8, TEST 7 - open LOOPBACK interface FAILED!!!!");
        }
#endif

        /* set up the client as listening on the address   */
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 1, 
                                ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 8 - add multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

#if (TEST_LOOP)
        /* set up the client as listening on the address on loopback as well   */
        if (!xn_interface_mcast(iface, mc1_ip_address, 1, ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 8 - add multicast LOOP device FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }
#endif

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP, 
                              NO_MCAST_LOOP);

#if (TEST_LOOP)
        /* set up to receive the packet on the loopback interface also   */
        uc2_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                               DO_NO_OPTIONS);
#endif

        sync_wait_send();

        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);
        exp_errno = ETIMEDOUT;
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */
#if (TEST_LOOP)
        /* receive over loopback   */
        us_pkt_rs_no_sync(uc2_sock, 17, 17, RCVF|NOSND, 1, MAX_LEN);
#endif
        pkt_wait_cnt = old_pkt_wait_cnt;
        exp_errno = 0;
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#if (TEST_LOOP)
        if (closesocket(uc2_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#endif

        /* clean up specical stuff for this test   */
#if (TEST_LOOP)
        xn_interface_close(iface);  
#endif
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                                CLEAR_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 8 - clear multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 9: server binds to MC1, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100, connect to MC1; pkt send; pkt recvf  */
    /*         client binds to MC1, loop opened, not mcast listeneing    */
    test_num = 9;

    if (run_this_test())
    {
        tm_puts( "****** EXPECT RECEIVE TIMEOUT ******");

#if (TEST_LOOP)
        /* open the loopback interface   */
        iface = xn_interface_open(LOOP_DEVICE, 0);
        if (iface == -1)
        {
            tm_puts( "GROUP 8, TEST 7 - open LOOPBACK interface FAILED!!!!");
        }
#endif

        /* set up the client as listening on the address   */
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 1, 
                                ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 9 - add multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP, 
                              DO_NO_OPTIONS);

#if (TEST_LOOP)
        /* set up to receive the packet on the loopback interface also   */
        uc2_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                               DO_NO_OPTIONS);
#endif

        sync_wait_send();

        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);

#if (TEST_LOOP)
        exp_errno = ETIMEDOUT;
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */
        /* receive over loopback   */
        us_pkt_rs_no_sync(uc2_sock, 17, 17, RCVF|NOSND, 1, MAX_LEN);
        pkt_wait_cnt = old_pkt_wait_cnt;
        exp_errno = 0;
#endif
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#if (TEST_LOOP)
        if (closesocket(uc2_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#endif

        /* clean up specical stuff for this test   */
#if (TEST_LOOP)
        xn_interface_close(iface);  
#endif
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                                CLEAR_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 9 - clear multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------    */
    /* GROUP 8:                                                           */
    /* TEST 10: server binds to MC1, connects to 100;  pkt recv; pkt send */
    /*         client binds to 100, connect to MC1; pkt send; pkt recvf   */
    /*         client binds to MC1, loop not opened                       */
    test_num = 10;

    if (run_this_test())
    {
        tm_puts( "****** EXPECT RECEIVE TIMEOUT ******");

        /* set up the client as listening on the address   */
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 1, 
                                ADD_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 10 - add multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        uc_sock = tcp_udp_sbc(SOCK_DGRAM, 100, MY_IP, 1050, MC1_IP, 
                              DO_NO_OPTIONS);

#if (TEST_LOOP)
        /* set up to receive the packet on the loopback interface also   */
        uc2_sock = tcp_udp_sbc(SOCK_DGRAM, 1050, MC1_IP, 0, NO_IP, 
                               DO_MCAST_LOOP);
#endif

        sync_wait_send();

        uc_pkt_sr(uc_sock, 17, 17, 0, NO_IP, SND|RCV, NUM_LOOPS, MAX_LEN);

#if (TEST_LOOP)
        exp_errno = ETIMEDOUT;
        old_pkt_wait_cnt = pkt_wait_cnt;
        pkt_wait_cnt = (word)(10*ks_ticks_p_sec());  /* make sure timeout is not INF */
        /* receive over loopback   */
        us_pkt_rs_no_sync(uc2_sock, 17, 17, RCVF|NOSND, 1, MAX_LEN);
        pkt_wait_cnt = old_pkt_wait_cnt;
        exp_errno = 0;
#endif
    
        if (closesocket(uc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#if (TEST_LOOP)
        if (closesocket(uc2_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
#endif

        /* clean up specical stuff for this test   */
        if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                                CLEAR_ENTRY))
        {
            tm_puts( "GROUP 8, TEST 10 - clear multicast interface FAILED!!!!");
            DEBUG_ERROR("ERRNO = ", STR1, xn_geterror_string(xn_getlasterror()), 0);
        }

        display_test_res(TRUE);
    }

    /* clear routing table entries added for MULTICAST TESTS (GROUP 8)   */
    clear_rt();

    }   /* end of if multicast worked on other machine */
#endif  /* INCLUDE_PKT_API */

}
#endif      /* INCLUDE_UDP && DO_REG_UDP */

/* ********************************************************************   */
/* SOCKET OPTIONS TEST                                                    */
/* ********************************************************************   */
void do_udpsockopt_test(void)                             /* __fn__ */
{
int sock_no;
PANYPORT pport;
int value;

    sock_no = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_no < 0)
    {
        tm_puts( "do_udpsockopt_test - socket failed");
    }

    tm_puts( "test UDP, SO_IP_TTL");
    test_sockopt_int(sock_no, SO_IP_TTL, 35);

    tm_puts( "test UDP, SO_MAX_UDP_QUE");
    test_sockopt_int(sock_no, SO_MAX_UDP_QUE, 26);
    pport = sock_to_port(sock_no);
    value = ((PUDPPORT)pport)->max_udp_que;
    if (value != 26)
    {
        form_str_int2(display_str, "max_udp_que is incorret, exp,act = ", 
            26, value);
        tm_puts( display_str);
    }

    
    if (closesocket(sock_no) < 0)
    {
        DEBUG_ERROR("closesocket failed: errno = ", STR1,
            xn_geterror_string(xn_getlasterror()), 0);
    }
}
