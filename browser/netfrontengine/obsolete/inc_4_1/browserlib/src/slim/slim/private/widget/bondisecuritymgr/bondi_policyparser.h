/*
* bondi_policyparser.h
* Copyright (C) 2009 ACCESS Co.,Ltd.
* All rights are reserved by ACCESS CO.,LTD.,
* whether the whole or part of the source code
* including any modifications is concerned.
*
* This is an unpublished source code of Access Co., Ltd., and must be
* treated as confidential material.  The above copyright notice does
* not evidence any actual or intended publication of this source code.
*/

#ifndef BONDI_POLICYPARSER_H_PRIVATE
#define BONDI_POLICYPARSER_H_PRIVATE

#include <slim/slim.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyat.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyatid.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyel.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyelid.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyvl.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyvlid.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policy_matchattr.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policy_matchattrid.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policy_modifier.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policy_modifierid.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtxml.h>

SLIM_BEGIN_C_LINKAGE

/* TBONDIPolicy */
enum {
	SLIM_BONDIPOLICY_TYPE_BASE = 0,
	SLIM_BONDIPOLICY_TYPE_ROOT,
	SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY,
	SLIM_BONDIPOLICY_TYPE_POLICYSET,
	SLIM_BONDIPOLICY_TYPE_POLICY,
	SLIM_BONDIPOLICY_TYPE_TARGET,
	SLIM_BONDIPOLICY_TYPE_RULE,
	SLIM_BONDIPOLICY_TYPE_CONDITION,
	SLIM_BONDIPOLICY_TYPE_SUBJECT,
	SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT,
	SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE,
	SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT,
	SLIM_BONDIPOLICY_TYPE_MATCHMODEL_ENVIRONMENT,
	SLIM_BONDIPOLICY_TYPE_MATCHMODEL_RESOURCE,
	SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT,
	SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA,
	SLIM_BONDIPOLICY_TYPES
};

enum {
	SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES = 0,
	SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES,
	SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET,
	SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTAPPLICABLE,
	SLIM_BONDIPOLICY_POLICY_COMBINES
};

enum {
	SLIM_BONDIPOLICY_CONDITION_COMBINE_AND = 0,
	SLIM_BONDIPOLICY_CONDITION_COMBINE_OR,
	SLIM_BONDIPOLICY_CONDITION_COMBINES
};

enum {
	SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT = 0,
	SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTBLANKET,
	SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTSESSION,
	SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTONESHOT,
	SLIM_BONDIPOLICY_RULE_EFFECT_DENY,
	SLIM_BONDIPOLICY_RULE_EFFECTS
};

enum {
	SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB = 0,
	SLIM_BONDIPOLICY_MATCHATTR_FUNC_EQUAL ,
	SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP,
	SLIM_BONDIPOLICY_MATCHATTR_FUNCS
};

enum {
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_CLASS = 0,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_INSTALLURI,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_VERSION,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYCN,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYROOTCN,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYCN,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYROOTCN,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRID,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRVERSION,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRHEIGHT,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRWIDTH,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_NETWORKACCESSURI,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_DEVICECAP,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_APIFEATURE,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_ROAMING,
	SLIM_BONDIPOLICY_MATCHATTR_ATTR_BEARERTYPE,
	SLIM_BONDIPOLICY_MATCHATTR_ATTRS
};

struct TBONDIPolicyBase_ {
	slim_int fType;  /* SLIM_BONDIPOLICY_TYPE_xxx */
	slim_int fNodeId;
};
typedef struct TBONDIPolicyBase_ TBONDIPolicyBase;

struct TBONDIPolicy_Rule_ {
	TBONDIPolicyBase fBase;
	slim_int fEffect;  /* SLIM_BONDIPOLICY_RULE_EFFECT_xxx */
};
typedef struct TBONDIPolicy_Rule_ TBONDIPolicy_Rule;

struct TBONDIPolicy_Target_ {
	TBONDIPolicyBase fBase;
	slim_pix fParent;
};
typedef struct TBONDIPolicy_Target_ TBONDIPolicy_Target;

struct TBONDIPolicy_MatchBase_ {
	TBONDIPolicyBase fBase;
	slim_pix fMatchAttrRoot;
};
typedef struct TBONDIPolicy_MatchBase_ TBONDIPolicy_MatchBase;

struct TBONDIPolicy_Subject_ {
	TBONDIPolicy_MatchBase fBase;
};
typedef struct TBONDIPolicy_Subject_ TBONDIPolicy_Subject;

struct TBONDIPolicy_Condition_ {
	TBONDIPolicy_MatchBase fBase;
	slim_int fCombine;  /* SLIM_BONDIPOLICY_CONDITION_COMBINE_xxx */
};
typedef struct TBONDIPolicy_Condition_ TBONDIPolicy_Condition;

struct TBONDIPolicy_MatchAttrBase_ {
	TBONDIPolicyBase fBase;
	slim_int fAttr;
	TString fAttrCDATA;
	slim_int fModifierType;
};
typedef struct TBONDIPolicy_MatchAttrBase_ TBONDIPolicy_MatchAttrBase;

struct TBONDIPolicy_MatchAttr_ {
	TBONDIPolicy_MatchAttrBase fBase;
	slim_pix fParent;
	TString fMatch;
	slim_int fFunc;  /* SLIM_BONDIPOLICY_MATCHATTR_FUNC_xxx */
};
typedef struct TBONDIPolicy_MatchAttr_ TBONDIPolicy_MatchAttr;

struct TBONDIPolicy_MatchModel_ {
	TBONDIPolicy_MatchAttrBase fBase;
};
typedef struct TBONDIPolicy_MatchModel_ TBONDIPolicy_MatchModel;

struct TBONDIPolicy_PCDATA_ {
	TBONDIPolicyBase fBase;
	TString fPCDATA;
};
typedef struct TBONDIPolicy_PCDATA_ TBONDIPolicy_PCDATA;


struct TBONDIPolicy_PolicyBase_ {
	TBONDIPolicyBase fBase;
	slim_pix fTarget;
	TString fID;
	slim_int fCombine; /* SLIM_BONDIPOLICY_POLICY_COMBINE_xxx */
	slim_split_ss fPolicyBaseSS;
};
typedef struct TBONDIPolicy_PolicyBase_ TBONDIPolicy_PolicyBase;

struct TBONDIPolicy_SignedPolicy_ {
	TBONDIPolicy_PolicyBase fBase;
};
typedef struct TBONDIPolicy_SignedPolicy_ TBONDIPolicy_SignedPolicy;

struct TBONDIPolicy_Policy_ {
	TBONDIPolicy_PolicyBase fBase;
	TString fDescription;
};
typedef struct TBONDIPolicy_Policy_ TBONDIPolicy_Policy;

struct TBONDIPolicy_PolicySet_ {
	TBONDIPolicy_PolicyBase fBase;
};
typedef struct TBONDIPolicy_PolicySet_ TBONDIPolicy_PolicySet;

union TBONDIPolicy_ {
	TBONDIPolicyBase uBase;
	TBONDIPolicy_PolicyBase uPolicyBase;
	TBONDIPolicy_SignedPolicy uSignedPolicy;
	TBONDIPolicy_PolicySet uPolicySet;
	TBONDIPolicy_Policy uPolicy;
	TBONDIPolicy_Target uTarget;
	TBONDIPolicy_Rule uRule;
	TBONDIPolicy_MatchBase uMatchBase;
	TBONDIPolicy_Condition uCondition;
	TBONDIPolicy_Subject uSubject;
	TBONDIPolicy_MatchAttrBase uMatchAttrBase;
	TBONDIPolicy_MatchModel uMatchModel;
	TBONDIPolicy_MatchAttr uMatchAttr;
	TBONDIPolicy_PCDATA uPCDATA;
};
typedef union TBONDIPolicy_ TBONDIPolicy;


/* TBONDIPolicyTree */
#define TBONDIPolicyTree TTree
#define TBONDIPolicyTree_Initialize(tree) TTree_Initialize((tree))
#define TBONDIPolicyTree_Finalize(tree) TTree_Finalize((tree))

#define TBONDIPolicyTree_ItemLock(self,pix) ((TBONDIPolicy *)TTree_LockItem((self),(pix)))
#define TBONDIPolicyTree_ItemUnlock(self,pix) TTree_UnlockItem((self),(pix))
#define TBONDIPolicyTree_ItemLocate(self,pix) ((TBONDIPolicy *)TTree_LocateItem((self),(pix)))
#define TBONDIPolicyTree_ItemUnlocate(self,pix) TTree_UnlocateItem((self),(pix))
#define TBONDIPolicyTree_TidyRemove(self,pix) TTree_TidyRemove((self),(pix),TBONDIPolicyTree_Tidy,slim_nil)

/* TBONDIPolicyParser */
struct TBONDIPolicyParser_ {
	slim_pix fCurrentPix;
	slim_int fSkipElementTKID; /* SLIM_TKID_BONDI_POLICYEL_xxx (default is -1 )*/
	slim_int fNodeCount;
	TFixedString fEmptyNSURI;
	TBONDIPolicyTree fPolicyTree;
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	TWidgetSignatureXMLInfo fSignatureInfo;
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */
	slim_split_ss fSignatureSS;
	slim_int fSignedPolicies;

	/* XMLReader */
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
};
typedef struct TBONDIPolicyParser_ TBONDIPolicyParser;

#define TBONDIPolicyParser_TreeItemLock(self,pix) ((TBONDIPolicy *)TTree_LockItem(&(self)->fPolicyTree,(pix)))
#define TBONDIPolicyParser_TreeItemUnlock(self,pix) TTree_UnlockItem(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeItemLocate(self,pix) ((TBONDIPolicy *)TTree_LocateItem(&(self)->fPolicyTree,(pix)))
#define TBONDIPolicyParser_TreeItemUnlocate(self,pix) TTree_UnlocateItem(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeChainChildLast(self,parent,pix) TTree_ChainChildLast(&(self)->fPolicyTree,(parent),(pix))
#define TBONDIPolicyParser_TreeRoot(self) TTree_Root(&(self)->fPolicyTree)
#define TBONDIPolicyParser_TreeParent(self,pix) TTree_Parent(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeFirstChild(self,pix) TTree_FirstChild(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeNext(self,pix) TTree_Next(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeSetRoot(self,pix) TTree_SetRoot(&(self)->fPolicyTree,(pix))
#define TBONDIPolicyParser_TreeTidyRemove(self,pix) TTree_TidyRemove(&(self)->fPolicyTree,(pix),TBONDIPolicyTree_Tidy,slim_nil)

slim_int TBONDIPolicyParser_Initialize(TBONDIPolicyParser *self);
void TBONDIPolicyParser_Finalize(TBONDIPolicyParser *self);
slim_int TBONDIPolicyParser_ApplyPolicyXML(TBONDIPolicyParser *self, slim_char *in_buf, slim_int in_len);
slim_int TBONDIPolicyParser_TreeType(TBONDIPolicyParser *self, slim_pix in_pix);
slim_pix TBONDIPolicyParser_TreeNewItem(TBONDIPolicyParser *self, slim_int in_size, slim_int in_type);
slim_int TBONDIPolicyParser_GetPolicyBaseSS(TBONDIPolicyParser *self, TString in_uri, slim_split_ss *out_ss, slim_int *out_index);

SLIM_END_C_LINKAGE

#endif /* BONDI_POLICYPARSER_H_PRIVATE */
