#ifndef __SYS_FOP_H__
#define __SYS_FOP_H__
#include "xtvfs_2_ara_api.h"
#include "ara_server.h"
#ifdef WIN32 
#include <winsock.h>
#endif



PUBFUNC XLONG SysOpen(client_request *creq, client_request *reply);
PUBFUNC XLONG SysClose(client_request *creq, client_request *reply);
PUBFUNC XLONG SysLseek(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetStat(client_request *creq, client_request *reply);
PUBFUNC XLONG SysRead(client_request *creq, client_request *reply, XCHAR *out_buff);
PUBFUNC XLONG SysWrite(client_request *creq, XCHAR *payload, XLONG len, client_request *sreply);
PUBFUNC XLONG SysRename(client_request *creq, client_request *reply);
PUBFUNC XLONG SysDelete(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetsize(client_request *creq, client_request *reply);
PUBFUNC XLONG SysFlush(client_request *creq, client_request *reply);
PUBFUNC XLONG SysIsDir(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetDirSize(client_request *creq, client_request *reply);
PUBFUNC XLONG SysRmDir(client_request *creq, client_request *reply);
PUBFUNC XLONG SysMkDir(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetCwd(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetFirst(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetNext(client_request *creq, client_request *reply);
PUBFUNC XLONG SysGetDone(client_request *creq, client_request *reply);
PUBFUNC XLONG ArasInit(void);
PUBFUNC void ConvertAraToXtvfsPath(_in_ const XSTRING araPath, _out_ XSTRING xtvfsPath);
PUBFUNC XLONG IsFileAllowed( struct sockaddr_in *serv_addr,XLONG IsStream);
PUBFUNC XLONG IsStreamingClient( struct sockaddr_in *serv_addr);
PUBFUNC XLONG AddClientInfo(struct sockaddr_in *serv_addr );
PUBFUNC XLONG DeleteClientInfo( struct sockaddr_in *serv_addr );
PUBFUNC XLONG IsStreamFileAllowed( struct sockaddr_in *serv_addr);
PUBFUNC XLONG AddFileInfo( struct sockaddr_in *serv_addr,XLONG fd,XLONG IsStreamFile,XCHAR *filePath);
PUBFUNC XLONG GetStreamFileInfo( struct sockaddr_in *serv_addr,XLONG fd,ARA_CALLBACK_PAYLOAD_STRUCT *pstPayload  );
PUBFUNC XLONG RemoveFileInfo( struct sockaddr_in *serv_addr,XLONG fd );
PUBFUNC void CloseSockFd( struct sockaddr_in *serv_addr );
PUBFUNC XLONG SetClientFds(fd_set *fds, XLONG cur_max);
PUBFUNC XLONG SetSockOptBool(XLONG fd, XLONG option, XLONG value);
PUBFUNC XLONG SrvOpen(void);
PUBFUNC XLONG SrvDoAccept(void);
PUBFUNC XLONG SrvDoSocketActivity(XLONG num_fds, fd_set *rfds, fd_set *wfds);
PUBFUNC XLONG SrvLoop(void);
PUBFUNC void StopSrv(void);
PUBFUNC XLONG FindClientIndex( struct sockaddr_in *serv_addr);

XLONG CheckIsStreamDir(XCHAR *path,XLONG *IsStreamDir);


#endif
