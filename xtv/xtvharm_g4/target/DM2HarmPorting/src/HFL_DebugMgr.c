/*"HFL_DebugMgr.c"*/
#include "HFL_DebugMgr.h"
#include "xhdebug.h"

#include<stdio.h>
#include<stdarg.h> 

/* adding a global that will be used to enable or disable debug output from debug manager*/
int is_DebugMgr_Print = 1; /* default is enable */

/* set state to 0 to disable output*/
void set_DebugMgr_Print(int state){
	is_DebugMgr_Print = state;
}

#define MSG_LEN (200)

void TRACE(int level, const char *format, ...){
/* This code is currently commented out, as we are not printing
	XUCHAR str[MSG_LEN];	
	va_list args;
	va_start(args, format);	
	vsnprintf(str,MSG_LEN,format,args);
	va_end(args);
	
	str[MSG_LEN-1]='\0';
	
	if(is_DebugMgr_Print != 0){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str);
	}
*/
}
void DM_Trace(char *level, const char *format, ...){
/* This code is currently commented out, as we are not printing

	XUCHAR str[MSG_LEN];	
	va_list args;
	va_start(args, format);	
	vsnprintf(str,MSG_LEN,format,args);
	va_end(args);
	
	str[MSG_LEN-1]='\0';
	
	if(is_DebugMgr_Print != 0){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str);
	}
*/
}

void  DEBUGMGR_COMPONENT_REGISTER(char* name){
	if(is_DebugMgr_Print != 0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DEBUGMGR_COMPONENT_REGISTER %s",name);
	}
}

void HFL_DEBUG_COMPONENT_REGISTER(char* name){
	if(is_DebugMgr_Print != 0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HFL_DEBUG_COMPONENT_REGISTER %s",name);
	}
}
