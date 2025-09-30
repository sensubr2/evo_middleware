/*
	flmetadata.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* FlashLiteMetadata */

#include <slim/libwww.h>
#include <slim/package/fl3/flmallelid.h>

#ifndef SLIM_FLMETADATA_H
#define SLIM_FLMETADATA_H

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_FLMSCHEMA_UNKNOWN = -1,
	SLIM_FLMSCHEMA_RDF = 0,
	SLIM_FLMSCHEMA_DUBLIN_CORE,
	SLIM_FLMSCHEMA_SWF,
	SLIM_FLMSCHEMA_XMPMM,
	SLIM_FLMSCHEMA_XMPDM,
	SLIM_FLMSCHEMA_XLINK,
};

#define	SLIM_FLMETADATA_ELEMID_maxstorage SLIM_TKID_FLMALLEL_maxstorage
#define	SLIM_FLMETADATA_ELEMID_bgalpha SLIM_TKID_FLMALLEL_bgalpha
#define	SLIM_FLMETADATA_ELEMID_forwardlock SLIM_TKID_FLMALLEL_forwardlock
/* TFLMetaTree */

struct TFLMetaTree_ {
	TTree fTree;
	slim_pix fRootPix;
};
typedef struct TFLMetaTree_ TFLMetaTree;

struct TFLMetalist_ {
	struct TFLMetalist_ *prev;
    TString elep;
};
typedef struct TFLMetalist_ TFLMetalist;

/* TFLMetadataParams */

struct TFLMetadataParams_ {
	TFLMetaTree fFLMetaTree;
	TFLMetalist *elem;
	slim_bool init_flag;
};
typedef struct TFLMetadataParams_ TFLMetadataParams;

/* Internal API */
slim_int TFLMetadataParams_InitializeX(TFLMetadataParams *self);
void TFLMetadataParams_FinalizeX(TFLMetadataParams *self);
slim_int TFLMetadataParams_LoadX(TFLMetadataParams *self, slim_byte *in_data, slim_int in_data_len);
slim_int TFLMetadataParams_CountMetaParamsX(TFLMetadataParams *self, slim_int in_ID);
TString TFLMetadataParams_GetMetaParamsX(TFLMetadataParams *self, slim_int in_ID, slim_int in_num);

SLIM_END_C_LINKAGE

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif /* SLIM_FLMETADATA_H */

