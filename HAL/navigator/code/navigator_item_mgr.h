/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NAVIGATOR
 *  Task/Module Name    :
 *  File Name           : navibrowsemgr.h
 *  Author              : Raghavendra Vemappa
 *  Originated          :
 *
 *  Description         : Navigator Browse sessions management file.
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_BROWSEMGR_ITEM_H_INCLUDED
#define NAV_BROWSEMGR_ITEM_H_INCLUDED

DLNA_RESULT DlnaAddItem(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemAudio(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemImage(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemPlaylist(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemText(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemVideo(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemAudioBook(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemAudioBroadcast(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemMusicTrack(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemImagePhoto(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemMusicVideoClip(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemMovie(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddItemVideoBroadcast(SYSTEMUTIL_XML_Node_t itemNode, NAV_GENERIC_OBJECT *generic_object);

#endif /* ITEM_H_INCLUDED */

