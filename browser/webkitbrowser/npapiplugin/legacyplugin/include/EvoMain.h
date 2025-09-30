#ifndef _EVOMAIN_H_
#define _EVOMAIN_H_

#include "npapi.h"
#ifdef __cplusplus
extern "C" {
#endif

NPError OSCALL NP_Initialize(NPNetscapeFuncs *browserFuncs
#ifdef XP_UNIX
                          , NPPluginFuncs *pluginFuncs
#endif
                          );
char* NP_GetMIMEDescription(void);
NPError NP_GetValue(NPP instance, NPPVariable variable, void* value);
void OSCALL NP_Shutdown(void);
NPError OSCALL NP_GetEntryPoints(NPPluginFuncs *pluginFuncs);
#ifdef __cplusplus
}
#endif

#endif // _EVOMAIN_H_
