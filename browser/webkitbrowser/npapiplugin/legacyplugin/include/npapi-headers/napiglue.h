#ifndef _NAPIGLUE_H_
#define _NAPIGLUE_H_

#include <npapi.h>
#include <npfunctions.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    char *name;
    NPError (*initialize)(NPNetscapeFuncs*, NPPluginFuncs*);
    void (*shutdown)(void);
    char* (*getdescription)(void);
    NPError (*getValue)(NPP instance, NPPVariable variable, void *ret_value);
} MHAP_NAPIGLUE_plugins_t;

void napiglue_registerPlugins(MHAP_NAPIGLUE_plugins_t *table, unsigned int nbPlugins);

#ifdef __cplusplus
}
#endif
#endif /* _NAPIGLUE_H_ */
