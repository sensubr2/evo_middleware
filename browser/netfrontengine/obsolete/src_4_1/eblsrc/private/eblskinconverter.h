/*
	ebl_skinconv.h
	Copyright(c) 2005 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SKIN_CONVERTER_H_PRIVATE
#define SKIN_CONVERTER_H_PRIVATE

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>

#ifdef STB_PATCHES_102
#include <slim/private/plate/plate.h>
#endif /* end of patch */

SLIM_BEGIN_C_LINKAGE

struct TWAVESkinPixelMapHolder_ {
	TWWWPixelMap fPush[4]; /* WAVE_SKIN_PUSH_TYPES */
	TWWWPixelMap fCheckBox[12]; /* WAVE_SKIN_CHECKBOX_TYPES */
	TWWWPixelMap fRadio[11]; /* WAVE_SKIN_RADIO_TYPES */
	TWWWPixelMap fList[12]; /* WAVE_SKIN_LIST_TYPES */
	TWWWPixelMap fChoice[22]; /* WAVE_SKIN_CHOICE_TYPES */
	TWWWPixelMap fTextBox[4]; /* WAVE_SKIN_TEXTBOX_TYPES */
	TWWWPixelMap fScrollBar[21]; /* WAVE_SKIN_SCROLLBAR_TYPES */
};
typedef struct TWAVESkinPixelMapHolder_ TWAVESkinPixelMapHolder;

struct TWAVESkinInfo_ {
	TResourceChain fChain;
	slim_handle fSkin;
	slim_byte *fAddr; /* pointer to ROM */
	slim_int fSize;
};
typedef struct TWAVESkinInfo_ TWAVESkinInfo;

union TWAVEStyle_ {
	TButtonCompoStyle  fButtonCompo;
	TListCompoStyle    fListCompo;
	TChoiceCompoStyle  fChoiceCompo;
	TTextBoxCompoStyle fTextBoxCompo;
	TScrollBarStyle    fScrollBar;
};
typedef union TWAVEStyle_ TWAVEStyle;

struct TWWWPixelMapFactory_ {
	TWWWPixelMapClassPool *fWWWPixelMapClassPool;
	slim_int fPixelMapType;
	slim_int fPixelMapTypeA;
};
typedef struct TWWWPixelMapFactory_ TWWWPixelMapFactory;

struct sEBLSkinConverter_ {
	TWAVESkinPixelMapHolder fPixelMapHolder;
	TWAVESkinInfo fSkinInfo;
	TWWWPixelMapFactory fPixelMapFactory;
};

typedef struct sEBLSkinConverter_ sEBLSkinConverter;

sEBLSkinConverter *EBL_skinConverter_New(TWWWPixelMapClassPool *in_pool, slim_int in_pixelmap_type, slim_int in_pixelmap_typeA);
void EBL_skinConverter_Delete(sEBLSkinConverter *self);
slim_bool EBL_setSkinData(sEBLSkinConverter *self, const slim_byte *in_skin, slim_int in_skin_size);
slim_bool EBL_skinConverter_ApplyToPlate(sEBLSkinConverter *self, TPWSGlobalContext *in_pwsctx);

SLIM_END_C_LINKAGE

#endif /* SKIN_CONVERTER_H_PRIVATE */
