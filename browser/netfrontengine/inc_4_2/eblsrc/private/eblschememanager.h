/*
	eblschememanager.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblschememanager.h
*	\brief EBLSchemeManager.h
*/

#ifndef EBL_SCHEMEMANAGER_H
#define EBL_SCHEMEMANAGER_H


#include <slim/slim.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"

struct sEBLSchemeEntry_
{
	TString			fScheme;
	EBL_onSchemeType	schemeproc;
	void			*schemeproc_arg;
};
typedef struct sEBLSchemeEntry_ sEBLSchemeEntry;

struct sEBLSchemeManager_
{
	EBLList	fSchemes;
};
typedef struct sEBLSchemeManager_ sEBLSchemeManager;

slim_bool EBLSchemeManager_initialize(hEBLSchemeManager* self, hEBL ebl);
void EBLSchemeManager_finalize(hEBLSchemeManager self);
slim_bool EBLSchemeManager_coreCommandHandler(TBrowserCommandHandler *in_self,
											  TBrowserCommand *in_cmd,
											  TBrowserReply *in_reply);
#endif
