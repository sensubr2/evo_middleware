/*
	sup_browser_cmd.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/sup/brcmd.h>

TBrowserPane *
TBrowserCommand_Sup_GetPane(TBrowserCommand *in_command)
{
	if (!in_command)
		return slim_nil;

	switch (in_command->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		return in_command->u.JSAlertDialog.fBind->fSelfPane;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		return in_command->u.JSConfirmDialog.fBind->fSelfPane;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		return in_command->u.JSPromptDialog.fBind->fSelfPane;
	}
	return slim_nil;
}
