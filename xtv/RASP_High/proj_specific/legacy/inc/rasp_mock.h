/******************************************************************************
 *
 * rasp_mock.h -- RASP High Level Component Mock header  file for CDI layer
 *
 * This file contains the RASP High Level Component Mock Header, which provides a mock of 
 * the (third-party) RASP Low Level Driver and higher layer software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/


void RaspMockInit(void);
int RaspMockOpen(const char *pathname, int flags);
int RaspMockClose(int desc);
int RaspMockPoll(void *fds, int nfds, int timeout);
int RaspMockIoctl0(int desc, int oper);
int RaspMockIoctl1(int desc, int oper, void * param);
int RaspMockIoctl1i(int desc, int oper, int param);
#if 0
int RaspMockMwInit(void);
int RaspMockGetDeviceOwnership(void);
int RaspMockReleaseDevice(void);
int RaspMockGetDeviceInfo(void);
#endif




