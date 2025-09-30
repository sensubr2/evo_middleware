/*
	pcmpeer.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PCMPEER_H
#define SLIM_PCMPEER_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/sound/pcmspec.h>

typedef slim_opaque TPCMDevice, TPCMHandle;

/* pcm device */
TPCMDevice slimGetPCMDevicePeer(void);
slim_bool slimPCMDeviceInitializePeer(TPCMDevice in_device);
void slimPCMDeviceFinalizePeer(TPCMDevice in_device);
void slimPCMDeviceSetMemoryProcs(TPCMDevice in_device, void* (*MemAllocProc)(slim_int size), void (*MemFreeProc)(void *ptr));
TPCMHandle slimPCMNewHandlePeer(TPCMDevice in_device);

slim_int slimPCMDeviceProgress(TPCMDevice self); /* for future extension */

/* device handler */
slim_bool slimPCMDeleteHandlePeer(TPCMHandle in_handle, slim_bool in_force);
slim_bool slimPCMOpenPeer(TPCMHandle in_handle, slim_bool in_ex, TPCMSpec *in_spec);
void slimPCMClosePeer(TPCMHandle in_handle);
slim_int slimPCMWritePeer(TPCMHandle in_handle, slim_byte *in_src, slim_int in_len);
slim_int slimPCMResetPeer(TPCMHandle in_handle);
slim_bool slimPCMGetSpecPeer(TPCMHandle in_handle, TPCMSpec *out_spec);

void slimPCMSetCallbackPeer(TPCMHandle in_handle, void (*in_cb)(slim_opaque taget, TPCMHandle in_hdl, slim_int in_id), slim_opaque in_target); /* for future extension */


SLIM_END_C_LINKAGE

#endif /* end SLIM_PCMPEER_H */
