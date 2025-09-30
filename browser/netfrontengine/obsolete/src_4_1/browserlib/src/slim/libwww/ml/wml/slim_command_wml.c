/*
	slim_browser_cmd.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

void
TBrowserCommand_TidyWMLError(TBrowserCommand *self)
{
	TBrowserCommand_WMLError *cmd = &self->u.WMLError;
	switch(self->fSubType){
	case SLIM_WML_E_ACCESS_DENIED:
		if (cmd->uAccess.fURL)
			TURLString_Delete(cmd->uAccess.fURL);
		if (cmd->uAccess.fReferer)
			TURLString_Delete(cmd->uAccess.fReferer);
		if (cmd->uAccess.fDomain)
			TString_Delete(cmd->uAccess.fDomain);
		if (cmd->uAccess.fPath)
			TString_Delete(cmd->uAccess.fPath);
		break;
	default:
		if(cmd->uGeneral.fMessage)
			TString_Delete(cmd->uGeneral.fMessage);
		break;
	}
}

#endif /*SLIM_CONFIG_USE_WML*/
