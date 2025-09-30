#ifndef _NCM_SYSINIT_H_
#define _NCM_SYSINIT_H_
/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#ifdef NO_WP_560_PVR_RUN_LEVEL
#define NCM_SYSINIT_NOTIFICATION_2_STRING(notif) \
                ((notif==NcmRunLevelNotificationUndef)?"UNDEFINED":            \
                ((notif==NcmRunLevelNotificationInitialised)?"Initialised":    \
                ((notif==NcmRunLevelNotificationPrepared)?"Prepared":          \
                ((notif==NcmRunLevelNotificationActive)?"Active":              \
                ((notif==NcmRunLevelNotificationStandby)?"Standby":            \
                ((notif==NcmRunLevelNotificationShutdown)?"Shutdown":          \
                "UNKNOWN"))))))
#else /* NO_WP_560_PVR_RUN_LEVEL */
#define NCM_SYSINIT_NOTIFICATION_2_STRING(notif) \
                ((notif==NcmRunLevelNotificationUndef)?"UNDEFINED":            \
                ((notif==NcmRunLevelNotificationInitialised)?"Initialised":    \
                ((notif==NcmRunLevelNotificationPrepared)?"Prepared":          \
                ((notif==NcmRunLevelNotificationActive)?"Active":              \
                ((notif==NcmRunLevelNotificationStandby)?"Standby":            \
                ((notif==NcmRunLevelNotificationPVR)?"PVR":                    \
                ((notif==NcmRunLevelNotificationShutdown)?"Shutdown":          \
                "UNKNOWN")))))))
#endif /* NO_WP_560_PVR_RUN_LEVEL */


SYSTEM_STATUS ncm_sysinit_notify_run_level_changed(
        uint32_t     handle);

SYSTEM_STATUS ncm_sysinit_update_run_level(
        uint32_t handle,
        bool success);


#endif /* _NCM_SYSINIT_H_ */
