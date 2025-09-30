/*
	certcnct.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CERTCNCT_H
#define SLIM_CERTCNCT_H

#include <slim/slim.h>
#include <slim/ssl/pkcs.h>
#include <slim/www/npglue.h>
#include <slim/www/nsplugin.h>

SLIM_BEGIN_C_LINKAGE

/* load/save private key peer */
slim_bool slimCertCnctLoadPrKeyPeer(slim_byte* out_buf, slim_int* out_len);
slim_bool slimCertCnctSavePrKeyPeer(slim_byte* in_buf, slim_int in_len);

struct TCertConnectClass_ {
    TNSPlugin_Class fBase;

	slim_handle fPrivateKey;	/* DER-Encoded */
	slim_int fPrivateKeyLen;
};
typedef struct TCertConnectClass_ TCertConnectClass;

struct TCertConnect_ {
    TString fHashAlgorithm;
    slim_int fKeySpec;
    slim_bool fLimitExchangeKeyToEncipherment;
    slim_int fGenKeyFlags;
    TString fProviderName;
};
typedef struct TCertConnect_ TCertConnect;

slim_bool TCertConnect_Initialize(TCertConnect *self);
void      TCertConnect_Finalize(TCertConnect *self);
#define NPP2CertConnect(instance) ((TCertConnect*)((instance)->pdata))
#define NPP2CertConnectClass(instance) (TCertConnectClass*)(NPP2CertConnect((instance))->fClass))
#define NPP_SetCertConnect(instance,in_cert) ((instance)->pdata)=((void*)(in_cert))
#define NPP_HoldClass(instance)	NPP2CertConnectClass((instance)) = (TCertConnectClass*)NPN_LockClass((instance))
#define NPP_ReleaseClass(instance) NPN_UnlockClass((instance))

slim_bool TNSPlugin_RegisterCertConnectClass(TNSPlugin *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_CERTCNCT_H */
