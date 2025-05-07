#include    "rtip.h" 
#include    "socket.h"
#include    "demo.h"
#include    "tcreg.h"

/* ********************************************************************   */
/* TCP/IP REGRESSION TEST                                                 */
/* ********************************************************************   */

#define TEST_IP_OPTION  1

/* ********************************************************************   */
/* This following tests will end the program so they should be run        */
/* individually (look for sync_if_end_test()):                            */
/*   Group 4, Test 3                                                      */
/*   Group 4, Test 4                                                      */
/*   Group 8, Test 3                                                      */
/*   Group 9, Test 1                                                      */
/* ********************************************************************   */

#if (DO_REG_TCP && INCLUDE_TCP)

extern byte KS_FAR io_buf[MAX_XFER];
extern timeval KS_FAR select_to; 

int test_no;
char KS_FAR tcp_buffer[100];

/* ********************************************************************   */
/* TCP SERVER                                                             */
void tcsrv_test(void)                             /* __fn__ */
{
struct sockaddr_in sin;
int     sin_len;
byte    run_timeout[10];
int     n_received;
BOOLEAN test_passed;
int     options;
int     option;
int     i;
int     tot_group;
int     socket_m;
int     socket_no;
byte    exp_byte;
word    old_mtu;
    
    DEBUG_LOG("start TCP server test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests                                 */
    tot_group = 2;  /* group 1=not SO_NO_COPY and group 2=SO_NO_COPY */

    /* group 1 is copy mode; group 2 is no copy mode   */
    for (group_num = 1; group_num <= tot_group; group_num++)
    {
    if (group_num == 1)
    {
#        if (INCLUDE_TCP_COPY)
            options = DO_NO_OPTIONS;
#        else
            continue;
#        endif
    }

    if (group_num == 2)
    {
#        if (INCLUDE_TCP_NO_COPY)
            options = DO_NO_COPY;
#        else
            continue;
#        endif
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 1: server binds to 1050;    recv (delayed ack)               */
    /*         client connects to 1050; send                             */
    test_num = 1;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (struct sockaddr_in KS_FAR *)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
    
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 2: server binds to 1020;    recvfrom (no delayed ack)        */
    /*         client connects to 1020; sendto                           */
    test_num = 2;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1020, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len, 
                             options);

        /* turn off delayed ack   */
        option = 0;
        if (setsockopt(ts_sock_s, SOL_SOCKET, SO_DELAYED_ACK, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
        
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 5, 
              RCVF, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   
    
        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
    
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 3: server binds to 1050, wild IP addr; recv                  */
    /*         client connects to 1050;            send                  */
    test_num = 3;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, WILD_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);
    
        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 1 and GROUP 2:                                                   */
    /* TEST 4: server binds to 1050, wild IP addr; recv  (NUM_LOOP times)     */
    /*         client connects to 1050;            sends (all data in 1 send) */
    test_num = 4;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, WILD_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);
    

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

#if (INCLUDE_TCP_COPY)
    /* ---------------------------------------------------------------        */
    /* GROUP 1 and GROUP 2:                                                   */
    /* TEST 5: server binds to 1050;    recv                                  */
    /*         client connects to 1050; send small pkts                       */
    /*         (sws sender-NAGLE, delayed ack enabled)                        */
    /*         NOTE: DO_NO_OPTIONS ALWAYS DONE to avoid running out of packet */
    test_num = 5;

    if (run_this_test())
    {
        /* NAGLE algorithm is enabled, therefore, should not send small   */
        /* packet if any unacked data -                                   */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("NO SMALL PKT IF UNACKED DATA", NOVAR, 0, 0);

        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* client will be sending 1 or more bytes at a time so set   */
        /* flag to tcp_udp_r will not choke                          */
        read_one_to_one = FALSE;
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS_ONE, MAX_LEN);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 6: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small pkts                      */
    /*         (sws sender-NO NAGLE, delayed ack enabled)                    */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    /*         NOTE: SELECT done by client every 10th loop to avoid          */
    /*               SERVER running out of packets                           */
    test_num = 6;

    if (run_this_test())
    {
        /* NAGLE algorithm is disabled, therefore, can send small         */
        /* packet if any unacked data but only if all data can be sent -  */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("SMALL PACKETS IF ALL DATA CAN BE SENT", NOVAR, 0, 0);

        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* client will be sending 1 or more bytes at a time so set   */
        /* flag to tcp_udp_r will not choke                          */
        read_one_to_one = FALSE;
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS_SHORT, SHORT_LEN);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
        
    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 7: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small pkts                      */
    /*         (sws sender-NAGLE, delayed ack not enabled)                   */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    test_num = 7;

    if (run_this_test())
    {
        /* NAGLE algorithm is enabled, therefore, should not send small   */
        /* packet if any unacked data -                                   */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("NO SMALL PACKETS IF UNACKED DATA", NOVAR, 0, 0);

        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* turn off delayed ack   */
        option = 0;
        if (setsockopt(ts_sock_s, SOL_SOCKET, SO_DELAYED_ACK, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
    
        /* client will be sending 1 or more bytes at a time so set   */
        /* flag to tcp_udp_r will not choke                          */
        read_one_to_one = FALSE;
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS_SHORTEST, MAX_LEN);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 8: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small pkts                      */
    /*         (sws sender-NO NAGLE, delayed ack not enabled)                */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    /*         NOTE: SELECT done by client every 10th loop to avoid          */
    /*               SERVER running out of packets                           */
    test_num = 8;

    if (run_this_test())
    {
        /* NAGLE algorithm is disabled, therefore, can send small         */
        /* packet if any unacked data but only if all data can be sent -  */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("SMALL PACKETS IF ALL DATA CAN BE SENT", NOVAR, 0, 0);

        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* turn off delayed ack   */
        option = 0;
        if (setsockopt(ts_sock_s, SOL_SOCKET, SO_DELAYED_ACK, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
    
        /* client will be sending 1 or more bytes at a time so set   */
        /* flag to tcp_udp_r will not choke                          */
        read_one_to_one = FALSE;
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS_SHORT, MAX_LEN);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_TCP_COPY */
        
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 9: server binds to 1050;    recv (delayed ack)               */
    /*         client connects to 1050; send                             */
    /*         server does message peek                                  */
    test_num = 9;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        n_received = recv(ts_sock_s, (PFCHAR)tcp_buffer, 20, MSG_PEEK);
        if (n_received != 20)
        {
            form_str_int(display_str, "incorrect number of bytes read = ", 
                        n_received);
            check_error();
        }

        exp_byte = 17;
        verify_data((PFBYTE)tcp_buffer, &exp_byte, 20, 0);

        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
    
#if (INCLUDE_IP_OPTIONS && TEST_IP_OPTION)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 10: server binds to 1050;    recv (delayed ack)              */
    /*          client connects to 1050; send                            */
    /*          IP options                                               */
    test_num = 10;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        read_one_to_one = FALSE;    /* due to options, window size is not */
                                    /* a multiple of packet size   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN_OPTION);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif /* INCLUDE_IP_OPTIONS && TEST_IP_OPTION */

#if (INCLUDE_TCP_TIMESTAMP)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 11: server binds to 1050;    recv (delayed ack)              */
    /*         client connects to 1050; send                             */
    /*         client sends TIMESTAMP option                             */
    test_num = 11;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        read_one_to_one = FALSE;    /* smaller packets force non full mss packets */
                                    /* to be sent   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, 1400);
        read_one_to_one = TRUE;     /* set back to default */

        sync_send_wait();

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 12: server binds to 1050;    recv (delayed ack)              */
    /*          client connects to 1050; send                            */
    /*          client sends TIMESTAMP option                            */
    test_num = 12;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        read_one_to_one = FALSE;    /* options force non full mss packets */
                                    /* to be sent   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);
        read_one_to_one = TRUE;     /* set back to default */

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif /* INCLUDE_TCP_TIMESTAMP */


#if (INCLUDE_TCP_TIMESTAMP && INCLUDE_IP_OPTIONS)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 13: server binds to 1050;    recv (delayed ack)              */
    /*         client connects to 1050; send                             */
    /*         client sends TIMESTAMP option, IP option                  */
    test_num = 13;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        read_one_to_one = FALSE;    /* smaller packets force non full mss packets */
                                    /* to be sent   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, 1400);
        read_one_to_one = TRUE;     /* set back to default */

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 14: server binds to 1050;    recv (delayed ack)              */
    /*          client connects to 1050; send                            */
    /*          MTU = 800                                                */
    test_num = 14;

    if (run_this_test())
    {
        old_mtu = set_mtu(CFG_PACKET_SIZE1-ETH_HLEN_BYTES);
/*      old_mtu = set_mtu(800);   */
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);

        read_one_to_one = FALSE;    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, 1460);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        set_mtu(old_mtu);
        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 15: server binds to 1050;    recv (delayed ack)              */
    /*          client connects to 1050; send                            */
    /*          MTU = small; client non-blocking                         */
    test_num = 15;

    if (run_this_test())
    {
        old_mtu = set_mtu(CFG_PACKET_SIZE1-ETH_HLEN_BYTES);
/*      old_mtu = set_mtu(800);   */
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);

        read_one_to_one = FALSE;    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, 1460);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        set_mtu(old_mtu);
        check_general();
    
        display_test_res(TRUE);
    }

#if (TEST_LARGE_SEND)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 16: server binds to 1050;    recv (delayed ack)              */
    /*          client connects to 1050; sends large buffer              */
    test_num = 16;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             options);
    
        read_one_to_one = FALSE;
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LARGE_SEND, LARGE_BUFFER);
        read_one_to_one = TRUE;

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif      /* TEST_LARGE_SEND */

    }   /* end of while for GROUP 1 and GROUP 2 */


    /* ---------------------------------------------------------------   */
    /* PKT SEND/SENDTO and PKT RCV/RCVFROM tests                         */

    group_num = 3;

#if (INCLUDE_PKT_API && INCLUDE_TCP_NO_COPY)
    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 1: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    test_num = 1;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_COPY);

        ts_pkt_r(ts_sock_s, 17, RCV, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
    
    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 2: server binds to 1020;    recvfrom                         */
    /*         client connects to 1020; sendto                           */
    test_num = 2;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1020, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len, 
                             DO_NO_COPY);
    
        ts_pkt_r(ts_sock_s, 5, RCVF, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   
    
        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
    
    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 3: server binds to 1050, wild IP addr; recv                  */
    /*         client connects to 1050;            send                  */
    test_num = 3;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, WILD_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_COPY);
    
        ts_pkt_r(ts_sock_s, 17, RCV, MAX_LEN);
    
        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif

    /* ---------------------------------------------------------------   */
    /* NOTE: TEST 4 done by GROUP 1 and 2 is not valid for PKT interface */
    /*       since pkt size must be less than MSS                        */
    /* ---------------------------------------------------------------   */


    /* ---------------------------------------------------------------   */
    /* ERROR TESTS                                                       */

    group_num = 4;

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 1: client connects to 110 (unknown port)                     */
    /*         NOTE: forces other side to send reset                     */

    test_num = 1;

    /* let TCP client know it can do a connect (i.e. listen needs to be   */
    /* done first) and wait until client is about to abort before printed */
    /* passed msg                                                         */
    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT NO PORT FOUND - SEND RESET");
        tm_puts( display_str);

        send_gt_sync();
        wait_gt_sync();   
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 2: client connects to bad IP address                         */
    /*         NOTE: forces arp timeout                                  */

    test_num = 2;

    /* let TCP client know it can do a connect (i.e. listen needs to be   */
    /* done first) and wait until client is about to abort before printed */
    /* passed msg                                                         */
    if (run_this_test())
    {
DEBUG_ERROR("call send_gt_sync: ", NOVAR, 0, 0);
        send_gt_sync();
DEBUG_ERROR("call wait_gt_sync: ", NOVAR, 0, 0);
        wait_gt_sync();
DEBUG_ERROR("back from wait_gt_sync: ", NOVAR, 0, 0);
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------             */
    /* GROUP 4:                                                                    */
    /* TEST 3: server binds to 1050;    recv                                       */
    /*         client connects to 1050; send                                       */
    /*         NOTE: forces connect to bind for client                             */
    /*         NOTE: forces tcp retry timeout                                      */
    /*         server will read once then bails; and client does                   */
    /*                   not try rest of sends until server bails, therefore,      */
    /*                   server will not ack clients data, client's tc_tcp_timeout */
    /*                   routine will giveup and close the socket; send will       */
    /*                   fail with not connected                                   */
    test_num = 3;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                                 (PSOCKADDR_IN)&sin, 
                                 (PFINT)&sin_len, DO_NO_OPTIONS);
            tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
                  RCV, 1, MAX_LEN);   /* just do 1 recv */

            xn_abort(ts_sock_s, DONT_SEND_RESET);
            xn_abort(ts_sock_m, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */
    
            check_general();

            sync_send_wait();           /* tell client bailed so it */
                                      /* can do more sends   */
            display_test_res(TRUE);

            close_interface();
            aos_exit();
        }
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 4:                                                               */
    /* TEST 4: server binds to 1050;    recv                                  */
    /*         client connects to 1050; send                                  */
    /*         NOTE: forces connect to bind for client                        */
    /*         NOTE: forces tcp retry timeout                                 */
    /*         server will read only once; the client sends a hugh            */
    /*                   buffer (in one call to send); servers input window   */
    /*                   fills up so it sends a 0 window size; clients output */
    /*                   window fills up; client's will send window probes    */
    /*                   forever                                              */
    /* NOTE: THIS TEST RUNS FOREVER                                           */
    test_num = 4;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                                 (PSOCKADDR_IN)&sin, 
                                 (PFINT)&sin_len, DO_NO_OPTIONS);
            tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
                  RCV, 1, MAX_LEN);   /* just do 1 recv */

            /* signal client receive is done so it can abort; this is done   */
            /* to avoid server aborting connection before client has         */
            /* timed out                                                     */
            sync_wait_send();   

            xn_abort(ts_sock_s, DONT_SEND_RESET);
            xn_abort(ts_sock_m, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

            check_general();

            display_test_res(TRUE);
        }
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 5: client connects to address already in use; fails          */

    test_num = 5;

    if (run_this_test())
    {
        wait_gt_sync();   /* wait until client is finished */
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 6: client connects to address already in use; succeeds       */

    test_num = 6;

    if (run_this_test())
    {
        wait_gt_sync();   /* wait until client is finished */
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 7: client connects to 110 (unknown port), non-blocking       */
    /*         NOTE: forces other side to send reset                     */

    test_num = 7;

    /* let TCP client know it can do a connect (i.e. listen needs to be   */
    /* done first) and wait until client is about to abort before printed */
    /* passed msg                                                         */
    if (run_this_test())
    {
        form_str(display_str, "****** EXPECT NO PORT FOUND - SEND RESET");
        tm_puts( display_str);

        send_gt_sync();
        wait_gt_sync();   
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------   */
    /* CLOSE tests                                                       */
    group_num = 5;

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 1: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    test_num = 1;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);
    
        /* close with data in input window   */
        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 2: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with linger,zero timeout (no block,hard)    */
    /*          (client sends reset)                                     */
    test_num = 2;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        /* do not do receive since client will close possibly before   */
        /* all data has been sent since hard close                     */
        /* NOTE: closes with data in input window                      */
        /* tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17,             */
        /*    RCV, NUM_PKTS_PER_WINDOW, MAX_LEN);                      */

        /* wait until the client has finished connecting before closing    */
        /* connection otherwise when server sends a FIN before the connect */
        /* has finished on the client side, the client will signal connect */
        /* when the FIN arrives and the state will not be established      */
        sync_wait_send();

        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed_read(ts_sock_s, FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 3: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with linger,timeout (block,graceful)        */
    test_num = 3;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        wait_gt_sync(); /* wait until client has closed */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_PKTS_PER_WINDOW+1, MAX_LEN);
    
        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 4: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces server to do read in CWAIT state             */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    /*         client does close after sending all data                  */
    /*         NOTE: forces server to do read in CWAIT state             */
    test_num = 4;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        sync_wait_send();    /* wait for client to sync after it sent data then */
                           /* closed   */

        check_state(ts_sock_s, TCP_S_CWAIT);

        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_PKTS_PER_WINDOW, MAX_LEN);

        /* input buffer is empty, try to read one more byte; should   */
        /* return end of file                                         */
        n_received = recv(ts_sock_s, (PFCHAR)tcp_buffer, 1, 0);
        if (n_received != 0)
        {
            form_str_int(display_str, "recvd bytes should be 0 but it = ", n_received);
            check_error();
            return;
        }
    
        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------    */
    /* GROUP 5:                                                           */
    /* TEST 5: server binds to 1050;    recv                              */
    /*         client connects to 1050; send                              */
    /*         server closes with no linger (default-no block,graceful)   */
    /*         client closes with linger,zero timeout (no block,hard) but */
    /*            data has not been segmentized (i.e. sent)               */
    test_num = 5;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        /* wait until the client has finished connecting before closing    */
        /* connection otherwise when server sends a FIN before the connect */
        /* has finished on the client side, the client will signal connect */
        /* when the FIN arrives and the state will not be established      */
        sync_wait_send();

        /* wait until the client has signalled before reading any data   */
        sync_wait_send();
        /* read some of the data so the client can do some sends but cannot   */
        /* send all of the data in its output window                          */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 
              17, RCV, NUM_PKTS_PER_WINDOW-2, MAX_LEN);  

        /* wait until the client has signalled before reading the rest of   */
        /* the data                                                         */
        sync_wait_send();

        /* read the rest of the data   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 
              33, RCV, 1, MAX_LEN);  
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 
              14, RCV, NUM_PKTS_PER_WINDOW, MAX_LEN);  

        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------       */
    /* GROUP 5:                                                              */
    /* TEST 6: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send                                 */
    /*         server closes with no linger (default-no block,graceful)      */
    /*         client closes with no linger (default-no block,graceful)      */
    /*         socket closed before server reads all the date (CLOSED state) */
    test_num = 6;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* read most but not all of the data   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS-1, MAX_LEN);

        /* close with data in input window   */
        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* wait until socket is in the CLOSED state   */
        wait_check_closed(TRUE);

        /* now that socket is closed, read the rest of the data   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 81, 
              RCV, 1, MAX_LEN);

        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 7: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    /*         (not necessarily CLOSED state)                            */
    test_num = 7;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* read most but not all of the data   */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS-1, MAX_LEN);
    
        /* close with data in input window   */
        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1, 
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* wait until server starts close   */
        sync_wait_send();

        /* now that closing of socket has been started, read the rest of    */
        /* the data                                                         */
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 81, 
              RCV, 1, MAX_LEN);

        /* wait until socket is freed   */
        wait_check_closed(FALSE);

        check_general();

        display_test_res(TRUE);

    }


    /* ---------------------------------------------------------------   */
    /* misc tests (SELECT, GETPEERNAME etc)                              */

    group_num = 6;

    /* ---------------------------------------------------------------        */
    /* GROUP 6:                                                               */
    /* TEST 1: server binds to 1050;    recv                                  */
    /*         client connects to 1050; send                                  */
    /*         server: tests select for accept (sets master to nonblocking so */
    /*               accept will fail if select says connection available     */
    /*               before it is)                                            */
    test_num = 1;

    if (run_this_test())
    {
        /* dont start the server until the client is ready;        */
        /* to avoid server timing out while client is finishing up */
        /* the GROUP 5 tests                                       */
        sync_wait_send();   

        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_SELECT);
    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------            */
    /* GROUP 6:                                                                   */
    /* TEST 2: server binds to 1050;    recv                                      */
    /*         client connects to 1050; send                                      */
    /*         client: tests select for connect (sets to nonblocking so           */
    /*                 connect will return right away; then calls select to block */
    test_num = 2;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);
    
        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, NUM_LOOPS, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 3: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: tests getpeername                                   */
    test_num = 3;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        check_getpeername(ts_sock_s, HIS_IP, 0);

        tcp_r(ts_sock_s, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              RCV, 1, MAX_LEN);

        /* signal client receive is done so it can abort; this is done   */
        /* to avoid client aborting connection before server has sent    */
        /* it all its updated window sizes                               */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 6:                                                            */
    /* TEST 4: server binds to 1050;    recv                               */
    /*         client connects to 1050; closes                             */
    /*         server: tests wake up when client closes (i.e. due to state */
    /*                 transition)                                         */
    test_num = 4;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* client does a closesocket while the server is blocked waiting   */
        /* for the read; wakeup() will signal read; the state will be      */
        /* CWAIT, therefore, recv() will return 0                          */
        n_received = recv(ts_sock_s, (PFCHAR)io_buf, MAX_LEN, 0);
        if (n_received != 0)
        {
            form_str(display_str, "sync verify data failed");
            check_error();
        }

        if (closesocket(ts_sock_s) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
        if (closesocket(ts_sock_m) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
        
        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN tests (includes error tests for shutdown, send and recv) */

    group_num = 7;

    /* ---------------------------------------------------------------   */
    /* KEEPALIVE tests                                                   */

    group_num = 8;

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 1: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         keepalive disabled, should never send keepalive packets   */
    test_num = 1;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        /* set in.sincetime so will send keepalive pkts sooner, otherwise   */
        /* test will take too long                                          */
        set_ka(ts_sock_s, CFG_KA_INTERVAL, 0);

        ks_sleep((word)(KA_WAIT_SECS*ks_ticks_p_sec()));

        /* signal client done so it can abort   */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 2: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         server: keepalive enabled, should send keepalives         */
    /*         client: should respond to keepalives                      */
    test_num = 2;

    if (run_this_test())
    {
        ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                             (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                             DO_NO_OPTIONS);

        form_str(display_str, "****** EXPECT ONE KEEPALIVE SENT");
        tm_puts( display_str);

        option = 1;
        if (setsockopt(ts_sock_s, SOL_SOCKET, SO_KEEPALIVE, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
        
        set_ka(ts_sock_s, CFG_KA_INTERVAL, 0);  /* CFG_KA_RETRY */

        ks_sleep((word)(KA_WAIT_SECS*ks_ticks_p_sec()));

        /* check if port->intime is < CFG_KA_INTERVAL; i.e. if received   */
        /* a response from keepalive it would be                          */
        check_ka(ts_sock_s, CFG_KA_INTERVAL);

        /* signal client done so it can abort;    */
        sync_send_wait();   

        xn_abort(ts_sock_s, DONT_SEND_RESET);
        xn_abort(ts_sock_m, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 3: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         server:keepalive enabled, should send keepalives          */
    /*         client: will not respond to keepalives (since aborted),   */
    /*                 therefore, server should close                    */
    /* NOTE: RUNNING THIS TEST WILL EXIT THE PROGRAM                     */
    test_num = 3;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            test_passed = TRUE;

            ts_sock_m = tcp_sbla((word)1050, MY_IP, &ts_sock_s, 
                                 (PSOCKADDR_IN)&sin, (PFINT)&sin_len,
                                 DO_NO_OPTIONS);

            /* wait until client has aborted before sending keepalives   */
            sync_wait_send();   

            form_str(display_str, "****** EXPECT 10 KEEPALIVES SENT, PORT CLOSED");
            tm_puts( display_str);
    
            option = 1;
            if (setsockopt(ts_sock_s, SOL_SOCKET, SO_KEEPALIVE, (PFCCHAR)&option, 
                           sizeof(int)))
            {
                form_str(display_str, "SETSOCKOPT Failed");
                check_error();
            }
    
            set_ka(ts_sock_s, CFG_KA_INTERVAL, 0);

            for (i=0; i < (CFG_KA_TMO/CFG_KA_RETRY+5); i++)
            {
                ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));

                /* speed up sending of keepalive   */
                set_ka(ts_sock_s, 0, CFG_KA_RETRY);
            }

            /* check state should be close   */
            if (!check_state(ts_sock_s, TCP_S_CLOSED))
                test_passed = FALSE;

            xn_abort(ts_sock_s, DONT_SEND_RESET);
            xn_abort(ts_sock_m, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

            check_general();
    
            display_test_res(test_passed);

            /* exit since client exited   */
            tm_puts( "close interface and exit");
            close_interface();
            aos_exit();
        }
    }
                

    /* ---------------------------------------------------------------   */
    /* OPEN + CLOSE SOCKETS IN INFINITE LOOP                             */

    group_num = 9;

    /* ---------------------------------------------------------------   */
    /* GROUP 9:                                                          */
    /* TEST 1:                                                           */
    /* NOTE: RUNNING THIS TEST WILL EXIT THE PROGRAM                     */
    test_num = 1;
    test_no = 0;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {

            /* Allocate a socket   */
            if ( (socket_m = socket(AF_INET, SOCK_STREAM, 0)) < 0 )
            {
                form_str(display_str, "Couldn\'t Allocate a TCP Socket");
                check_error();
            }

            /* let socket be reused if in TWAIT state and run out of sockets   */
            option = 1;     
            if ( setsockopt(socket_m, SOL_SOCKET, SO_REUSESOCK, (PFCCHAR)&option, 
                            sizeof(int)) )
            {
                form_str(display_str, "setsockopt failed");
                check_error();
            }

            /* Bind my ip address port 7   */
            sin.sin_family = AF_INET;
            tc_movebytes((PFBYTE)&sin.sin_addr, my_ip_address, 4);

            sin.sin_port = hs2net(7);
            if (bind(socket_m, (PCSOCKADDR)&sin, sizeof(sin)) < 0)
            {
                form_str(display_str, "Bind failed");
                check_error();
            }

            if (listen(socket_m, 5) == -1)   /* 2 slave ports */
            {
                form_str(display_str, "listen failed");
                check_error();
            }

            while(1)
            {
                test_no++;

                sin_len = sizeof(sin);
                if ( (socket_no = accept(socket_m, (PSOCKADDR)&sin, (PFINT) &sin_len)) < 0)
                {
                    form_str(display_str, "Accept failed");
                    check_error();
                }

                /* Get a packet   */
                n_received = recv(socket_no, (PFCHAR)tcp_buffer, 255, 0);
                if (n_received < 0)
                    break;

                /* Echo it to the other side   */
                send(socket_no, (PFCCHAR)tcp_buffer, n_received, 0);
        
                /* display it on the console   */
                tcp_buffer[n_received] = '\0';     /* make sure it's null term  */
                tm_puts( tcp_buffer);

                if (closesocket(socket_no) < 0)
                {
                    DEBUG_ERROR("closesocket failed: errno = ", STR1,
                        xn_geterror_string(xn_getlasterror()), 0);
                }
            }
            if (closesocket(socket_m) < 0)
            {
                DEBUG_ERROR("closesocket failed: errno = ", STR1,
                    xn_geterror_string(xn_getlasterror()), 0);
            }

        }
    }
    
}


/* ********************************************************************   */
/* TCP CLIENT                                                             */
void  tccli_test(void)                             /* __fn__ */
{
struct  sockaddr_in sin;
int     sin_len;
BOOLEAN test_passed;
byte run_timeout[10];
LINGER  ling;
int     tot_group;
int     options;
int     option;
int     n_sent;
int     n_received;
int     tc_sock2;
long    save_sec;
PANYPORT pport;
#if (INCLUDE_IP_OPTIONS)
ROUTE_INFO route_info;
#endif
#if (CFG_TCP_SEND_WAIT_ACK)
unsigned long arg;
#endif

    DEBUG_LOG("start TCP client test", LEVEL_2, NOVAR, 0, 0);

    /* check lists before even starting   */
    check_general();

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests                                 */

    tot_group = 2;  /* not SO_NO_COPY and SO_NO_COPY */

    for (group_num = 1; group_num <= tot_group; group_num++)
    {
    if (group_num == 1)
    {
#        if (INCLUDE_TCP_COPY)
            options = DO_NO_OPTIONS;
#        else
            continue;
#        endif
    }

    if (group_num == 2)
    {
#        if (INCLUDE_TCP_NO_COPY)
            options = DO_NO_COPY;
#        else
            continue;
#        endif
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 1: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 1;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 2: server binds to 1020;    recvfrom                         */
    /*         client connects to 1020; sendto                           */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 2;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1020, HIS_IP, options);
        
        /* set up bad values for sendto since they should be ignored for TCP   */
        sin.sin_family = AF_INET;
        tc_movebytes((PFBYTE)&sin.sin_addr, my_ip_address, 4);
        sin.sin_port = hs2net(109);
        tcp_s(tc_sock, (PSOCKADDR_IN)&sin, (PFINT)&sin_len, 
              5, SNDTO, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 3: server binds to 1050, wild IP addr; recv                  */
    /*         client connects to 1050;            send                  */
    test_num = 3;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 4: server binds to 1050, wild IP addr; recv (NUM_LOOP times)     */
    /*         client connects to 1050;            send (all data in 1 send) */
    test_num = 4;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, 1, max_len(tc_sock, MAX_LEN)*NUM_LOOPS);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

#if (INCLUDE_TCP_COPY)
    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 5: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small packet                    */
    /*         (sws sender-NAGLE, delayed ack enabled)                       */
    /*         NOTE: forces connect to bind for client                       */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    test_num = 5;

    if (run_this_test())
    {
        /* NAGLE algorithm is enabled, therefore, should not send small   */
        /* packet if any unacked data -                                   */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("NO SMALL PKT IF UNACKED DATA", NOVAR, 0, 0);

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        /* must set to non-blocking mode or send will wait until all   */
        /* data has been acked                                         */
        if (!set_non_block(tc_sock, TRUE))
            tm_puts( "GROUP 1, TEST 5: set non-blocking mode failed");

        /* NOTE: NAGLE algorithm is enabled as the default      */
        /* NOTE: to prevent server from running out of packets, */
        /*       the server is in COPY mode on input            */
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS_ONE*max_len(tc_sock, MAX_LEN), 1); /* send 1 byte at a time */
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 6: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small packet                    */
    /*         (sws sender-NO NAGLE, delayed ack enabled)                    */
    /*         NOTE: forces connect to bind for client                       */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    /*         NOTE: SELECT done by client every 10th loop to avoid          */
    /*               SERVER running out of packets                           */
    test_num = 6;

    if (run_this_test())
    {
        /* NAGLE algorithm is disabled, therefore, can send small         */
        /* packet if any unacked data but only if all data can be sent -  */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("SMALL PACKETS IF ALL DATA CAN BE SENT", NOVAR, 0, 0);

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        /* disable NAGLE algorithm (therefore, can send small pkts even   */
        /* if unacked data as long as all the data queued can be sent     */
        option = 0;
        if (setsockopt(tc_sock, SOL_SOCKET, SO_NAGLE, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
    
        /* NOTE: NAGLE algoritm is disabled (can send small pkts with unacked   */
        /*       data)                                                          */
        /* NOTE: wait every 10 sends for ACK to prevent server from             */
        /*       running out of packets (i.e. they will back up on              */
        /*       the IP exchange on a slow machine)                             */
        /* NOTE: for the same reason the server is in COPY mode on input        */
        tc_wait_every_x = 10;       
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS_SHORT*SHORT_LEN, 1);    /* send 1 byte at a time */
        tc_wait_every_x = -1;       /* set back to default */
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        /* signal server client is done; need to wait for server           */
        /* to send delayed ack before aborting                             */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }


    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 7: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small packet                    */
    /*         (sws sender-NAGLE, delayed ack not enabled)                   */
    /*         NOTE: forces connect to bind for client                       */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    test_num = 7;

    if (run_this_test())
    {
        /* NAGLE algorithm is enabled, therefore, should not send small   */
        /* packet if any unacked data -                                   */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("NO SMALL PKT IF UNACKED DATA", NOVAR, 0, 0);

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        /* NOTE: NAGLE algorithm is enabled as the default      */
        /* NOTE: to prevent server from running out of packets, */
        /*       the server is in COPY mode on input            */
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS_SHORTEST*max_len(tc_sock, MAX_LEN), 1);
                                                    /* send 1 byte at a time   */

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 1 and GROUP 2:                                                  */
    /* TEST 8: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send small packet                    */
    /*         (sws sender-NO NAGLE, delayed ack not enabled)                */
    /*         NOTE: forces connect to bind for client                       */
    /*         NOTE: DONT_NO_COPY ALWAYS DONE to avoid running out of packet */
    /*         NOTE: SELECT done by client every 10th loop to avoid          */
    /*               SERVER running out of packets                           */
    test_num = 8;

    if (run_this_test())
    {
        /* NAGLE algorithm is disabled, therefore, can send small         */
        /* packet if any unacked data but only if all data can be sent -  */
        /* only can verify this by looking at snooper                     */
        display_check_snooper();
        DEBUG_ERROR("SMALL PACKETS IF ALL DATA CAN BE SENT", NOVAR, 0, 0);

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        /* disable NAGLE algorithm (therefore, can send small pkts even   */
        /* if unacked data as long as all the data queued can be sent     */
        option = 0;
        if (setsockopt(tc_sock, SOL_SOCKET, SO_NAGLE, (PFCCHAR)&option, 
                       sizeof(int)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }
    
        /* NOTE: NAGLE algoritm is disabled (can send small pkts with unacked   */
        /*       data)                                                          */
        /* NOTE: wait every 10 sends for ACK to prevent server from             */
        /*       running out of packets (i.e. they will back up on              */
        /*       the IP exchange on a slow machine)                             */
        /* NOTE: for the same reason the server is in COPY mode on input        */
        tc_wait_every_x = 10;       
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS_SHORT*max_len(tc_sock, MAX_LEN), 1);    /* send 1 byte at a time */
        tc_wait_every_x = -1;       /* set back to default */
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_TCP_COPY */

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 9: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server does message peek                                  */
    test_num = 9;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

#if (INCLUDE_IP_OPTIONS && TEST_IP_OPTION)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 10: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          testing IP options                                       */
    test_num = 10;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              options | DO_LOOSE_ROUTE_OPTION);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS, MAX_LEN);
    
        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

#if (INCLUDE_IP_OPTIONS)
        /* turn off LOOSE_ROUTE option     */
        route_info.route_addresses = 0;
        route_info.route_len = 0;
        if (xn_ip_set_option(tc_sock, SO_LOOSE_ROUTE_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed to turn off: SO_LOOSE_ROUTE_OPTION");
#endif

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();


        display_test_res(TRUE);
    }
#endif /* INCLUDE_IP_OPTIONS && TEST_IP_OPTION */

#if (INCLUDE_TCP_TIMESTAMP)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 11: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          client sends TIMESTAMP option                            */
    test_num = 11;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              options | DO_TCP_TIMESTAMP);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
            SND, NUM_LOOPS, 1400);
    
        sync_wait_send();

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 12: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          client sends TIMESTAMP option                            */
    test_num = 12;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              options | DO_TCP_TIMESTAMP);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, NUM_LOOPS, MAX_LEN);
    
        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif /* INCLUDE_TCP_TIMESTAMP */

#if (INCLUDE_TCP_TIMESTAMP && INCLUDE_IP_OPTIONS)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and 2                                                     */
    /* TEST 13: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          client sends TIMESTAMP option                            */
    test_num = 13;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              options | DO_LOOSE_ROUTE_OPTION | 
                              DO_TCP_TIMESTAMP);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
            SND, NUM_LOOPS, 1400);
    
        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

#if (INCLUDE_IP_OPTIONS)
        /* turn off LOOSE_ROUTE option     */
        route_info.route_addresses = 0;
        route_info.route_len = 0;
        if (xn_ip_set_option(tc_sock, SO_LOOSE_ROUTE_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed to turn off: SO_LOOSE_ROUTE_OPTION");
#endif

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif  /* INCLUDE_TCP_TIMESTAMP && INCLUDE_IP_OPTIONS */

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 14: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          MTU = 800                                                */
    test_num = 14;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS, 1460);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 15: server binds to 1050;    recv                            */
    /*          client connects to 1050; send                            */
    /*          NOTE: forces connect to bind for client                  */
    /*          MTU = small; client non_blocking                         */
    test_num = 15;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              options | DO_SELECT);

        tc_wait_every_x = 4;        
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
              SND, NUM_LOOPS, 1460);
        tc_wait_every_x = -1;       /* set back to default */
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

#if (TEST_LARGE_SEND)
    /* ---------------------------------------------------------------   */
    /* GROUP 1 and GROUP 2:                                              */
    /* TEST 16: server binds to 1050;    recv                            */
    /*          client connects to 1050; sends large buffer              */
    /*          NOTE: forces connect to bind for client                  */
    test_num = 16;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, options);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, 
            SND, NUM_LARGE_SEND, LARGE_BUFFER);

        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }
#endif  /* TEST_LARGE_SEND */


    }       /* end of while for GROUP 1 and GROUP 2 */

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests                                 */

    /* ---------------------------------------------------------------   */
    /* NOTE: TEST 4 done by GROUP 1 and 2 is not valid for PKT interface */
    /*       since pkt size must be less than MSS                        */
    /* ---------------------------------------------------------------   */

    group_num = 3; 

#if (INCLUDE_PKT_API && INCLUDE_TCP_NO_COPY)
    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 1: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 1;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_COPY);

        tc_pkt_s(tc_sock, 17, 0, NO_IP, SND, NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 2: server binds to 1020;    recvfrom                         */
    /*         client connects to 1020; sendto                           */
    /*         NOTE: forces connect to bind for client                   */
    test_num = 2;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1020, HIS_IP, DO_NO_COPY);
        
        /* set up bad values for sendto since they should be ignored for TCP   */
        tc_pkt_s(tc_sock, 5, 109, MY_IP, SND, NUM_LOOPS, MAX_LEN);

        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 3:                                                          */
    /* TEST 3: server binds to 1050, wild IP addr; recv                  */
    /*         client connects to 1050;            send                  */
    test_num = 3;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_COPY);
        
        tc_pkt_s(tc_sock, 17, 0, NO_IP, SND, NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

#endif

    /* ---------------------------------------------------------------   */
    /* ERROR TESTS                                                       */

    group_num = 4;

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 1: client connects to 110 (unknown port)                     */
    /*         NOTE: forces other side to send reset                     */
    test_num = 1;

    if (run_this_test())
    {
        test_passed = TRUE;

        form_str(display_str, "****** EXPECT RECEIPT OF RESET and CONNECT FAILURE");
        tm_puts( display_str);

        exp_errno = ECONNREFUSED;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 110, HIS_IP, DO_NO_OPTIONS);
        exp_errno = 0;

        /* check state should be close   */
        if (!check_state(tc_sock, TCP_S_CLOSED))
            test_passed = FALSE;

        /* NORMALLY: wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent                */
        /* it all its updated window sizes                                           */
        /* BUT: in this case server is not doing reads so send sync to               */
        /* server so it will not go on until client is almost done                   */
        send_gt_sync(); 

        /* free the port resources   */
        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();

        display_test_res(test_passed);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 2: client connects to bad IP address                         */
    /*         NOTE: forces arp timeout                                  */
    test_num = 2;

    if (run_this_test())
    {
        test_passed = TRUE;

        form_str(display_str, "****** EXPECT ARP RETRIES, GIVEUP and CONNECT FAILURE");
        tm_puts( display_str);

        /* set expected error; for point-to-point interfaces will not   */
        /* match an entry in routing table but for other interfaces it  */
        /* will match but will timeout                                  */
        if ( (device_id == SLIP_DEVICE)  ||
             (device_id == CSLIP_DEVICE) ||
             (device_id == PPP_DEVICE)  )
            exp_errno = EADDRNOTAVAIL;
        else
            exp_errno = ETIMEDOUT;

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, BAD_IP, DO_NO_OPTIONS);

        exp_errno = 0;

        /* check state should be close   */
        if ( (device_id != SLIP_DEVICE)  &&
             (device_id != CSLIP_DEVICE) &&
             (device_id != PPP_DEVICE)  )
        {
            if (!check_state(tc_sock, TCP_S_CLOSED))
                test_passed = FALSE;
        }

        /* NORMALLY: wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent                */
        /* it all its updated window sizes                                           */
        /* BUT: in this case server is not doing reads so send sync to               */
        /* server so it will not go on until client is almost done                   */
        send_gt_sync();

        /* free the port resources   */
        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();

        display_test_res(test_passed);
    }


    /* ---------------------------------------------------------------             */
    /* GROUP 4:                                                                    */
    /* TEST 3: server binds to 1050;    recv                                       */
    /*         client connects to 1050; send                                       */
    /*         NOTE: forces connect to bind for client                             */
    /*         server will read once then bails; and client does                   */
    /*                   not try rest of sends until server bails, therefore,      */
    /*                   server will not ack clients data, client's tc_tcp_timeout */
    /*                   routine will giveup and close the socket; send will       */
    /*                   fail with not connected                                   */
    test_num = 3;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            test_passed = TRUE;

            /* in first test call send 5 times; send should fail due          */
            /* to closed state  (errno = ENOTCONN); i.e. server               */
            /* bailed before send so will not ack                             */
            /* NOTE: timeout will signal but send will not block, therefore,  */
            /*       send will not see the timeout but will detect the closed */
            /*       state                                                    */
            form_str(display_str, "****** EXPECT TCP RETRIES(state=6) and SEND FAILURE(errno=ENOTCONN)");
            tm_puts( display_str);
    
            tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
            tc_wait_every_send = TRUE;  /* have select wait instead  */
                                        /* of send, therefore, timeout will detect   */
                                        /* error when select running causing send    */
                                        /* to detect illegal state                   */
            tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
                  17, SND, 1, MAX_LEN);
            wait_gt_sync();  /* wait for server to bail */
    
            /* otherside will not ack this pkt   */
            tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
                  17, SND, 1, MAX_LEN);
    
            /* wait for timeout to close connection   */
            ks_sleep((word)((CFG_RETRANS_TMO/1000ul) * ks_ticks_p_sec())); 
    
            /* should fail since timeout should have closed connection   */
            exp_errno = ENOTCONN;
            tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
                  17, SND, 1, MAX_LEN);  
    
            exp_errno = 0;
    
            if (!check_state(tc_sock, TCP_S_CLOSED))
                test_passed = FALSE;
    
            /* make sure write is complete before close socket or otherside            */
            /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
            do_reg_write_select(tc_sock);
#else
            do_reg_wait_window_empty(tc_sock);
#endif

            xn_abort(tc_sock, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */
    
            check_general();

            display_test_res(test_passed);

            close_interface();
            aos_exit();
        }
    }

    /* ---------------------------------------------------------------        */
    /* GROUP 4:                                                               */
    /* TEST 4: server binds to 1050;    recv                                  */
    /*         client connects to 1050; send                                  */
    /*         NOTE: forces connect to bind for client                        */
    /*         NOTE: server will read only once; the client sends a hugh      */
    /*                   buffer (in one call to send); servers input window   */
    /*                   fills up so it sends a 0 window size; clients output */
    /*                   window fills up; client's will send window           */
    /*                   probes forever                                       */
    /* NOTE: THIS TEST RUNS FOREVER                                           */
    test_num = 4;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            test_passed = TRUE;
    
            /* in second test call send 1 time; send should fail due      */
            /* to timeout; i.e. both input buffer in server and output    */
            /* buffer in client will fill up, cannot send due to 0 window */
            /* size                                                       */
            form_str(display_str, "****** THIS TEST RUNS FOREVER");
            tm_puts( display_str);
            form_str(display_str, "****** EXPECT WINDOW PROBES");
            tm_puts( display_str);
    
            tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
            exp_errno = ETIMEDOUT;
            tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
                  17, SND, 1, max_len(tc_sock, MAX_LEN)*10); /* 1 queue will get acked */
                                        /* 4 queues will fill other buffer   */
                                        /*   but will be acked on our side   */
                                        /* 4 queues will fill our buffer     */
                                        /* last queue will timeout           */
    
            exp_errno = 0;
    
            if (!check_state(tc_sock, TCP_S_CLOSED))
                test_passed = FALSE;
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
            do_reg_write_select(tc_sock);
#else
            do_reg_wait_window_empty(tc_sock);
#endif
    
            /* let server know client is done so it can abort   */
            wait_gt_sync();

            xn_abort(tc_sock, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */
    
            check_general();

            display_test_res(test_passed);
        }
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 5: client binds to address                                   */
    /*         NOTE: forces other side to send reset                     */
    test_num = 5;

    if (run_this_test())
    {
        test_passed = TRUE;

        /* bind but do not connect (NOTE: connect will send sync packet   */
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 120, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        exp_errno = EADDRINUSE;
        tc_sock2 = tcp_udp_sbc(SOCK_STREAM, 120, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        exp_errno = 0;

        /* free the port resources   */
        xn_abort(tc_sock, DONT_SEND_RESET);
        xn_abort(tc_sock2, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */
        send_gt_sync();         /* tell server client is done */

        check_general();

        display_test_res(test_passed);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 6: client binds to address in use; succeeds                  */
    test_num = 6;

    if (run_this_test())
    {
        test_passed = TRUE;

        /* bind but do not connect (NOTE: connect will send sync packet)   */
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 120, MY_IP, 0, NO_IP, DO_NO_OPTIONS);
        tc_sock2 = tcp_udp_sbc(SOCK_STREAM, 120, MY_IP, 0, NO_IP, DO_REUSEADDR);

        /* free the port resources   */
        xn_abort(tc_sock, DONT_SEND_RESET);
        xn_abort(tc_sock2, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */
        send_gt_sync();         /* tell server client is done */

        check_general();

        display_test_res(test_passed);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 4:                                                          */
    /* TEST 7: client connects to 110 (unknown port)                     */
    /*         NOTE: forces other side to send reset                     */
    test_num = 7;

    if (run_this_test())
    {
        test_passed = TRUE;

        form_str(display_str, "****** EXPECT RECEIPT OF RESET and CONNECT FAILURE");
        tm_puts( display_str);

        save_sec = select_to.tv_sec;
        select_to.tv_sec = RTIP_INF;

        exp_errno = ECONNREFUSED;
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 110, HIS_IP, 
                              0);
        exp_errno = 0;

        select_to.tv_sec = save_sec;

        /* check state should be close   */
        if (!check_state(tc_sock, TCP_S_CLOSED))
            test_passed = FALSE;

        /* NORMALLY: wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent                */
        /* it all its updated window sizes                                           */
        /* BUT: in this case server is not doing reads so send sync to               */
        /* server so it will not go on until client is almost done                   */
        send_gt_sync(); 

        /* free the port resources   */
        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();

        display_test_res(test_passed);
    }

    /* ******   */
    exp_errno = 0;


    /* ---------------------------------------------------------------   */
    /* CLOSE TESTS                                                       */

    group_num = 5;

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 1: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    test_num = 1;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS, MAX_LEN);
    
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 2: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with linger,zero timeout (no block,hard)    */
    test_num = 2;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        /* signal the server the connect has completed so the server   */
        /* can close the socket; if client receives a FIN before       */
        /* connect is finished, connect will fail                      */
        sync_send_wait();

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_PKTS_PER_WINDOW, MAX_LEN);

        /* set socket option to linger with 0 timeout - hard close   */
        ling.l_onoff = 1;
        ling.l_linger = 0;
        if (setsockopt(tc_sock, SOL_SOCKET, SO_LINGER, (PFCCHAR)&ling, 
                       sizeof(struct linger)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }

        /* verify setsockopt using getsockopt   */
        check_linger_opt(tc_sock, 1, 0);

        /* close the socket   */
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 3: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with linger,timeout (block,graceful)        */
    test_num = 3;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        ling.l_onoff = 1;
        ling.l_linger = 30;   /* block at most 30 secs */
        if (setsockopt(tc_sock, SOL_SOCKET, SO_LINGER, (PFCCHAR)&ling, 
                       sizeof(struct linger)))
        {
            form_str(display_str, "SETSOCKOPT Failed");
            check_error();
        }

        /* verify setsockopt using getsockopt   */
        check_linger_opt(tc_sock, 1, 30);

        /* turn blocking off so accept will return an error if port not   */
        /* ready to accept                                                */
        arg = 1;   /* enable non-blocking mode */
        if (ioctlsocket(tc_sock, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
        {
            tm_puts("GROUP 5, TEST 3: ioctlsocket Failed");
        }

        /* fill up othersides window and que one packet   */
        /* must be in non-blocking for send not to hang   */
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
              17, SND, NUM_PKTS_PER_WINDOW, MAX_LEN);

        /* wait for the window size of data to be acked   */
        do_reg_wait_window_empty(tc_sock);

        /* que data in output window   */
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 
              49, SND, 1, MAX_LEN);

        /* close the socket   */
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }
        send_gt_sync(); /* let server know it can start reading data */

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 4: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    /*         client does close after sending all data                  */
    /*         NOTE: forces server to do read in CWAIT state             */
    test_num = 4;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_PKTS_PER_WINDOW, MAX_LEN);

        if (closesocket(tc_sock) < 0)   /* force server into CWAIT */
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* wait until server acks our FIN to ensure server is in CWAIT state   */
        while (socket_state(tc_sock) != TCP_S_FW2)
        {
            ks_sleep((word)(2 * ks_ticks_p_sec()));
        }

        sync_send_wait();           /* enable server to do rest of reads */

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 5: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with linger,zero timeout (no block,hard);   */
    /*            not all data has been segmentized                      */
    test_num = 5;

    if (run_this_test())
    {
        test_passed = TRUE;

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        /* signal the server the connect has completed so the server   */
        /* can close the socket; if client receives a FIN before       */
        /* connect is finished, connect will fail                      */
        sync_send_wait();

        /* send enough data to fill both remote sides input window and      */
        /* local output window                                              */
        /* NOTE: do it in 2 send calls to correspond to the 2 receive calls */
        /*       the server will do; this is done only for check_data to    */
        /*       work, otherwise, the second recv call the server does      */
        /*       would have to calculate what the first expected data byte  */
        /*       would be                                                   */
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_PKTS_PER_WINDOW-1, MAX_LEN);
#if (CFG_TCP_SEND_WAIT_ACK)
        /* turn blocking off so send will not block wait for data to be acked   */
        /* ready to accept                                                      */
        arg = 1;   /* enable non-blocking mode */
        if (ioctlsocket(tc_sock, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
        {
            form_str(display_str, "ioctlsocket Failed");
            check_error();
        }

        /* wait for output window to empty   */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif
#endif

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 14, SND, 
              NUM_PKTS_PER_WINDOW, MAX_LEN);

        /* close the socket   */
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* should not have started close since not all data has been sent;   */
        /* other side might have close so CWAIT is valid also                */
        if (!check_state2("CHECK 1: ", tc_sock, TCP_S_EST, TCP_S_CWAIT))
        {
            pport = sock_to_port(tc_sock);
            DEBUG_ERROR("first call to check_state2 failed: state = ",
                EBS_INT1, ((PTCPPORT)pport)->state, 0);
            test_passed = FALSE;
        }

        /* signal the server to read data most but not enough of the   */
        /* data to beable to start the close                           */
        sync_send_wait();

        /* should not have started close since not all data has been sent;   */
        /* other side might have close so CWAIT is valid also                */
        if (!check_state2("CHECK 2: ", tc_sock, TCP_S_EST, TCP_S_CWAIT))
        {
            pport = sock_to_port(tc_sock);
            DEBUG_ERROR("second call to check_state2 failed: state = ",
                EBS_INT1, ((PTCPPORT)pport)->state, 0);
            test_passed = FALSE;
        }

        /* signal the server to read the rest of the data so the close   */
        /* may start                                                     */
        sync_send_wait();

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(test_passed);
    }

    /* ---------------------------------------------------------------       */
    /* GROUP 5:                                                              */
    /* TEST 6: server binds to 1050;    recv                                 */
    /*         client connects to 1050; send                                 */
    /*         NOTE: forces connect to bind for client                       */
    /*         server closes with no linger (default-no block,graceful)      */
    /*         client closes with no linger (default-no block,graceful)      */
    /*         socket closed before server reads all the date (CLOSED state) */
    test_num = 6;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS, MAX_LEN);
    
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 5:                                                          */
    /* TEST 7: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         server closes with no linger (default-no block,graceful)  */
    /*         client closes with no linger (default-no block,graceful)  */
    /*         socket closed before server reads all the date            */
    /*         (not necessarily CLOSED state)                            */
    test_num = 7;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS, MAX_LEN);
    
        if (closesocket(tc_sock) < 0)
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        /* let client know server has started the close handshake   */
        sync_send_wait();

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* SELECT tests                                                      */

    group_num = 6;

    /* ---------------------------------------------------------------        */
    /* GROUP 6:                                                               */
    /* TEST 1: server binds to 1050;    recv                                  */
    /*         client connects to 1050; send                                  */
    /*         NOTE: forces connect to bind for client                        */
    /*         server: tests select for accept (sets master to nonblocking so */
    /*               accept will fail if select says connection available     */
    /*               before it is)                                            */
    test_num = 1;

    if (run_this_test())
    {
        /* dont start the server until the client is ready         */
        /* to avoid server timing out while client is finishing up */
        /* the GROUP 5 tests                                       */
        sync_send_wait();   

        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------            */
    /* GROUP 6:                                                                   */
    /* TEST 2: server binds to 1050;    recv                                      */
    /*         client connects to 1050; send                                      */
    /*         NOTE: forces connect to bind for client                            */
    /*         client: tests select for connect (sets to nonblocking so           */
    /*                 connect will return right away; then calls select to block */
    test_num = 2;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              DO_SELECT_CONNECT);
       
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 
              NUM_LOOPS, MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 6:                                                          */
    /* TEST 3: server binds to 1050;    recv                             */
    /*         client connects to 1050; send                             */
    /*         NOTE: forces connect to bind for client                   */
    /*         NOTE: tests getpeername                                   */
    test_num = 3;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

        check_getpeername(tc_sock, HIS_IP, 1050);
        
        tcp_s(tc_sock, (PSOCKADDR_IN)0, (PFINT)0, 17, SND, 1,
              MAX_LEN);
    
        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
#if (CFG_SELECT_TCP_EMPTY)
        do_reg_write_select(tc_sock);
#else
        do_reg_wait_window_empty(tc_sock);
#endif

        /* wait until server signals its receives are done; this is done   */
        /* to avoid client aborting connection before server has sent      */
        /* it all its updated window sizes                                 */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------     */
    /* GROUP 6:                                                            */
    /* TEST 4: server binds to 1050;    recv                               */
    /*         client connects to 1050; closes                             */
    /*         NOTE: forces connect to bind for client                     */
    /*         server: tests wake up when client closes (i.e. due to state */
    /*                 transition)                                         */
    test_num = 4;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, 
                              DO_SELECT_CONNECT);
       
        /* give the server a chance to start the read;                    */
        /* NOTE: this is not fool proof but it should work; if not up the */
        /*       delay time                                               */
        ks_sleep(ks_ticks_p_sec());

        if (closesocket(tc_sock))   /* force server into CWAIT */
        {
            DEBUG_ERROR("closesocket failed: errno = ", STR1,
                xn_geterror_string(xn_getlasterror()), 0);
        }

        wait_check_closed(FALSE);

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* SHUTDOWN tests (includes error tests for shutdown, send and recv) */

    group_num = 7;

    /* ---------------------------------------------------------------   */
    /* SEND/SENDTO and RCV/RCVFROM tests                                 */

    group_num = 8;

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 1: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         NOTE: forces connect to bind for client                   */
    /*         keepalive disabled, should never send keepalives          */
    test_num = 1;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        /* wait until server signals its done   */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 2: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         NOTE: forces connect to bind for client                   */
    /*         server:keepalive enabled, should send keepalives          */
    /*         client: should respond to keepalives                      */
    test_num = 2;

    if (run_this_test())
    {
        tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);
        
        /* wait until server signals its done   */
        sync_wait_send();   

        xn_abort(tc_sock, DONT_SEND_RESET);
        ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

        check_general();
    
        display_test_res(TRUE);
    }

    /* ---------------------------------------------------------------   */
    /* GROUP 8:                                                          */
    /* TEST 3: server binds to 1050;                                     */
    /*         client connects to 1050;                                  */
    /*         NOTE: forces connect to bind for client                   */
    /*         server:keepalive enabled, should send keepalives          */
    /*         client: will not respond to keepalives (since aborted)    */
    /* NOTE: RUNNING THIS TEST WILL EXIT THE PROGRAM                     */
    test_num = 3;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            tc_sock = tcp_udp_sbc(SOCK_STREAM, 0, NO_IP, 1050, HIS_IP, DO_NO_OPTIONS);

            xn_abort(tc_sock, DONT_SEND_RESET);
            ks_sleep((word)(TMEOUT_EXEC*ks_ticks_p_sec()));  /* wait for timeout to give back port */

            check_general();
        
            /* tell server exit so it can enable keepalives   */
            sync_send_wait();   
    
            display_test_res(TRUE);

            /* exit so otherside will not get response from keepalive msg   */
            tm_puts( "close interface and exit");
            close_interface();
            aos_exit();
        }
    }

    /* ---------------------------------------------------------------   */
    /* ERROR TESTS                                                       */

    group_num = 9;

    /* ---------------------------------------------------------------   */
    /* GROUP 9:                                                          */
    /* TEST 1:                                                           */
    /* NOTE: RUNNING THIS TEST WILL EXIT THE PROGRAM                     */
    test_num = 1;
    test_no = 0;

    if (run_this_test())
    {
        sync_if_end_test(run_timeout);

        if (run_timeout[0] == 'y')
        {
            for (;;)
            {
                test_no++;

                /* Allocate a socket   */
                if ( (tc_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0 )
                {
                    form_str(display_str, "Can\'t Allocate Socket");
                    check_error();
                    aos_exit();
                }
    
                /* let socket be reused if in TWAIT state and run out of sockets   */
                option = 1;     
                if ( setsockopt(tc_sock, SOL_SOCKET, SO_REUSESOCK, (PFCCHAR)&option, 
                                sizeof(int)) )
                {
                    tm_puts( "setsockopt failed - REUSESOCK");
                }

                /* ******                           */
                /* connect if port number passed in */
                sin.sin_family = AF_INET;
                set_sin_ip((PSOCKADDR_IN)&sin, HIS_IP);
                sin.sin_port = hs2net(7);
                if (connect(tc_sock, (PCSOCKADDR)&sin, sizeof(sin)) < 0)
                {
                    form_str(display_str, "Connect Failed");
                    check_error();
                    aos_exit();
                }

                tcp_buffer[0] = '\0';
                tc_ltoa(3000+test_no, tcp_buffer, 10);

                n_sent = send(tc_sock, (PFCCHAR)tcp_buffer, 
                              tc_strlen(tcp_buffer), 0);
                if (n_sent < 0)
                {
                    form_str(display_str, "Send Failed");
                    check_error();
                    aos_exit();
                }

                /* Wait for a response. Be flexible in case they are single stepping on   */
                /* the other side.                                                        */
                do_reg_read_select(tc_sock);
        
                /* Receive the echo   */
                n_received = recv(tc_sock, (PFCHAR)tcp_buffer, n_sent, 0);
        
                /* display it on the console   */
                tcp_buffer[n_received] = '\0';     /* make sure it's null term  */
                tcp_buffer[60] = '\0';
                tm_cputs( "Echoed: ");
                tm_puts( tcp_buffer);

                if (closesocket(tc_sock) < 0)
                {
                    DEBUG_ERROR("closesocket failed: errno = ", STR1,
                        xn_geterror_string(xn_getlasterror()), 0);
                }
            }
        }
    }


}

/* ********************************************************************   */
/* SOCKET OPTIONS TEST                                                    */
/* ********************************************************************   */
void do_tcpsockopt_test(void)                             /* __fn__ */
{
int sock_no;

    sock_no = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_no < 0)
    {
        tm_puts( "do_tcp_sockopt_test - socket failed");
    }

    tm_puts( "test TCP SO_IP_TTL");
    test_sockopt_int(sock_no, SO_IP_TTL, 29);

    if (closesocket(sock_no) < 0)
    {
        DEBUG_ERROR("closesocket failed: errno = ", STR1,
            xn_geterror_string(xn_getlasterror()), 0);
    }
}

#endif      /* DO_REG_TCP */

