#include "type.h"
#include "apitype.h"

extern STATUS iADKCreatePlayer(ULONG opId, void *data);
extern STATUS iADKDestroyPlayer(ULONG opId, void *data);
extern STATUS iADKCreatePlayerSession(ULONG opId, void *data);
extern STATUS iADKDestroyPlayerSession(ULONG opId, void *data);
extern STATUS iADKStartPlay(ULONG opId, void *data);
extern STATUS iADKStopPlay(ULONG opId, void *data);
extern STATUS iADKSetPosition(ULONG opId, void *data);
extern STATUS iADKSetSpeed(ULONG opId, void *data);
extern STATUS iADKGetPosition(ULONG opId, void *data);
extern STATUS iADKGetSpeed(ULONG opId, void *data);
extern STATUS iADKGetPlayerStreamStatus(ULONG opId, void *data);
extern STATUS iADKGetPlayerError(ULONG opId, void *data);
extern STATUS iADKGetCatalogue(ULONG opId, void *data);
extern STATUS iADKGetSynopsis(ULONG opId, void *data);
extern STATUS iADKGetFECM(ULONG opId, void *data);
extern STATUS iADKGetAssetID(ULONG opId, void *data);
extern STATUS iADKGetExtendedEventInfo(ULONG opId, void *data);
extern STATUS iADKGetProgramEventList(ULONG opId, void *data);
extern STATUS iADKGetProgramGroupList(ULONG opId, void *data);
extern STATUS iADKGetSessionParameters(ULONG opId, void *data);
extern STATUS iADKIsCableVODSupported(ULONG opId, void *data);
extern STATUS iADKIGetCableVODOtherNwID(ULONG opId, void *data);
extern STATUS iADKRegSupplementarySec(ULONG opId, void *data);
extern STATUS iADKVOD2CreatePlayerSession(ULONG opId, void *data);
extern STATUS iADKStartPlayerSession(ULONG opId, void *data);
extern STATUS iADKGetVODGroupID(ULONG opId, void *data);
extern STATUS iADKGetVODGroupIDInfo(ULONG opId, void *data);
extern STATUS iADKCreatePlayerSessionEx(ULONG opId, void *data);
extern  STATUS iADKSetSessionParameters(ULONG opId, void * data);
extern STATUS iADKSetVODSNMPInfo(ULONG opId, void *data);
extern STATUS iADKGetPlayerErrorGroupCode(ULONG opId, void *data); 
extern STATUS iADKGetSGDFromVODTSID(ULONG opId, void * data);
extern STATUS iADKIsTSIDSupportedFromSRM(ULONG opId, void *data);
extern STATUS iADKResetLastSGDNITVersion(ULONG opId, void *data);
extern STATUS iADKSetNWFPlbDeliveryParameters(ULONG opId, void *data);
extern STATUS iADKClearNWFPlbDeliveryParameters(ULONG opId, void *data);

