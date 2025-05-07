/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_TEST_PRIVATE_COMMON_H_
#define CAPTRANS_TEST_PRIVATE_COMMON_H_

int CAPTRANS_TEST_ioctl_pvoid(int fd, int request, void* data);
int CAPTRANS_TEST_ioctl_puint8_t(int fd, int request, uint8_t* data);
int CAPTRANS_TEST_ioctl_uint32_t(int fd, int request, uint32_t data);
int CAPTRANS_TEST_open(const char* path, int flags, mode_t mode);
ssize_t CAPTRANS_TEST_read(int fd, void *buf, size_t nbyte);
ssize_t CAPTRANS_TEST_write(int fd, const void *buf, size_t nbyte);
int CAPTRANS_TEST_poll(struct pollfd *fds, nfds_t nfds, int timeout);
int CAPTRANS_TEST_close(int d);
int CAPTRANS_TEST_fcntl(int fd, int cmd);
int CAPTRANS_TEST_fcntl_int(int fd, int cmd, int val);

#define IOCTL_PV(fd, request, data) CAPTRANS_TEST_ioctl_pvoid((int)(fd), (int)(request), (void*)(data))
#define IOCTL_PUINT8_T(fd, request, data) CAPTRANS_TEST_ioctl_puint8_t((int)(fd), (int)(request), (uint8_t*)(data))
#define IOCTL_UINT32_T(fd, request, data) CAPTRANS_TEST_ioctl_uint32_t((int)(fd), (int)(request), (uint32_t)(data))
#define OPEN CAPTRANS_TEST_open
#define READ CAPTRANS_TEST_read
#define WRITE CAPTRANS_TEST_write
#define POLL CAPTRANS_TEST_poll
#define CLOSE CAPTRANS_TEST_close
#define FCNTL CAPTRANS_TEST_fcntl
#define FCNTL_INT CAPTRANS_TEST_fcntl_int


#define PRIVATE

#endif

