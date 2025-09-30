/*
	wcfgel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WCFGEL_H
#define SLIM_TOKEN_WCFGEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgelid.h>

SLIM_BEGIN_C_LINKAGE

struct TWidgetConfigXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWidgetConfigXMLElementInfo_ TWidgetConfigXMLElementInfo;

#define SLIM_TKOFF_BASE_WCFGEL0	(0)
#define SLIM_TKNAM_BASE_WCFGEL0	((slim_char *)cSlim_TokenName_WCFGEL)
#define SLIM_TKOFF_WCFGEL_access	(SLIM_TKOFF_BASE_WCFGEL0 + 0)
#define SLIM_TKNAM_WCFGEL_access	(SLIM_TKNAM_BASE_WCFGEL0 + 0)
#define SLIM_TKLEN_WCFGEL_access	(6)
#define SLIM_TOKEN_WCFGEL_access	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_access))
#define SLIM_TKOFF_WCFGEL_author	(SLIM_TKOFF_BASE_WCFGEL0 + 7)
#define SLIM_TKNAM_WCFGEL_author	(SLIM_TKNAM_BASE_WCFGEL0 + 7)
#define SLIM_TKLEN_WCFGEL_author	(6)
#define SLIM_TOKEN_WCFGEL_author	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_author))
#define SLIM_TKOFF_WCFGEL_description	(SLIM_TKOFF_BASE_WCFGEL0 + 14)
#define SLIM_TKNAM_WCFGEL_description	(SLIM_TKNAM_BASE_WCFGEL0 + 14)
#define SLIM_TKLEN_WCFGEL_description	(11)
#define SLIM_TOKEN_WCFGEL_description	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_description))
#define SLIM_TKOFF_WCFGEL_icon	(SLIM_TKOFF_BASE_WCFGEL0 + 26)
#define SLIM_TKNAM_WCFGEL_icon	(SLIM_TKNAM_BASE_WCFGEL0 + 26)
#define SLIM_TKLEN_WCFGEL_icon	(4)
#define SLIM_TOKEN_WCFGEL_icon	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_icon))
#define SLIM_TKOFF_WCFGEL_license	(SLIM_TKOFF_BASE_WCFGEL0 + 31)
#define SLIM_TKNAM_WCFGEL_license	(SLIM_TKNAM_BASE_WCFGEL0 + 31)
#define SLIM_TKLEN_WCFGEL_license	(7)
#define SLIM_TOKEN_WCFGEL_license	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_license))
#define SLIM_TKOFF_WCFGEL_name	(SLIM_TKOFF_BASE_WCFGEL0 + 39)
#define SLIM_TKNAM_WCFGEL_name	(SLIM_TKNAM_BASE_WCFGEL0 + 39)
#define SLIM_TKLEN_WCFGEL_name	(4)
#define SLIM_TOKEN_WCFGEL_name	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_name))
#define SLIM_TKOFF_WCFGEL_widget	(SLIM_TKOFF_BASE_WCFGEL0 + 44)
#define SLIM_TKNAM_WCFGEL_widget	(SLIM_TKNAM_BASE_WCFGEL0 + 44)
#define SLIM_TKLEN_WCFGEL_widget	(6)
#define SLIM_TOKEN_WCFGEL_widget	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_widget))
#define SLIM_TKOFF_WCFGEL_feature	(SLIM_TKOFF_BASE_WCFGEL0 + 51)
#define SLIM_TKNAM_WCFGEL_feature	(SLIM_TKNAM_BASE_WCFGEL0 + 51)
#define SLIM_TKLEN_WCFGEL_feature	(7)
#define SLIM_TOKEN_WCFGEL_feature	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_feature))
#define SLIM_TKOFF_WCFGEL_network_access	(SLIM_TKOFF_BASE_WCFGEL0 + 59)
#define SLIM_TKNAM_WCFGEL_network_access	(SLIM_TKNAM_BASE_WCFGEL0 + 59)
#define SLIM_TKLEN_WCFGEL_network_access	(14)
#define SLIM_TOKEN_WCFGEL_network_access	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_network_access))
#define SLIM_TKOFF_WCFGEL_preference	(SLIM_TKOFF_BASE_WCFGEL0 + 74)
#define SLIM_TKNAM_WCFGEL_preference	(SLIM_TKNAM_BASE_WCFGEL0 + 74)
#define SLIM_TKLEN_WCFGEL_preference	(10)
#define SLIM_TOKEN_WCFGEL_preference	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_preference))
#define SLIM_TKOFF_WCFGEL_content	(SLIM_TKOFF_BASE_WCFGEL0 + 85)
#define SLIM_TKNAM_WCFGEL_content	(SLIM_TKNAM_BASE_WCFGEL0 + 85)
#define SLIM_TKLEN_WCFGEL_content	(7)
#define SLIM_TOKEN_WCFGEL_content	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_content))
#define SLIM_TKOFF_WCFGEL_nocursor	(SLIM_TKOFF_BASE_WCFGEL0 + 93)
#define SLIM_TKNAM_WCFGEL_nocursor	(SLIM_TKNAM_BASE_WCFGEL0 + 93)
#define SLIM_TKLEN_WCFGEL_nocursor	(8)
#define SLIM_TOKEN_WCFGEL_nocursor	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_nocursor))
#define SLIM_TKOFF_WCFGEL_title	(SLIM_TKOFF_BASE_WCFGEL0 + 102)
#define SLIM_TKNAM_WCFGEL_title	(SLIM_TKNAM_BASE_WCFGEL0 + 102)
#define SLIM_TKLEN_WCFGEL_title	(5)
#define SLIM_TOKEN_WCFGEL_title	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_title))
#define SLIM_TKOFF_WCFGEL_display	(SLIM_TKOFF_BASE_WCFGEL0 + 108)
#define SLIM_TKNAM_WCFGEL_display	(SLIM_TKNAM_BASE_WCFGEL0 + 108)
#define SLIM_TKLEN_WCFGEL_display	(7)
#define SLIM_TOKEN_WCFGEL_display	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_display))
#define SLIM_TKOFF_WCFGEL_netaccess	(SLIM_TKOFF_BASE_WCFGEL0 + 116)
#define SLIM_TKNAM_WCFGEL_netaccess	(SLIM_TKNAM_BASE_WCFGEL0 + 116)
#define SLIM_TKLEN_WCFGEL_netaccess	(9)
#define SLIM_TOKEN_WCFGEL_netaccess	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_netaccess))
#define SLIM_TKOFF_WCFGEL_accessControl	(SLIM_TKOFF_BASE_WCFGEL0 + 126)
#define SLIM_TKNAM_WCFGEL_accessControl	(SLIM_TKNAM_BASE_WCFGEL0 + 126)
#define SLIM_TKLEN_WCFGEL_accessControl	(13)
#define SLIM_TOKEN_WCFGEL_accessControl	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_accessControl))
#define SLIM_TKOFF_WCFGEL_accesscontrol	(SLIM_TKOFF_BASE_WCFGEL0 + 140)
#define SLIM_TKNAM_WCFGEL_accesscontrol	(SLIM_TKNAM_BASE_WCFGEL0 + 140)
#define SLIM_TKLEN_WCFGEL_accesscontrol	(13)
#define SLIM_TOKEN_WCFGEL_accesscontrol	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_accesscontrol))
#define SLIM_TKOFF_WCFGEL_xwidget	(SLIM_TKOFF_BASE_WCFGEL0 + 154)
#define SLIM_TKNAM_WCFGEL_xwidget	(SLIM_TKNAM_BASE_WCFGEL0 + 154)
#define SLIM_TKLEN_WCFGEL_xwidget	(7)
#define SLIM_TOKEN_WCFGEL_xwidget	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_xwidget))
#define SLIM_TKOFF_WCFGEL_width	(SLIM_TKOFF_BASE_WCFGEL0 + 162)
#define SLIM_TKNAM_WCFGEL_width	(SLIM_TKNAM_BASE_WCFGEL0 + 162)
#define SLIM_TKLEN_WCFGEL_width	(5)
#define SLIM_TOKEN_WCFGEL_width	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_width))
#define SLIM_TKOFF_WCFGEL_height	(SLIM_TKOFF_BASE_WCFGEL0 + 168)
#define SLIM_TKNAM_WCFGEL_height	(SLIM_TKNAM_BASE_WCFGEL0 + 168)
#define SLIM_TKLEN_WCFGEL_height	(6)
#define SLIM_TOKEN_WCFGEL_height	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_height))
#define SLIM_TKOFF_WCFGEL_widgetname	(SLIM_TKOFF_BASE_WCFGEL0 + 175)
#define SLIM_TKNAM_WCFGEL_widgetname	(SLIM_TKNAM_BASE_WCFGEL0 + 175)
#define SLIM_TKLEN_WCFGEL_widgetname	(10)
#define SLIM_TOKEN_WCFGEL_widgetname	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_widgetname))
#define SLIM_TKOFF_WCFGEL_id	(SLIM_TKOFF_BASE_WCFGEL0 + 186)
#define SLIM_TKNAM_WCFGEL_id	(SLIM_TKNAM_BASE_WCFGEL0 + 186)
#define SLIM_TKLEN_WCFGEL_id	(2)
#define SLIM_TOKEN_WCFGEL_id	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_id))
#define SLIM_TKOFF_WCFGEL_maximum_display_mode	(SLIM_TKOFF_BASE_WCFGEL0 + 189)
#define SLIM_TKNAM_WCFGEL_maximum_display_mode	(SLIM_TKNAM_BASE_WCFGEL0 + 189)
#define SLIM_TKLEN_WCFGEL_maximum_display_mode	(20)
#define SLIM_TOKEN_WCFGEL_maximum_display_mode	(WidgetConfigXMLElementInfo_GetItem(SLIM_TKID_WCFGEL_maximum_display_mode))
#define SLIM_TKOFF_BASE_WCFGEL1	(SLIM_TKOFF_BASE_WCFGEL0 + 210)
#define SLIM_TKNAM_BASE_WCFGEL1	(SLIM_TKNAM_BASE_WCFGEL0 + SLIM_TKOFF_BASE_WCFGEL1)
#define SLIM_TKLEN_TOTAL_WCFGEL	SLIM_TKOFF_BASE_WCFGEL1

extern SLIM_ROM slim_char cSlim_TokenName_WCFGEL[SLIM_TKLEN_TOTAL_WCFGEL];

extern SLIM_ROM TWidgetConfigXMLElementInfo cSlim_Token_WCFGEL[SLIM_TOKEN_WCFGEL_TOKENS];
#define WidgetConfigXMLElementInfo_GetItem(id)		((TWidgetConfigXMLElementInfo *)&cSlim_Token_WCFGEL[(id)])
#define WidgetConfigXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WCFGEL + ((TToken *)&cSlim_Token_WCFGEL[(id)])->fOffset)
#define WidgetConfigXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WCFGEL[(id)])->fLength)

TWidgetConfigXMLElementInfo *WidgetConfigXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
