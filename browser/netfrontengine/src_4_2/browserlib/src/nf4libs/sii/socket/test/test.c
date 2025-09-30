/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifdef SII_CONFIG_WIN32

#include <windows.h>
#include <sii/unittest.h>
#include <sii/socket.h>
#include <sii/networkpeer.h>

struct Test0001SocketState_ {
    sii_bool fReady;
    sii_int fEventReady;
    sii_int fEventRequested;
};
typedef struct Test0001SocketState_ Test0001SocketState;

void
test_0001_socket_ready(FTCPSocket self, sii_int in_event_type, sii_int in_ret, sii_opaque in_userdata)
{
    Test0001SocketState *sock_state = (Test0001SocketState *)in_userdata;

    if (in_event_type == FSocket_EVENT_DISCONNECT) {
        sock_state->fReady = sii_true;
        return;
    }

    SII_UT_ASSERT(sock_state->fEventRequested & in_event_type);
    sock_state->fEventRequested &= ~in_event_type;

    SII_UT_ASSERT(in_ret == SII_E_OK);

    if (in_ret == SII_E_OK) {
        SII_ASSERT(!sock_state->fReady);
        sock_state->fReady = sii_true;
        sock_state->fEventReady = in_event_type;
    } else {
        PostQuitMessage(0);
    }
}

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    HINSTANCE hinstance;
    WNDCLASSEX wndclass;
    HWND hwnd;
    MSG msg;
    sii_bool ok;
    sii_int result;
    FTCPSocket sock;
    Test0001SocketState sock_state = {0};
    sii_ip_addr addr = {0};
    sii_char *req = SII_T("GET /\r\n");
    static sii_int nwrite = 7;
    sii_int nwritten;
    sii_char resp[100];
    sii_int nread;

    sii_peer_network_initialize();
    sii_package_all_initialize();

    result = FTCPSocket_Open(SII_IP_ADDR_TYPE_V4, test_0001_socket_ready, (sii_opaque)&sock_state, &sock);
    SII_UT_ASSERT(result == SII_E_OK);

    /* Retrieve http://adam.access.co.jp/ */
    addr.fType = SII_IP_ADDR_TYPE_V4;
    addr.fAddr[0] = 157;
    addr.fAddr[1] = 78;
    addr.fAddr[2] = 56;
    addr.fAddr[3] = 128;
    result = FTCPSocket_Connect(sock, &addr, 80);
    SII_UT_ASSERT(result == SII_E_OK || result == SII_E_IOSLEEP);
    switch(result) {
    case SII_E_OK:
        sock_state.fReady = sii_true;
        sock_state.fEventReady = FSocket_EVENT_CONNECT;
        break;
    case SII_E_IOSLEEP:
        sock_state.fEventRequested = FSocket_EVENT_CONNECT;
        break;
    default:
        goto close_sock;
    }
    for (;;) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                break;
            } else {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        if (sock_state.fReady) {
            sock_state.fReady = sii_false;

            switch (sock_state.fEventReady) {
            case FSocket_EVENT_CONNECT:
            case FSocket_EVENT_WRITE:
                result = FTCPSocket_Write(sock, req, nwrite, &nwritten);
                SII_UT_ASSERT(result == SII_E_OK || result == SII_E_IOSLEEP);
                switch(result) {
                case SII_E_OK:
                    nwrite -= nwritten;
                    if (nwrite > 0) {
                        req += nwritten;
                        sock_state.fReady = sii_true;
                        sock_state.fEventReady = FSocket_EVENT_WRITE;
                    } else {
                        sock_state.fReady = sii_true;
                        sock_state.fEventReady = FSocket_EVENT_READ;
                    }
                    break;
                case SII_E_IOSLEEP:
                    sock_state.fEventRequested = FSocket_EVENT_WRITE;
                    break;
                default:
                    PostQuitMessage(0);
                }
                break;
            case FSocket_EVENT_READ:
                result = FTCPSocket_Read(sock, resp, 100, &nread);
                SII_UT_ASSERT(result == SII_E_OK || result == SII_E_IOSLEEP);
                switch(result) {
                case SII_E_OK:
                    if (nread > 0) {
                        sock_state.fReady = sii_true;
                        sock_state.fEventReady = FSocket_EVENT_READ;
                    } else if (nread == 0) {
                        PostQuitMessage(0);
                    } else {
                        SII_UT_ASSERT(sii_false);
                    }
                    break;
                case SII_E_IOSLEEP:
                    sock_state.fEventRequested = FSocket_EVENT_READ;
                    break;
                default:
                    PostQuitMessage(0);
                }
                break;
            default:
                SII_UT_ASSERT(sii_false);
                break;
            }
        }
    }

close_sock:
    FTCPSocket_Close(sock);
    sii_package_all_finalize();
    sii_peer_network_finalize();
}

#endif /* SII_CONFIG_WIN32 */
