/*
	wave_compo_menu.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

/* type */
typedef TSpecList TMenuCompoItemList;
typedef TListVisit TMenuCompoItemListVisit;

struct TMenuCompoItem_ {
	slim_int fID;
	TWnd fSubMenu;
};
typedef struct TMenuCompoItem_ TMenuCompoItem;

struct TMenuCompoAuxData_ {
	TMenuCompoStyle *fStyle;
	TMenuCompoMode *fMode;
	TWnd fActionReceiver;
	TWnd fParentMenu;
	TMenuCompoItemList fItems;
	TWWWPixelMap *fMenuCompo_CheckImage;
	TWWWPixelMap *fMenuCompo_SubMenuImage;
#ifdef WAVE_CONFIG_USE_RTL
	TWWWPixelMap *fMenuCompo_SubMenuRTLImage;
#endif
	TWWWPixelMap *fMenuCompo_LessImage;
	TWWWPixelMap *fMenuCompo_MoreImage;
	slim_int fMinWidth;
	slim_int fMaxWidth;
	slim_int fMinHeight;
	slim_int fMaxHeight;
};
typedef struct TMenuCompoAuxData_ TMenuCompoAuxData;

struct TMenuCompoContext_ {
	TMenuCompoStyle fMenuCompoStyle;
	TMenuCompoMode fMenuCompoMode;
	TWndClassHandle fMenuCompoClassHandle;
	TWndClass fMenuCompoClass;

	TWWWPixelMap fMenuCompo_CheckImageInstance;
	TWWWPixelMap fMenuCompo_SubMenuImageInstance;
#ifdef WAVE_CONFIG_USE_RTL
	TWWWPixelMap fMenuCompo_SubMenuRTLImageInstance;
#endif
	TWWWPixelMap fMenuCompo_LessImageInstance;
	TWWWPixelMap fMenuCompo_MoreImageInstance;
};
typedef struct TMenuCompoContext_ TMenuCompoContext;

/* variable */

/* image resource for menu compo */
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
SLIM_PRIVATE SLIM_ROM slim_int cWave_MenuCompo_ImagePalette[] = {
	0xff000000, 0x00ffffff, 0x00000000, 0x00000000
};
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
SLIM_PRIVATE SLIM_ROM slim_int cWave_MenuCompo_ImagePalette[] = {
	0x00000000, 0xffffffff, 0xff000000, 0xff000000
};
#endif

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cWave_MenuCompo_CheckImageResource[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x28, 0x00, 0x00, 0xa0, 0x00, 0x02, 0x80, 0x00,
	0x0a, 0x00, 0x28, 0x28, 0x00, 0x0a, 0xa0, 0x00,
	0x02, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00
};

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cWave_MenuCompo_SubMenuImageResource[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
	0x00, 0x00, 0x0a, 0x00, 0x00, 0x0a, 0x80, 0x00,
	0x0a, 0xa0, 0x00, 0x0a, 0xa0, 0x00, 0x0a, 0x80,
	0x00, 0x0a, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00
};

#ifdef WAVE_CONFIG_USE_RTL
/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cWave_MenuCompo_SubMenuRTLImageResource[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20,
	0x00, 0x00, 0xa0, 0x00, 0x02, 0xa0, 0x00, 0x0a,
	0xa0, 0x00, 0x0a, 0xa0, 0x00, 0x02, 0xa0, 0x00,
	0x00, 0xa0, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00 
};
#endif

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cWave_MenuCompo_LessImageResource[] = {
	0x00, 0x00, 0x00, 0x00, 0x28, 0x00, 0x02, 0x82,
	0x80, 0x28, 0x28, 0x28, 0x02, 0x82, 0x80, 0x28,
	0x00, 0x28
};

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cWave_MenuCompo_MoreImageResource[] = {
	0x28, 0x00, 0x28, 0x02, 0x82, 0x80, 0x28, 0x28,
	0x28, 0x02, 0x82, 0x80, 0x00, 0x28, 0x00, 0x00,
	0x00, 0x00
};

/* function */
#define TMenuCompo_LockAuxData(self, ctx)		((TMenuCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fMenuCompoClass)))
#define TMenuCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TMenuCompo_LocateAuxData(self, ctx)		((TMenuCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fMenuCompoClass)))
#define TMenuCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

#define MenuCompo_ItemListInitialize(list) 				(TSpecList_Initialize((list), sizeof(TMenuCompoItem)))
#define MenuCompo_ItemListFinalize(list)				{TSpecList_Finalize((list));}
#define MenuCompo_ItemListIsEmpty(list)					(TSpecList_IsEmpty((list)))
#define MenuCompo_ItemListLength(list)					(TSpecList_Length((list)))
#define MenuCompo_ItemListNth(list, n)					(TSpecList_Nth((list), (n)))
#define MenuCompo_ItemListLockItem(list, pix)			((TMenuCompoItem *)(TSpecList_LockItem((list), (pix))))
#define MenuCompo_ItemListUnlockItem(list, pix)			(TSpecList_UnlockItem((list), (pix)))
#define MenuCompo_ItemListLocateItem(list, pix)			((TMenuCompoItem *)(TSpecList_LocateItem((list), (pix))))
#define MenuCompo_ItemListUnlocateItem(list, pix)		(TSpecList_UnlocateItem((list), (pix)))
#define MenuCompo_ItemListPrepend(list, item)			(TSpecList_Prepend((list), (item)))
#define MenuCompo_ItemListInsertBefore(list, pix, item)	(TSpecList_InsertBefore((list), (pix), (item)))
#define MenuCompo_ItemListAppend(list, item)			(TSpecList_Append((list), (item)))
#define MenuCompo_ItemListRemove(list, pix)				(TSpecList_Remove((list), (pix)))
#define MenuCompo_ItemListBeginVisit(list, pix, visit)	(TSpecList_BeginVisit((list), (pix), (visit)))
#define MenuCompo_ItemListEndVisit(list, visit)			(TSpecList_EndVisit((list), (visit)))
#define MenuCompo_ItemListVisitAt(list, pix, visit)		((TMenuCompoItem *)(TSpecList_VisitAt((list), (pix), (visit))))
#define MenuCompo_ItemListVisitFirst(list, visit)		((TMenuCompoItem *)(TSpecList_VisitFirst((list), (visit))))
#define MenuCompo_ItemListVisitNext(list, visit)		((TMenuCompoItem *)(TSpecList_VisitNext((list), (visit))))

static slim_int TMenuCompo_ItemIndex(TWnd self, slim_int in_id, TWnd *out_sub);

/* This is a alternative function for SLIM_WWWPIXMAP_INDEX2 */
static slim_bool
MenuCompo_CreateImageResource(TWave *in_wave, TWWWPixelMap *out_pixmap, slim_int in_to_type, slim_int in_width, slim_int in_height, void *in_bitmap)
{
	slim_byte *src, *dst, *dst_l;
	slim_int x, y, dst_rowbytes;

	SLIM_ASSERT(in_to_type == SLIM_WWWPIXMAP_ARGB32);
	TWWWPixelMap_Initialize(out_pixmap, &in_wave->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(out_pixmap, in_to_type);
	TWWWPixelMap_SetSize(out_pixmap, in_width, in_height);
	if (!TWWWPixelMap_AllocPixels(out_pixmap)) {
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	src = in_bitmap;
	dst = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	dst_rowbytes = SLIM_ROUNDUP_P2(in_width * sizeof(TColor), SLIM_WWWPIXMAP_SCANLINEALIGN);
	for (y = 0; y < in_height; y++) {
		dst_l = dst;
		for (x = 0; x < in_width; x++) {
			slim_int c = *src;
			switch (x & 3) {
			case 0:	c >>= 2;
			case 1:	c >>= 2;
			case 2:	c >>= 2;
			case 3:	c &= 3;
			}
			SLIM_POKE_32_NE_AL(dst_l, cWave_MenuCompo_ImagePalette[c]);
			if ((x & 3) == 3)
				*src++;
			dst_l += 4;
		}
		dst += dst_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	return slim_true;
}

static void
TMenuCompo_DrawItems(TWnd self, TGraphics *in_g)
{
	TListCompoStyle *style;
	slim_int height, index, indent, cindex, id;
	slim_char *s;
	TColor color;
	TRect r0, r1, img_r;
	slim_int flag, caret, items, lines, line;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool selecting, enabled, item_enabled;
#else
	slim_bool enabled, item_enabled;
#endif
	TWWWPixelMap *image, *submenu_image;
#ifdef WAVE_CONFIG_USE_RTL
	TWWWPixelMap *submenu_rtl_image;
#endif
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_int marquee_index, marquee_offset;
	slim_bool need_marque;
	slim_int s_width;
#endif
#ifdef WAVE_CONFIG_USE_RTL
	TString bidi_text;
	slim_int bidi_flag;
	slim_int charset;
	slim_int text_width;
	slim_int x;
#endif

	SLIM_ENTER(TListCompo_DrawItems);

	height = TListCompo_ItemHeight(self);
	items = TListCompo_Items(self);
	submenu_image = TMenuCompo_SubMenuImage(self);
#ifdef WAVE_CONFIG_USE_RTL
	submenu_rtl_image = TMenuCompo_SubMenuRTLImage(self);
#endif
	caret = TListCompo_CaretIndex(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	selecting = TListCompo_IsSelecting(self);
#else
	TListCompo_IsSelecting(self);
#endif
	style = TListCompo_Style(self);
	TListCompo_ImageSize(self, &img_r.fWidth, &img_r.fHeight);
	img_r.fX = 0;
	img_r.fY = 0;
#ifdef WAVE_CONFIG_USE_MARQUEE
	need_marque = TListCompo_MarqueeInfo(self, &marquee_index, &marquee_offset);
	s_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), SLIM_T(" "), 0, 1) * marquee_offset;
#endif

	TWnd_ContentRect(self, &r0);
	index = 0;
	enabled = TWnd_IsEnabled(self);

#ifdef WAVE_CONFIG_USE_RTL
	bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
	if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
		bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
	}
	charset = TWnd_Charset(self);
#endif
	if (TGraphics_VisibleRect(in_g, &r1)) {
		index = TListCompo_ItemIndexByPosition(self, r1.fX, r1.fY);
		if (index == -1){
			r0.fHeight = height;
		}else{
			TListCompo_ItemRect(self, index, &r0);
		}
		while (r0.fY < r1.fY + r1.fHeight) {
			flag = TListCompo_ItemFlag(self, index);
			lines = r0.fHeight / height;

			/* draw background */
			cindex = 0;
			item_enabled = !(flag & WAVE_LISTCOMPO_ITEM_DISABLED);
			indent = WAVE_LISTCOMPO_ITEM_INDENT(flag);
			if ((flag & WAVE_LISTCOMPO_ITEM_SELECTED))
				cindex |= 1;
			if (caret == index)
				cindex |= (1 << 1);
			if (!enabled || !item_enabled)
				cindex |= (1 << 2);
			color = style->fItemBackgroundColor[cindex];
			TGraphics_SetColor(in_g, color);
			TGraphics_FillRect(in_g, &r0);

			/* draw image */
			image = TListCompo_ItemImage(self, index);
			if (image != slim_nil) {
				TRect dst, src;

				TRect_SetXYWH(&src, 0, 0, image->fWidth, image->fHeight);
				TRect_SetXYWH(&dst, 0, 0, image->fWidth, image->fHeight);
				if (img_r.fWidth == 0 || img_r.fHeight == 0) {
					/* center align w/o stretch */
					if (img_r.fHeight == 0) {
						dst.fHeight = SLIM_MIN(height, image->fHeight);
						dst.fY = 0;
					} else {
						dst.fHeight = img_r.fHeight;
						dst.fY = 0;
					}
					src.fHeight = dst.fHeight;
					if (img_r.fWidth == 0) {
						dst.fWidth = SLIM_MIN(height, image->fWidth);
						dst.fX += (height - dst.fWidth) / 2;
					} else {
						dst.fWidth = img_r.fWidth;
						dst.fX = 0;
					}
					src.fWidth = dst.fWidth;
				} else {
					/* center align w/ stretch */
					TRect_SetRect(&dst, &img_r);
					TRect_SetXYWH(&src, 0, 0, image->fWidth, image->fHeight);
					TRect_Offset0(&src);
				}
#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_Offset(&dst, r0.fX + r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - image->fWidth, r0.fY);
				} else {
#endif
					if (flag & WAVE_LISTCOMPO_ITEM_IMAGE_RIGHT)
						TRect_Offset(&dst, r0.fX + r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - image->fWidth, r0.fY);
					else {
						TRect_Offset(&dst, style->fTextMargin[SLIM_EDGE_LEFT], r0.fY);
					}
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
				switch (flag & WAVE_LISTCOMPO_ITEM_IMAGE_CENTER){
				case WAVE_LISTCOMPO_ITEM_IMAGE_TOP:
					TRect_Offset(&dst, 0, style->fTextMargin[SLIM_EDGE_TOP]);
					break;
				case WAVE_LISTCOMPO_ITEM_IMAGE_BOTTOM:
					TRect_Offset(&dst, 0, r0.fHeight - (style->fTextMargin[SLIM_EDGE_BOTTOM] + src.fHeight));
					break;
				case WAVE_LISTCOMPO_ITEM_IMAGE_CENTER:
				default: /* center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);
					break;
				}
				if (dst.fWidth == src.fWidth && dst.fHeight == src.fHeight)
					TGraphics_BitBlt(in_g, &dst, image, &src);
				else
#ifdef USE_EXT_RESIZE
					TGraphics_StretchBlt(in_g, slim_nil, &dst, image, &src);
#else /* USE_EXT_RESIZE */
					TGraphics_StretchBlt(in_g, &dst, image, &src);
#endif /* USE_EXT_RESIZE */

			}

			/* sub menu icon */
			TMenuCompo_ItemID(self, index, &id);
			if (TMenuCompo_IsSubMenu(self, id)){
				TRect dst, src;

#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_SetXYWH(&src, 0, 0, submenu_rtl_image->fWidth, submenu_rtl_image->fHeight);
					TRect_SetXYWH(&dst, r0.fX, r0.fY, submenu_rtl_image->fWidth, submenu_rtl_image->fHeight);
					/* align horizontal right */
					TRect_Offset(&dst, r0.fX + style->fTextMargin[SLIM_EDGE_LEFT], 0);
					/* align vertical center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);

					TGraphics_BitBlt(in_g, &dst, submenu_rtl_image, &src);
				} else {
#endif
					TRect_SetXYWH(&src, 0, 0, submenu_image->fWidth, submenu_image->fHeight);
					TRect_SetXYWH(&dst, r0.fX, r0.fY, submenu_image->fWidth, submenu_image->fHeight);
					/* align horizontal right */
					TRect_Offset(&dst, r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - src.fWidth, 0);
					/* align vertical center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);

					TGraphics_BitBlt(in_g, &dst, submenu_image, &src);
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
			}

			/* draw text */
			for (line = 0; line < lines; line++){
				TString text;
				TRect clip, oclip;
				slim_offlen offlen;

				text = TListCompo_LineInfo(self, index, line, &offlen);
				if (text == slim_nil)
					break;
				
				s = TString_Lock(text) + offlen.off;
#ifdef WAVE_CONFIG_USE_RTL
				slim_bidi_make_display_text(s, offlen.len, charset, bidi_flag, &bidi_text);
				if (bidi_text) {
					s = TString_Lock(bidi_text);
					offlen.len = slim_strlen(s);
				}
#endif
				TGraphics_SetColor(in_g, style->fItemTextColor[cindex]);
				TGraphics_ClipRect(in_g, &oclip);
#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_SetXYWH(&clip,
						style->fTextMargin[SLIM_EDGE_LEFT],
						r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP],
						r0.fWidth - style->fTextMargin[SLIM_EDGE_LEFT] - style->fTextMargin[SLIM_EDGE_RIGHT] - indent,
						r0.fHeight - style->fTextMargin[SLIM_EDGE_TOP] - style->fTextMargin[SLIM_EDGE_BOTTOM]);
				} else {
#endif
					TRect_SetXYWH(&clip,
						style->fTextMargin[SLIM_EDGE_LEFT] + indent,
						r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP],
						r0.fWidth - style->fTextMargin[SLIM_EDGE_LEFT] - style->fTextMargin[SLIM_EDGE_RIGHT] - indent,
						r0.fHeight - style->fTextMargin[SLIM_EDGE_TOP] - style->fTextMargin[SLIM_EDGE_BOTTOM]);
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
				TGraphics_SetClipRect(in_g, &clip);
#ifdef WAVE_CONFIG_USE_MARQUEE
				if (need_marque && marquee_index == index) {
#ifdef WAVE_CONFIG_USE_RTL
					text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, offlen.len);

					if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - indent - style->fTextMargin[SLIM_EDGE_RIGHT] + s_width;
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] - s_width;
						}
					} else {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - style->fTextMargin[SLIM_EDGE_RIGHT] + s_width;
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] + indent - s_width;
						}
					}
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							x, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#else
					if (marquee_offset < 0){
						TGraphics_DrawChars(in_g, s, 0, offlen.len,
								style->fTextMargin[SLIM_EDGE_LEFT] + indent - s_width, r0.fY + style->fTextMargin[SLIM_EDGE_TOP]);
					}else{
						TGraphics_DrawChars(in_g, s, marquee_offset, offlen.len - marquee_offset,
								style->fTextMargin[SLIM_EDGE_LEFT] + indent, r0.fY + style->fTextMargin[SLIM_EDGE_TOP]);
					}
#endif /* WAVE_CONFIG_USE_RTL */
				} else {
#endif /* WAVE_CONFIG_USE_MARQUEE */
#ifdef WAVE_CONFIG_USE_RTL
					text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, offlen.len);

					if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - indent - style->fTextMargin[SLIM_EDGE_RIGHT];
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT];
						}
					} else {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - style->fTextMargin[SLIM_EDGE_RIGHT];
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] + indent;
						}
					}
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							x, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#else
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							style->fTextMargin[SLIM_EDGE_LEFT] + indent, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#endif
#ifdef WAVE_CONFIG_USE_MARQUEE
				}
#endif
#ifdef WAVE_CONFIG_USE_RTL
				if (bidi_text) {
					TString_Unlock(bidi_text);
					TString_Delete(bidi_text);
				}
#endif
				TGraphics_SetClipRect(in_g, &oclip);
				TString_Unlock(text);
			}
	
			/* draw separator */
			if ((flag & WAVE_LISTCOMPO_ITEM_SEPARATOR)  && !TListCompo_LineInfo(self, index, 0, slim_nil)) {
				TColor lt, rb;
				TRect r;

				TRect_SetRect(&r, &r0);
				r.fY += r.fHeight / 2 - 1;
				r.fHeight = 1;
				r.fX += style->fTextMargin[SLIM_EDGE_LEFT];
				r.fWidth -= WAVE_EDGE_WIDTH(style->fTextMargin);
				TWave_Graphics_Calc3DColor(TWnd_Wave(self), style->fItemTextColor[0], slim_true, &lt, &rb);
				TGraphics_SetColor(in_g, rb);
				TGraphics_FillRect(in_g, &r);
				r.fY++;
				TGraphics_SetColor(in_g, lt);
				TGraphics_FillRect(in_g, &r);
			}
			index++;
			r0.fY += r0.fHeight;
			if (index < items)
				r0.fHeight = TListCompo_ItemHeightByIndex(self, index);
			else
				r0.fHeight = height;
		}
	}
}

/* class's window behavior function */
static slim_bool
TMenuCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TMenuCompoAuxData *auxdata;
	slim_bool ret;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleInitialize);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	MenuCompo_ItemListInitialize(&auxdata->fItems);
	auxdata->fActionReceiver = slim_nil;
	auxdata->fStyle = TWave_MenuCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_MenuCompo_ClassMode(TWnd_Wave(self));
	auxdata->fMinWidth = 0;
	auxdata->fMaxWidth = 0;
	auxdata->fMinHeight = 0;
	auxdata->fMaxHeight = 0;
	auxdata->fMenuCompo_CheckImage = slim_nil;
	auxdata->fMenuCompo_SubMenuImage = slim_nil;
#ifdef WAVE_CONFIG_USE_RTL
	auxdata->fMenuCompo_SubMenuRTLImage = slim_nil;
#endif
	auxdata->fMenuCompo_LessImage = slim_nil;
	auxdata->fMenuCompo_MoreImage = slim_nil;
	TMenuCompo_UnlockAuxData(self, ctx);

	/* Base Compo's InitializeHandler must be called */
	ret = WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
	/* override ListCompo Style */
	TListCompo_SetStyle(self, &auxdata->fStyle->fListCompoStyle);
	TListCompo_SetMode(self, &auxdata->fMode->fListCompoMode);
	return ret;
}

static slim_bool
TMenuCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItemListVisit visit;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;
	if (MenuCompo_ItemListBeginVisit(list, slim_pix_nil, &visit)) {
		TMenuCompoItem *pItem = MenuCompo_ItemListVisitFirst(list, &visit);
		while (pItem != slim_nil) {
			if (pItem->fSubMenu) {
				TWnd_Delete(pItem->fSubMenu);
			}
			pItem = MenuCompo_ItemListVisitNext(list, &visit);
		}
		MenuCompo_ItemListEndVisit(list, &visit);
	}
	MenuCompo_ItemListFinalize(&auxdata->fItems);
	if (auxdata->fMenuCompo_CheckImage) {
		TWWWPixelMap_Finalize(auxdata->fMenuCompo_CheckImage);
		slim_memory_free(auxdata->fMenuCompo_CheckImage);
		auxdata->fMenuCompo_CheckImage = slim_nil;
	}
	if (auxdata->fMenuCompo_SubMenuImage) {
		TWWWPixelMap_Finalize(auxdata->fMenuCompo_SubMenuImage);
		slim_memory_free(auxdata->fMenuCompo_SubMenuImage);
		auxdata->fMenuCompo_SubMenuImage = slim_nil;
	}
#ifdef WAVE_CONFIG_USE_RTL
	if (auxdata->fMenuCompo_SubMenuRTLImage) {
		TWWWPixelMap_Finalize(auxdata->fMenuCompo_SubMenuRTLImage);
		slim_memory_free(auxdata->fMenuCompo_SubMenuRTLImage);
		auxdata->fMenuCompo_SubMenuRTLImage = slim_nil;
	}
#endif
	if (auxdata->fMenuCompo_LessImage) {
		TWWWPixelMap_Finalize(auxdata->fMenuCompo_LessImage);
		slim_memory_free(auxdata->fMenuCompo_LessImage);
		auxdata->fMenuCompo_LessImage = slim_nil;
	}
	if (auxdata->fMenuCompo_MoreImage) {
		TWWWPixelMap_Finalize(auxdata->fMenuCompo_MoreImage);
		slim_memory_free(auxdata->fMenuCompo_MoreImage);
		auxdata->fMenuCompo_MoreImage = slim_nil;
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	/* Base Compo's FinalizeHandler must be called */
	return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
}

static slim_bool
TMenuCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index, action;
	TEvent e;

	SLIM_ENTER(TMenuCompo_HandleMouseUp);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&e, 0, sizeof(TEvent));
#endif

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
	if (index >= 0) {
		if (TListCompo_ItemFlag(self, index) & (WAVE_LISTCOMPO_ITEM_SEPARATOR | WAVE_LISTCOMPO_ITEM_DISABLED))
			return slim_true;
		if (index != TListCompo_CurrentSelectedItemIndex(self)) {
			TListCompo_SetCurrentSelectedItem(self, index);
		}
		action = WAVE_LISTCOMPO_ACTION_EXIT_OK;
	} else {
		action = WAVE_LISTCOMPO_ACTION_EXIT_CANCEL;
	}
	TListCompo_SetSelecting(self, slim_false);
	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = self;
	e.fKeyCode = action;
	e.fKeyChar = WAVE_COMPO_TYPE_MENU;
	e.fArg = (slim_opaque)action;
	TWnd_PostEvent(self, &e);
	return slim_true;
}

static slim_bool
TMenuCompo_HandleFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	TRect frame;
	TWnd parent;
	TEvent e;

	SLIM_ENTER(TMenuCompo_HandleFrameMouseDown);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_ScrollFrameMouseDown(self, in_x, in_y))
		return slim_true;

	TWnd_FrameRectX(self, &frame, self);
	TRect_Offset0(&frame);
	if (TRect_IsPointIn(&frame, in_x, in_y))
		return slim_true;

	TListCompo_SetSelecting(self, slim_false);
	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = self;
	e.fKeyCode = WAVE_LISTCOMPO_ACTION_EXIT_CANCEL;
	e.fKeyChar = WAVE_COMPO_TYPE_MENU;
	e.fArg = (slim_opaque)WAVE_LISTCOMPO_ACTION_EXIT_CANCEL;
	TWnd_SendEvent(self, &e);

	/* If this is a sub-menu,  post event to parent menu. */
	parent = TMenuCompo_LocateAuxData(self, ctx)->fParentMenu;
	TMenuCompo_UnlocateAuxData(self, ctx);
	if (parent) {
		TWnd_FrameRectX(self, &frame, self);

		e.fTarget = parent;
		e.fX = in_x + frame.fX;
		e.fY = in_y + frame.fY;
		TWnd_TransPoint(self, &e.fX, &e.fY, parent);
		e.fArg = slim_nil;
		if (TWnd_InsideContent(parent, e.fX, e.fY))
			e.fID = SLIM_EVENT_MOUSEDOWN;
		else {
			TWnd_FrameRectX(parent, &frame, parent);
			e.fX -= frame.fX;
			e.fY -= frame.fY;
			e.fID = SLIM_EVENT_FRAMEMOUSEDOWN;
		}
		TWnd_PostEvent(parent, &e);
		return slim_true;
	}
	return slim_true;
}

static slim_bool
TMenuCompo_HandleFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TRect frame;

	SLIM_ENTER(TMenuCompo_HandleFrameMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
	if (TWnd_ScrollFrameMouseUp(self, in_x, in_y))
		return slim_true;

	TWnd_FrameRectX(self, &frame, self);
	TRect_Offset0(&frame);
	if (TRect_IsPointIn(&frame, in_x, in_y))
		return slim_true;
	return slim_true;
}

static slim_bool
TMenuCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;

	SLIM_ENTER(TMenuCompo_HandleMouseMove);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
	if (index >= 0) {
		if (index != TListCompo_CurrentSelectedItemIndex(self)
			&& !(TListCompo_ItemFlag(self, index) & WAVE_LISTCOMPO_ITEM_SEPARATOR)) {
			TListCompo_SetCurrentSelectedItem(self, index);
		}
	}
	return slim_true;
}

static slim_bool
TMenuCompo_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	TMenuCompoAuxData *auxdata;
	TWnd receiver, subMenu, parentMenu;
	TEvent e;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleAction);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&e, 0, sizeof(TEvent));
#endif
	auxdata = TMenuCompo_LocateAuxData(self, ctx);
	receiver = auxdata->fActionReceiver;
	parentMenu = auxdata->fParentMenu;
	TMenuCompo_UnlocateAuxData(self, ctx);

	if (in_type == -1){
		/* accelerator exit */
		SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
		TListCompo_SetSelecting(self, slim_false);
		TWave_ReleaseCapture(TWnd_Wave(self));
		if (parentMenu) {
			e.fID = SLIM_EVENT_ACTION;
			e.fTarget = parentMenu;
			e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_OK;
			e.fKeyChar = WAVE_COMPO_TYPE_MENU;
			e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_OK;
			TWnd_PostEvent(parentMenu, &e);
		}
		if (receiver) {
			e.fID = SLIM_EVENT_ACTION;
			e.fTarget = receiver;
			e.fKeyCode = in_action;
			e.fKeyChar = WAVE_COMPO_TYPE_MENU;
			e.fArg = (slim_opaque)-1;	/* from Accelerator */
			TWnd_PostEvent(receiver, &e);
		}
		TWnd_Hide(self);
		return slim_true;
	}

	switch ((slim_int)in_action) {
	case WAVE_MENUCOMPO_SUB_EXIT_OK:
		TWnd_Hide(self);
		return slim_true;

	case WAVE_MENUCOMPO_SUB_EXIT_CANCEL:
	case WAVE_MENUCOMPO_SUB_EXIT_FOCUS:
	case WAVE_MENUCOMPO_SUB_EXIT_DISABLE:
		if (TWave_ActiveWnd(TWnd_Wave(self)) == self) {
			TWnd_SetCapture(self);
			TListCompo_SetSelecting(self, slim_true);
			return slim_true;
		} else {
			if (parentMenu) {
				e.fID = SLIM_EVENT_ACTION;
				e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_CANCEL;
				e.fKeyChar = WAVE_COMPO_TYPE_MENU;
				e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_CANCEL;
				e.fTarget = parentMenu;
				TWnd_SendEvent(parentMenu, &e);
			}
			TWnd_Hide(self);
			return slim_true;
		}

	case WAVE_LISTCOMPO_ACTION_EXIT_OK:
		{
			slim_int index, id;
			TEvent e;
			slim_pix pix;
			TMenuCompoItem *pItem;

			SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
			slim_memset(&e, 0, sizeof(TEvent));
#endif
			TWave_ReleaseCapture(TWnd_Wave(self));

			index = TListCompo_CurrentSelectedItemIndex(self);
			auxdata = TMenuCompo_LocateAuxData(self, ctx);
			pix = MenuCompo_ItemListNth(&auxdata->fItems, index);
			pItem = MenuCompo_ItemListLocateItem(&auxdata->fItems, pix);
			id = pItem->fID;
			subMenu = pItem->fSubMenu;
			MenuCompo_ItemListUnlocateItem(&auxdata->fItems, pix);
			TMenuCompo_UnlocateAuxData(self, ctx);

			if (subMenu) {
				TRect r;
				slim_int x, y;
				index = index - TListCompo_TopIndex(self);
				TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
				TWnd_FrameLocX(subMenu, &x, &y, subMenu);
				x = r.fX + r.fWidth;
				TWnd_ContentRectX(self, &r, TWnd_DesktopWnd(self));
				y += index * TListCompo_ItemHeight(self) + r.fY;

				TMenuCompo_DoPopup(subMenu, WAVE_MENUCOMPO_FLAG_LAYOUT_AUTOMATICALIGN, x, y, slim_nil);
			} else {
				if (parentMenu) {
					e.fID = SLIM_EVENT_ACTION;
					e.fTarget = parentMenu;
					e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_OK;
					e.fKeyChar = WAVE_COMPO_TYPE_MENU;
					e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_OK;
					TWnd_PostEvent(parentMenu, &e);
				}
				if (receiver) {
					e.fID = SLIM_EVENT_ACTION;
					e.fTarget = receiver;
					e.fKeyCode = id;
					e.fKeyChar = WAVE_COMPO_TYPE_MENU;
					e.fArg = (slim_opaque)id;
					TWnd_PostEvent(receiver, &e);
				}
				TWnd_Hide(self);
			}
			return slim_true;
		}

	case WAVE_LISTCOMPO_ACTION_EXIT_CANCEL:
		SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
		TWave_ReleaseCapture(TWnd_Wave(self));
		if (parentMenu) {
			e.fID = SLIM_EVENT_ACTION;
			e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_CANCEL;
			e.fKeyChar = WAVE_COMPO_TYPE_MENU;
			e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_CANCEL;
			e.fTarget = parentMenu;
			TWnd_PostEvent(parentMenu, &e);
		}
		TWnd_Hide(self);
		return slim_true;
	case WAVE_LISTCOMPO_ACTION_EXIT_FOCUS:
		if (TWave_CaptureWnd(TWnd_Wave(self)) == self)
			TWave_ReleaseCapture(TWnd_Wave(self));
		if (parentMenu) {
			e.fID = SLIM_EVENT_ACTION;
			e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_FOCUS;
			e.fKeyChar = WAVE_COMPO_TYPE_MENU;
			e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_FOCUS;
			e.fTarget = parentMenu;
			TWnd_SendEvent(parentMenu, &e);
		}
		TWnd_Hide(self);
		return slim_true;
	case WAVE_LISTCOMPO_ACTION_EXIT_DISABLE:
		SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
		TWave_ReleaseCapture(TWnd_Wave(self));
		if (parentMenu) {
			e.fID = SLIM_EVENT_ACTION;
			e.fKeyCode = WAVE_MENUCOMPO_SUB_EXIT_DISABLE;
			e.fKeyChar = WAVE_COMPO_TYPE_MENU;
			e.fArg = (slim_opaque)WAVE_MENUCOMPO_SUB_EXIT_DISABLE;
			e.fTarget = parentMenu;
			TWnd_PostEvent(parentMenu, &e);
		}
		TWnd_Hide(self);
		return slim_true;
	case WAVE_LISTCOMPO_ACTION_SELCHANGED:
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	return slim_true;
}

static slim_bool
TMenuCompo_HandleKeyEvent(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TMenuCompo_HandleKeyEvent);

	if (in_keycode == SLIM_VK_RIGHT) {
		TMenuCompoAuxData *auxdata;
		slim_int cur;
		slim_pix pix;

		cur = TListCompo_CurrentSelectedItemIndex(self);
		auxdata = TMenuCompo_LocateAuxData(self, ctx);
		pix = MenuCompo_ItemListNth(&auxdata->fItems, cur);
		if (pix != slim_pix_nil) {
			TWnd submenu;
			
			submenu = MenuCompo_ItemListLocateItem(&auxdata->fItems, pix)->fSubMenu;
			MenuCompo_ItemListUnlocateItem(&auxdata->fItems, pix);

			if (submenu)
				in_event->fKeyCode = SLIM_VK_ENTER;
		}
		TMenuCompo_UnlocateAuxData(self, ctx);
	} else if (in_keycode == SLIM_VK_LEFT) {
		TMenuCompoAuxData *auxdata;

		auxdata = TMenuCompo_LocateAuxData(self, ctx);
		if (auxdata->fParentMenu)
			in_event->fKeyCode = SLIM_VK_ESCAPE;
		TMenuCompo_UnlocateAuxData(self, ctx);
	} else if (in_keycode >= SLIM_VK_0 && in_keycode <= SLIM_VK_9 && in_event->fID == SLIM_EVENT_KEYPRESS) {
		TMenuCompoAuxData *auxdata;
		TEvent e;
		slim_int i;

		auxdata = TMenuCompo_LockAuxData(self, ctx);
		if (in_modifiers == auxdata->fMode->fListCompoMode.fShortCutModifiers) {
			if (in_keycode == SLIM_VK_0)
				i = 9;
			else
				i = in_keycode - SLIM_VK_1;
			if (TListCompo_Items(self) > i) {
				TListCompo_SetCurrentSelectedItem(self, i);

				e = *in_event;
				e.fKeyCode = SLIM_VK_ENTER;
				e.fKeyChar = 0;
				e.fModifiers = 0;

				TMenuCompo_UnlockAuxData(self, ctx);

				(void)WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, &e);
				return slim_true;
			}
		}
		TMenuCompo_UnlockAuxData(self, ctx);
	}
	(void)WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
	/* Don't pass key event to parent window while menu popup */
	return slim_true;
}

static slim_bool
TMenuCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TColor bgcolor;

	SLIM_ENTER(TListCompo_HandlePaint);

	/* content background (even items background) */
	TWnd_ContentRect(self, &r);
	bgcolor = TListCompo_Style(self)->fItemBackgroundColor[0];
	TGraphics_SetColor(in_g, bgcolor);
	TGraphics_FillRect(in_g, &r);
	/* items */
	TMenuCompo_DrawItems(self, in_g);
	return slim_true;
}

static slim_bool
TMenuCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	slim_int scrollbar_style;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TColor framecolor;
#endif
	TRect r, rr;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TGUIStyle *pStyle;*/
#else
	TGUIStyle *pStyle;
#endif
	TMenuCompoAuxData *auxdata;
	TMenuCompoStyle *compostyle;
	TMenuCompoMode *mode;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleFramePaint);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TWnd_Style(self);
#else
	pStyle = TWnd_Style(self);
#endif
	TWnd_FrameRectX(self, &r, self);
	TWnd_ContentRectX(self, &rr, self);
	TRect_Offset0(&r);

	auxdata = TMenuCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	mode = auxdata->fMode;
	scrollbar_style = mode->fScrollBarStyle;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	framecolor = compostyle->fFrameColor;
#endif
	TMenuCompo_UnlocateAuxData(self, ctx);

	/* margin (focused condition) */
	TGraphics_SetColor(in_g, compostyle->fFrameColor);
	TGraphics_FrameRectEdges(in_g, &r, compostyle->fListCompoStyle.fMargin);
	TRect_InsetEdgesA(&r, compostyle->fListCompoStyle.fMargin);

	if ((TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL)
		&& scrollbar_style == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC) {
		/* only when self is showing, this can be called. */
		slim_int items, maxrows, min, max, top;

		min = 0;
		max = TWnd_ScrollVRes(self);
		items = TMenuCompo_Items(self);
		top = TListCompo_TopIndex(self);
		if (items > 0) {
			min = Wnd_ScrollRatio(max, top, items);
			maxrows = TListCompo_MaxRows(self);
			if (top + maxrows < items) {
				max = Wnd_ScrollRatio(max, top + maxrows, items);
			}
		}
		TWnd_ScrollSetPos(self, slim_false, min, max);
	}
	TWnd_ScrollDraw(self, in_g);

	return slim_true;
}

static slim_bool
TMenuCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleGotFocus);

	return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
}

static slim_bool
TMenuCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleLostFocus);

	return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
}

static slim_bool
TMenuCompo_HandleCalcScrollRects(TWnd self, slim_bool in_horizontal, TRect *out_r, TRect *inout_contents, slim_int *out_result, TEvent *in_event)
{
	/* out_r should point to TRect[WAVE_SCROLLRECTS] or more */
	slim_int flag, btnheight, xmargin, ymargin, itemheight;
	TRect contents, frame;
	TFontMetrics met;
	TGraphics g;
	TWave *wave;
	TWnd desktop;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleCalcScrollRects);

	if (TMenuCompo_LocateAuxData(self, ctx)->fMode->fScrollBarStyle == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC) {
		TMenuCompo_UnlocateAuxData(self, ctx);
		return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
	}
	TMenuCompo_UnlocateAuxData(self, ctx);

	wave = TWnd_Wave(self);
	*out_result = 0;
	TWnd_CreateTemporaryGraphics(self, &g);
	TGraphics_FontMetrics(&g, TGraphics_Font(&g), &met);
	TWave_MenuCompo_MinSize(wave, TWave_GUIStyle_SystemStyle(wave), TMenuCompo_Style(self), &xmargin, &ymargin, &itemheight);
	xmargin /= 2;
	ymargin /= 2;
	itemheight += met.fHeight;
	btnheight = itemheight / 2;

	flag = TWnd_Flag(self);
	if (inout_contents) {
		if (flag & WAVE_WNDFLAG_VSCROLL) {
			inout_contents->fY += btnheight;
			inout_contents->fHeight -= btnheight * 2;
		}
	}
	if ((in_horizontal && (flag & WAVE_WNDFLAG_HSCROLL) == 0)
		|| (!in_horizontal && (flag & WAVE_WNDFLAG_VSCROLL) == 0)) {
		return slim_true;
	}
	if (in_horizontal)
		return slim_true;

	desktop = TWnd_DesktopWnd(self);
	TWnd_ContentRectX(self, &contents, desktop);
	TWnd_FrameRectX(self, &frame, desktop);

	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_BAR], 0, 0, frame.fWidth, frame.fHeight);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], contents.fX - frame.fX, ymargin, contents.fWidth, btnheight);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], contents.fX - frame.fX, frame.fHeight - ymargin - btnheight, contents.fWidth, btnheight);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], 0, 0, 0, 0);

	*out_result = 1;
	return slim_true;
}

static slim_bool
TMenuCompo_HandleScrollPaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int flag, hit;
#else
	slim_int flag;
#endif
	TRect ra[WAVE_SCROLLRECTS];
	TMenuCompoAuxData *auxdata;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleScrollPaint);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	if (auxdata->fMode->fScrollBarStyle == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC) {
		TMenuCompo_UnlockAuxData(self, ctx);
		return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
	}

	flag = TWnd_Flag(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	hit = TWnd_ScrollHit(self);
#else
	TWnd_ScrollHit(self);
#endif
	if (TWnd_ScrollBarRects(self, slim_false, slim_false, &ra[0])) {
		slim_int color;
		TListCompoStyle *pStyle;
		TRect r, ir;
	
		pStyle = TListCompo_Style(self);
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		flag |= WAVE_WNDFLAG_VSCROLL;
		color = pStyle->fItemBackgroundColor[0];
		TGraphics_SetColor(in_g, color);

		/* Less Button */
		TRect_SetRect(&ir, &ra[WAVE_SCROLLRECT_LESSBUTTON]);
		TGraphics_FillRect(in_g, &ir);
		if (auxdata->fMenuCompo_LessImage) {
			TRect_SetXYWH(&r, 0, 0, auxdata->fMenuCompo_LessImage->fWidth, auxdata->fMenuCompo_LessImage->fHeight);
			ir.fX += (ir.fWidth - r.fWidth) / 2;
			ir.fY += (ir.fHeight - r.fHeight) / 2;
			ir.fWidth = r.fWidth;
			ir.fHeight = r.fHeight;
			TGraphics_BitBlt(in_g, &ir, auxdata->fMenuCompo_LessImage, &r);
		}

		/* More Button */
		TRect_SetRect(&ir, &ra[WAVE_SCROLLRECT_MOREBUTTON]);
		TGraphics_FillRect(in_g, &ir);
		if (auxdata->fMenuCompo_MoreImage) {
			TRect_SetXYWH(&r, 0, 0, auxdata->fMenuCompo_MoreImage->fWidth, auxdata->fMenuCompo_MoreImage->fHeight);
			ir.fX += (ir.fWidth - r.fWidth) / 2;
			ir.fY += (ir.fHeight - r.fHeight) / 2;
			ir.fWidth = r.fWidth;
			ir.fHeight = r.fHeight;
			TGraphics_BitBlt(in_g, &ir, auxdata->fMenuCompo_MoreImage, &r);
		}
	}
	TMenuCompo_UnlockAuxData(self, ctx);
	return slim_true;
}
static slim_bool
TMenuCompo_HandleHide(TWnd self, TEvent *in_event)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItemListVisit visit;
	TMenuCompoItem *pItem;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_HandleHide);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;

	if (MenuCompo_ItemListBeginVisit(list, slim_pix_nil, &visit)) {
		pItem = MenuCompo_ItemListVisitFirst(list, &visit);
		while (pItem != slim_nil) {
			if (pItem->fSubMenu){
				TWnd_Hide(pItem->fSubMenu);
			}
			pItem = MenuCompo_ItemListVisitNext(list, &visit);
		}
		MenuCompo_ItemListEndVisit(list, &visit);
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TMenuCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TWnd parent;
	slim_pix pix;
	slim_int flag, mask, cur;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	TMenuCompoAuxData *auxdata;

	SLIM_ENTER(TMenuCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TMenuCompo_HandleUpdateGuidance : %08x", self)); */

	(void)WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, inout_event);

	/* If someone already set guidance information, preserve this */
	flag = inout_event->fKeyCode;
	mask = inout_event->fKeyChar;

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	parent = auxdata->fActionReceiver;
	cur = TListCompo_CurrentSelectedItemIndex(self);
	pix = MenuCompo_ItemListNth(&auxdata->fItems, cur);
	if (pix != slim_pix_nil) {
		TWnd submenu = MenuCompo_ItemListLocateItem(&auxdata->fItems, pix)->fSubMenu;
		MenuCompo_ItemListUnlocateItem(&auxdata->fItems, pix);
		if (submenu) {
			flag |= SLIM_GUIDANCE_RIGHT;
			mask |= SLIM_GUIDANCE_RIGHT;
		}
	}
	if (auxdata->fParentMenu) {
		flag |= SLIM_GUIDANCE_LEFT;
		mask |= SLIM_GUIDANCE_LEFT;
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	inout_event->fKeyCode = flag;
	inout_event->fKeyChar = mask;
	inout_event->fModifiers = WAVE_COMPO_TYPE_MENU;
	inout_event->fArg = self;

	if (parent) {
		TWnd_SendEvent(parent, inout_event);
		return slim_true;
	}
	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

static slim_bool
TMenuCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TMenuCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TMenuCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TMenuCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TMenuCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TMenuCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TMenuCompo_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TMenuCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TMenuCompo_HandleFrameMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TMenuCompo_HandleFrameMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TMenuCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TMenuCompo_HandleKeyEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TMenuCompo_HandleKeyEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCSCROLLRECTS, in_event, TMenuCompo_HandleCalcScrollRects);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAINT, in_event, TMenuCompo_HandleScrollPaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TMenuCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TMenuCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_HIDE, in_event, TMenuCompo_HandleHide);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TMenuCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
			return WAVE_BASE_WBP(self, &ctx->fMenuCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_MenuCompo_RegisterClass(TWave *in_wave)
{
	TWndClassHandle base;
	TMenuCompoContext *ctx;
		
	SLIM_ENTER(TWave_MenuCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TMenuCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_MENU, (slim_opaque)ctx);
	base = TWave_ListCompo_ClassHandle(in_wave);
	ctx->fMenuCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fMenuCompoClass, base,
									sizeof(TMenuCompoAuxData), TMenuCompo_WndBehaviorProc);
	ctx->fMenuCompoClass.fClassStyle = (slim_opaque)&ctx->fMenuCompoStyle;
	ctx->fMenuCompoClass.fClassMode = (slim_opaque)&ctx->fMenuCompoMode;
	ctx->fMenuCompoStyle.fFrameColor = SLIM_COLOR_BLACK;
	ctx->fMenuCompoMode.fScrollBarStyle = WAVE_MENUCOMPO_SCROLLBAR_STYLE_WINDOWS;
	ctx->fMenuCompoMode.fDisableCheckMark = slim_true;

	TWave_WndClass_SetClassName(in_wave, ctx->fMenuCompoClassHandle, SLIM_T("Menu"));

	MenuCompo_CreateImageResource(in_wave, &ctx->fMenuCompo_CheckImageInstance,
			SLIM_WWWPIXMAP_ARGB32, 12, 12, (slim_byte *)cWave_MenuCompo_CheckImageResource);
	MenuCompo_CreateImageResource(in_wave, &ctx->fMenuCompo_SubMenuImageInstance,
			SLIM_WWWPIXMAP_ARGB32, 12, 12, (slim_byte *)cWave_MenuCompo_SubMenuImageResource);
#ifdef WAVE_CONFIG_USE_RTL
	MenuCompo_CreateImageResource(in_wave, &ctx->fMenuCompo_SubMenuRTLImageInstance,
			SLIM_WWWPIXMAP_ARGB32, 12, 12, (slim_byte *)cWave_MenuCompo_SubMenuRTLImageResource);
#endif
	MenuCompo_CreateImageResource(in_wave, &ctx->fMenuCompo_MoreImageInstance,
			SLIM_WWWPIXMAP_ARGB32, 12, 6, (slim_byte *)cWave_MenuCompo_MoreImageResource);
	MenuCompo_CreateImageResource(in_wave, &ctx->fMenuCompo_LessImageInstance,
			SLIM_WWWPIXMAP_ARGB32, 12, 6, (slim_byte *)cWave_MenuCompo_LessImageResource);

	slim_memcpy(&ctx->fMenuCompoStyle.fListCompoStyle, TWave_ListCompo_ClassStyle(in_wave), sizeof (TListCompoStyle));
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[0] = SLIM_COLOR_LIGHTGRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[1] = SLIM_COLOR_ORANGE;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[2] = SLIM_COLOR_LIGHTGRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[3] = SLIM_COLOR_ORANGE;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[4] = SLIM_COLOR_LIGHTGRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[5] = SLIM_COLOR_ORANGE;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[6] = SLIM_COLOR_LIGHTGRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemBackgroundColor[7] = SLIM_COLOR_ORANGE;

	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[0] = SLIM_COLOR_BLACK;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[1] = SLIM_COLOR_WHITE;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[2] = SLIM_COLOR_GRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[3] = SLIM_COLOR_GRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[4] = SLIM_COLOR_BLACK;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[5] = SLIM_COLOR_WHITE;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[6] = SLIM_COLOR_GRAY;
	ctx->fMenuCompoStyle.fListCompoStyle.fItemTextColor[7] = SLIM_COLOR_GRAY;

	ctx->fMenuCompoMode.fListCompoMode.fPageScrollPolicy = WAVE_LISTCOMPO_PAGESCROLL_FULL0;
	ctx->fMenuCompoMode.fListCompoMode.fOnceExitInMultiple = slim_false;
	ctx->fMenuCompoMode.fListCompoMode.fCyclicScroll = slim_false;
	ctx->fMenuCompoMode.fListCompoMode.fDisableScrollBar = slim_false;
	ctx->fMenuCompoMode.fListCompoMode.fEnableTextFolding = slim_false;
#ifdef WAVE_CONFIG_USE_MARQUEE
	ctx->fMenuCompoMode.fListCompoMode.fMaxMarqueeCount = 0;
	ctx->fMenuCompoMode.fListCompoMode.fEnableMarquee = slim_false;
	ctx->fMenuCompoMode.fListCompoMode.fMarqueeFirstDelay = 1000;
	ctx->fMenuCompoMode.fListCompoMode.fMarqueeDelay = 500;
#endif
	ctx->fMenuCompoMode.fListCompoMode.fShortCutModifiers = -1;
	ctx->fMenuCompoMode.fListCompoMode.fFlag = WAVE_LISTCOMPO_MODE_NONE;
	ctx->fMenuCompoMode.fListCompoMode.fMinLines = 0;
	ctx->fMenuCompoMode.fListCompoMode.fMaxLines = 0;

	ctx->fMenuCompoStyle.fListCompoStyle.fMargin[SLIM_EDGE_LEFT] = 1;
	ctx->fMenuCompoStyle.fListCompoStyle.fMargin[SLIM_EDGE_TOP] = 1;
	ctx->fMenuCompoStyle.fListCompoStyle.fMargin[SLIM_EDGE_RIGHT] = 1;
	ctx->fMenuCompoStyle.fListCompoStyle.fMargin[SLIM_EDGE_BOTTOM] = 1;

	ctx->fMenuCompoStyle.fListCompoStyle.fTextMargin[SLIM_EDGE_LEFT] = 2;
	ctx->fMenuCompoStyle.fListCompoStyle.fTextMargin[SLIM_EDGE_TOP] = 2;
	ctx->fMenuCompoStyle.fListCompoStyle.fTextMargin[SLIM_EDGE_RIGHT] = 2;
	ctx->fMenuCompoStyle.fListCompoStyle.fTextMargin[SLIM_EDGE_BOTTOM] = 2;

	return &ctx->fMenuCompoClass;
}

void
TWave_MenuCompo_UnregisterClass(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	if (ctx) {
		TWWWPixelMap_Finalize(&ctx->fMenuCompo_CheckImageInstance);
		TWWWPixelMap_Finalize(&ctx->fMenuCompo_SubMenuImageInstance);
#ifdef WAVE_CONFIG_USE_RTL
		TWWWPixelMap_Finalize(&ctx->fMenuCompo_SubMenuRTLImageInstance);
#endif
		TWWWPixelMap_Finalize(&ctx->fMenuCompo_LessImageInstance);
		TWWWPixelMap_Finalize(&ctx->fMenuCompo_MoreImageInstance);
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_MENU, slim_nil);
}

TMenuCompoStyle *
TWave_MenuCompo_ClassStyle(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TWave_MenuCompo_ClassStyle);

	return (TMenuCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fMenuCompoClassHandle);
}

TMenuCompoStyle *
TWave_MenuCompo_ClassDefaultStyle(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TWave_MenuCompo_ClassDefaultStyle);

	return (TMenuCompoStyle *)&ctx->fMenuCompoStyle;
}

TMenuCompoMode *
TWave_MenuCompo_ClassMode(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TWave_MenuCompo_ClassMode);

	return (TMenuCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fMenuCompoClassHandle);
}

TWndClassHandle
TWave_MenuCompo_ClassHandle(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	return ctx->fMenuCompoClassHandle;
}


TWWWPixelMap *
TWave_MenuCompo_SubMenuImage(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TWave_MenuCompo_SubMenuImage);

	return (TWWWPixelMap *)&ctx->fMenuCompo_SubMenuImageInstance;
}

#ifdef WAVE_CONFIG_USE_RTL
TWWWPixelMap *
TWave_MenuCompo_SubMenuRTLImage(TWave *in_wave)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TWave_MenuCompo_SubMenuRTLImage);

	return (TWWWPixelMap *)&ctx->fMenuCompo_SubMenuRTLImageInstance;
}
#endif

TWnd
TWave_MenuCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	SLIM_ENTER(TWave_MenuCompo_New);
	return TWave_MenuCompo_NewWithFlag(in_wave, in_parent, in_bounds, 0, 0);
}

TWnd
TWave_MenuCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret, desktop;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_MENU);
	slim_int default_flag = 0;
	slim_int flag;

	SLIM_ENTER(TWave_MenuCompo_NewWithFlag);

	/* Don't pass in_parent to Wnd_New().
	   parent is not window parent but that is ActionEvent receiver window */
	desktop = TWave_ActiveDesktopWnd(in_wave);
	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, desktop, &ctx->fMenuCompoClass, slim_nil, 0, flag, in_bounds, slim_nil);
	if (ret) {
		TWWWPixelMap *pixmap;
		TScreen *s = TWnd_Screen(desktop);
		TMenuCompoAuxData *auxdata = TMenuCompo_LockAuxData(ret, ctx);

		auxdata->fActionReceiver = in_parent;
		/* check image */
		auxdata->fMenuCompo_CheckImage = slim_memory_alloc(sizeof(TWWWPixelMap));
		if (auxdata->fMenuCompo_CheckImage) {
			pixmap = &ctx->fMenuCompo_CheckImageInstance;
			if (!TWWWPixelMap_InitializePixelMap(auxdata->fMenuCompo_CheckImage,
					s->fPixelMapTypeA, pixmap->fWidth, pixmap->fHeight, pixmap)) {
				slim_memory_free(auxdata->fMenuCompo_CheckImage);
				auxdata->fMenuCompo_CheckImage = slim_nil;
			}
		}
		/* submenu image */
		auxdata->fMenuCompo_SubMenuImage = slim_memory_alloc(sizeof(TWWWPixelMap));
		if (auxdata->fMenuCompo_SubMenuImage) {
			pixmap = &ctx->fMenuCompo_SubMenuImageInstance;
			if (!TWWWPixelMap_InitializePixelMap(auxdata->fMenuCompo_SubMenuImage,
					s->fPixelMapTypeA, pixmap->fWidth, pixmap->fHeight, pixmap)) {
				slim_memory_free(auxdata->fMenuCompo_SubMenuImage);
				auxdata->fMenuCompo_SubMenuImage = slim_nil;
			}
		}
#ifdef WAVE_CONFIG_USE_RTL
		auxdata->fMenuCompo_SubMenuRTLImage = slim_memory_alloc(sizeof(TWWWPixelMap));
		if (auxdata->fMenuCompo_SubMenuRTLImage) {
			pixmap = &ctx->fMenuCompo_SubMenuRTLImageInstance;
			if (!TWWWPixelMap_InitializePixelMap(auxdata->fMenuCompo_SubMenuRTLImage,
					s->fPixelMapTypeA, pixmap->fWidth, pixmap->fHeight, pixmap)) {
				slim_memory_free(auxdata->fMenuCompo_SubMenuRTLImage);
				auxdata->fMenuCompo_SubMenuRTLImage = slim_nil;
			}
		}
#endif
		/* less image */
		auxdata->fMenuCompo_LessImage = slim_memory_alloc(sizeof(TWWWPixelMap));
		if (auxdata->fMenuCompo_LessImage) {
			pixmap = &ctx->fMenuCompo_LessImageInstance;
			if (!TWWWPixelMap_InitializePixelMap(auxdata->fMenuCompo_LessImage,
					s->fPixelMapTypeA, pixmap->fWidth, pixmap->fHeight, pixmap)) {
				slim_memory_free(auxdata->fMenuCompo_LessImage);
				auxdata->fMenuCompo_LessImage = slim_nil;
			}
		}
		/* more image */
		auxdata->fMenuCompo_MoreImage = slim_memory_alloc(sizeof(TWWWPixelMap));
		if (auxdata->fMenuCompo_MoreImage) {
			pixmap = &ctx->fMenuCompo_MoreImageInstance;
			if (!TWWWPixelMap_InitializePixelMap(auxdata->fMenuCompo_MoreImage,
					s->fPixelMapTypeA, pixmap->fWidth, pixmap->fHeight, pixmap)) {
				slim_memory_free(auxdata->fMenuCompo_MoreImage);
				auxdata->fMenuCompo_MoreImage = slim_nil;
			}
		}
		TMenuCompo_UnlockAuxData(ret, ctx);
		TListCompo_SetCurrentSelectedItem(ret, 0);
		TListCompo_SetSelecting(ret, slim_true);

		TWnd_SetSkinID(ret, WAVE_SKIN_MENU);
	}
	return ret;
}

/* re-layout menu.  all coordinate must be desktop coordinate. */
slim_bool
TMenuCompo_Layout(TWnd self, slim_int in_flag, slim_int in_x, slim_int in_y, TRect *in_bound)
{
	TFontMetrics met;
	TFont font;
	TGraphics g;
	slim_int index, items, max, max_width, scroll_height;
	slim_bool bCanRelayout;
	TMenuCompoAuxData *auxdata;
	TRect r, bound;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_Layout);

	auxdata = TMenuCompo_LockAuxData(self, ctx);

	TWnd_CreateTemporaryGraphics(self, &g);
	font = TGraphics_Font(&g);
	TGraphics_FontMetrics(&g, font, &met);

	if (!(in_flag & WAVE_MENUCOMPO_FLAG_NOAUTOSCROLL)) {
		/* At first,  layout w/o scrollbar */
		scroll_height = 0;
		bCanRelayout = slim_true;
		TWnd_AndFlag(self, ~WAVE_WNDFLAG_VSCROLL);
	} else {
		TRect r, c;
		slim_int min_width, min_height, item_height;

		scroll_height = 0;

		TWnd_CalcContentRect(self);
		TWave_MenuCompo_MinSize(TWnd_Wave(self), TWnd_Style(self), TMenuCompo_Style(self), &min_width, &min_height, &item_height);
		TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
		TWnd_ContentRect(self, &c);
		/* relayout with scrollbar */
		scroll_height = r.fHeight - c.fHeight - min_height;
		bCanRelayout = slim_false;
	}

relayout:
	/* Set item indent to display check image.
	 * At same time, calculate maximum item width to determine menu width */
	max = TMenuCompo_Items(self);
	max_width = -1;
	for (index = 0; index < max; index++) {
		TString text;
		slim_int width;
	
		text = TListCompo_ItemText(self, index);
		width = TGraphics_CharsWidth(&g, font, TString_Lock(text), 0, TString_Length(text));
		TString_Unlock(text);
		if (max_width < width + met.fHeight * 2)
			max_width = width + met.fHeight * 2;
		if (!auxdata->fMode->fDisableCheckMark)
			TListCompo_SetItemIndent(self, index, met.fHeight);
	}
	/* disable item image stretching */
	if (!auxdata->fMode->fDisableCheckMark)
		TListCompo_SetImageSize(self, 0, 0);

	/* calculate menu size */
	{
		slim_int h, min_width, min_height, max_height, item_height;
		TRect ra[4];

		items = TMenuCompo_Items(self);
		min_height = WAVE_EDGE_HEIGHT(auxdata->fStyle->fListCompoStyle.fMargin);
		min_width = WAVE_EDGE_WIDTH(auxdata->fStyle->fListCompoStyle.fMargin) + WAVE_EDGE_WIDTH(auxdata->fStyle->fListCompoStyle.fTextMargin);
		item_height = WAVE_EDGE_HEIGHT(auxdata->fStyle->fListCompoStyle.fTextMargin);
		min_height += scroll_height;
		max_width += min_width;
		max_height = min_height + items * (item_height + met.fHeight);
		if (auxdata->fMinWidth && auxdata->fMinWidth > max_width)
			max_width = auxdata->fMinWidth;
		if (auxdata->fMaxWidth && auxdata->fMaxWidth < max_width)
			max_width = auxdata->fMaxWidth;
		if (auxdata->fMinHeight && auxdata->fMinHeight > max_height)
			max_height = auxdata->fMinHeight;
		if (auxdata->fMaxHeight && auxdata->fMaxHeight < max_height)
			max_height = auxdata->fMaxHeight;

		TRect_SetXYWH(&ra[0], 0, 0, 0, 0);
		TRect_SetXYWH(&ra[1], 0, 0, 0, 0);
		TRect_SetXYWH(&ra[2], 0, 0, 0, 0);
		TRect_SetXYWH(&ra[3], 0, 0, 0, 0);
		/* left/top align */
		if (!(in_x + max_width > in_bound->fX + in_bound->fWidth
			  || in_y > in_bound->fY + in_bound->fHeight)) {
			h = SLIM_MIN(max_height, in_bound->fY + in_bound->fHeight - in_y);
			h = min_height + (h - min_height) / (item_height + met.fHeight) * (item_height + met.fHeight);
			TRect_SetXYWH(&ra[0], in_x, in_y, max_width, h);
		}
		/* right/top align */
		if (!(in_x - max_width < in_bound->fX
			  || in_y > in_bound->fY + in_bound->fHeight)) {
			h = SLIM_MIN(max_height, in_bound->fY + in_bound->fHeight - in_y);
			h = min_height + (h - min_height) / (item_height + met.fHeight) * (item_height + met.fHeight);
			TRect_SetXYWH(&ra[1], in_x - max_width, in_y, max_width, h);
		}
		/* left/bottom align */
		if (!(in_x + max_width > in_bound->fX + in_bound->fWidth
			  || in_y < in_bound->fY)) {
			h = SLIM_MIN(max_height, in_y - in_bound->fY);
			h = min_height + (h - min_height) / (item_height + met.fHeight) * (item_height + met.fHeight);
			TRect_SetXYWH(&ra[2], in_x, in_y - h, max_width, h);
		}
		/* right/bottom align */
		if (!(in_x - max_width < in_bound->fX
			  || in_y < in_bound->fY)) {
			h = SLIM_MIN(max_height, in_y - in_bound->fY);
			h = min_height + (h - min_height) / (item_height + met.fHeight) * (item_height + met.fHeight);
			TRect_SetXYWH(&ra[3], in_x - max_width, in_y - h, max_width, h);
		}

		if (in_flag & WAVE_MENUCOMPO_FLAG_LAYOUT_AUTOMATICALIGN) {
			TRect_SetXYWH(&bound, 0,0,0,0);
			if (ra[0].fWidth)
				TRect_SetRect(&bound, &ra[0]);
			if (ra[1].fWidth && ra[1].fHeight > bound.fHeight)
				TRect_SetRect(&bound, &ra[1]);
			if (ra[2].fWidth && ra[2].fHeight > bound.fHeight)
				TRect_SetRect(&bound, &ra[2]);
			if (ra[3].fWidth && ra[3].fHeight > bound.fHeight)
				TRect_SetRect(&bound, &ra[3]);
			if (TRect_IsEmpty(&bound)){
				TRect_SetXYWH(&bound, in_x, in_y, in_bound->fWidth, in_bound->fHeight);
				TRect_IntersectRect(&bound, in_bound, &bound);
			}
		} else {
			switch (in_flag & (WAVE_MENUCOMPO_FLAG_LAYOUT_RIGHTALIGN | WAVE_MENUCOMPO_FLAG_LAYOUT_BOTTOMALIGN)) {
			case 0:
				if (ra[0].fWidth == 0) {
					TMenuCompo_UnlockAuxData(self, ctx);
					return slim_false;
				}
				TRect_SetRect(&bound, &ra[0]);
				break;
			case WAVE_MENUCOMPO_FLAG_LAYOUT_RIGHTALIGN:
				if (ra[1].fWidth == 0) {
					TMenuCompo_UnlockAuxData(self, ctx);
					return slim_false;
				}
				TRect_SetRect(&bound, &ra[1]);
				break;
			case WAVE_MENUCOMPO_FLAG_LAYOUT_BOTTOMALIGN:
				if (ra[2].fWidth == 0) {
					TMenuCompo_UnlockAuxData(self, ctx);
					return slim_false;
				}
				TRect_SetRect(&bound, &ra[2]);
				break;
			case WAVE_MENUCOMPO_FLAG_LAYOUT_RIGHTALIGN | WAVE_MENUCOMPO_FLAG_LAYOUT_BOTTOMALIGN:
				if (ra[3].fWidth == 0) {
					TMenuCompo_UnlockAuxData(self, ctx);
					return slim_false;
				}
				TRect_SetRect(&bound, &ra[3]);
				break;
			}
		}
	}

	/* recalc content rects */
	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	if (r.fWidth == bound.fWidth
		&& r.fHeight == bound.fHeight)
		TWnd_CalcContentRect(self);
	else
		TWnd_Reshape(self, &bound);
	TWnd_Move(self, bound.fX, bound.fY);


	{	/* update scrollbar status */
		slim_int min, max, top, maxrows;

		min = 0;
		max = TWnd_ScrollVRes(self);
		if (items > 0) {
			top = TListCompo_TopIndex(self);
			min = Wnd_ScrollRatio(max, top, items);
			maxrows = TListCompo_MaxRows(self);
			if (maxrows < items) {
				if (!(in_flag & WAVE_MENUCOMPO_FLAG_NOAUTOSCROLL)) {
					TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
					TWnd_CalcContentRect(self);
					if (bCanRelayout) {
						TRect c;
						slim_int min_width, min_height, item_height;

						bCanRelayout = slim_false;
						TWave_MenuCompo_MinSize(TWnd_Wave(self), TWnd_Style(self), TMenuCompo_Style(self), &min_width, &min_height, &item_height);
						TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
						TWnd_ContentRect(self, &c);
						/* relayout with scrollbar */
						scroll_height = r.fHeight - c.fHeight - min_height;
						goto relayout;
					}
				}
			} else {
				if (!(in_flag & WAVE_MENUCOMPO_FLAG_NOAUTOSCROLL)) {
					TWnd_AndFlag(self, ~WAVE_WNDFLAG_VSCROLL);
				}
			}
			if (top + maxrows < items) {
				max = Wnd_ScrollRatio(max, top + maxrows, items);
			}
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL)
			TWnd_ScrollSetPos(self, slim_false, min, max);
	}

	TMenuCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TMenuCompo_ItemNew(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id, slim_int in_index)
{
	return TMenuCompo_ItemNewWithFlag(self, in_s, in_len, in_id, in_index, 0);
}

slim_bool
TMenuCompo_ItemNewWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id, slim_int in_index, slim_int in_flag)
{
	slim_pix pix;
	slim_bool ret;
	slim_int  index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem item;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TMenuCompo_ItemNew);

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_s != slim_nil);

	index = TListCompo_CurrentSelectedItemIndex(self);
	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;

	ret = TListCompo_AddItemWithFlag(self, in_s, in_len, in_index, in_flag);
	if (ret) {
		item.fID = in_id;
		item.fSubMenu = slim_nil;
		if (in_index < 0) {
			SLIM_ASSERT(in_index == -1);
			in_index = MenuCompo_ItemListLength(list);
			pix = MenuCompo_ItemListAppend(list, &item);
		} else {
			if (in_index == 0) {
				pix = MenuCompo_ItemListPrepend(list, &item);
			} else {
				SLIM_ASSERT(in_index >= 0 && in_index < MenuCompo_ItemListLength(list));
				pix = MenuCompo_ItemListNth(list, in_index);
				pix = MenuCompo_ItemListInsertBefore(list, pix, &item);
			}
		}
		if (pix == slim_pix_nil) {
			TListCompo_DeleteItem(self, in_index);
		} else {
			TListCompo_SetItemData(self, in_index, (slim_opaque)in_index); /* need this? */
		}
	}
	TMenuCompo_UnlockAuxData(self, ctx);
	TListCompo_SetCurrentSelectedItem(self, index);
	return ret;
}

slim_bool
TMenuCompo_SeparatorNew(TWnd self, slim_int in_index)
{
	slim_bool ret;

	SLIM_ENTER(TMenuCompo_SeparatorNew);

	ret = TMenuCompo_ItemNew(self, SLIM_T(""), 0, 0, in_index);
	if (ret) {
		if (in_index < 0)
			in_index = TMenuCompo_Items(self) - 1;
		TListCompo_SetItemFlag(self, in_index, TListCompo_ItemFlag(self, in_index) | WAVE_LISTCOMPO_ITEM_SEPARATOR);
	}
	return ret;
}

void
TMenuCompo_ItemDelete(TWnd self, slim_int in_id)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	SLIM_ENTER(TMenuCompo_ItemDelete);

	SLIM_ASSERT(self != slim_nil);

	index = TMenuCompo_ItemIndex(self, in_id, slim_nil);
	if (index >= 0) {
		TListCompo_DeleteItem(self, index);
		auxdata = TMenuCompo_LockAuxData(self, ctx);
		list = &auxdata->fItems;
		MenuCompo_ItemListRemove(list, MenuCompo_ItemListNth(list, index));
		TMenuCompo_UnlockAuxData(self, ctx);
	}
}

slim_int
TMenuCompo_Items(TWnd self)
{
	slim_int ret;
	TMenuCompoAuxData *auxdata;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_Items);

	SLIM_ASSERT(self != slim_nil);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	ret = MenuCompo_ItemListLength(&auxdata->fItems);
	TMenuCompo_UnlockAuxData(self, ctx);
	
	return ret;
}

slim_bool
TMenuCompo_ItemEnable(TWnd self, slim_int in_id)
{
	slim_int index;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemEnable);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0)
		return (TListCompo_ItemFlag(target, index) & WAVE_LISTCOMPO_ITEM_DISABLED) ? slim_false : slim_true;
	else
		return slim_false;
}

void
TMenuCompo_ItemSetEnable(TWnd self, slim_int in_id, slim_bool in_enable)
{
	slim_int index;
	slim_int flag;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemSetEnable);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0) {
		flag = TListCompo_ItemFlag(target, index);
		if (in_enable)
			flag &= ~WAVE_LISTCOMPO_ITEM_DISABLED;
		else
			flag |= WAVE_LISTCOMPO_ITEM_DISABLED;
		TListCompo_SetItemFlag(target, index, flag);
	}
	return;
}

slim_bool
TMenuCompo_ItemCheck(TWnd self, slim_int in_id)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem *pItem;
	slim_pix pix;
	slim_bool ret;
	TWnd target;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_ItemCheck);

	ret = slim_false;
	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index <= 0){
		auxdata = TMenuCompo_LockAuxData(target, ctx);
		list = &auxdata->fItems;
		pix = MenuCompo_ItemListNth(list, index);
		pItem = MenuCompo_ItemListLockItem(list, pix);
		if (pItem->fSubMenu == slim_nil) {
			if (TListCompo_ItemImage(target, index))
				ret = slim_true;
		}
		MenuCompo_ItemListUnlockItem(list, pix);
		TMenuCompo_UnlockAuxData(target, ctx);
	}
	return ret;
}

slim_bool
TMenuCompo_ItemID(TWnd self, slim_int in_index, slim_int *out_id)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	slim_pix pix;
	slim_int ret;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_ItemID);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;
	pix = MenuCompo_ItemListNth(list, in_index);
	ret = slim_false;
	if (pix != slim_pix_nil) {
		*out_id = MenuCompo_ItemListLocateItem(list, pix)->fID;
		MenuCompo_ItemListUnlocateItem(list, pix);
		ret = slim_true;
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	return ret;
}

slim_bool
TMenuCompo_SetItemID(TWnd self, slim_int in_index, slim_int in_id)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	slim_pix pix;
	slim_bool ret;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_SetItemID);

	ret = slim_false;
	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;
	pix = MenuCompo_ItemListNth(list, in_index);
	if (pix != slim_pix_nil) {
		MenuCompo_ItemListLocateItem(list, pix)->fID = in_id;
		MenuCompo_ItemListUnlocateItem(list, pix);
		ret = slim_true;
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	return ret;
}

void
TMenuCompo_ItemSetCheck(TWnd self, slim_int in_id, slim_bool in_check)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem *pItem;
	slim_pix pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool ret;
#endif
	TWnd target;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_ItemCheck);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0){
		auxdata = TMenuCompo_LockAuxData(target, ctx);
		SLIM_ASSERT((!auxdata->fMode->fDisableCheckMark));
		list = &auxdata->fItems;
		pix = MenuCompo_ItemListNth(list, index);
		pItem = MenuCompo_ItemListLockItem(list, pix);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		ret = slim_false;
#endif
		if (pItem->fSubMenu == slim_nil) {
			if (in_check)
				TListCompo_SetItemImage(target, index, auxdata->fMenuCompo_CheckImage);
			else
				TListCompo_SetItemImage(target, index, slim_nil);
		}
		MenuCompo_ItemListUnlockItem(list, pix);
		TMenuCompo_UnlockAuxData(target, ctx);
	}
}

void
TMenuCompo_ItemLinkSubMenu(TWnd self, slim_int in_id, TWnd in_submenu)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem *pItem;
	slim_pix pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool ret;
#endif
	TWnd target;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_ItemLinkSubMenu);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0){
		auxdata = TMenuCompo_LockAuxData(target, ctx);
		list = &auxdata->fItems;
		pix = MenuCompo_ItemListNth(list, index);
		if (pix != slim_pix_nil){
			pItem = MenuCompo_ItemListLockItem(list, pix);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
			ret = slim_false;
#endif
			if (pItem->fSubMenu == slim_nil) {
				TMenuCompo_LocateAuxData(in_submenu, ctx)->fParentMenu = self;
				TMenuCompo_UnlocateAuxData(in_submenu, ctx);
				pItem->fSubMenu = in_submenu;
			}
			MenuCompo_ItemListUnlockItem(list, pix);
		}
		TMenuCompo_UnlockAuxData(target, ctx);
	}
}

void
TMenuCompo_ItemUnlinkSubMenu(TWnd self, slim_int in_id)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem *pItem;
	TWnd subMenu;
	slim_pix pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool ret;
#endif
	TWnd target;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_ItemUnlinkSubMenu);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0){
		auxdata = TMenuCompo_LockAuxData(target, ctx);
		list = &auxdata->fItems;
		pix = MenuCompo_ItemListNth(list, index);
		pItem = MenuCompo_ItemListLockItem(list, pix);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		ret = slim_false;
#endif
		subMenu = pItem->fSubMenu;
		if (subMenu) {
			TMenuCompo_LocateAuxData(subMenu, ctx)->fParentMenu = slim_nil;
			TMenuCompo_UnlocateAuxData(subMenu, ctx);
			pItem->fSubMenu = slim_nil;
		}
		MenuCompo_ItemListUnlockItem(list, pix);
		TMenuCompo_UnlockAuxData(target, ctx);
	}
}

slim_int
TMenuCompo_DoPopup(TWnd self, slim_int in_flag, slim_int in_x, slim_int in_y, TRect *in_bound)
{
	TRect r;
	SLIM_ENTER(TMenuCompo_DoPopup);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == slim_nil);
	if (in_bound == slim_nil) {
		TWnd_ContentRectX(TWnd_DesktopWnd(self), &r, TWnd_DesktopWnd(self));
		in_bound = &r;
	}
	TMenuCompo_Layout(self, in_flag, in_x, in_y, in_bound);
	TWnd_Show(self);
	TListCompo_SetSelecting(self, slim_true);
	TWnd_SetCapture(self);
	return 0;
}

static slim_int
TMenuCompo_ItemIndex(TWnd self, slim_int in_id, TWnd *out_target)
{
	slim_int index, ret;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItemListVisit visit;
	TMenuCompoItem *pItem;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	TWnd target;
	SLIM_ENTER(TMenuCompo_ItemIndex);

	SLIM_ASSERT(self != slim_nil);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	list = &auxdata->fItems;

	index = ret = 0;
	target = slim_nil;
	if (MenuCompo_ItemListBeginVisit(list, slim_pix_nil, &visit)) {
		pItem = MenuCompo_ItemListVisitFirst(list, &visit);
		while (pItem != slim_nil) {
			if (pItem->fID == in_id)
				break;
			if (pItem->fSubMenu && out_target){
				ret = TMenuCompo_ItemIndex(pItem->fSubMenu, in_id, &target);
				if (target)
					break;
			}
			index++;
			pItem = MenuCompo_ItemListVisitNext(list, &visit);
		}
		MenuCompo_ItemListEndVisit(list, &visit);
		if (pItem == slim_nil)
			index = -1;
	}
	TMenuCompo_UnlockAuxData(self, ctx);

	if (target)
		index = ret;
	else if (index != -1)
		target = self;

	if (out_target)
		*out_target = target;
	
	return index;
}

void
TWave_MenuCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TMenuCompoStyle *in_compostyle, slim_int *out_width, slim_int *out_height, slim_int *out_itemheight)
{
	SLIM_ENTER(TWave_MenuCompo_MinSize);

	TWave_ListCompo_MinSize(in_wave, in_wndstyle, &in_compostyle->fListCompoStyle, &(TWave_MenuCompo_ClassMode(in_wave)->fListCompoMode), out_width, out_height, out_itemheight);
	if (out_width)
		*out_width -= in_wndstyle->fScroll.fScrollSize;
}

TWnd
TWave_MenuCompo_LoadTemplate(TWave *in_wave, TWnd in_listener, TMenuTemplate *in_templ)
{
	SLIM_ENTER(TMenuCompo_LoadTemplate);
	return TWave_MenuCompo_LoadTemplateWithFlag(in_wave, in_listener, in_templ, 0, 0);
}

TWnd
TWave_MenuCompo_LoadTemplateWithFlag(TWave *in_wave, TWnd in_listener, TMenuTemplate *in_templ, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TMenuItem *pItem;
	TWnd ret;
	TRect r;
	slim_int i;

	SLIM_ENTER(TMenuCompo_LoadTemplateWithFlag);

	SLIM_ASSERT(in_listener != slim_nil);
	SLIM_ASSERT(in_templ != slim_nil);
	if (in_listener == slim_nil || in_templ == slim_nil)
		return slim_nil;
	TRect_SetXYWH(&r, 0, 0, 100, 100);
	ret = TWave_MenuCompo_NewWithFlag(in_wave, in_listener, &r, in_wndflag_mask, in_wndflag);
	if (ret == slim_nil)
		return ret;
	TWnd_SetSkinID(ret, in_templ->fSkinID);
	pItem = in_templ->fItems;
	for (i = 0; i < in_templ->fNumItems; i++) {
		slim_char *caption;
		slim_int caplen;

		caplen = 0;
		caption = pItem->fCaption;
		if (caption)
			caplen = slim_strlen(caption);
		if (caplen) {
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(ret) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				TMenuCompo_ItemNewWithFlag(ret, caption, caplen, pItem->fID, -1, WAVE_LISTCOMPO_ITEM_RTL);
			} else
#endif
			TMenuCompo_ItemNew(ret, caption, caplen, pItem->fID, -1);
			if (pItem->fSubMenu) {
				TWnd sub;

				sub = TWave_MenuCompo_LoadTemplateWithFlag(in_wave, in_listener, pItem->fSubMenu, in_wndflag_mask, in_wndflag);
				if (sub)
					TMenuCompo_ItemLinkSubMenu(ret, pItem->fID, sub);
			}
		} else {
			TMenuCompo_SeparatorNew(ret, -1);
		}
		if (pItem->fDisabled)
			TMenuCompo_ItemSetEnable(ret, pItem->fID, slim_false);
		pItem++;
	}
	TListCompo_SetCurrentSelectedItem(ret, 0);
	return ret;
}

TMenuCompoStyle *
TMenuCompo_Style(TWnd self)
{
	TMenuCompoStyle *style;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_Style);

	style = TMenuCompo_LocateAuxData(self, ctx)->fStyle;
	TMenuCompo_UnlocateAuxData(self, ctx);

	return style;
}

TMenuCompoStyle *
TMenuCompo_SetStyle(TWnd self, TMenuCompoStyle *in_style)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoStyle *compostyle;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_SetStyle);

	auxdata = TMenuCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TListCompo_SetStyle(self, &in_style->fListCompoStyle);
	TMenuCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TMenuCompoMode *
TMenuCompo_Mode(TWnd self)
{
	TMenuCompoMode *mode;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_Mode);

	mode = TMenuCompo_LocateAuxData(self, ctx)->fMode;
	TMenuCompo_UnlocateAuxData(self, ctx);

	return mode;
}

TMenuCompoMode *
TMenuCompo_SetMode(TWnd self, TMenuCompoMode *in_mode)
{
	TMenuCompoAuxData *auxdata;
	TMenuCompoMode *compomode;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_SetMode);

	auxdata = TMenuCompo_LockAuxData(self, ctx);
	compomode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TListCompo_SetMode(self, &in_mode->fListCompoMode);
	TMenuCompo_UnlockAuxData(self, ctx);
	return compomode;
}

void
TMenuCompo_SetMinMaxWidth(TWnd self, slim_int in_minwidth, slim_int in_maxwidth)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	TMenuCompoAuxData *auxdata;

	SLIM_ENTER(TMenuCompo_SetLayoutOptions);

	auxdata = TMenuCompo_LocateAuxData(self, ctx);
	auxdata->fMinWidth = in_minwidth;
	auxdata->fMaxWidth = in_maxwidth;
	TMenuCompo_UnlocateAuxData(self, ctx);

	return;
}

void
TMenuCompo_SetMinMaxHeight(TWnd self, slim_int in_minheight, slim_int in_maxheight)
{
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);
	TMenuCompoAuxData *auxdata;

	SLIM_ENTER(TMenuCompo_SetMinMaxHeight);

	auxdata = TMenuCompo_LocateAuxData(self, ctx);
	auxdata->fMinHeight = in_minheight;
	auxdata->fMaxHeight = in_maxheight;
	TMenuCompo_UnlocateAuxData(self, ctx);

	return;
}

void
TMenuCompo_SetCurrentSelectedItemID(TWnd self, slim_int in_id)
{
	slim_int index;
	SLIM_ENTER(TMenuCompo_SetCurrentSelectedItemID);

	index = TMenuCompo_ItemIndex(self, in_id, slim_nil);
	TListCompo_SetCurrentSelectedItem(self, index);
	TListCompo_SetSelecting(self, slim_true);
}

slim_int
TMenuCompo_CurrentSelectedItemID(TWnd self)
{
	slim_int index, id;
	SLIM_ENTER(TMenuCompo_CurrentSelectedItemID);

	index = TListCompo_CurrentSelectedItemIndex(self);
	if (TMenuCompo_ItemID(self, index, &id))
		return id;
	return -1;
}

void
TMenuCompo_SetItemVisible(TWnd self, slim_int in_id)
{
	slim_int index, max, top;
	SLIM_ENTER(TMenuCompo_SetItemVisible);

	top = 0;
	index = TMenuCompo_ItemIndex(self, in_id, slim_nil);
	max = TListCompo_MaxRows(self);
	if (index >= max)
		top = index - (max - 1);
	TListCompo_SetTopIndex(self, top);
}

slim_bool
TMenuCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id)
{
	slim_int index;
	TWnd target;
	SLIM_ENTER(TMenuCompo_ReplaceItemText);	

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0)
		return TListCompo_ReplaceItemText(target, in_s, in_len, index);
	return slim_false;
}

TWnd
TMenuCompo_SubMenu(TWnd self, slim_int in_id)
{
	slim_int index;
	TMenuCompoAuxData *auxdata;
	TMenuCompoItemList *list;
	TMenuCompoItem *pItem;
	TWnd subMenu;
	slim_pix pix;
	TWnd target;
	TMenuCompoContext *ctx = (TMenuCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_MENU);

	SLIM_ENTER(TMenuCompo_IsSubMenu);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0){
		auxdata = TMenuCompo_LockAuxData(target, ctx);
		list = &auxdata->fItems;
		pix = MenuCompo_ItemListNth(list, index);
		pItem = MenuCompo_ItemListLockItem(list, pix);
		subMenu = pItem->fSubMenu;
		MenuCompo_ItemListUnlockItem(list, pix);
		TMenuCompo_UnlockAuxData(target, ctx);
		if (subMenu)
			return subMenu;
	}
	return slim_nil;
}

slim_bool
TMenuCompo_IsSubMenu(TWnd self, slim_int in_id)
{
	return (TMenuCompo_SubMenu(self, in_id) != slim_nil);
}

void
TMenuCompo_ItemSetImage(TWnd self, slim_int in_id, TWWWPixelMap *in_pixelmap)
{
	slim_int index;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemSetImage);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0) {
		TListCompo_SetItemImage(target, index, in_pixelmap);
	}
}

TWWWPixelMap*
TMenuCompo_ItemImage(TWnd self, slim_int in_id)
{
	TWWWPixelMap *image = slim_nil;
	slim_int index;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemImage);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0) {
		image = TListCompo_ItemImage(target, index);
	}

	return image;
}

void
TMenuCompo_ItemSetIndent(TWnd self, slim_int in_id, slim_int in_indent)
{
	slim_int index;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemSetIndent);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0) {
		TListCompo_SetItemIndent(target, index, in_indent);
	}
}

slim_int
TMenuCompo_ItemIndent(TWnd self, slim_int in_id)
{
	slim_int index, indent = 0;
	TWnd target;

	SLIM_ENTER(TMenuCompo_ItemIndent);

	index = TMenuCompo_ItemIndex(self, in_id, &target);
	if (index >= 0) {
		indent = TListCompo_ItemIndent(target, index);
	}
	return indent;
}

void
TMenuCompo_SetImageSize(TWnd self, slim_int in_width, slim_int in_height)
{
	SLIM_ENTER(TMenuCompo_SetImageSize);

	TListCompo_SetImageSize(self, in_width, in_height);
}
