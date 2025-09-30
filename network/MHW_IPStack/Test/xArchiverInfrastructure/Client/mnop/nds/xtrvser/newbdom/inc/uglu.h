#ifndef NDC_MLCAPI_HPP
#define NDC_MLCAPI_HPP

#ifndef MLC_IN_NATIVE
#define MLC_IN_NATIVE
#endif

#include "mlc2opentvx.h"
#include "mlc2api.h"
/****************************************************************************
 * $Source: /users/stb/cvsroot/mlc2/macapi.h,v $
 * $Revision: 4 $
 * $Date: 6/22/03 4:42p $
 * $Author: Yreiss $
 *
 * System: Module Acquisition Controller - API
 */

/* Major structure change by Yair Mirsky

   - - - - - - - - - - - - - - - - - - -

   In NATIVE:

   The api functions mentioned here realy call WRAPPER functions
   that LOCK & UNLOCK a semaphore before entering the function.


   In OCODE:

   The api functions actually call the real functions without
   the wrapper.

   ----
   This is pulled off using the MlcApiWrapper.c for NATIVE
   that wraps the API functions, the real API functions
   will be called MLC_internal_XXXXX (for ex. MLC_internal_LoadModule).

   In OCODE, MlcApiWrapper.c will be more or less #ifdef'ed out,
   and an .h file will convert with #defines all the :
   MLC_internal_XXXX to MLC_XXXX, so the real function will
   actually be called.

*/


 /**************************************************************************
 * MLC typedefs
 * **************************************************************************/
#include "pdlcommon.h"

#ifndef MEMH_BIN_SETUP_STRUCT
#define MEMH_BIN_SETUP_STRUCT
typedef struct MEMH_Bin_Setup {
	unsigned short count;
	size_t size;
} MEMH_Bin_Setup;
#endif

#define MLC_LAST_VER     0xffffffff
/* *************************************************************************
 * MLC messages for the OpenTV message loop
 * **************************************************************************/
#ifndef MLC_MESSAGE_BASE
 #define MLC_MESSAGE_BASE 0
#endif
#define MLC_MODULE_READY     MLC_MESSAGE_BASE + 1
#define MLC_MODULE_FAILED    MLC_MESSAGE_BASE + 2
#define MLC_TRANSACT_START   MLC_MESSAGE_BASE + 3
#define MLC_NOTIFY_NEW       MLC_MESSAGE_BASE + 4
#define MLC_NOTIFY_DOWNLOAD  MLC_MESSAGE_BASE + 5
#define MLC_SWAPPED          MLC_MESSAGE_BASE + 6
#define MLC_SWAP_FAILED      MLC_MESSAGE_BASE + 7



/* un-comment this line in order to use the mlc_test application */

/*#define TST_DEB
*/

#ifdef TST_DEB
#define MSG_TYPE_MLC_MODULE_FREED       (MAC_MSG_BASE + 8)
#define MSG_TYPE_MLC_MODULE_MEM_FREED   (MAC_MSG_BASE + 9)
#define MSG_TYPE_MLC_MODULE_STOPPED     (MAC_MSG_BASE + 10)
#define MSG_TYPE_MLC_MODULE_REQUESTED   (MAC_MSG_BASE + 11)
#define MSG_TYPE_MLC_MODULE_2           (MAC_MSG_BASE + 12)
#endif

#define INFO_CALLBACK_MODULE  info.vfp[0]
#define MODULE_NAME_MAX_SIZE 16 /*  max size of module name */

/* *************************************************************************
 * Module types
 * **************************************************************************/
typedef enum {
	MLC_MODULE_TYPE_RAW = 1,
	MLC_MODULE_TYPE_RESOURCE,

	MLC_TYPE_INVALID
}Mlc_module_type;

/* *************************************************************************
 * Module refresh policies
 * **************************************************************************/
typedef enum {
	MLC_POLICY_NONE = 0,
	MLC_POLICY_IGNORE,
	MLC_POLICY_SWAP,
	MLC_POLICY_NOTIFY_NEW,
	MLC_POLICY_DOWNLOAD,
	MLC_POLICY_DIRECTDOWNLOAD,
	MLC_POLICY_COUNT
}Mlc_policy;

/**************************************************************************
 * MLC function return values - a function that returns an integer returns
 * one of the following values
 ***************************************************************************/

#define MLC_NO_ERROR               0
#define MLC_TRANSACTION_EXISTS    -2
#define MLC_LOAD_REQUEST_FAILED   -3
#define MLC_NO_SUCH_MODULE        -4
#define MLC_FREE_FAILED           -5
#define MLC_NO_SUCH_POLICY        -6
#define MLC_RESUBMIT_TRANSACTION  -7
#define MLC_RESUBMIT_MODULE		  -8
#define MLC_ERROR                 -1
#define MLC_FATAL_ERROR			  -9 /* a previous fatal error disabled MLC */
#define MLC_NOT_ENOUGH_MEMORY     -10		/* added by Y&Y */

/**************************************************************************
 * Module list types
 ***************************************************************************/
typedef enum {
	MOD_STATE_INACTIVE = 0,
	MOD_STATE_PENDING,
	MOD_STATE_TRANS_PENDING,
	MOD_STATE_LOADED,
	MOD_STATE_WAIT_FOR_STOP,
	MOD_STATE_FAILED_VER,
	MOD_STATE_FAILED_FATAL,
	MOD_STATE_ABORTED,
	MOD_STATE_TUNE_PENDING,
	MOD_STATE_WAIT_FOR_MSG,
	MOD_STATE_COUNT
}Mlc_mod_state;

typedef enum {
	MLC_TRANS_STATE_PENDING = 0,
	MLC_TRANS_STATE_LOADED,
	MLC_TRANS_STATE_FAILED_VER,
	MLC_TRANS_STATE_FAILED_FATAL,
	MLC_TRANS_STATE_ABORTED,
	MLC_TRANS_STATE_RESUBMITTED,
	MLC_TRANS_STATE_COUNT
}Mlc_trans_state;

/* the currently supported values for 'trans_mode' are:
 * MLC_MODULE_TRANS - indicates that 'module_list' contains a void pointer that MLC
 *                    will turn into a new transaction struct.
 * MLC_MODULE_LIST_PREFIX - indicates that 'module_list' contains prefix string.
 * MLC_MODULE_LIST_LIST - indicates that 'module_list' contains RTDemEntry pointers.
 */

typedef enum {
	MLC_MODULE_LIST_NAME = 0,
	MLC_MODULE_LIST_PREFIX,
	MLC_MODULE_LIST_DIR,
	MLC_MODULE_LIST_LIST,
	MLC_MODULE_LIST_MOD_INFO,
	MLC_MODULE_LIST_TRANS
} Mlc_trans_mode;

 /**************************************************************************
  * Module priorities
  ***************************************************************************/
typedef enum {
	MLC_MODULE_PRIORITY_DISCARD = 0,
	MLC_MODULE_PRIORITY_LOW,
	MLC_MODULE_PRIORITY_HOLD,
	MLC_MODULE_PRIORITY_KEEP,
	MLC_MODULE_PRIORITY_COUNT
  /*  Reserved 0x80 - 0xFF    */
}Mlc_priority;

typedef enum {
	MODULE_NOT_PRELOAD,
	MODULE_PRELOADED,
	MODULE_AUTOLOADED
}Mod_preload_state;



typedef struct _ugluModNode ugluModNode;
typedef ugluModNode *Loaded_module;
/**************************************************************************
 *  callback function - first arg. is pointer to callback data (its a parameter
 *  given in MLC_loadModule function)
 *  second argument is a pointer to the loaded module. access to this data is
 *  done by the convenience functions below (like MLC_getModuleData())
 * ***************************************************************************/
typedef int (MLC_callback_func)(void *cb_data, void *loaded);

/* *************************************************************************
 * MLC API
 * **************************************************************************/

void uglu_init(void);

void MLC_init(int reserved,MEMH_Bin_Setup *binsetup);

int MLC_loadModule(mlc2_context_handle ctx, char *name,MLC_callback_func *cbfunc,void *cb_data,
		Mlc_priority priority);
int MLC_loadModuleEx(mlc2_context_handle ctx,char *name,ULONG ver,ULONG size,MLC_callback_func *cbfunc,
		void *cb,Mlc_priority priority);


/**************************************************************************
 * MLC convenience functions.
 *
 * Purpose: These functions set and extract information from the RTDemEntry struct
 *          that is passed as argument in the MLC callbacks (or inside
 *          o_message structs).
 *
 * Note:    in MLC_ the "name" variable is an in-out
 *          variable. The application should manage its memory.
 **************************************************************************/
int MLC_isLastVersionLoaded(char *name);
void MLC_getModuleName(Loaded_module module, char *name);
void MLC_updateModuleVersion(char *name);
void *MLC_getModuleEntry(char *name);
void *MLC_setModuleEntry(char *name);
/* should be called by the client before trying to use a module with any priority level
 * below the maximum one. returns NULL if the module was deleted  */
void *MLC_getModuleData(Loaded_module module);
MLC_callback_func *MLC_getModuleOwner(char *mod_name);
void *MLC_getModuleCallbackData(char *mod_name);
Loaded_module MLC_getModLastVer(char *mod_name);
ULONG MLC_getModuleSize(Loaded_module module);
ULONG MLC_getModuleVersion(Loaded_module module);
Mlc_mod_state MLC_getModuleState(Loaded_module module);
/* int MLC_getModulePreloadState(char *name, Mod_preload_state *preload_state); */
int MLC_getLastVerState(char *mod_name, Mlc_mod_state *st);
Mlc_policy MLC_getModulePolicy(char *mod_name);
Mlc_priority MLC_getModulePriority(Loaded_module module);
o_module_load_info *MLC_getModuleLoadInfo(Loaded_module module);
Mlc_module_type MLC_getModuleType(Loaded_module module);
int MLC_releaseModule(char *name, char *moddata, Mlc_priority priority/*,MLC_callback_func *cbfunc, void *cb_data*/);
int MLC_setModulePriority(Loaded_module module, Mlc_priority priority);
int MLC_setModulePolicy(char *mod_name, Mlc_policy policy);
int MLC_setModulePolicyWC(char *mod_name, Mlc_policy policy);
int MLC_setMaxModuleSize(char *mod_name, ULONG size);
Loaded_module MLC_bufferModule(Loaded_module module);

/*	types to be defined, may include wild card	*/
#define MLCEVENT_NEWVERSION 1
void MLC_addListener(mlc2_context_handle ctx, char *name,int type,MLC_callback_func *cbfunc,void *cbdata);
void MLC_removeListener(mlc2_context_handle ctx, char *name,int type);
void MLC_cancelOwnerModuleRequests(void *owner/*,MLC_callback_func *cbfunc, void *cb_data*/); // @@@
void MLC_removeOwnerReceivedRequests(void *owner);


void MLC_panicButton(void );
/* The following functions are only activated in debug builds */
void mlc_printAllModules(void);
void mlc_DEMDump(void);
void mlc_OTVDirDump(void);
void memh_print_bins(void);
void mlc_listRequestedModules(void);
void mlc_listPendingModules(void);
/* end only debug builds */
/**************************************************************************
 * MLC transaction functions.
 * Purpose: These functions handle transaction
 **************************************************************************/
void *MLC_newTransaction(int mod_count);
int MLC_loadMultipleModules(mlc2_context_handle ctx, int modcount,void *module_list,Mlc_trans_mode mode,
			 MLC_callback_func *cbfunc,void *cb_data,Mlc_priority priority);
int MLC_SetTransModule(mlc2_context_handle ctx, char *name,ULONG size,o_module_version ver,void *trans,int trans_idx);
int MLC_freeTransaction(void *transptr,int cancel/*,MLC_callback_func *cbfunc,void *cbdata*/);

/* A client can extract info about the transaction as well as specific modules */
UBYTE MLC_getTransactionSize(void *transptr);
Mlc_trans_state MLC_getTransState(void *transptr);
Loaded_module MLC_getTransactionModule(void *transptr,UBYTE index);
void MLC_cancelTransaction(void *trans);
void MLC_cancelAllModuleRequests(int wait_for_msg);

int MLC_isDemLoaded(void);

#ifdef MLC_IN_NATIVE
int MLC_acqSem(void);
int MLC_relSem(void);
#else
#define MLC_acqSem()
#define	MLC_relSem()
#endif

/*
**
** Special prototypes for MLC -> without semaphores
**
*/
mlc2_status mlc2_prepareClose_after_sem(mlc2_context_handle context, void *pUserData );
mlc2_status mlc2_open_after_sem(char* sourceLocator,
					  mlc2_memory_handle memHandle,
					  mlc2_callback client,
					  void* pUserData,
					  mlc2_context_handle* outContext);
mlc2_status mlc2_close_after_sem(mlc2_context_handle context);

#endif
