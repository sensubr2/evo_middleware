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
 *  Description         : Navigator Browse sessions management file
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_BROWSEMGR_CONTAINER_H_INCLUDED
#define NAV_BROWSEMGR_CONTAINER_H_INCLUDED

DLNA_RESULT DlnaAddContainerAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaParseCommonMetadata(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainer(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerStorageFolder(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerGenre(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerPerson(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT  *generic_object);

DLNA_RESULT DlnaAddContainerPlaylistContainer(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerStorageSystem(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerStorageVolume(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerAlbumMusicAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerAlbumPhotoAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerGenreMovieGenre(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerGenreMusicGenre(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);

DLNA_RESULT DlnaAddContainerPersonMusicArtist(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object);


#endif /* ITEM_H_INCLUDED */

