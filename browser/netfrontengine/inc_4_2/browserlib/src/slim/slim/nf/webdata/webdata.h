/*
	webdata.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WEBDATA_H
#define SLIM_WEBDATA_H

SLIM_BEGIN_C_LINKAGE

/* for search Hash Table */
#define SLIM_WEBDATA_HASH_SIZE 32

/* for max data num initialize */
#define SLIM_WEBDATA_MAXDATA_NUM 128

/* for search Hash Kinds */
enum {
	SLIM_WEBDATA_HASH_URL = 0,
	SLIM_WEBDATA_HASH_REALM, /* HTTP Auth's "Realm" or Form item's name attribute. */
	SLIM_WEBDATA_HASH_enums
};

struct TWebDataHashHolder_ {
	THash fHash;
	slim_opaque fHashTable[SLIM_WEBDATA_HASH_SIZE];
};
typedef struct TWebDataHashHolder_ TWebDataHashHolder;

struct TWebDataManager_;            /* forwarding declaration */
typedef struct TWebDataManager_ TWebDataManager;  /* no matter if ASE_PATCH_1 is turned on or off, this should be declared */

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
typedef void (*Webdata_DataChangedProc)(TWebDataManager* self);
#endif

/* for serialization */
typedef slim_int (*TWebDataKeyEncodeProc)(slim_byte *in_key, slim_int in_key_len, slim_byte *out_buf);
typedef slim_int (*TWebDataEncodeStringProc)(slim_byte *in_str, slim_int in_str_len, slim_byte *in_key, slim_int in_key_len, slim_byte *out_buf);
typedef TString (*TWebDataDecodeStringProc)(slim_byte *in_str, slim_int in_len, slim_byte *in_key, slim_int in_key_len);

/* TWebDataManager class */
struct TWebDataManager_ {
	TTree fTree;
	TWebDataHashHolder fHashHolder[SLIM_WEBDATA_HASH_enums];
	slim_int fDataNum;
	slim_int fMaxDataNum;
	slim_handle fMasterHash;
	TString fMasterKey;
	slim_pix fLRUFirstPix;
	slim_pix fLRULastPix;
	slim_opaque fSerializationCtx;
	TWebDataKeyEncodeProc fKeyEncodeProc;
	TWebDataEncodeStringProc fEncodeStringProc;
	TWebDataDecodeStringProc fDecodeStringProc;
	
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	Webdata_DataChangedProc fDataChangedProc;
	slim_opaque 	fApp;
	slim_bool		fDataInconsistent;
	slim_bool		fHidewebdata;
	/* slim_bool 	fAllRemoved; */
	slim_bool		fWebdataPwdValid;
#endif

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	void (*fDebugProc)(char *in_format, ...);
	void (*fDumpProc)(TWebDataManager *self);
#endif
};

/* tree node */
struct TWebDataList_ {
	slim_opaque fKey;
	slim_opaque fNext;
	slim_pix fNextPix;
	slim_pix fPrevPix;
};
typedef struct TWebDataList_ TWebDataList;

#define SLIM_WEBDATAINFO_MEMBER_COMMON		\
	slim_short fType;						\
	slim_short fFlag;						\
	slim_pix fLRUNextPix;					\
	slim_pix fLRUPrevPix;

struct TWebDataInfo_Object_ {
	SLIM_WEBDATAINFO_MEMBER_COMMON
};
typedef struct TWebDataInfo_Object_ TWebDataInfo_Object;

struct TWebDataInfo_HTTP_ {
	SLIM_WEBDATAINFO_MEMBER_COMMON
	slim_int fPort;
	TString fUser;
	TString fPass;
	TString fChallenge;
	TString fNextNonce;
	slim_word fNC;
};
typedef struct TWebDataInfo_HTTP_ TWebDataInfo_HTTP;

struct TWebDataInfo_Form_ {
	SLIM_WEBDATAINFO_MEMBER_COMMON
	TFixedString fFormName;
	TFixedString fFormID;
	TString fValue;
	slim_pix fNextFormPix;
	slim_pix fPrevFormPix;
	slim_int fReferenceCount;
};
typedef struct TWebDataInfo_Form_ TWebDataInfo_Form;

union TWebDataInfo_ {
	TWebDataInfo_Object uObj;
	TWebDataInfo_HTTP uHTTP;
	TWebDataInfo_Form uForm;
};
typedef union TWebDataInfo_ TWebDataInfo;

/* TWebDataInput class */
typedef struct TWebDataHolder_ TWebDataHolder;
typedef struct TWebDataInput_ TWebDataInput;
struct TWebDataInput_ {
	slim_int fMaxItems;
	slim_int fItems;
	slim_short fInfoType;
	slim_short fSearchFlag;
	TWebDataHolder *fHolder;
};
struct TWebDataHolder_ {
	slim_int fType;
	slim_opaque fValue;
};

/* TWebDataIterator class */
struct TWebDataIterator_ {
	TWebDataManager *fManager;
	slim_opaque fKey[SLIM_WEBDATA_HASH_enums];
	TWebDataInfo fInfo;
	slim_pix fListPix;
	slim_pix fInfoPix;
	slim_int fParam;
	slim_char *fSearchStr;
	slim_int fSearchStrLen;
};
typedef struct TWebDataIterator_ TWebDataIterator;

/* for TWebDataInfo_Object.fType */
enum {
	SLIM_WEBDATA_TYPE_LRU = -1,
	SLIM_WEBDATA_TYPE_HTTP = 0,
	SLIM_WEBDATA_TYPE_FORM,
	SLIM_WEBDATA_TYPE_enums
};

/* for TWebDataInput.fType */
enum {
	SLIM_WEBDATA_TYPE_URL = SLIM_WEBDATA_HASH_URL,
	SLIM_WEBDATA_TYPE_REALM = SLIM_WEBDATA_HASH_REALM,
	/* for HTTP */
	SLIM_WEBDATA_TYPE_PORT,
	SLIM_WEBDATA_TYPE_USER,
	SLIM_WEBDATA_TYPE_PASS,
	SLIM_WEBDATA_TYPE_CHALLENGE,
	SLIM_WEBDATA_TYPE_NEXTNONCE,
	SLIM_WEBDATA_TYPE_NCOUNT,
	/* for FORM */
	SLIM_WEBDATA_TYPE_FORMNAME,
	SLIM_WEBDATA_TYPE_FORMID,
	SLIM_WEBDATA_TYPE_NAME,
	SLIM_WEBDATA_TYPE_VALUE,
	SLIM_WEBDATA_TYPE_inputs
};

/* for TWebDataIterator.fParam */
#define SLIM_WEBDATA_FLAG_LRU		0x0001
#define SLIM_WEBDATA_FLAG_REALM		0x0002
#define SLIM_WEBDATA_FLAG_URL		0x0004
#define SLIM_WEBDATA_FLAG_FORMNAME	0x0008
#define SLIM_WEBDATA_FLAG_FORMID	0x0010
#define SLIM_WEBDATA_FLAG_VALUE		0x0020
#define SLIM_WEBDATA_FLAG_USER		0x0040
#define SLIM_WEBDATA_FLAG_PASS		0x0080
#define SLIM_WEBDATA_FLAG_PORT		0x0100
#define SLIM_WEBDATA_FLAG_STRING	0x0200 /* for VALUE or USER as string */
#define SLIM_WEBDATA_FLAGs			0x0400

#define SLIM_WEBDATA_FLAG_FORM_URL	0x1000
#define SLIM_WEBDATA_FLAG_HTTP_URL	0x2000
#define SLIM_WEBDATA_FLAG_IGNORE_QUERY	0x4000

/* for TWebDataInfo.fFlag */
#define SLIM_WEBDATA_FLAG_DEFAULT	0x0100
#define SLIM_WEBDATA_FLAG_PRESERVE	0x0200
#define SLIM_WEBDATA_FLAG_VOLATILE	0x0400
#define SLIM_WEBDATA_FLAG_CRYPTED	0x0800
	/* for FORM */
#define SLIM_WEBDATA_FLAG_HAS_FORM	0x1000 
	/* for HTTP */
#define SLIM_WEBDATA_FLAG_AUTHORIZED	0x1000 
#define SLIM_WEBDATA_FLAG_TARGET_PAGE	0x2000
#define SLIM_WEBDATA_FLAG_TARGET_PROXY	0x4000

/* macro */
#define TWebDataInfo_SetDefault(self) (((self)->fFlag) |= SLIM_WEBDATA_FLAG_DEFAULT)
#define TWebDataInfo_Preserve(self) (((self)->fFlag) |= SLIM_WEBDATA_FLAG_PRESERVE)
#define TWebDataInfo_Volatile(self) (((self)->fFlag) |= SLIM_WEBDATA_FLAG_VOLATILE)
#define TWebDataInfo_SetCrypted(self) (((self)->fFlag) |= SLIM_WEBDATA_FLAG_CRYPTED)
#define TWebDataInfo_CancelDefault(self) (((self)->fFlag) &= ~SLIM_WEBDATA_FLAG_DEFAULT)
#define TWebDataInfo_CancelPreserve(self) (((self)->fFlag) &= ~SLIM_WEBDATA_FLAG_PRESERVE)
#define TWebDataInfo_CancelVolatile(self) (((self)->fFlag) &= ~SLIM_WEBDATA_FLAG_VOLATILE)
#define TWebDataInfo_SetDecrypted(self) (((self)->fFlag) &= ~SLIM_WEBDATA_FLAG_CRYPTED)
#define TWebDataInfo_IsDefault(self) (((self)->fFlag) & SLIM_WEBDATA_FLAG_DEFAULT)
#define TWebDataInfo_IsPreserve(self) (((self)->fFlag) & SLIM_WEBDATA_FLAG_PRESERVE)
#define TWebDataInfo_IsVolatile(self) (((self)->fFlag) & SLIM_WEBDATA_FLAG_VOLATILE)
#define TWebDataInfo_IsCrypted(self) (((self)->fFlag) & SLIM_WEBDATA_FLAG_CRYPTED)


#define TWebDataManager_FormPasswordItem(self, pix) TWebDataManager_NextFormItem((self), (pix))

/* accessor */
#define TWebDataIterator_URL(self) ((TURLString)((self)->fKey[SLIM_WEBDATA_HASH_URL]))
#define TWebDataIterator_Realm(self) ((TFixedString)((self)->fKey[SLIM_WEBDATA_HASH_REALM]))
#define TWebDataIterator_Name(self) ((TFixedString)((self)->fKey[SLIM_WEBDATA_HASH_REALM]))
#define TWebDataIterator_Type(self) ((self)->fInfo.uObj.fType)
#define TWebDataIterator_Flag(self) ((self)->fInfo.uObj.fFlag)
#define TWebDataIterator_User(self) ((self)->fInfo.uHTTP.fUser)
#define TWebDataIterator_Pass(self) ((self)->fInfo.uHTTP.fPass)
#define TWebDataIterator_Port(self) ((self)->fInfo.uHTTP.fPort)
#define TWebDataIterator_Challenge(self) ((self)->fInfo.uHTTP.fChallenge)
#define TWebDataIterator_NextNonce(self) ((self)->fInfo.uHTTP.fNextNonce)
#define TWebDataIterator_NC(self) ((self)->fInfo.uHTTP.fNC)
#define TWebDataIterator_FormName(self) ((self)->fInfo.uForm.fFormName)
#define TWebDataIterator_FormID(self) ((self)->fInfo.uForm.fFormID)
#define TWebDataIterator_Value(self) ((self)->fInfo.uForm.fValue)
#define TWebDataIterator_InfoPix(self) ((self)->fInfoPix)

#define TWebDataIterator_IsDefault(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_DEFAULT)
#define TWebDataIterator_IsPreserve(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_PRESERVE)
#define TWebDataIterator_IsVolatile(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_VOLATILE)
#define TWebDataIterator_IsCrypted(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_CRYPTED)
#define TWebDataIterator_HasForm(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_HAS_FORM)
#define TWebDataIterator_IsAuthorized(self) (((self)->fInfo.uObj.fFlag) & SLIM_WEBDATA_FLAG_AUTHORIZED)

SLIM_END_C_LINKAGE

#endif
