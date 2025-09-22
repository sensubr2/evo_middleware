/* HFL_DebugMgr.h Stub */
/* Alexander Kruman */
#ifndef HFL_DEBUG_MANAGER_H
#define HFL_DEBUG_MANAGER_H

#define HFL_ERROR 1
#define HFL_TRACE1 2

#define HFL_DEBUG_SET_FUNCTION(name)      char HFL_DebugMgr_FuncName[]= name;
#define HFL_TRACE2  0 /*fast shutup*/
#define HFL_WARNING 0 /*fast shutup*/

#include "xdebug.h"
#define HFL_DEBUGMGR_ASSERT(x) XDEBUG_ASSERT((x))

void  DEBUGMGR_COMPONENT_REGISTER(char* name);

void TRACE(int level, const char *format, ...);
void DM_Trace(char *level, const char *format, ...);
void HFL_DEBUG_COMPONENT_REGISTER(char* name);

/* set state to 0 to disable output*/
void set_DebugMgr_Print(int state);

#endif /* HFL_DEBUG_MANAGER_H */
