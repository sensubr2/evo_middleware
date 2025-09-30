/*
	bondi_policyel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_BONDI_POLICYEL_H
#define SLIM_TOKEN_BONDI_POLICYEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyelid.h>

SLIM_BEGIN_C_LINKAGE

struct TBONDIPolicyXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TBONDIPolicyXMLElementInfo_ TBONDIPolicyXMLElementInfo;

#define SLIM_TKOFF_BASE_BONDI_POLICYEL0	(0)
#define SLIM_TKNAM_BASE_BONDI_POLICYEL0	((slim_char *)cSlim_TokenName_BONDI_POLICYEL)
#define SLIM_TKOFF_BONDI_POLICYEL_signed_policy	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 0)
#define SLIM_TKNAM_BONDI_POLICYEL_signed_policy	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 0)
#define SLIM_TKLEN_BONDI_POLICYEL_signed_policy	(13)
#define SLIM_TOKEN_BONDI_POLICYEL_signed_policy	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_signed_policy))
#define SLIM_TKOFF_BONDI_POLICYEL_Signature	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 14)
#define SLIM_TKNAM_BONDI_POLICYEL_Signature	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 14)
#define SLIM_TKLEN_BONDI_POLICYEL_Signature	(9)
#define SLIM_TOKEN_BONDI_POLICYEL_Signature	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_Signature))
#define SLIM_TKOFF_BONDI_POLICYEL_policy_set	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 24)
#define SLIM_TKNAM_BONDI_POLICYEL_policy_set	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 24)
#define SLIM_TKLEN_BONDI_POLICYEL_policy_set	(10)
#define SLIM_TOKEN_BONDI_POLICYEL_policy_set	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_policy_set))
#define SLIM_TKOFF_BONDI_POLICYEL_policy	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 35)
#define SLIM_TKNAM_BONDI_POLICYEL_policy	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 35)
#define SLIM_TKLEN_BONDI_POLICYEL_policy	(6)
#define SLIM_TOKEN_BONDI_POLICYEL_policy	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_policy))
#define SLIM_TKOFF_BONDI_POLICYEL_rule	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 42)
#define SLIM_TKNAM_BONDI_POLICYEL_rule	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 42)
#define SLIM_TKLEN_BONDI_POLICYEL_rule	(4)
#define SLIM_TOKEN_BONDI_POLICYEL_rule	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_rule))
#define SLIM_TKOFF_BONDI_POLICYEL_condition	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 47)
#define SLIM_TKNAM_BONDI_POLICYEL_condition	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 47)
#define SLIM_TKLEN_BONDI_POLICYEL_condition	(9)
#define SLIM_TOKEN_BONDI_POLICYEL_condition	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_condition))
#define SLIM_TKOFF_BONDI_POLICYEL_target	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 57)
#define SLIM_TKNAM_BONDI_POLICYEL_target	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 57)
#define SLIM_TKLEN_BONDI_POLICYEL_target	(6)
#define SLIM_TOKEN_BONDI_POLICYEL_target	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_target))
#define SLIM_TKOFF_BONDI_POLICYEL_subject	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 64)
#define SLIM_TKNAM_BONDI_POLICYEL_subject	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 64)
#define SLIM_TKLEN_BONDI_POLICYEL_subject	(7)
#define SLIM_TOKEN_BONDI_POLICYEL_subject	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_subject))
#define SLIM_TKOFF_BONDI_POLICYEL_subject_match	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 72)
#define SLIM_TKNAM_BONDI_POLICYEL_subject_match	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 72)
#define SLIM_TKLEN_BONDI_POLICYEL_subject_match	(13)
#define SLIM_TOKEN_BONDI_POLICYEL_subject_match	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_subject_match))
#define SLIM_TKOFF_BONDI_POLICYEL_resource_match	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 86)
#define SLIM_TKNAM_BONDI_POLICYEL_resource_match	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 86)
#define SLIM_TKLEN_BONDI_POLICYEL_resource_match	(14)
#define SLIM_TOKEN_BONDI_POLICYEL_resource_match	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_resource_match))
#define SLIM_TKOFF_BONDI_POLICYEL_environment_match	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 101)
#define SLIM_TKNAM_BONDI_POLICYEL_environment_match	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 101)
#define SLIM_TKLEN_BONDI_POLICYEL_environment_match	(17)
#define SLIM_TOKEN_BONDI_POLICYEL_environment_match	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_environment_match))
#define SLIM_TKOFF_BONDI_POLICYEL_subject_attr	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 119)
#define SLIM_TKNAM_BONDI_POLICYEL_subject_attr	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 119)
#define SLIM_TKLEN_BONDI_POLICYEL_subject_attr	(12)
#define SLIM_TOKEN_BONDI_POLICYEL_subject_attr	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_subject_attr))
#define SLIM_TKOFF_BONDI_POLICYEL_resource_attr	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 132)
#define SLIM_TKNAM_BONDI_POLICYEL_resource_attr	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 132)
#define SLIM_TKLEN_BONDI_POLICYEL_resource_attr	(13)
#define SLIM_TOKEN_BONDI_POLICYEL_resource_attr	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_resource_attr))
#define SLIM_TKOFF_BONDI_POLICYEL_environment_attr	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 146)
#define SLIM_TKNAM_BONDI_POLICYEL_environment_attr	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + 146)
#define SLIM_TKLEN_BONDI_POLICYEL_environment_attr	(16)
#define SLIM_TOKEN_BONDI_POLICYEL_environment_attr	(BONDIPolicyXMLElementInfo_GetItem(SLIM_TKID_BONDI_POLICYEL_environment_attr))
#define SLIM_TKOFF_BASE_BONDI_POLICYEL1	(SLIM_TKOFF_BASE_BONDI_POLICYEL0 + 163)
#define SLIM_TKNAM_BASE_BONDI_POLICYEL1	(SLIM_TKNAM_BASE_BONDI_POLICYEL0 + SLIM_TKOFF_BASE_BONDI_POLICYEL1)
#define SLIM_TKLEN_TOTAL_BONDI_POLICYEL	SLIM_TKOFF_BASE_BONDI_POLICYEL1

extern SLIM_ROM slim_char cSlim_TokenName_BONDI_POLICYEL[SLIM_TKLEN_TOTAL_BONDI_POLICYEL];

extern SLIM_ROM TBONDIPolicyXMLElementInfo cSlim_Token_BONDI_POLICYEL[SLIM_TOKEN_BONDI_POLICYEL_TOKENS];
#define BONDIPolicyXMLElementInfo_GetItem(id)		((TBONDIPolicyXMLElementInfo *)&cSlim_Token_BONDI_POLICYEL[(id)])
#define BONDIPolicyXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_BONDI_POLICYEL + ((TToken *)&cSlim_Token_BONDI_POLICYEL[(id)])->fOffset)
#define BONDIPolicyXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_BONDI_POLICYEL[(id)])->fLength)

TBONDIPolicyXMLElementInfo *BONDIPolicyXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
