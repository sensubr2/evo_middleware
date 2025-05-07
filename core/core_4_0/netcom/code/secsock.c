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
 *  File Name           :    secsock.c
 *  Author              :    R.Mckee
 *  Originated          :
 *
 *  Description         :    Interface for secure IP transaction.
 *
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  Issue    Author   Date     Time     Comment
 *
 *  $Revision:   1.2  $$Author:   HOLDEND  $$Date:   Feb 12 2004 11:05:30  $
 *
 ******************************************************************************/
#ifdef HTTPC_USED

#include "type.h"
#include "socket.h"
#include "nss.h"
#include "secsock.h"



/****************************************************************************
 *
 *  Function Name : SecSocket
 *  Description   : Create a secured socket  
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : family  - address format
 *                  type    - socket type (ie. SOCK_STREAM - tcp 
 *                                         or  SOCK_DGRAM  - udp)
 *                  protocol- protocol used ( for SOCK_RAW only )
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       : sec_sock_ref 
 *    
 ******************************************************************************/
int *SecSocket(int family, int type, int protocol)
{
    NSS_SOCKET sec_sock_ref;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    sec_sock_ref = NSS_Socket(family, type, protocol);
#else /* if new NSS interface defined */
    sec_sock_ref = NSS_socket(family, type, protocol);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 
    return ((int *) sec_sock_ref);

}

/****************************************************************************
 *
 *  Function Name : SecConnect
 *  Description   : make a secured socket connection 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  target_addr  - address of target server to connect to
 *                  addrlen      - length of target_addr
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       :  0 - successful connection made  
 *                  -1 - error encountered
 *    
 ******************************************************************************/
int SecConnect(int *  sec_sock_ref, PCSOCKADDR target_addr, int addrlen)
{
    int ret_val = -1;

#ifdef NSS_LIB_API

#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_Connect((NSS_SOCKET)sec_sock_ref, target_addr, addrlen);
    /* Non-blocking socket will give E_INPROGRESS error */
    /* If no connection, there are several errors we could get */
    if ( (ret_val == INVALID_SOCKET) && (NSS_XnGetLastError() == E_INPROGRESS) )
    { 
        ret_val = 0;
    }
#else /* if new NSS interface defined */
    ret_val = NSS_connect((NSS_SOCKET) sec_sock_ref, target_addr, addrlen);
    /* Non-blocking socket will give E_INPROGRESS error */
    /* If no connection, there are several errors we could get */
    if ( (ret_val == INVALID_SOCKET) && (NSS_xn_getlasterror() == E_INPROGRESS) )
    { 
        ret_val = 0;
    }
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif
    return(ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecSetSockOpt
 *  Description   : set socket option 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  cmd     - command to be performed ( FIONBIO, FIONREA, or FIONWRITE)
 *                  arg     - enable or disable non-blocking mode when cmd is FIONBIO
 * 
 *  Output Params : arg     - contains number of bytes available to read if cmd is FIONREA
 *                          - contains number of bytes available to write if cmd is FIONWRITE
 *          
 *  Changes       : 
 *  Returns       :  0      - successful  
 *                  -1      - error encountered
 *    
 ******************************************************************************/
int SecSetSockOpt(int *  sec_sock_ref, int level, int opt_name, PFCCHAR opt_value, int opt_value_len)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_SetSockOpt(((NSS_SOCKET) sec_sock_ref), level, opt_name, opt_value, opt_value_len);
#else /* if new NSS interface defined */
    ret_val = NSS_setsockopt(((NSS_SOCKET) sec_sock_ref), level, opt_name, opt_value, opt_value_len);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 
    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecGetSockOpt
 *  Description   : get socket option 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  cmd     - command to be performed ( FIONBIO, FIONREA, or FIONWRITE)
 *                  arg     - enable or disable non-blocking mode when cmd is FIONBIO
 * 
 *  Output Params : arg     - contains number of bytes available to read if cmd is FIONREA
 *                          - contains number of bytes available to write if cmd is FIONWRITE
 *          
 *  Changes       : 
 *  Returns       :  0      - successful  
 *                  -1      - error encountered
 *    
 ******************************************************************************/
int SecGetSockOpt(int *  sec_sock_ref, int level, int opt_name, PFCCHAR opt_value, int *opt_value_len)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_GetSockOpt ((NSS_SOCKET) sec_sock_ref , level , opt_name , (char *) opt_value , opt_value_len);
#else /* if new NSS interface defined */
    ret_val = NSS_getsockopt(((NSS_SOCKET) sec_sock_ref), level, opt_name, opt_value, opt_value_len);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 
    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecIoctlSocket
 *  Description   : Get a socket option 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  cmd     - command to be performed ( FIONBIO, FIONREA, or FIONWRITE)
 *                  arg     - enable or disable non-blocking mode when cmd is FIONBIO
 * 
 *  Output Params : arg     - contains number of bytes available to read if cmd is FIONREA
 *                          - contains number of bytes available to write if cmd is FIONWRITE
 *          
 *  Changes       : 
 *  Returns       :  0      - successful  
 *                  -1      - error encountered
 *    
 ******************************************************************************/
int SecIoctlSocket(int *  sec_sock_ref, LONG cmd, ULONG *arg)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_IoctlSocket(((NSS_SOCKET) sec_sock_ref), cmd, arg);
#else /* if new NSS interface defined */
    ret_val = NSS_ioctlsocket(((NSS_SOCKET) sec_sock_ref), cmd, arg);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 
    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecSelect
 *  Description   : determine a socket state over a secure layer 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : fd - number of sockets in all the lists (NI)
 *                  fread  - list of sockets to be checkd if ready for reading
 *                  fwrite - list of sockets to be checkd if ready for writing
 *                  fexception - list of sockets to be checkd for error status (NI)
 *                  timeout - block waiting duration for a socket to meet criteria
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       :  0 - successful  
 *                  -1 - error encountered
 *    
 ******************************************************************************/
int SecSelect(int fd, PFDSET fread, PFDSET fwrite, PFDSET fexception, PCTIMEVAL timeout)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_Select(fd, fread, fwrite, fexception, timeout);
#else /* if new NSS interface defined */
    ret_val = NSS_select(fd, fread, fwrite, fexception, timeout);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif

    return (ret_val);

}

/****************************************************************************
 *
 *  Function Name : SecSend
 *  Description   : send data over secure layer 
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  p_data - buffer holding data bytes to be sent
 *                  data_size    - number of byte to be sent
 *                  flags - control flags
 * 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       :  0 - successful  
 *                  -1 - error encountered
 *    
 ******************************************************************************/
int SecSend(int *  sec_sock_ref, PFCCHAR p_data, int data_size, int flags )
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_Send((NSS_SOCKET) sec_sock_ref, p_data, data_size, flags);
#else /* if new NSS interface defined */
    ret_val = NSS_send((NSS_SOCKET) sec_sock_ref, p_data, data_size, flags);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 

    return (ret_val);

}

/****************************************************************************
 *
 *  Function Name : SecRecv
 *  Description   : recv data over secure layer - data return should be decrypted
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                  buffer - buffer to hold returned data byte
 *                  len    - number of byte to read
 *                  flags - control flags
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       :  0 - successful  
 *                  -1 - error encountered
 *    
 ******************************************************************************/
int SecRecv(int *  sec_sock_ref, PFCHAR buffer, int len, int flags )
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_Recv((NSS_SOCKET) sec_sock_ref, buffer, len, flags);
#else /* if new NSS interface defined */
    ret_val = NSS_recv((NSS_SOCKET) sec_sock_ref, buffer, len, flags);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 

    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecClosesocket
 *  Description   : close a secured socket  
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       :  0       - for successful socket closure
 *                  -1       - error encountered
 *    
 ******************************************************************************/
int SecCloseSocket(int *  sec_sock_ref)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = NSS_CloseSocket((NSS_SOCKET) sec_sock_ref);
#else /* if new NSS interface defined */
    ret_val = NSS_closesocket((NSS_SOCKET) sec_sock_ref);
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 

    return (ret_val);
}
/****************************************************************************
 *
 *  Function Name : SecGetLastError
 *  Description   : Get last error code  
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : nil
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       : error code
 *    
 ******************************************************************************/
int SecGetLastError(void)
{
    int ret_val;

#ifdef NSS_LIB_API
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    ret_val = (int) NSS_XnGetLastError();
#else /* if new NSS interface defined */
    ret_val = (int) NSS_xn_getlasterror();
#endif /* if new NSS interface defined */
#else
    /* to be filled in when other secure layer is known */
#endif 

    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : SecFD_SET
 *  Description   :   
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 *                : pFdSocks -                        
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       : nil               
 *    
 ******************************************************************************/

void SecFD_SET(int *  sec_sock_ref, PFDSET pFdSocks)
{
#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */
    NSS_FdSet((NSS_SOCKET) sec_sock_ref, pFdSocks);
#else /* if new NSS interface defined */
    NSS_FD_SET(((NSS_SOCKET) sec_sock_ref), pFdSocks);
#endif /* if new NSS interface defined */
}

#ifdef NSS_NEW_INTERFACE /* iOFS not used */
/****************************************************************************
 *
 *  Function Name : SecGetSockNum
 *  Description   : Returns the secure socket number  
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : sec_sock_ref - secure socket reference
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       : socket number
 *    
 ******************************************************************************/
int SecGetSockNum(int *sec_sock_ref)
{
    int ret_val;

#ifdef NSS_LIB_API
    ret_val = ((NSS_SOCKET) sec_sock_ref)->s;
#else
    /* to be filled in when other secure layer is known */
#endif 

    return (ret_val);
}

#endif /*end of NSS_NEW_INTERFACE.  iOFS not used */

/****************************************************************************
 *
 *  Function Name : SecGetMaxSocketSessions
 *  Description   : Returns the maximum number of secure socket sessions
 *                  allowed.
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : nil
 * 
 *  Output Params : nil
 *          
 *  Changes       : 
 *  Returns       : max number of secure socket sessions
 *    
 ******************************************************************************/
UBYTE SecGetMaxSocketSessions(void)
{
    /* return (CFG_NSS_Max_Sockets); */
    /* As the NSS layer no longer defines this variable we now return 1 directly. 
       this value was always 1 previously to change this the NSS layer will need to supply this value.*/

#ifndef NSS_NEW_INTERFACE /* iOFS not used */       
    return (1);
#else /* iOFS not used */   
    return (CFG_NSS_Max_Sockets);
#endif /* iOFS not used */   

}


#endif /* HTTPC_USED */
