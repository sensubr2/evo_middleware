/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    httpc
*  File Name           :    secsock.h
*  Author              :    R.Mckee
*  Originated          :
*
*  Description         :    header file 
*                           function prototypes for secure socket interface
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   MCKEER  $$Date:   Mar 07 2003 15:56:50  $
*
******************************************************************************/
#ifdef HTTPC_USED

#define SecFD_ZERO    FD_ZERO

void SecFD_SET(int *sec_sock_ref, PFDSET pFdSocks);
int *SecSocket(int family,int type,int protocol);
int SecConnect(int *sec_sock_ref, PCSOCKADDR target_addr, int addrlen);
int SecSetSockOpt(int *sec_sock_ref, int level, int opt_name, PFCCHAR opt_value, int opt_value_len);
int SecGetSockOpt(int *sec_sock_ref, int level, int opt_name, PFCCHAR opt_value, int *opt_value_len);
int SecIoctlSocket(int *sec_sock_ref, LONG cmd, ULONG *arg);
int SecSelect(int fd, PFDSET f_read, PFDSET f_write, PFDSET fexception, PCTIMEVAL timeout);
int SecSend(int *sec_sock_ref, PFCCHAR p_data,int data_size, int flags);
int SecRecv(int *sec_sock_ref, PFCHAR buffer,int len,int flags);
int SecCloseSocket(int *sec_sock_ref);
int SecGetLastError(void);
int SecGetSockNum(int *sec_sock_ref);
UBYTE SecGetMaxSocketSessions(void);

#endif /* HTTPC_USED */

