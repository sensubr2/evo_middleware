#include "coresock.h"
#include "nss.h"

#ifndef NSS_NEW_INTERFACE

NSS_LIB_API NSS_SOCKET NSS_Socket (int family, int type, int protocol)
{
    return 0;
}

NSS_LIB_API int NSS_Connect     (NSS_SOCKET sec_s, PCSOCKADDR sockaddr, int namelen)
{
    return -1;
}
NSS_LIB_API int NSS_Recv        (NSS_SOCKET sec_s, PFCHAR buf, int len, int flags)
{
    return -1;
}

NSS_LIB_API int NSS_Send        (NSS_SOCKET sec_s, PFCCHAR buffer, int bufflen, int flags)
{
    return -1;
}

NSS_LIB_API int NSS_CloseSocket (NSS_SOCKET sec_s)
{
    return -1;
}


NSS_LIB_API int NSS_Select (int fd, PFDSET fread, PFDSET fwrite,
                                    PFDSET fexception, PCTIMEVAL timeout)
{
    return 0;
}




NSS_LIB_API int NSS_IoctlSocket (NSS_SOCKET sec_s, long cmd, unsigned long *arg)
{
    return -1;
}

NSS_LIB_API int NSS_SetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   const char *option_value, int option_len)
{
    return -1;
}

NSS_LIB_API int NSS_GetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   char *option_value, int *option_len)
{
    return -1;
}
/* Return a 32 bytes error code */
NSS_LIB_API unsigned long NSS_XnGetLastError(void)
{
  return (0);
}
NSS_LIB_API int NSS_FdSet     (NSS_SOCKET sec_s, PFDSET set)
{
  return (0);

}

#else

NSS_LIB_API NSS_SOCKET NSS_socket (int family, int type, int protocol)
{
  return (0);
}

NSS_LIB_API int NSS_recv        (NSS_SOCKET s, PFCHAR buf, int len, int flags)
{
  return (-1);
}

NSS_LIB_API int NSS_connect     (NSS_SOCKET s, PCSOCKADDR sockaddr, int namelen)
{
  return (-1);
}

NSS_LIB_API int NSS_send        (NSS_SOCKET s, PFCCHAR buffer, int bufflen, int flags)
{
  return (-1);
}

NSS_LIB_API int NSS_closesocket (NSS_SOCKET s)
{
  return (-1);
}


NSS_LIB_API int NSS_select (int fd, PFDSET fread, PFDSET fwrite,
                            PFDSET fexception, PCTIMEVAL timeout)
{
  return (0);
}

/* Return a 32 bytes error code */
NSS_LIB_API unsigned long NSS_xn_getlasterror (void)
{
  return (0);
}

#endif

NSS_LIB_API int NSS_SetSecurityMode (unsigned char *security_blob)
{
  return (0);
}


