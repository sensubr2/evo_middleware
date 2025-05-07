#ifndef __g_mhc_config__
#define __g_mhc_config__


SYSTEMCONFIG_LIST g_mhc_config[] = {
{"MHC_THREAD_NAME",(void*)"MHC_THREAD"},
{"MHC_THREAD_STACKSIZE",(void*)8192},
{"MHC_THREAD_PRIO",(void*)201},
{"MHC_MEM_POOL_NAME",(void*)"MHC_POOL"},
{"MHC_MEM_POOL_SIZE",(void*)32768},
{"MHC_MAX_CLIENT",(void*)5},
{"MHC_MAX_SESSION",(void*)10},
{"MHC_MAX_MODULE",(void*)20},
{"MHC_MAX_MODULE_NOTIFY_NODE",(void*)0},
{"MHC_MAX_MEDIA_CONNECTION",(void*)6},
{"MHC_MAX_SERVICE_PER_MEDIA_CONN",(void*)3},
{"MHC_MAX_ROOT_PER_SERVICE",(void*)3},
{"MHC_MAX_SESSION_SIZE",(void*)3072},
{"MHC_MODULE_PRIORITY",(void*)2},
{"NULL",0}
 };

#endif    /*_SYSTEMCONFIG_LIST_*/
