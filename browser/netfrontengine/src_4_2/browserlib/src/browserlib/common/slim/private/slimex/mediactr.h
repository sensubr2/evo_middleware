/*
	mediactr.h
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  mediactr.h
 *
 * @brief  The private header file of the media data controller implementation.
 */

#ifndef SLIM_MEDIA_CTRL_H_PRIVATE
#define SLIM_MEDIA_CTRL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#include <slim/slimex/mediactr.h>

/**
 * @brief  This structure of THTMLBox_ObjectElement to extend.
 *
 * This structure of THTMLBox_ObjectElement to extend for multimedia data.
 */
struct MediaDataCtrl_ObjectElement_ {
	THTMLBox_ObjectElement fBase;
	slim_pix fInclPix;
	slim_int fDataFlag;
};
typedef struct MediaDataCtrl_ObjectElement_ MediaDataCtrl_ObjectElement;

/**
 * @brief  This structure of THTMLBox_BGSoundElement to extend.
 *
 * This structure of THTMLBox_BGSoundElement to extend for multimedia data.
 */
struct MediaDataCtrl_BGSoundElement_ {
	THTMLBox_BGSoundElement fBase;
	slim_int fDataFlag;
};
typedef struct MediaDataCtrl_BGSoundElement_ MediaDataCtrl_BGSoundElement;

SLIM_END_C_LINKAGE

#endif
