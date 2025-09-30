/*
	supplug.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef PLUG_SUP_H
#define PLUG_SUP_H

SLIM_BEGIN_C_LINKAGE

enum {
	SUP_FOCUS_PLUGIN = 0x01,
	SUP_UNSUPPORTED_PLUGIN = 0x02
};

void TBrowser_Sup_EnablePluginFocus(TBrowser *self);
void TBrowser_Sup_EnableUnsupportedPluginNotification(TBrowser *self);

SLIM_END_C_LINKAGE

#endif	/* end of PLUG_SUP_H */
