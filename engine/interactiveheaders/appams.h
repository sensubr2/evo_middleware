

#ifndef _APPAMS_H
#define _APPAMS_H



extern STATUS APPAMS_SignalStartTrigger(BOOLEAN bAttemptLoad);
extern STATUS APPAMS_SignalApplicationStart(void);
extern STATUS APPAMS_SignalShutdown(USHORT errCode);
extern STATUS APPAMS_SignalPrivateData(UBYTE *data, USHORT dataLen);
extern STATUS APPAMS_SignalPrivateDataWithId(USHORT appId,USHORT providerId,UBYTE *data, USHORT dataLen);
extern STATUS APPAMS_IsTransitionLoggingEnabled(BOOLEAN *enabled);

#endif /* _APPAMS_H */
