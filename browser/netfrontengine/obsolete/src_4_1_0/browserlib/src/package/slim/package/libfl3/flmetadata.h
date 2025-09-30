/*
	flmetadata.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/*
#include <slim/libwww.h>
#include <slim/token/sscrelem.h>
*//*
#ifndef SLIM_FOMA_SSCR_H
#define SLIM_FOMA_SSCR_H
*/
#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

SLIM_BEGIN_C_LINKAGE

#define	SLIM_FLASHLITE_ELEMID_rights SLIM_TKID_FLASHMETAELEM_rights
#define	SLIM_FLASHLITE_ELEMID_ENUMS SLIM_TKID_FLASHMETAELEM_ENUMS

struct TFlashLiteMetaTree_ {
	TTree fTree;
	slim_pix fRootPix;
};
typedef struct TFlashLiteMetaTree_ TFlashLiteMetaTree;

struct TFlashLiteMetaNodeInfo_ {
	TString fText;
	struct TFlashLiteMetaNodeInfo_ *fNextnode;
};
typedef struct TFlashLiteMetaNodeInfo_ TFlashLiteMetaNodeInfo;

struct TFlashLiteMetaElementInfo_ {
	TFlashLiteMetaNodeInfo* fNode;
	slim_int fNodecnt;
	TFlashLiteMetaNodeInfo* fLastnode;
};
typedef struct TFlashLiteMetaElementInfo_ TFlashLiteMetaElementInfo;

struct TFlashLiteMetaParamInfo_ {
	TFlashLiteMetaElementInfo fContent_dl;
	TFlashLiteMetaElementInfo fCpid;
	TFlashLiteMetaElementInfo fRequest_cpid;
	TFlashLiteMetaElementInfo fWebto_cpid;
	TFlashLiteMetaElementInfo fCpname;
	TFlashLiteMetaElementInfo fMusic_id;
	TFlashLiteMetaElementInfo fContent_url;
};
typedef struct TFlashLiteMetaParamInfo_ TFlashLiteMetaParamInfo;

struct TFlashLiteMetaParam_ {
	TFlashLiteMetaTree fFlashLiteMetaTree;
	TFlashLiteMetaParamInfo fParam;
};
typedef struct TFlashLiteMetaParam_ TFlashLiteMetaParam;

slim_int TFlashLiteMetaParam_Initialize(TFlashLiteMetaParam *self);
void TFlashLiteMetaParam_Finalize(TFlashLiteMetaParam *self);
slim_int TFlashLiteMetaParam_Load(TFlashLiteMetaParam *self, slim_byte *in_data, slim_int in_data_len);
slim_int TFlashLiteMetaParam_CountElement(TFlashLiteMetaParam *self, slim_int in_ID);
TString* TFlashLiteMetaParam_GetValue(TFlashLiteMetaParam *self, slim_int in_ID, slim_int in_num);

SLIM_END_C_LINKAGE

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

/*#endif /* SLIM_FOMA_SSCR_H */
*/