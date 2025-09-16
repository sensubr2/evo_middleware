#include "ca_api.h"
#include "n3t008.h"
#include "type.h"

NDS_STATUS CancelFingerprint (void);
void GetFrameTime (NDS_BYTE *frame_time);
NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params);
 
/* Yanor: implementing functions needed by verifier and that are supposed to be in casm
   (which is a glue between verfier and core) */
#ifndef LLT_DRM_OTT   
 NDS_STATUS CancelFingerprint (void)
{
    return OK;
}

 void GetFrameTime (NDS_BYTE *frame_time)
{
    return;
}


NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params)
{
    return OK;
}
#endif
NDS_STATUS X_GetIrdExtendedIdentifier(X_RX_IDENTIFIER *ird_ident)
{
   return OK;
}

NDS_STATUS X_SetCciData(NDS_ULONG x_connection, NDS_BYTE cci_byte)
{
   return OK;
}
