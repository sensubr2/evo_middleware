/*
	skin.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SKIN_H
#define SKIN_H

SLIM_BEGIN_C_LINKAGE

#ifdef WAVE_RESOURCE_STATIC
#ifdef WAVE_RESOURCE_MULTI_LANGUAGE
typedef TWWWPixelMapResource **TSkinPixelMapResource;
typedef struct TSkinPart_ **TSkinResource;
typedef slim_opaque *TStyleResource;
#else
typedef TWWWPixelMapResource *TSkinPixelMapResource;
typedef struct TSkinPart_ *TSkinResource;
typedef slim_opaque TStyleResource;
#endif
#else
typedef slim_int TSkinPixelMapResource;
typedef slim_int TSkinResource;
typedef slim_int TStyleResource;
#endif

enum {
	SKIN_PART_NORMAL = 0,
	SKIN_PART_FOCUSED,
	SKIN_PART_HIT,
	SKIN_PART_DISABLED,
	SKIN_PARTS
};

enum {
	WAVE_CLASSCONTEXT_SKIN_BUTTON = WAVE_CLASSCONTEXTS,
	WAVE_CLASSCONTEXT_SKIN_CHOICE,
	WAVE_CLASSCONTEXT_SKIN_DIALOG,
	WAVE_CLASSCONTEXT_SKIN_LABEL,
	WAVE_CLASSCONTEXT_SKIN_LIST,
	WAVE_CLASSCONTEXT_SKIN_MENU,
	WAVE_CLASSCONTEXT_SKIN_PROGRESS,
	WAVE_CLASSCONTEXT_SKIN_SCROLLBAR,
	WAVE_CLASSCONTEXT_SKIN_TAB,
	WAVE_CLASSCONTEXT_SKIN_TABLE,
	WAVE_CLASSCONTEXT_SKIN_TEXTBOX,
	WAVE_CLASSCONTEXTS_SKIN
};


typedef struct TSkinPart_ {
	TSkinPixelMapResource fPixelMapID;
	slim_int fX0;
	slim_int fX1;
	slim_int fY0;
	slim_int fY1;
	slim_handle fPixelMap;
} TSkinPart;

typedef struct TMenuCompoSkin_ {
	TSkinPart fBackground;
	TSkinPart fItem[SKIN_PARTS];
	TSkinPart fScrollUp;
	TSkinPart fScrollDown;
} TMenuCompoSkin;

typedef struct TTabCompoSkin_ {
	TSkinPart fBackground;
	TSkinPart fUpperTab[3];
	TSkinPart fLowerTab[3];
} TTabCompoSkin;

typedef struct TScrollBarSkin_ {
	TSkinPart fVBar;
	TSkinPart fVKnob;
	TSkinPart fVUp[SKIN_PARTS];
	TSkinPart fVDown[SKIN_PARTS];

	TSkinPart fHBar;
	TSkinPart fHKnob;
	TSkinPart fHUp[SKIN_PARTS];
	TSkinPart fHDown[SKIN_PARTS];

	TSkinPart fSpacer;
} TScrollBarSkin;

typedef struct TPushSkin_ {
	TSkinPart fPush[SKIN_PARTS];
} TPushSkin;

typedef struct TCheckboxSkin_ {
	TSkinPart fBackground[SKIN_PARTS];
	TSkinPart fSurface[SKIN_PARTS];
	TSkinPart fCheck[SKIN_PARTS];
} TCheckboxSkin;

typedef struct TRadioSkin_ {
	TSkinPart fBackground[SKIN_PARTS];
	TSkinPart fSurface[SKIN_PARTS];
	TSkinPart fCheck[SKIN_PARTS];
} TRadioSkin;

typedef struct TChoiceCompoSkin_ {
	TSkinPart fDropdownBackground[SKIN_PARTS];
	TSkinPart fDropdownItem[8];
	TSkinPart fBackground[SKIN_PARTS];
	TSkinPart fItemBackground;
	TSkinPart fFocusedItemBackground;
	TSkinPart fDropDown[SKIN_PARTS];
} TChoiceCompoSkin;

typedef struct TLabelCompoSkin_ {
	TSkinPart fBackground;
} TLabelCompoSkin;

typedef struct TListCompoSkin_ {
	TSkinPart fBackground[SKIN_PARTS];
	TSkinPart fItem[8];
} TListCompoSkin;

typedef struct TTextBoxCompoSkin_ {
	TSkinPart fBackground[SKIN_PARTS];
} TTextBoxCompoSkin;

typedef struct TProgressCompoSkin_ {
	TSkinPart fBackground;
	TSkinPart fBarBackground;
	TSkinPart fBar;
} TProgressCompoSkin;

typedef struct TDialogCompoSkin_ {
	TSkinPart fBackground[2];
	TSkinPart fTitleBackground[2];
} TDialogCompoSkin;

typedef struct TTableCompoSkin_ {
	TSkinPart fBackground[SKIN_PARTS];
	TSkinPart fItem[SKIN_PARTS];
} TTableCompoSkin;

/* skin utility */
TSkinPart *skin_load_parts(TSkinResource in_skin, slim_int *out_size);
void skin_dispose_parts(slim_int in_size, TSkinPart *in_parts);
slim_bool skin_draw_pixelmap(TGraphics *in_g, TRect *in_dst, TWWWPixelMap *in_src, slim_int in_x0, slim_int in_x1, slim_int in_y0, slim_int in_y1);
slim_bool skin_draw_part(TGraphics *in_g, TRect *in_dst, TSkinPart *in_part);
slim_bool skin_find(TWave *in_wave, slim_int in_id, TSkinPart **out_skin, slim_int *out_skin_size, slim_opaque *out_style, slim_int *out_style_size);
slim_opaque skin_load_style(TWave *in_wave, slim_int in_id, slim_int in_size, slim_opaque in_default);
slim_bool skin_part_check_transparent(TSkinPart *in_part, slim_int in_items);

/* class registration */
TWndClass *SkinMenuCompo_RegisterClass(TWave *in_wave);
void SkinMenuCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinTabCompo_RegisterClass(TWave *in_wave);
void SkinTabCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinProgressCompo_RegisterClass(TWave *in_wave);
void SkinProgressCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinTableCompo_RegisterClass(TWave *in_wave);
void SkinTableCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinLabelCompo_RegisterClass(TWave *in_wave);
void SkinLabelCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinDialogCompo_RegisterClass(TWave *in_wave);
void SkinDialogCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinButtonCompo_RegisterClass(TWave *in_wave);
void SkinButtonCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinChoiceCompo_RegisterClass(TWave *in_wave);
void SkinChoiceCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinListCompo_RegisterClass(TWave *in_wave);
void SkinListCompo_UnregisterClass(TWave *in_wave);
TWndClass *SkinTextBoxCompo_RegisterClass(TWave *in_wave);
void SkinTextBoxCompo_UnregisterClass(TWave *in_wave);

TWndClass *SkinScrollBar_RegisterClass(TWave *in_wave, TStyleResource in_style, TSkinResource in_skin);
void SkinScrollBar_UnregisterClass(TWave *in_wave);
void SkinScrollBar_ApplyStyle(TWave *in_wave, TStyleResource in_styleid);

slim_bool SkinScrollBar_UpdateClassSkin(TWave *in_wave,  TStyleResource in_style, TSkinResource in_skin);
void SkinButtonCompo_UpdateClassSkin(TWave *in_wave);
void SkinChoiceCompo_UpdateClassSkin(TWave *in_wave);
void SkinDialogCompo_UpdateClassSkin(TWave *in_wave);
void SkinLabelCompo_UpdateClassSkin(TWave *in_wave);
void SkinListCompo_UpdateClassSkin(TWave *in_wave);
void SkinMenuCompo_UpdateClassSkin(TWave *in_wave);
void SkinProgressCompo_UpdateClassSkin(TWave *in_wave);
void SkinTabCompo_UpdateClassSkin(TWave *in_wave);
void SkinTableCompo_UpdateClassSkin(TWave *in_wave);
void SkinTextBoxCompo_UpdateClassSkin(TWave *in_wave);

void skin_initialize(TWave *in_wave);
void skin_finalize(TWave *in_wave);
slim_bool skin_update(TWave *in_wave);

SLIM_END_C_LINKAGE

#endif /* SKIN_H */
