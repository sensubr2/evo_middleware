/*
	wmlcmd.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_COMMAND_H
#define SLIM_WWW_WML_COMMAND_H

SLIM_BEGIN_C_LINKAGE

union TBrowserCommand_WMLError_ {
	struct {
		TURLString fURL;
		TURLString fReferer;
		TString fDomain;
		TString fPath;
	} uAccess;
	struct {
		TString fMessage;
	} uGeneral;
};
typedef union TBrowserCommand_WMLError_ TBrowserCommand_WMLError;

SLIM_END_C_LINKAGE
#endif
