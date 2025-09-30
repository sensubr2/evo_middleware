/*
	ceadom.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef CEA_DOM_H
#define CEA_DOM_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA
/* subscribeToNotifications */
enum {
	SLIM_DBLCPRM_TYPE_3PN = SLIM_DBLCPRM_TYPE_extend + 1
};

#define TDOMBind_SetWaitFor3PN(self,thrd)	(TDOMBind_SetWaitForDialogX((self),(thrd),SLIM_DBLCPRM_TYPE_3PN,slim_false))
#define TDOMBind_IsReturnFrom3PN(self)		(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_REPLIED) == SLIM_DBLCPRM_TYPE_3PN)
#endif /* SLIM_CONFIG_SUPPORT_FULL_CEA */

/* DOM special proc */
slim_int CEADOM_SpecialProc(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_val);


SLIM_END_C_LINKAGE

#endif /* CEA_DOM_H */
