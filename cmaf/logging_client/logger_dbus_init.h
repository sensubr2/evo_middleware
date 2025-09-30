/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : LOGGER Dbus Init
* Task/Module Name :
* File Name        : logger_dbus_init.h
* Author           : Ruchi
* Description      :
*
***********************************************************************/
#ifndef LOGGER_DBUS_INIT_
#define LOGGER_DBUS_INIT_
#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    WARN,
    INFO,
    FATAL
} LogLevel;

typedef enum
{
    BOX_OFF,
    BOX_ON
} LoggerPowerState;

typedef enum
{
    FAVOURITE_ADDED,
    FAVOURITE_DELETED
} FavouriteEventType;

STATUS LoggerDBusInit(void);

void NotifyStandbyModeChange(OPERATING_MODES mode);

void NotifyBitrateChange(int decoderChunkBitrate);

void NotifyUILanguageChange(char *displayLanguage);

void NotifyStopSession(unsigned long contextId, BOOLEAN isRBPlayback);

void NotifyFavouriteEvent(FavouriteEventType favEventType, USHORT channelId);

STATUS DiskEventLoggerInit(void);

STATUS SignalLockStatusLoggerInit(void);

STATUS PowerOnStatusLoggerInit(void);

STATUS DepModeLoggerInit(void);

STATUS WaitingRoomLoggerInit(void);

STATUS ConnectionStatusLoggerInit(void);

#ifdef FEATURE_LINEAR_DAI
STATUS ARSEventLoggerInit();

void NotifyDAILoggingEvent(const char * category,
                        const char * event,
                        LogLevel level,
                        const char *msg);
#endif

void NotifyLoggingEvent(const char * category,
                        const char * event,
                        LogLevel level,
                        const char *msg);

void DiskEventLoggerDeInit(void);

void SignalLockStatusLoggerDeInit(void);

void DepModeLoggerDeInit(void);

void WaitingRoomLoggerDeInit(void);

#ifdef __cplusplus
}
#endif
#endif  // LOGGER_DBUS_INIT_
