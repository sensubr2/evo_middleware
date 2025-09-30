/*
	widgetmgr_lib_peer.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef WIDGETMGR_LIB_PEER_H
#define WIDGETMGR_LIB_PEER_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

typedef slim_opaque TAppHandle;
typedef slim_opaque TMutexHandle;

enum {
	WM_APP_HANDLE_TYPE_MYSELF = 0,
	WM_APP_HANDLE_TYPE_PLAYER,
	WM_APP_HANDLE_TYPE_DAEMON,
	WM_APP_HANDLE_TYPE_MANAGER,
	WM_APP_HANDLE_TYPES
};

struct TWMLibInitConfig_ {
	slim_char *fRootDir;
	slim_char *fSystemRootDir;
};
typedef struct TWMLibInitConfig_ TWMLibInitConfig;

/* SharedMemory Peer */
/* These is used only if Daemon does not use Sharing SLIM Heap */
slim_int wmlibCreateSharedMemoryPeer(slim_char *in_Key, slim_int in_size, slim_int in_flag);
void wmlibDisposeSharedMemoryPeer(slim_int in_mem_id);
slim_opaque wmlibAttachSharedMemoryPeer(slim_int in_mem_id);
void wmlibDetachSharedMemoryPeer(slim_int in_mem_id);

/* Mutex Peer */
/* If system does not use Multi-Thread, it does not need to implement these peer */
slim_int wmlibCreateMutexPeer(slim_char *in_mutex, TMutexHandle* out_handle);
void wmlibMutexLockPeer(TMutexHandle in_handle);
void wmlibMutexUnlockPeer(TMutexHandle in_handle);
void wmlibDisposeMutexPeer(TMutexHandle in_handle);

/* Event Peer */
slim_int wmlibDaemonStartPeer(slim_opaque in_app_data);
slim_int wmlibPostEventPeer(slim_opaque in_app_data, TAppHandle in_target, slim_byte *in_data, slim_int in_data_len);
slim_int wmlibGetAppHandlePeer(slim_opaque in_app_data, slim_int in_app_type, slim_int in_len, TAppHandle* out_handle);

/* Config Peer */
slim_int wmlibGetInitConfigPeer(TWMLibInitConfig *out_config);

/* Ext SLIM Peer */
slim_int slimFileExtGetSizePeer(slim_char *in_fname);

SLIM_END_C_LINKAGE

#endif /* WIDGETMGR_LIB_PEER_H */
