/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>

#include "mock_defs.h"

int     SC_open     (const char *pathname, int flags);
int     SC_close    (int fd);
off_t   SC_lseek    (int fildes, off_t offset, int whence);
ssize_t SC_read     (int fd, void *buf, size_t count);

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_file_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_file_action(void)
{
    uint32_t action = ACTION_PASS_THROUGH;

    if (f_call_to_fail != MOCK_PASS_THROUGH)
    {
        if (f_call_to_fail == 1U)
        {
            action = ACTION_FAIL;
        }
        else
        {
            action = ACTION_SUCCEED;
        }
        if (f_call_to_fail > 0U)
        {
            f_call_to_fail--;
        }
    }
    return action;
}

int SC_open(const char *pathname, int flags)
{
    int fd = -1;
    switch(SO_MOCK_file_action())
    {
    case ACTION_SUCCEED:
        fd = 0;
        break;
    case ACTION_FAIL:
        fd = -1;
        break;
    case ACTION_PASS_THROUGH:
        fd = open(pathname, flags);
        break;
    default:
        break;
    }
    return fd;
}

int SC_close(int fd)
{
    int rtn = -1;
    switch(SO_MOCK_file_action())
    {
    case ACTION_SUCCEED:
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = close(fd);
        break;
    default:
        break;
    }
    return rtn;
}

off_t SC_lseek(int fildes, off_t offset, int whence)
{
    off_t rtn = -1;
    switch(SO_MOCK_file_action())
    {
    case ACTION_SUCCEED:
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = lseek(fildes, offset, whence);
        break;
    default:
        break;
    }
    return rtn;
}

ssize_t SC_read(int fd, void *buf, size_t count)
{
    ssize_t rtn = -1;
    switch(SO_MOCK_file_action())
    {
    case ACTION_SUCCEED:
        rtn = (ssize_t)count;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = read(fd, buf, count);
        break;
    default:
        break;
    }
    return rtn;
}
