#if defined (XAPP_PROJECT_PVOD) && !defined (XAPP_PROJECT_XTV6)
#include "XRPC_client_xtv1_037.c"
#include "XRPC_client_opentvx.c"
#include "XRPC_client_deviceman.c"
#include "XRPC_client_rpc_utils.c"
#include "XRPC_client_xsignup.c"
#include "XRPC_client_xpush_types.c"
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"

#elif defined (XTVSER_CONFIG_PROJECT_SKY_PLUS) && !defined (XAPP_PROJECT_XTV6)

#include "XRPC_client_xtv1_037.c"
#include "XRPC_client_opentvx.c"
#include "XRPC_client_deviceman.c"
#include "XRPC_client_rpc_utils.c"
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV) && !defined (XTVSER_CONFIG_XTV_4_2)

#include "XRPC_client_xtv1_037.c"
#include "XRPC_client_xt_t048.c"
#include "XRPC_client_ApiDtv.c"
#include "XRPC_client_apisvm.c"
#include "XRPC_client_xquota.c"
#include "XRPC_client_xseg.c"
#include "XRPC_client_xsignup.c"
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV) && defined (XTVSER_CONFIG_XTV_4_2)
#include "XRPC_client_x37_gen.c"
#include "XRPC_client_xt_t048.c"
#include "XRPC_client_core_api.c"
#include "XRPC_client_rpc_utils.c"
//TODO: take those in once they needed (need to change xrpcgen)
//#include "XRPC_client_apisvm.c"
//#include "XRPC_client_xquota.c"
//#include "XRPC_client_xseg.c"
//#include "XRPC_client_xsignup.c"
//#include "XRPC_client_suppress.c"
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"

#elif defined (XAPP_PROJECT_XTV6)&& !defined (XAPP_PROJECT_XTV6_7)  
#define _CRT_SECURE_NO_DEPRECATE //AG@NDS: to disable deprecation

	#include "XRPC_client_x37_gen.c"
	#include "XRPC_client_opentvx.c"
	#include "XRPC_client_deviceman.c"
	#include "XRPC_client_rpc_utils.c"
	#include "XRPC_client_xsignup.c"

#if defined (XAPP_WITH_PDB)
	#include "XRPC_client_xtt_833.c"
	#include "XRPC_client_scripts_pdb.c"
	#include "XRPC_client_xapp_pdb.c"
#endif
	#include "XOBJECT_structs.c"
	#include "XOBJECT_basic.c"
	#include "xrpc_modules_main.c"
	#include "xrpc.c"

#elif defined (XTVSER_CONFIG_PROJECT_MOR) //XAPP_PROJECT_XTV6_1.0.7 for MOR
#define _CRT_SECURE_NO_DEPRECATE //AG@NDS: to disable deprecation
#include "XRPC_client_x37_utils.c"
#include "XRPC_client_x37_psched.c"
#include "XRPC_client_x37_deviceman.c"
#include "XRPC_client_x37_client.c"
#include "XRPC_client_x37_pvr.c"
#include "XRPC_client_x37_setup.c"
#include "XRPC_client_x37_rcm.c"
#include "XRPC_client_x37_ctlg.c"
#include "XRPC_client_xsignup.c"
#include "XRPC_client_enqutils.c"
//#include "XRPC_client_x37_init.c"
#ifdef x37_xdevman_module
#include "XRPC_client_x37_xdevman.c"
#endif
#ifdef x37_init_module
#include "XRPC_client_x37_init.c"
#endif
//#include "XRPC_client_opentvx.c"
//#include "XRPC_client_deviceman.c"
#include "XRPC_client_xt_t048.c"
#include "XRPC_client_xt_t448.c"
#include "XRPC_client_rpc_utils.c"
#include "XRPC_client_apisvm.c"
#include "XRPC_client_apisienq.c"
#include "XRPC_client_apirtc.c"
#include "XRPC_client_apidbm.c"
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"
#include "XRPC_client_X37_utils_high.c"


#else //other XAPP_PROJECT_XTV6_1.0.7 (No MOR)

#define _CRT_SECURE_NO_DEPRECATE //AG@NDS: to disable deprecation

#include "XRPC_client_x37_utils.c"
#include "XRPC_client_x37_psched.c"
#include "XRPC_client_x37_deviceman.c"
#include "XRPC_client_x37_client.c"
#include "XRPC_client_x37_pvr.c"
#include "XRPC_client_x37_setup.c"
#include "XRPC_client_x37_rcm.c"
#include "XRPC_client_x37_ctlg.c"
#include "XRPC_client_opentvx.c"
#include "XRPC_client_deviceman.c"
#include "XRPC_client_rpc_utils.c"
#ifdef x37_xdevman_module
#include "XRPC_client_x37_xdevman.c"
#endif
#ifdef x37_init_module
#include "XRPC_client_x37_init.c"
#endif
#if !defined (SKIT_XLOC_PARSER) 
#include "XRPC_client_xsignup.c"
#endif
#include "XOBJECT_structs.c"
#include "XOBJECT_basic.c"
#include "xrpc_modules_main.c"
#include "xrpc.c"


#endif

