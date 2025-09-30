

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
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_upnp_cds.h
 *  Author              : Raghavendra Vemappa / T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This contains the Browse manager implementations of
 *                      : the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  0.1                      Initial Draft                       V. Raghavendra
 *  0.2      29/12/2010      Complete refactor of source file    T.Keerthi Kumar
 ******************************************************************************/
#ifndef NAV_UPNP_CDS_H_INCLUDED
#define NAV_UPNP_CDS_H_INCLUDED
#include <stdio.h>
#include <string.h>

/******************************* Macros *****************************************/

#define NAV_UPNP_SUCCESS (200) /* UPNP success code */

#define UPNP_CONTIANER                         "object.container"

#define UPNP_CONTIANER_PERSON                  "object.container.person"

#define UPNP_CONTIANER_ALBUM                   "object.container.album"

#define UPNP_CONTIANER_PLAYLIST                "object.container.playlistContainer"

#define UPNP_CONTIANER_GENRE                   "object.container.genre"

#define UPNP_CONTIANER_STORAGESYSTEM           "object.container.storageSystem"

#define UPNP_CONTIANER_STORAGEVOLUME           "object.container.storageVolume"

#define UPNP_CONTIANER_STORAGEFOLDER           "object.container.storageFolder"

#define UPNP_CONTIANER_PERSON_MUSIC_ARTIST     "object.container.person.musicArtist"

#define UPNP_CONTIANER_ALBUM_PHOTO_ALBUM       "object.container.album.photoAlbum"

#define UPNP_CONTIANER_ALBUM_MUSIC_ALBUM       "object.container.album.musicAlbum"

#define UPNP_CONTIANER_GENRE_MUSIC_GENRE       "object.container.genre.musicGenre"

#define UPNP_CONTIANER_GENRE_MOVIE_GENRE       "object.container.genre.movieGenre"

#define PRIVATE_CONTIANER_AUDIO_ROOT              "object.container.audioRoot"

#define PRIVATE_CONTIANER_VIDEO_ROOT              "object.container.videoRoot"

#define PRIVATE_CONTIANER_IMAGE_ROOT              "object.container.imageRoot"

#define PRIVATE_CONTIANER_INTERNET_ROOT           "object.container.internetRoot"

#define PRIVATE_CONTIANER_FOLDER_ROOT             "object.container.folderRoot"

#define PRIVATE_CONTIANER_GENRE_ROOT              "object.container.genreRoot"

#define PRIVATE_CONTIANER_PUBLISHER_ROOT          "object.container.publisherRoot"

#define PRIVATE_CONTIANER_ALBUM_ROOT              "object.container.albumRoot"

#define PRIVATE_CONTIANER_PLAYLIST_ROOT           "object.container.playlistRoot"

#define PRIVATE_CONTIANER_ARTIST_ROOT             "object.container.artistRoot"

#define PRIVATE_CONTIANER_DATE_ROOT               "object.container.dateRoot"

#define PRIVATE_CONTIANER_ALL_ROOT                "object.container.allRoot"

#define UPNP_ITEM                                 "object.item"

#define UPNP_ITEM_AUDIO                           "object.item.audioItem"

#define UPNP_ITEM_IMAGE                           "object.item.imageItem"

#define UPNP_ITEM_PLAYLIST                        "object.item.playlistItem"

#define UPNP_ITEM_TEXT                            "object.item.textItem"

#define UPNP_ITEM_VIDEO                           "object.item.videoItem"

#define UPNP_ITEM_AUDIOITEM_AUDIOBOOK             "object.item.audioItem.audioBook"

#define UPNP_ITEM_AUDIOITEM_AUDIOBROADCAST        "object.item.audioItem.audioBroadcast"

#define UPNP_ITEM_AUDIOITEM_MUSICTRACK            "object.item.audioItem.musicTrack"

#define UPNP_ITEM_IMAGE_PHOTO                     "object.item.imageItem.photo"

#define UPNP_ITEM_VIDEO_MUSICVIDEOCLIP            "object.item.videoItem.musicVideoClip"

#define UPNP_ITEM_VIDEO_MOVIE                     "object.item.videoItem.movie"

#define UPNP_ITEM_VIDEO_VIDEOBROADCAST            "object.item.videoItem.videoBroadcast"

#define PRIVATE_ITEM_TYPE_ALL                     ""

#define UPNP_TOTAL_MATCHES_STR                    "TotalMatches"

extern FILTER_TYPE_STRING l_filter_type[];


NAV_API_STATUS NAV_BROWSEMGR_FrameSearchCriteria(NAV_BROWSE_REQUEST *browse_request,NAV_UBYTE *search_criteria);

NAV_API_STATUS NAV_BROWSEMGR_AppendPlaylistCriteria(NAV_PLYALIST_PARAMETERS *playlist_params,NAV_UBYTE request_number,
                                                 NAV_UBYTE *search_criteria, NAV_PARAM_SORT_ORDER sort_order);

NAV_BOOL NAV_SEARCHMGR_IsGroupingRequired(NAV_BOOL group_value);

NAV_ULONG NAV_BROWSEMGR_GetAllocLengthOfCriteriaStr(NAV_BROWSEMGR_BROWSE_PARAM * src_params);

#endif /*NAV_UPNP_CDS_H_INCLUDED*/
