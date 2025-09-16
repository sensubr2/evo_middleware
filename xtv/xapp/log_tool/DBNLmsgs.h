#ifndef __DBNLog_H_
#define __DBNLog_H_

//#define AsDll

#ifdef AsDll 
#define DllImport    __declspec( dllimport )
#define DllExport    __declspec( dllexport )
#else
#define DllImport    
#define DllExport    
#endif

#ifdef __cplusplus
extern "C"
{
#endif

DllExport  int __cdecl close_DBNLog();
DllExport  int __cdecl send_DBNLog(char LogLevel, char Group, char *buffer);
DllExport  int __cdecl init_DBNLog(char current_log_level) ;



// Log messages severety levels	
#define DBNLOG_ERR0		0
#define DBNLOG_ERR1		1
#define DBNLOG_ERR2		2
#define DBNLOG_ERR3		3

#define DBNLOG_WARN0		4
#define DBNLOG_WARN1		5
#define DBNLOG_WARN2		6
#define DBNLOG_WARN3		7

#define DBNLOG_TRACE0		8
#define DBNLOG_TRACE1		9
#define DBNLOG_TRACE2		10
#define DBNLOG_TRACE3		11
#define DBNLOG_TRACE4		12
#define DBNLOG_TRACE5		13
#define DBNLOG_TRACE6		14
#define DBNLOG_TRACE7		15

#define DBNLOG_MAX_LEVEL 15


#define SEND_DBNLog
#ifdef SEND_DBNLog

#define INIT_DBNLog_MESSAGES(l)				init_DBNLog(l)
#define SEND_DBNLog_MESSAGES(l,g,msg)		send_DBNLog(l,g,msg)
#define END_DBNLog_MESSAGES()				close_DBNLog()
//DllExport void __cdecl SEND_DBNLog_MsgARGS(char LogLevel, char Group, LPCTSTR lpszFormat, ...);
DllExport void __cdecl SEND_DBNLog_MsgARGS(char LogLevel, char Group, char* buf);

#else

#define INIT_DBNLog_MESSAGES(l)			(0)
#define SEND_DBNLog_MESSAGES(l,g,msg)		(0)	
#define END_DBNLog_MESSAGES()			(0)	

inline void __cdecl SEND_DBNLog_MsgARGS(char LogLevel, char Group, LPCTSTR lpszFormat, ...) {}

#endif 

#ifdef __cplusplus
}
#endif


#endif //__DBNLog_H_
