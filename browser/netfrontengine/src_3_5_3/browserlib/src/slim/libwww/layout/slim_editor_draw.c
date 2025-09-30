/*
	slim_editor_draw.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_DRAWATONCE
#define TBrowserPane_IsIFrameRoot(self)			(((self)->fPaneFlag & SLIM_PANE_IFRAMEROOT) != 0)		
#endif

struct TPageEditorClip_ {
	TRect fClipRect;
	slim_pix fClipPix;
};
typedef struct TPageEditorClip_ TPageEditorClip;

#define SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND		0x00000001
#define SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND		0x00000002
#define SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND		0x00000004
#define SLIM_EDITORDRAW_FLAG_SELECT_RECALC			0x00000008
#define SLIM_EDITORDRAW_FLAG_SELECT_START			0x00000010
#define SLIM_EDITORDRAW_FLAG_SELECT_END				0x00000020
#define SLIM_EDITORDRAW_FLAG_SELECT_OPEN			0x00000040
#define SLIM_EDITORDRAW_FLAG_SELECT_CLOSE			0x00000080
#define SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE			0x00000100
#define SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP		0x00000200
#define SLIM_EDITORDRAW_FLAG_EMPTY_CLIP				0x00000400

enum {
	SLIM_EDITOR_DRAW_CTXBACKGROUND = 0,
	SLIM_EDITOR_DRAW_LOWERCTX,
	SLIM_EDITOR_DRAW_BACKGROUND,
	SLIM_EDITOR_DRAW_FLOAT,
	SLIM_EDITOR_DRAW_FOREGROUND,
	SLIM_EDITOR_DRAW_UPPERCTX,
	SLIM_EDITOR_DRAW_enums
};

struct TPageEditorDraw_ {
	TAWSDrawContext fAWSDC;
	slim_char *fContentString;
	slim_char *fEditorContentString;
	slim_int fCharSet;
	slim_pix fFloatBasePix;
	slim_pix fParagraphPix;
	TEditorItem_Paragraph *fParagraph;
	slim_pix fAnonInlinePix;
	slim_pix fLinePix;
	TEditorItem_Line *fLine;
	slim_pix fLeafPix;
	TEditorItem *fLeaf;
	slim_pix fInlinePix;
	TEditorItem_Inline *fInline;
	slim_int fBlockX, fBlockY;
	slim_int fParaX, fParaY;
	slim_int fLeafX, fLeafY, fLeafWidth, fLeafHeight;
	slim_pix fClipRoot;
	slim_int fUnderhangWidth, fOverhangWidth;
	slim_int fMaxLineUnderhangHeight, fMaxLineOverhangHeight;
	slim_int fDrawFlag;
	TRect fSavedClipRect;
	TEditorCaretPos fSelectStart, fSelectEnd;
	TEditorElementPos fSelectStartElement, fSelectEndElement;
	slim_pix fTopNormalBlockPix;
	slim_pix fBlockContextBlock;
	slim_bool fHasInlineOutline;
	slim_pix fInlineContext;
	slim_pix fCurrentInlineContext;
	slim_decimal_fixed_point fOpacity;
};
typedef struct TPageEditorDraw_ TPageEditorDraw;

static slim_bool
TPageEditor_PushClip(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix,
					 TRect *in_r, slim_bool *out_empty_rect)
{
	TDataArena *arena;
	TPageEditorClip *clip;
	TRect old_r, new_r;
	slim_pix pix;

	TBrowserPane_AWSGetClipRect(self->fPane, in_cookie->fAWSDC, &old_r);
	TRect_IntersectRect(in_r, &old_r, &new_r);
	if (TRect_IsEmpty(&new_r)) {
		*out_empty_rect = slim_true;
		return slim_true;
	}
	*out_empty_rect = slim_false;
	if (TRect_IsEqual(&old_r, &new_r))
		return slim_true;

	arena = &self->fPane->fBrowserWindow->fApp->fDataArena;
	if (in_cookie->fClipRoot == slim_pix_nil) {
		in_cookie->fClipRoot = TDataArena_NewItem(arena, 1);
		if (in_cookie->fClipRoot == slim_pix_nil)
			return slim_false;
	}

	pix = TDataArena_NewItem(arena, sizeof(TPageEditorClip));
	if (pix == slim_pix_nil)
		return slim_false;

	clip = TDataArena_LocateItem(arena, pix);
	TRect_SetRect(&clip->fClipRect, &old_r);
	clip->fClipPix = in_pix;
	TDataArena_UnlocateItem(arena, pix);
	TDataArena_ChainChildFirst(arena, in_cookie->fClipRoot, pix);

	TBrowserPane_AWSSetClipRect(self->fPane, in_cookie->fAWSDC, &new_r);
	return slim_true;
}

static slim_pix
TPageEditor_PeekClip(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *out_r)
{
	TDataArena *arena;
	TPageEditorClip *clip;
	slim_pix pix, block_pix;

	if (in_cookie->fClipRoot == slim_pix_nil)
		return slim_pix_nil;

	arena = &self->fPane->fBrowserWindow->fApp->fDataArena;
	pix = TDataArena_FirstChild(arena, in_cookie->fClipRoot);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	clip = TDataArena_LocateItem(arena, pix);
	if (out_r)
		TRect_SetRect(out_r, &clip->fClipRect);
	block_pix = clip->fClipPix;
	TDataArena_UnlocateItem(arena, pix);

	return block_pix;
}

static void
TPageEditor_PopClip(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	TDataArena *arena;
	TPageEditorClip *clip;
	TRect r;
	slim_pix pix;

	if (in_cookie->fClipRoot == slim_pix_nil)
		return;

	arena = &self->fPane->fBrowserWindow->fApp->fDataArena;
	pix = TDataArena_FirstChild(arena, in_cookie->fClipRoot);
	if (pix == slim_pix_nil)
		return;

	clip = TDataArena_LocateItem(arena, pix);
	TRect_SetRect(&r, &clip->fClipRect);
	TDataArena_UnlocateItem(arena, pix);
	TDataArena_RemoveItem(arena, pix);

	TBrowserPane_AWSSetClipRect(self->fPane, in_cookie->fAWSDC, &r);
}

static void
TPageEditor_DrawFocusOutline(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r,
							 TPageEditorFocusOutlineInfo *in_focus_outline_info)
{
	TRect r, outer_r, clip_r, saved_clip_r, tmp_r;
	slim_int dummy, w;
	slim_bool ok, clipped;

	SLIM_ASSERT(self->fPane->fBrowserWindow->fFocusedPane == self->fPane);

	ok = TPageDepot_FocusTargetPixOutlineRect(TPageEditor_PageDepot(self),
		in_focus_outline_info->fFocusOutlineTargetPix, &r);
	if (!ok)
		return;
	TRect_Offset(&r, -self->fPageLayout->fDisplayLeft, -self->fPageLayout->fDisplayTop);
	/* NOTE:
	 * currently, r includes border-width(of CSS, not fFocusOutlineWidth) and padding.
	 */

	w = in_focus_outline_info->fFocusOutlineWidth;
	clipped = TPageEditor_TransCoordToView(self,
		in_focus_outline_info->fFocusOutlineBoxPix, &dummy, &dummy, &clip_r);

#ifdef STB_PATCHES_111
	if (TPageEditor_BrowserPref(self)->fFocusOutlineInside)
            TRect_Inset(&r, SLIM_MIN(r.fWidth/2, w), SLIM_MIN(r.fHeight/2, w));
#endif

#ifdef STB_PATCHES_180
	/*------------------------------------------------------------------------------------------*/
	/* Update the outline rect  case any floating elements nearby */
	{
		slim_pix element_pix   = slim_nil;
		slim_int element_width = 0;
		TEditorItem *    item  = slim_nil;
		slim_bool  overlapping = slim_false;
		slim_bool	  modified = slim_false;

		element_pix = TPageEditor_ParentItem(self,in_focus_outline_info->fFocusOutlineBoxPix);

		item = TPageEditor_LocateItem(self, element_pix);
		if ( item->uBlock.fRect.fWidth == r.fWidth && r.fWidth > 2*w ) overlapping = slim_true;
		TPageEditor_UnlocateItem(self, element_pix);

		element_pix = TPageEditor_FirstChild(self,element_pix);
		if ( slim_nil != element_pix)
		{
			
			TEditorItem_FloatMark* floatmark = slim_nil;
			slim_pix					 pix = slim_nil;
			slim_int			 float_align = 0;
			slim_int				float_fX = 0;
			TTreeTraverse trav;
			slim_int dir;
						
			do 
			{	
				item = TPageEditor_LocateItem(self,element_pix);
				if ( slim_nil != item &&  SLIM_EDITOR_TYPEID_FLOATBASE == item->uObject.fType->fID)
				{						
						floatmark = TPageEditor_LocateItem(self, item->uFloatBase.fMark);
						float_fX  = ((TEditorItem_FloatBase*)item)->fX;
						float_align = floatmark->fAlign;
						TPageEditor_UnlocateItem(self, item->uFloatBase.fMark);	

						if (SLIM_LEFT == float_align || SLIM_RIGHT == float_align) 
						{
						
							TPageEditorTraverse_Initialize(&trav, element_pix, SLIM_DOWN);
							TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
							for(;;)
							{
									if (TPageEditorTraverse_Visited(&trav, element_pix, SLIM_UP))
										break;

									TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);

									item = TPageEditor_LocateItem(self, pix);
									if ( SLIM_EDITOR_TYPEID_BLOCK == item->uObject.fType->fID)
									{
											element_width = item->uBlock.fRect.fWidth;
											break;
									}
									TPageEditor_UnlocateItem(self, pix);
							}
							modified = slim_true;
							if (SLIM_LEFT == float_align)
							{
								r.fX  +=element_width;
								r.fWidth -= ( element_width );
							}
							else
								r.fWidth =  float_fX - r.fX;	
						}
						
				}
				TPageEditor_UnlocateItem(self, element_pix);
			} while  (slim_nil != (element_pix = TPageEditor_NextItem(self,element_pix)) && element_pix != in_focus_outline_info->fFocusOutlineBoxPix);
		}
		if ( slim_true == overlapping && slim_true == modified ) r.fWidth -= 2*w;
	
	}	
#endif /* STB_PATCHES_180 */
	if (clipped && !TRect_IsEmpty(&clip_r)) {
		TRect_SetRect(&tmp_r, &r);
		TRect_Inset(&tmp_r, -w, -w);
		if (TRect_IntersectRect(&tmp_r, &clip_r, &outer_r)) {
			if (w > 0) {
				TPageEditor_AdjustFocusOutlineRectByClip(self,
					&tmp_r, w, &clip_r, &outer_r);
				TRect_UnionRect(&clip_r, &outer_r, &clip_r);
			}
			if (TRect_IntersectRect(&clip_r, in_r, &clip_r)) {
				TRect_SetRect(&r, &outer_r);
				TRect_Inset(&r, w, w);
				TBrowserPane_AWSGetClipRect(self->fPane, in_aws_dc, &saved_clip_r);
				if (!TRect_IsEqual(&clip_r, &saved_clip_r)) {
					TBrowserPane_AWSSetClipRect(self->fPane, in_aws_dc, &clip_r);
					TBrowserPane_AWSDrawFocusOutline(self->fPane, in_aws_dc, &r, w);
					TBrowserPane_AWSSetClipRect(self->fPane, in_aws_dc, &saved_clip_r);
				} else {
					TBrowserPane_AWSDrawFocusOutline(self->fPane, in_aws_dc, &r, w);
				}
			}
		}
	} else {
		TBrowserPane_AWSDrawFocusOutline(self->fPane, in_aws_dc, &r, w);
	}
}

static void
TPageEditor_DrawOutline(TPageEditor *self, TAWSDrawContext in_dc, TRect *in_rect, slim_int in_width, TColor in_color, slim_int in_style, slim_int in_offset)
{
	TRect inner_r, outer_r;
	TColor outline_color[4];
	slim_int outline_style[4], i;

	if (in_width <= 0)
		return;
	inner_r = *in_rect;
	TRect_Inset(&inner_r, -in_offset, -in_offset);
	outer_r = inner_r;
	TRect_Inset(&outer_r, -in_width, -in_width);
	if (outer_r.fWidth <= 0 || outer_r.fHeight <= 0)
		return;
	if (inner_r.fWidth < 0) {
		inner_r.fX += inner_r.fWidth / 2;
		inner_r.fWidth = 0;
	}
	if (inner_r.fHeight < 0) {
		inner_r.fY += inner_r.fHeight / 2;
		inner_r.fHeight = 0;
	}
	for (i=0; i<4; i++) {
		outline_color[i] = in_color;
		outline_style[i] = in_style;
	}
	TBrowserPane_AWSDrawBorder(self->fPane, in_dc, &outer_r, &inner_r, outline_color, outline_style);
}

static void
TPageEditor_DrawBlock(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix, TEditorItem_Block *in_block)
{
	TRect border_r, border_inner_r, padding_r;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorItem_Scroll *scroll;
	slim_pix scroll_pix;

	if (in_block->fDisplayStyleEx == slim_pix_nil) {
		/*
			nop. 
			It means
				- visibility: visible;
				- background-color: transparent;
				- background-image: none;
				- border-style: none;
		*/
	} else {
		disp_style_ex = TPageEditor_LockBlockDisplayStyleEx(self, in_pix);
		if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
			TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
			return;
		}

		border_r = in_block->fRect;
		TRect_Offset(&border_r, in_cookie->fBlockX, in_cookie->fBlockY);
		if (in_block->fStyleEx == slim_pix_nil) {
no_border:
			if (in_block->fBlockType != SLIM_EDITOR_BOX_ROOT &&
				self->fOmitDrawBGBoxPix != in_pix) {
				if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
					TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC,
						&border_r, disp_style_ex->fBackgroundColor);
				}
				if (disp_style_ex->fBackgroundImage) {
					if ((in_block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
						scroll_pix = TPageEditor_LastChild(self, in_pix);
						scroll = TPageEditor_LocateItem(self, scroll_pix);
						TRect_SetRect(&padding_r, &scroll->fClientRect);
						TRect_Offset(&padding_r, border_r.fX, border_r.fY);
						TPageEditor_UnlocateItem(self, scroll_pix);
						TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self),
							in_cookie->fAWSDC, &border_r, &padding_r,
							SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
					} else {
						/* TRect_SetRect(&padding_r, &border_r); */
						TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self),
							in_cookie->fAWSDC, &border_r, &border_r /* &padding_r */,
							SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
					}
				}
			}
		} else {
			style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
			if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
				TRect_Offset(&border_r, style_ex->fRelX, style_ex->fRelY);
			}
			if ((style_ex->fBorderWidth[SLIM_STYLE_TOP] == 0) &&
				(style_ex->fBorderWidth[SLIM_STYLE_RIGHT] == 0) &&
				(style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] == 0) &&
				(style_ex->fBorderWidth[SLIM_STYLE_LEFT] == 0)) {
				TPageEditor_UnlocateBlockStyleEx(self, in_pix);
				goto no_border;
			}

			TRect_SetRect(&border_inner_r, &border_r);
			TRect_InsetEdges(&border_inner_r,
				style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
				style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateBlockStyleEx(self, in_pix);

			if (in_block->fBlockType != SLIM_EDITOR_BOX_ROOT &&
				self->fOmitDrawBGBoxPix != in_pix) {
				if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
					TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC,
						&border_r, disp_style_ex->fBackgroundColor);
				}
				if (disp_style_ex->fBackgroundImage) {
					if ((in_block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
						scroll_pix = TPageEditor_LastChild(self, in_pix);
						scroll = TPageEditor_LocateItem(self, scroll_pix);
						TRect_SetRect(&padding_r, &scroll->fClientRect);
						TRect_Offset(&padding_r, border_r.fX, border_r.fY);
						TPageEditor_UnlocateItem(self, scroll_pix);
						TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self),
							in_cookie->fAWSDC, &border_r, &padding_r,
							SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
					} else {
						/* TRect_SetRect(&padding_r, &border_inner_r); */
						TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self),
							in_cookie->fAWSDC, &border_r, &border_inner_r /* &padding_r */,
							SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
					}
				}
			}
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &border_r, &border_inner_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
	}
#ifdef SLIM_CONFIG_DEBUG
if (self->fEditorFlag & SLIM_EDITOR_DEBUG_DRAWBORDER) {
	TColor color;
	TRect r;
	slim_int thick;

	if ((in_block->fBlockType & SLIM_EDITOR_BOX_POSITIONMASK) != SLIM_EDITOR_BOX_POSITION_STATIC) {
		color = SLIM_COLOR_RED;	thick = 2;
	} else if ((in_block->fBlockType & SLIM_EDITOR_BOX_FLOATMASK) != SLIM_EDITOR_BOX_FLOAT_NONE) {
		color = SLIM_COLOR_BLUE; thick = 2;
	} else if ((in_block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_TABLE ||
		(in_block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_TCELL) {
		color = SLIM_COLOR_GREEN; thick = 1;
	} else {
		color = SLIM_COLOR_BLACK; thick = 1;
	}
	r = in_block->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	TRect_Inset(&r, -thick, -thick);
	TBrowserPane_AWSFrameRect(self->fPane, in_cookie->fAWSDC, &r, thick, color);
}
#endif 
}

static void
TPageEditor_DrawTableBackground(TPageEditor *self, TPageEditorDraw *in_cookie,
								slim_pix in_pix, TEditorItem_Table *in_table)
{
	TRect r, rr;

	SLIM_ASSERT(in_table->fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE);

	if (in_table->fDisplayStyle.fBackgroundColor == SLIM_COLOR_TRANSPARENT
		&& in_table->fDisplayStyle.fBackgroundImage == slim_pix_nil)
		return;

	r = in_table->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	TRect_InsetEdges(&rr,
		in_table->fStyle.fBorderWidth[SLIM_STYLE_TOP], in_table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT],
		in_table->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM], in_table->fStyle.fBorderWidth[SLIM_STYLE_LEFT]);
	if (in_table->fDisplayStyle.fBackgroundColor != SLIM_COLOR_TRANSPARENT)
		TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, in_table->fDisplayStyle.fBackgroundColor);
	if (in_table->fDisplayStyle.fBackgroundImage && self->fOmitDrawBGBoxPix != in_pix) {
		TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &rr,
			SLIM_EDITORITEM_BGIMAGEBLOCK(&in_table->fDisplayStyle));
	}
}

static void
TPageEditor_DrawTCaptionBackground(TPageEditor *self, TPageEditorDraw *in_cookie,
								   slim_pix in_pix, TEditorItem_TCaption *in_tcap)
{
	TRect r, rr;

	if (in_tcap->fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE
		|| (in_tcap->fDisplayStyle.fBackgroundColor == SLIM_COLOR_TRANSPARENT
			&& in_tcap->fDisplayStyle.fBackgroundImage == slim_pix_nil))
		return;

	r = in_tcap->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	TRect_InsetEdges(&rr,
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT],
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT]);
	if (in_tcap->fDisplayStyle.fBackgroundColor != SLIM_COLOR_TRANSPARENT)
		TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, in_tcap->fDisplayStyle.fBackgroundColor);
	if (in_tcap->fDisplayStyle.fBackgroundImage && self->fOmitDrawBGBoxPix != in_pix) {
		TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &rr,
			SLIM_EDITORITEM_BGIMAGEBLOCK(&in_tcap->fDisplayStyle));
	}
}

static void
TPageEditor_DrawTCellBackground(TPageEditor *self, TPageEditorDraw *in_cookie,
								slim_pix in_pix, TEditorItem_TCell *in_tcell)
{
	TRect r, rr;
	TEditorStyle_TCellEx *style_ex;
	TEditorStyle_TCellDisplayEx *disp_style_ex;

	disp_style_ex = TPageEditor_LockTCellDisplayStyleEx(self, in_pix);
	if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE
		|| (disp_style_ex->fBackgroundColor == SLIM_COLOR_TRANSPARENT
			&& disp_style_ex->fBackgroundImage == slim_pix_nil)) {
		TPageEditor_UnlockTCellDisplayStyleEx(self, in_pix);
		return;
	}

	r = in_tcell->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	style_ex = TPageEditor_LocateTCellStyleEx(self, in_pix);
	TRect_InsetEdges(&rr,
		style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
		style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
	TPageEditor_UnlocateTCellStyleEx(self, in_pix);
	if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
		TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, disp_style_ex->fBackgroundColor);
	if (disp_style_ex->fBackgroundImage && self->fOmitDrawBGBoxPix != in_pix) {
		TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &rr,
			SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
	}
	TPageEditor_UnlockTCellDisplayStyleEx(self, in_pix);
}

static void
TPageEditor_DrawTableBorder(TPageEditor *self, TPageEditorDraw *in_cookie,
							slim_pix in_pix, TEditorItem_Table *in_table)
{
	TRect r, rr;

	SLIM_ASSERT(in_table->fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE);

	if (in_table->fStyle.fBorderWidth[SLIM_STYLE_TOP] == 0
		&& in_table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT] == 0
		&& in_table->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM] == 0
		&& in_table->fStyle.fBorderWidth[SLIM_STYLE_LEFT] == 0)
		return;

	r = in_table->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	TRect_InsetEdges(&rr,
		in_table->fStyle.fBorderWidth[SLIM_STYLE_TOP], in_table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT],
		in_table->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM], in_table->fStyle.fBorderWidth[SLIM_STYLE_LEFT]);
	TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &r, &rr, in_table->fDisplayStyle.fBorderColor,
			in_table->fDisplayStyle.fBorderStyle);
}

static void
TPageEditor_DrawTCaptionBorder(TPageEditor *self, TPageEditorDraw *in_cookie,
							   slim_pix in_pix, TEditorItem_TCaption *in_tcap)
{
	TRect r, rr;

	if (in_tcap->fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE)
		return;

	if (in_tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT] == 0)
		return;

	r = in_tcap->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	TRect_InsetEdges(&rr,
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT],
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT]);
	TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &r, &rr, in_tcap->fDisplayStyle.fBorderColor,
			in_tcap->fDisplayStyle.fBorderStyle);
}

static void
TPageEditor_DrawTCellBorder(TPageEditor *self, TPageEditorDraw *in_cookie,
							slim_pix in_pix, TEditorItem_TCell *in_tcell)
{
	TRect r, rr;
	TEditorStyle_TCellEx *style_ex;
	TEditorStyle_TCellDisplayEx *disp_style_ex;

	if ((in_tcell->fCellFlag & (SLIM_TCELL_FLAG_EMPTY|SLIM_TCELL_FLAG_STYLE_EMPTYCELLS_HIDE)) != (SLIM_TCELL_FLAG_EMPTY|SLIM_TCELL_FLAG_STYLE_EMPTYCELLS_HIDE)) {
		style_ex = TPageEditor_LocateTCellStyleEx(self, in_pix);
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_RIGHT] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_LEFT] == 0) {
			TPageEditor_UnlocateTCellStyleEx(self, in_pix);
			return;
		}
		disp_style_ex = TPageEditor_LockTCellDisplayStyleEx(self, in_pix);
		if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
			TPageEditor_UnlocateTCellStyleEx(self, in_pix);
			TPageEditor_UnlockTCellDisplayStyleEx(self, in_pix);
			return;
		}
		r = in_tcell->fRect;
		TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
		rr = r;
		TRect_InsetEdges(&rr,
			style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
		TPageEditor_UnlocateTCellStyleEx(self, in_pix);
		TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC,
			&r, &rr, disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		TPageEditor_UnlockTCellDisplayStyleEx(self, in_pix);
	}
#ifdef SLIM_CONFIG_DEBUG
if (0){
TRect_Inset(&rr, -1, -1);
TBrowserPane_AWSFrameRect(self->fPane, in_cookie->fAWSDC, &rr, 0, SLIM_COLOR_RED);
}
#endif 
}

static void
TPageEditor_DrawCloseTable(TPageEditor *self, TPageEditorDraw *in_cookie,
							slim_pix in_pix, TEditorItem_Table *in_table)
{
	TRect r;

	if (in_table->fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE ||
		in_table->fDisplayStyle.fOutlineWidth <= 0)
		return;

	r = in_table->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &r, in_table->fDisplayStyle.fOutlineWidth, in_table->fDisplayStyle.fOutlineColor,
			in_table->fDisplayStyle.fOutlineStyle, in_table->fDisplayStyle.fOutlineOffset);
}

static void
TPageEditor_DrawCloseTCaption(TPageEditor *self, TPageEditorDraw *in_cookie,
							   slim_pix in_pix, TEditorItem_TCaption *in_tcap)
{
	TRect r;

	if (in_tcap->fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE ||
		in_tcap->fDisplayStyle.fOutlineWidth <= 0)
		return;

	r = in_tcap->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &r, in_tcap->fDisplayStyle.fOutlineWidth, in_tcap->fDisplayStyle.fOutlineColor,
			in_tcap->fDisplayStyle.fOutlineStyle, in_tcap->fDisplayStyle.fOutlineOffset);
}

static void
TPageEditor_DrawOpenTCell(TPageEditor *self, TPageEditorDraw *in_cookie, TTreeTraverse *in_trav,
						  slim_pix in_pix, TEditorItem_TCell *in_tcell)
{
	TEditorStyle_TCellEx *style_ex;
	TRect r;
	slim_bool empty;

	if (in_tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN) {
		r = in_tcell->fRect;
		TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
		style_ex = TPageEditor_LocateTCellStyleEx(self, in_pix);
		TRect_InsetEdges(&r, style_ex->fBorderWidth[SLIM_STYLE_TOP],
			style_ex->fBorderWidth[SLIM_STYLE_RIGHT], style_ex->fBorderWidth[SLIM_STYLE_BOTTOM],
			style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
		TPageEditor_UnlocateTCellStyleEx(self, in_pix);
		TPageEditor_PushClip(self, in_cookie, in_pix, &r, &empty);
		if (empty) {
			TTreeTraverse_SkipDescendants(in_trav);
			if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)
				in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
		}
	}
}

static void
TPageEditor_DrawCloseTCell(TPageEditor *self, TPageEditorDraw *in_cookie,
						   slim_pix in_pix, TEditorItem_TCell *in_tcell)
{
	TRect r;
	TEditorStyle_TCellDisplayEx *disp_style_ex;
	slim_pix clip_pix;
	slim_int ol_width, ol_style, ol_offset;
	TColor ol_color;

	if (in_tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN) {
		clip_pix = TPageEditor_PeekClip(self, in_cookie, slim_nil);
		if (clip_pix == in_pix) {
			TPageEditor_PopClip(self, in_cookie);
		}
	}

	if (!(in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND))
		return;

	disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, in_pix);
	if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE ||
		disp_style_ex->fOutlineWidth <= 0) {
		TPageEditor_UnlocateTCellDisplayStyleEx(self, in_pix);
		return;
	}

	ol_width = disp_style_ex->fOutlineWidth;
	ol_color = disp_style_ex->fOutlineColor;
	ol_style = disp_style_ex->fOutlineStyle;
	ol_offset = disp_style_ex->fOutlineOffset;
	TPageEditor_UnlocateTCellDisplayStyleEx(self, in_pix);

	r = in_tcell->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &r,
		ol_width, ol_color, ol_style, ol_offset);
}

static void
TPageEditor_TraverseSkipTCells(TPageEditor *self, TPageEditorTraverse *inout_trav, slim_pix in_pix,
	slim_int *inout_x, slim_int *inout_y)
{
	slim_pix pix;
	TEditorItem *item;

	pix = TPageEditor_ParentItem(self, in_pix);
	while(pix) {
		item = TPageEditor_LocateItem(self, pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			SLIM_ASSERT(SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase));
			*inout_x -= item->uFloatBase.fX;
			*inout_y -= item->uFloatBase.fY;
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			*inout_x -= item->uTCell.fRect.fX;
			*inout_y -= item->uTCell.fRect.fY;
			break;
		case SLIM_EDITOR_TYPEID_TROW:
			break;
		case SLIM_EDITOR_TYPEID_TBODY:
			TPageEditor_UnlocateItem(self, pix);
			goto exit;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	SLIM_ASSERT(pix != slim_pix_nil);
exit:
	TPageEditorTraverse_SkipSiblings(inout_trav, pix);
}


static void
TPageEditor_DrawTable(TPageEditor *self, TPageEditorDraw *inout_cookie, slim_pix in_pix)
{
	TEditorItem *item;
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;

	/* draw table/tcaption/tcell background */
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_TABLE:
			if (dir == SLIM_DOWN){
				if (item->uTable.fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_DrawTableBackground(self, inout_cookie, pix, &item->uTable);
				} else {
					TPageEditorTraverse_SkipDescendants(&trav);
				}
				inout_cookie->fBlockX += item->uTable.fRect.fX;
				inout_cookie->fBlockY += item->uTable.fRect.fY;
			}else{
				inout_cookie->fBlockX -= item->uTable.fRect.fX;
				inout_cookie->fBlockY -= item->uTable.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (dir == SLIM_DOWN){
				/* Ugh!: check position:relative; */
				TPageEditor_DrawTCellBackground(self, inout_cookie, pix, &item->uTCell);
				TPageEditorTraverse_SkipDescendants(&trav);
			}else{
				if (!(item->uTCell.fCellFlag & SLIM_TCELL_FLAG_FORMATTED)) {
					TPageEditor_TraverseSkipTCells(self, &trav, pix, &inout_cookie->fBlockX, &inout_cookie->fBlockY);
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN){
				/* Ugh!: check position:relative; */
				TPageEditor_DrawTCaptionBackground(self, inout_cookie, pix, &item->uTCaption);
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}

	/* draw table/tcaption/tcell border */
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_TABLE:
			if (dir == SLIM_DOWN){
				if (item->uTable.fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_DrawTableBorder(self, inout_cookie, pix, &item->uTable);
				} else {
					TPageEditorTraverse_SkipDescendants(&trav);
				}
				inout_cookie->fBlockX += item->uTable.fRect.fX;
				inout_cookie->fBlockY += item->uTable.fRect.fY;
			}else{
				inout_cookie->fBlockX -= item->uTable.fRect.fX;
				inout_cookie->fBlockY -= item->uTable.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (dir == SLIM_DOWN){
				TPageEditor_DrawTCellBorder(self, inout_cookie, pix, &item->uTCell);
				TPageEditorTraverse_SkipDescendants(&trav);
			}else{
				if (!(item->uTCell.fCellFlag & SLIM_TCELL_FLAG_FORMATTED)) {
					TPageEditor_TraverseSkipTCells(self, &trav, pix, &inout_cookie->fBlockX, &inout_cookie->fBlockY);
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN){
				TPageEditor_DrawTCaptionBorder(self, inout_cookie, pix, &item->uTCaption);
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
}

static void
TPageEditor_DrawOpenScroll(TPageEditor *self, TPageEditorDraw *in_cookie, TTreeTraverse *in_trav,
						   slim_pix in_pix, TEditorItem_Scroll *in_scroll)
{
	TEditorItem_Scroll *scroll;
	TRect r;
	slim_bool empty;

	scroll = TPageEditor_LocateItem(self, in_pix);
	TRect_SetRect(&r, &scroll->fClientRect);
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	TPageEditor_UnlocateItem(self, in_pix);
	TPageEditor_PushClip(self, in_cookie, in_pix, &r, &empty);
	if (empty) {
		TTreeTraverse_SkipDescendants(in_trav);
		if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)
			in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
	}
}

static void
TPageEditor_DrawCloseScroll(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix, TEditorItem_Scroll *in_scroll)
{
	slim_pix clip_pix;

	clip_pix = TPageEditor_PeekClip(self, in_cookie, slim_nil);
	if (clip_pix == in_pix) {
		TPageEditor_PopClip(self, in_cookie);
	}

	/* TODO: draw scrollbar for overflow: scroll/auto; */
}

TColor
TPageEditor_GetTextColor(TPageEditor *self, TEditorStyle_InlineDisplay *in_display_style,
						 TColor in_fg_color, TColor in_bg_color)
{
	TColor text_color;
	slim_int text_r, text_g, text_b, text_luminance;
	slim_int bg_r, bg_g, bg_b, bg_luminance;
	slim_int threshold;

	text_color = in_fg_color;
	threshold = TBrowserPane_LuminanceThreshold(self->fPane);
	if (threshold > 0 && text_color != SLIM_COLOR_TRANSPARENT) {
		/* compute luminance component (cf. http://www.w3.org/TR/AERT#color-contrast) */
		SLIM_ASSERT(SLIM_COLOR_PEEK_ALPHA(text_color) == SLIM_COLOR_ALPHA_OPAQUE);
		bg_r = SLIM_COLOR_PEEK_RED(in_bg_color);
		bg_g = SLIM_COLOR_PEEK_GREEN(in_bg_color);
		bg_b = SLIM_COLOR_PEEK_BLUE(in_bg_color);
		bg_luminance = (bg_r * 299 + bg_g * 587 + bg_b * 114) / 1000;
		text_r = SLIM_COLOR_PEEK_RED(text_color);
		text_g = SLIM_COLOR_PEEK_GREEN(text_color);
		text_b = SLIM_COLOR_PEEK_BLUE(text_color);
		text_luminance = (text_r * 299 + text_g * 587 + text_b * 114) / 1000;
		if (SLIM_ABS(text_luminance - bg_luminance) < threshold) {
			text_color = bg_luminance < 125 ? SLIM_COLOR_WHITE : SLIM_COLOR_BLACK;
		}
	}
	return text_color;
}

/* selected text */

static void
TPageEditor_InitSelectContext(TPageEditor *self, slim_pix in_pix, TPageEditorDraw *inout_cookie)
{
	TEditorElementPos elem_open_pos, elem_close_pos;
	TEditorCaretPos box_pos;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE || 
		TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	inout_cookie->fDrawFlag = SLIM_FLAG_NONE;
	TEditorCaretPos_Initialize(&inout_cookie->fSelectStart);
	TEditorCaretPos_Initialize(&inout_cookie->fSelectEnd);
	TEditorElementPos_Initialize(&inout_cookie->fSelectStartElement);
	TEditorElementPos_Initialize(&inout_cookie->fSelectEndElement);
	if (!TEditorSelection_IsEmpty(&self->fCurrentSelection)) {
		slim_int cmp;
		cmp = TPageEditor_CmpElementPos(self, &self->fCurrentSelection.fHead, &self->fCurrentSelection.fTail);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			TEditorSelection_Head(&self->fCurrentSelection, &inout_cookie->fSelectStartElement);
			TEditorSelection_Tail(&self->fCurrentSelection, &inout_cookie->fSelectEndElement);
		} else if (cmp == SLIM_NODE_CMP_FOLLOWING) {
			TEditorSelection_Tail(&self->fCurrentSelection, &inout_cookie->fSelectStartElement);
			TEditorSelection_Head(&self->fCurrentSelection, &inout_cookie->fSelectEndElement);
		} else {
			SLIM_ASSERT(slim_false);
			return;
		}
		if (TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE) {
			box_pos.fPix = TPageEditor_FirstChild(self, in_pix);
		} else {
			box_pos.fPix = in_pix; /* block context */
		}
		box_pos.fOffset = 0;
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pos.fPix) == SLIM_EDITOR_TYPEID_BLOCK);
		TPageEditor_CaretPosToElementPos(self, &box_pos, &elem_open_pos);
		elem_close_pos.fPix = elem_open_pos.fPix;
		elem_close_pos.fOffset = elem_open_pos.fOffset;
		elem_close_pos.fDir = SLIM_UP;

		cmp = TPageEditor_CmpElementPos(self, &inout_cookie->fSelectEndElement, &elem_open_pos);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN|SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
			return;
		}
		cmp = TPageEditor_CmpElementPos(self, &elem_close_pos, &inout_cookie->fSelectStartElement);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			return;
		}
		cmp = TPageEditor_CmpElementPos(self, &inout_cookie->fSelectStartElement, &elem_open_pos);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
		} else {
			TPageEditor_ElementPosToCaretPos(self, &inout_cookie->fSelectStartElement, &inout_cookie->fSelectStart);
		}
		cmp = TPageEditor_CmpElementPos(self, &elem_close_pos, &inout_cookie->fSelectEndElement);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			/* no need to check end */
		} else {
			TPageEditor_ElementPosToCaretPos(self, &inout_cookie->fSelectEndElement, &inout_cookie->fSelectEnd);
		}
	}
}

static void
TPageEditor_RecalcSelectContext(TPageEditor *self, slim_pix in_pix, TPageEditorDraw *inout_cookie)
{
	TEditorItem_TextFragment *text_frag;
	slim_int cmp;
	TEditorCaretPos box_pos;
	TEditorElementPos elem_pos;
#ifdef SLIM_CONFIG_DEBUG
	slim_int type_id;
	type_id = TPageEditor_ItemTypeID(self, in_pix);
	SLIM_ASSERT((type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) || (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR));
#endif
	if (inout_cookie->fSelectStart.fPix != slim_pix_nil || inout_cookie->fSelectEnd.fPix != slim_pix_nil) {
		box_pos.fPix = TPageEditor_ParentItem(self, in_pix);
		text_frag = TPageEditor_LocateItem(self, in_pix);
		box_pos.fOffset = text_frag->fText.off;
		TPageEditor_UnlocateItem(self, in_pix);
		TPageEditor_CaretPosToElementPos(self, &box_pos, &elem_pos);
		if (inout_cookie->fSelectEnd.fPix != slim_pix_nil) {
			cmp = TPageEditor_CmpElementPos(self, &inout_cookie->fSelectEndElement, &elem_pos);
			if (cmp == SLIM_NODE_CMP_PRECEDING)
				inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
			else
				inout_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
		}
		if (inout_cookie->fSelectStart.fPix != slim_pix_nil) {
			cmp = TPageEditor_CmpElementPos(self, &inout_cookie->fSelectStartElement, &elem_pos);
			if (cmp == SLIM_NODE_CMP_PRECEDING)
				inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
			else
				inout_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
		}
	}
	inout_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
}

#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING

static slim_int
TPageEditor_FastCharLen(slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	TI18NCharLenInfo charlen_info;
	slim_int n=0;
	
	TI18NCharLenInfo_Init(&charlen_info, in_charset);
	n =  slim_i18n_fastcharlen(in_s,in_len, &charlen_info);
	return n;
	
}

static slim_int
TPageEditor_GetCharsNum(slim_char* in_s,slim_int in_len ,slim_int in_start,slim_int in_end,slim_int in_charset)
{
	int i = in_start;
	int j = in_end;
	int charlen = 0;
	int n=0;
	while(i<j) {
		charlen = TPageEditor_FastCharLen(in_s+i, in_len-i,in_charset);
		n++;
		i = i+charlen;
	}
	return n;
}




static slim_int
TPageEditor_GetCharsWidth(TPageEditor *self,slim_char* in_s, slim_int in_len, slim_pix in_pagefontpix, slim_int in_charset)
{
	TPageDepot *depot;
	TPageFont *page_font;
	TI18NCharLenInfo chlen_info;
	slim_int width=0;
	slim_pix page_font_pix = in_pagefontpix;
	depot = TPageEditor_PageDepot(self);
	if (page_font_pix == slim_pix_nil) {
		page_font_pix = TPageDepot_DefaultPageFont(depot);
	}
	page_font = TPageDepot_LockItem(depot, page_font_pix);
	TI18NCharLenInfo_Init(&chlen_info,in_charset);
	width = TPageDepot_GetCharsWidth(depot, page_font,
				   in_s, in_len, in_charset, &chlen_info);	
	TPageDepot_UnlockItem(depot, page_font_pix);
	
	return width;
}

#endif /* SLIM_CONFIG_CSS_PROPERTY_SPACING */



static void
TPageEditor_DrawSelectedText(TPageEditor *self, TPageEditorDraw *in_cookie,
	slim_char *in_s, slim_int in_len, TColor in_color)
{
	slim_int text_head, text_tail, sel_head, sel_tail, n, i;
	slim_int type_id;
	TColor sel_text_color, sel_bg_color, fg[3], bg[3];
	slim_split_ss ss[3];
	TRect r[3];
	TEditorStyle_InlineEx *style_ex;
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING 
	slim_pix text_frag_pix;
	slim_int word_spacing=0,letter_spacing=0;
	slim_int charlen=0;
	slim_int white_space = 0;
#else
	slim_pix text_frag_pix, page_font_pix;
#endif
	TAWSFont awsfont;

	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);

	sel_text_color = SLIM_COLOR_WHITE;
	sel_bg_color = SLIM_COLOR_RGB(128,0,0);
	if (self->fClass->fGetSelectedTextColor)
		self->fClass->fGetSelectedTextColor(self, in_cookie->fInlinePix, &sel_text_color, &sel_bg_color);

	text_frag_pix = in_cookie->fLeafPix;
	type_id = TPageEditor_ItemTypeID(self, text_frag_pix);
	SLIM_ASSERT((type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				|| (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR));
	if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		text_head = in_cookie->fLeaf->uTextFragment.fText.off;
	} else {
		text_head = in_cookie->fLeaf->uTextFragment_Editor.fText.off;
	}
	text_tail = text_head + in_len;

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_SELECT_START) {
		if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			sel_head = in_cookie->fSelectStart.fOffset;
		} else {
			sel_head = TPageEditor_CalcTextFragEditorOffset(self, in_cookie->fLeafPix, in_cookie->fSelectStart.fOffset);
		}
	} else {
		sel_head = text_head;
	}

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_SELECT_END) {
		if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			sel_tail = in_cookie->fSelectEnd.fOffset;
		} else {
			sel_tail = TPageEditor_CalcTextFragEditorOffset(self, in_cookie->fLeafPix, in_cookie->fSelectEnd.fOffset);
		}
	} else {
		sel_tail = text_tail;
	}

	if (sel_tail <= text_head || text_tail <= sel_head){
		n = 1;
		fg[0] = in_color; bg[0] = SLIM_COLOR_TRANSPARENT;
		ss[0].s = in_s; ss[0].len = in_len;
	}else if (sel_head <= text_head && text_tail <= sel_tail){
		n = 1;
		fg[0] = sel_text_color; bg[0] = sel_bg_color;
		ss[0].s = in_s; ss[0].len = in_len;
	}else if (sel_head <= text_head && sel_tail < text_tail){
		n = 2;
		fg[0] = sel_text_color; bg[0] = sel_bg_color;
		ss[0].s = in_s; ss[0].len = sel_tail - text_head;
		fg[1] = in_color; bg[1] = SLIM_COLOR_TRANSPARENT;
		ss[1].s = ss[0].s + ss[0].len; ss[1].len = in_len - ss[0].len;
	}else if (text_head < sel_head && text_tail <= sel_tail){
		n = 2;
		fg[0] = in_color; bg[0] = SLIM_COLOR_TRANSPARENT;
		ss[0].s = in_s; ss[0].len = sel_head - text_head;
		fg[1] = sel_text_color; bg[1] = sel_bg_color;
		ss[1].s = ss[0].s + ss[0].len; ss[1].len = in_len - ss[0].len;
	}else{
		n = 3;
		fg[0] = in_color; bg[0] = SLIM_COLOR_TRANSPARENT;
		ss[0].s = in_s; ss[0].len = sel_head - text_head;
		fg[1] = sel_text_color; bg[1] = sel_bg_color;
		ss[1].s = ss[0].s + ss[0].len; ss[1].len = sel_tail - sel_head;
		fg[2] = in_color; bg[2] = SLIM_COLOR_TRANSPARENT;
		ss[2].s = ss[1].s + ss[1].len; ss[2].len = text_tail - sel_tail;
	}
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING 
		white_space = TPageEditor_GetCharsWidth(self, SLIM_T(" "),1, style_ex->fPageFont,in_cookie->fCharSet);
		word_spacing =  style_ex->fWordSpacing;
		letter_spacing =  style_ex ->fLetterSpacing;
		if(word_spacing ==0)
			word_spacing = white_space;
		for (i = 0; i < n; i++){
			r[i].fY = in_cookie->fLeafY;
			r[i].fHeight = in_cookie->fLeafHeight;
		}
		r[0].fX = in_cookie->fLeafX;
		if (n == 1){
			r[0].fWidth = in_cookie->fLeafWidth;
		} else {
			slim_char *p;
			slim_int char_num = 0 , word_num = 0 , space_num;
			slim_int len=0;

			for (i = 0; i < n; i++){
				char_num = 0;
				word_num = 0;
				r[i].fWidth =TPageEditor_GetCharsWidth(self,ss[i].s,ss[i].len, style_ex->fPageFont,in_cookie->fCharSet);
				if(word_spacing !=0 || letter_spacing !=0) {
					p = ss[i].s;
					while(p <= ss[i].s+ss[i].len) {
						len = ss[i].len-(p-ss[i].s);
						if(len == 0)
							break;
						charlen =TPageEditor_FastCharLen(p,len, in_cookie->fCharSet) ;
						if( charlen ==1 && slim_iswhite(*p) )
							word_num++;	
						else
							char_num++;
						p+=charlen;
					}
					r[i].fWidth += word_num*word_spacing;
					r[i].fWidth -= word_num*white_space;
					if (slim_iswhite(*(ss[i].s+ss[i].len-1)) || slim_iswhite(*(ss[i].s)))
						space_num = char_num-word_num;
					else
						space_num = char_num-word_num-1;
					if(space_num>0) {
						r[i].fWidth += letter_spacing*space_num;
					}
				}
			}
			if(word_spacing!=0 || letter_spacing!=0) {
				for (i = 1; i < n; i++){
					if(slim_iswhite(*(ss[i].s))  )
						r[i].fX = r[i - 1].fX + r[i - 1].fWidth + word_spacing;
					else {
						if(slim_iswhite(*(ss[i-1].s+ss[i-1].len-1)))
							r[i].fX = r[i - 1].fX + r[i - 1].fWidth;
						else
							r[i].fX = r[i - 1].fX + r[i - 1].fWidth+letter_spacing;
					}
				}
			} else {
				for (i = 1; i < n; i++){
					r[i].fX = r[i - 1].fX + r[i - 1].fWidth;
				}
			}
		}
		for (i = 0; i < n; i++){
			slim_int j,k;
			
			if (bg[i] != SLIM_COLOR_TRANSPARENT)
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r[i], bg[i]);
			awsfont = style_ex->fAWSFont;
			if (!awsfont) {
				awsfont = TPageDepot_DefaultAWSFont(TPageEditor_PageDepot(self));
			}
			if(word_spacing == 0 && letter_spacing ==0)
				TBrowserPane_AWSDrawText(
				self->fPane, in_cookie->fAWSDC, awsfont,
				ss[i].s, ss[i].len, in_cookie->fCharSet,
				r[i].fX, r[i].fY, r[i].fWidth, r[i].fHeight, fg[i], 
				slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));
			else {
					slim_int letterx = r[i].fX;
					slim_int prev = 0;
					slim_int	prevletterx=r[i].fX;
					
					for(k=0;k<=ss[i].len;) {
					slim_int lastcharwidth=0;
					charlen=TPageEditor_FastCharLen(ss[i].s+k,ss[i].len-k, in_cookie->fCharSet) ;
					
					if ( (charlen==1 && slim_iswhite(*(ss[i].s+k) ) ) || k == ss[i].len)  {
						for(j=prev;j<k && j<ss[i].len;)  {
							slim_int lettern;
							slim_int spacenum;
							slim_int width;

							lettern = TPageEditor_FastCharLen(ss[i].s+j,ss[i].len-j, in_cookie->fCharSet) ;
							letterx = prevletterx;
							lastcharwidth = TPageEditor_GetCharsWidth(self,ss[i].s+j,lettern, style_ex->fPageFont, in_cookie->fCharSet);
							width = TPageEditor_GetCharsWidth(self,ss[i].s+prev,j-prev, style_ex->fPageFont, in_cookie->fCharSet);
							spacenum = TPageEditor_GetCharsNum(ss[i].s,ss[i].len,prev,j,in_cookie->fCharSet);
							letterx += spacenum*letter_spacing + width;

							TBrowserPane_AWSDrawText(
								self->fPane, in_cookie->fAWSDC, awsfont,
								ss[i].s+j, lettern, in_cookie->fCharSet,
								letterx, r[i].fY, r[i].fWidth, r[i].fHeight, fg[i], 
								slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));							
							j=j+lettern;
						}
						prev = k+1;
						if(k!=0) {
							letterx+=word_spacing + lastcharwidth;
						}
						prevletterx = letterx;
					}
					if(charlen == 0)
						break;					
					charlen = SLIM_ABS(charlen);
					k = k+charlen;
				}
			}
		}
#else /* !SLIM_CONFIG_CSS_PROPERTY_SPACING */

	for (i = 0; i < n; i++){
		r[i].fY = in_cookie->fLeafY;
		r[i].fHeight = in_cookie->fLeafHeight;
	}
	r[0].fX = in_cookie->fLeafX;
	if (n == 1){
		r[0].fWidth = in_cookie->fLeafWidth;
	}else{
		TPageDepot *depot;
		TPageFont *page_font;
		TI18NCharLenInfo chlen_info;
		depot = TPageEditor_PageDepot(self);
		page_font_pix = style_ex->fPageFont;
		if (page_font_pix == slim_pix_nil) {
			page_font_pix = TPageDepot_DefaultPageFont(depot);
		}
		page_font = TPageDepot_LockItem(depot, page_font_pix);
		TI18NCharLenInfo_Init(&chlen_info,in_cookie->fCharSet); 
		for (i = 0; i < n; i++){
			r[i].fWidth = TPageDepot_GetCharsWidth(depot, page_font,
												   ss[i].s, ss[i].len, in_cookie->fCharSet, &chlen_info);
		}
		TPageDepot_UnlockItem(depot, page_font_pix);
		for (i = 1; i < n; i++){
			r[i].fX = r[i - 1].fX + r[i - 1].fWidth;
		}
	}
	for (i = 0; i < n; i++){
		if (bg[i] != SLIM_COLOR_TRANSPARENT)
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r[i], bg[i]);
		awsfont = style_ex->fAWSFont;
		if (!awsfont) {
			awsfont = TPageDepot_DefaultAWSFont(TPageEditor_PageDepot(self));
		}
		TBrowserPane_AWSDrawText(
			self->fPane, in_cookie->fAWSDC, awsfont,
			ss[i].s, ss[i].len, in_cookie->fCharSet,
			r[i].fX, r[i].fY, r[i].fWidth, r[i].fHeight, fg[i], 
			slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));
	}
#endif	/* SLIM_CONFIG_CSS_PROPERTY_SPACING */
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
}

static void
TPageEditor_DrawText(TPageEditor *self, TPageEditorDraw *in_cookie, slim_char *in_s, slim_int in_len)
{
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TRect r;
	TColor text_color, bg_color, line_color, overline_color, line_through_color;
	slim_int line_weight;
	slim_bool default_focus = slim_false;
	TAWSFont awsfont;
#ifdef SLIM_CONFIG_USE_BIDI
	TString reverse_text = slim_nil;
#endif
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING
	slim_int word_spacing=0,letter_spacing=0,white_spacing=0;
	slim_int letternum=0, wordnum=0;
	slim_int i,j, letterx,prev,prevletterx;
#endif
	if (in_len <= 0)
		return;

	if (in_cookie->fInline->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		bg_color = disp_style_ex->fOpaqueBGColor;
		overline_color = disp_style_ex->fOverlineColor;
		line_through_color = disp_style_ex->fLineThroughColor;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	} else {
		bg_color = SLIM_COLOR_WHITE;
		overline_color = line_through_color = SLIM_COLOR_TRANSPARENT;
	}

	if ((in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_FOCUSED) && !TPageEditor_IsSelectImageMode(self)) {
		/* Ugh! config */
#ifdef STB_PATCHES_169
		if (TPageEditor_BrowserPref(self)->fHighlightLinkFocused)
#endif
		{text_color = SLIM_COLOR_WHITE;
		bg_color = SLIM_COLOR_BLUE;}
#ifdef STB_PATCHES_169
		else
		{text_color = TPageEditor_GetTextColor(self, &in_cookie->fInline->fDisplayStyle,
			in_cookie->fInline->fDisplayStyle.fColor, bg_color);
		bg_color = SLIM_COLOR_TRANSPARENT;}
#endif
		if (self->fClass->fGetFocusColor) {
			(*self->fClass->fGetFocusColor)(self, in_cookie->fInlinePix, &text_color, &bg_color);
		}
		TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
		if (bg_color != SLIM_COLOR_TRANSPARENT) {
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, bg_color);
		}
		default_focus = slim_true;
	}else{
		text_color = TPageEditor_GetTextColor(self, &in_cookie->fInline->fDisplayStyle,
			in_cookie->fInline->fDisplayStyle.fColor, bg_color);
	}

	if (!(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINK)
			|| (in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINKSTOP)
			|| !(TPageEditor_PageDepot(self)->fFlag & SLIM_DEPOT_BLINKOFF)
			|| !TBrowserPane_EnableBlink(self->fPane)
			|| (self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)){
		/* underline */
		if (in_cookie->fInline->fDisplayStyle.fUnderlineColor != SLIM_COLOR_TRANSPARENT){
			SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE);
			line_weight = in_cookie->fLeafHeight / 24 + 1;
			TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY + in_cookie->fLeafHeight - line_weight,
				in_cookie->fLeafWidth, line_weight);
			if (default_focus ||
				in_cookie->fInline->fDisplayStyle.fUnderlineColor == in_cookie->fInline->fDisplayStyle.fColor) {
				line_color = text_color;
			} else {
				line_color = TPageEditor_GetTextColor(self, &in_cookie->fInline->fDisplayStyle,
					in_cookie->fInline->fDisplayStyle.fUnderlineColor, bg_color);
			}
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, line_color);
		}

		/* overline */
		if (overline_color != SLIM_COLOR_TRANSPARENT){
			SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE);
			line_weight = in_cookie->fLeafHeight / 24 + 1;
			TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, line_weight);
			if (default_focus || overline_color == in_cookie->fInline->fDisplayStyle.fColor) {
				line_color = text_color;
			} else {
				line_color = TPageEditor_GetTextColor(self,
					&in_cookie->fInline->fDisplayStyle, overline_color, bg_color);
			}
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, line_color);
		}

		/* text */
		style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
#ifdef SLIM_CONFIG_USE_BIDI
		if ((in_cookie->fLeaf->uObject.fType->fVariantFlag & SLIM_EDITOR_TFRAGVARIANT_RTL) == SLIM_EDITOR_TFRAGVARIANT_RTL) {
			slim_bidi_make_reverse_text(in_s, in_len, in_cookie->fCharSet, &reverse_text);
		}
		if (reverse_text != slim_nil) {
			/* in_s and in_len are overridden. */
			in_s = TString_Lock(reverse_text);
			in_len = slim_strlen(in_s);
		}
#endif
		if ((in_cookie->fDrawFlag & (SLIM_EDITORDRAW_FLAG_SELECT_OPEN|SLIM_EDITORDRAW_FLAG_SELECT_CLOSE)) !=
			SLIM_EDITORDRAW_FLAG_SELECT_OPEN){
			awsfont = style_ex->fAWSFont;
			if (!awsfont) {
				awsfont = TPageDepot_DefaultAWSFont(TPageEditor_PageDepot(self));
			}
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING
			word_spacing =  style_ex->fWordSpacing;
			letter_spacing =  style_ex ->fLetterSpacing;
			letterx = in_cookie->fLeafX;
			white_spacing = TPageEditor_GetCharsWidth(self, SLIM_T(" "),1, style_ex->fPageFont,in_cookie->fCharSet);

			prev = 0;
			if(word_spacing == 0 && letter_spacing ==0)
				TBrowserPane_AWSDrawText(
					self->fPane, in_cookie->fAWSDC, awsfont,
					in_s, in_len, in_cookie->fCharSet,
					in_cookie->fLeafX, in_cookie->fLeafY,
					in_cookie->fLeafWidth, in_cookie->fLeafHeight, text_color,
					slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));

				else {
				prevletterx = in_cookie->fLeafX;
				for(i=0;i<=in_len;) {
					slim_int n=TPageEditor_FastCharLen(in_s+i,in_len-i, in_cookie->fCharSet) ;
					slim_int lastcharwidth=0;
					if ( (n==1 && slim_iswhite(*(in_s+i) ) ) || i == in_len)  {
						wordnum ++;
						for(j=prev;j<i && j<in_len;)  {
							slim_int lettern;
							slim_int spacenum;
							slim_int width;

							lettern = TPageEditor_FastCharLen(in_s+j,in_len-j, in_cookie->fCharSet) ;
							letterx = prevletterx;
							width = TPageEditor_GetCharsWidth(self,in_s+prev,j-prev, style_ex->fPageFont, in_cookie->fCharSet);
							spacenum = TPageEditor_GetCharsNum(in_s,in_len,prev,j,in_cookie->fCharSet);
							letterx += spacenum*letter_spacing + width;
							lastcharwidth = TPageEditor_GetCharsWidth(self,in_s+j,lettern, style_ex->fPageFont, in_cookie->fCharSet);

							TBrowserPane_AWSDrawText(
								self->fPane, in_cookie->fAWSDC, awsfont,
								in_s+j, lettern, in_cookie->fCharSet,
								letterx, in_cookie->fLeafY,
								in_cookie->fLeafWidth, in_cookie->fLeafHeight, text_color,
								slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));
							j=j+lettern;
						}
						prev = i+1;

						if(word_spacing == 0)
							letterx += white_spacing +lastcharwidth;
						else
							letterx+=word_spacing + lastcharwidth;
						prevletterx = letterx;
					}
					if(n == 0)
						return;					
					n = SLIM_ABS(n);
					i = i+n;
				}
			}
#else /* !SLIM_CONFIG_CSS_PROPERTY_SPACING */
			TBrowserPane_AWSDrawText(
				self->fPane, in_cookie->fAWSDC, awsfont,
				in_s, in_len, in_cookie->fCharSet,
				in_cookie->fLeafX, in_cookie->fLeafY,
				in_cookie->fLeafWidth, in_cookie->fLeafHeight, text_color,
				slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));
#endif /* SLIM_CONFIG_CSS_PROPERTY_SPACING */
		}else{
			TPageEditor_DrawSelectedText(self, in_cookie, in_s, in_len, text_color);
		}
#ifdef SLIM_CONFIG_USE_BIDI
		if (reverse_text != slim_nil) {
			TString_Unlock(reverse_text);
			TString_Delete(reverse_text);
			reverse_text = slim_nil;
		}
#endif
		TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

		/* line-through */
		if (line_through_color != SLIM_COLOR_TRANSPARENT) {
			SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH);
			line_weight = in_cookie->fLeafHeight / 24 + 1;
			TRect_SetXYWH(&r, in_cookie->fLeafX,
				in_cookie->fLeafY + (in_cookie->fLeafHeight - line_weight) / 2,
				in_cookie->fLeafWidth, line_weight);
			if (default_focus || line_through_color == in_cookie->fInline->fDisplayStyle.fColor) {
				line_color = text_color;
			} else {
				line_color = TPageEditor_GetTextColor(self,
					&in_cookie->fInline->fDisplayStyle, line_through_color, bg_color);
			}
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, line_color);
		}
	}
}

static void
TPageEditor_DrawReplacedFocusOutline(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_outer_r)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TRect r;
	slim_int bw;
	slim_bool is_block;

	if (!(in_cookie->fInline->fDisplayStyle.fTextDecor &
	    (SLIM_STYLE_TEXTDECOR_FOCUSED | SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED)))
		return;
	if (TRect_IsEmpty(&in_cookie->fLeaf->uReplaced.fInnerRect))
		return;
	if (TPageEditor_IsSelectImageMode(self))
		return;

	depot = TPageEditor_PageDepot(self);
	if (self->fPane->fFocusedEventTarget != slim_pix_nil) {
		evt = TPageDepot_LocateItem(depot, self->fPane->fFocusedEventTarget);
		is_block = (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BLOCK);
		TPageDepot_UnlocateItem(depot, self->fPane->fFocusedEventTarget);
		if (is_block)
			return;
	} else {
		SLIM_ASSERT(slim_false);
	}

	TRect_SetRect(&r, in_outer_r);

	switch (in_cookie->fLeaf->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_IMAGE:
		bw = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
#ifdef STB_PATCHES_111
	        if (TPageEditor_BrowserPref(self)->fFocusOutlineInside)
#endif
		TPageEditor_AdjustImageFocusRect(self, &in_cookie->fLeaf->uImage, bw, &r);
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		bw = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:
		bw = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_INPUT];
		break;
	case SLIM_EDITOR_TYPEID_IFRAME:
		bw = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_IFRAME];
		break;
	case SLIM_EDITOR_TYPEID_EMBED:
		bw = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN];
		break;
	default:
		bw = 0;
		SLIM_ASSERT(slim_false);
		break;
	}

	TBrowserPane_AWSDrawFocusOutline(self->fPane, in_cookie->fAWSDC, &r, bw);
}

static void
TPageEditor_DrawImage(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_view_r)
{
	TPageDepot *depot;
	TEditorItem_Image *image;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int x, y;
	TRect outer_r, padding_r;

	depot = TPageEditor_PageDepot(self);
	image = &in_cookie->fLeaf->uImage;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);

	/* precalc geometries */
	x = in_cookie->fLeafX + image->fInnerRect.fX;
	y = in_cookie->fLeafY + image->fInnerRect.fY;
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, image->fRect.fWidth, image->fRect.fHeight);
	TRect_InsetEdges(&outer_r,
		style_ex->fMargin[SLIM_STYLE_TOP], style_ex->fMargin[SLIM_STYLE_RIGHT],
		style_ex->fMargin[SLIM_STYLE_BOTTOM], style_ex->fMargin[SLIM_STYLE_LEFT]);

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		/* draw outline */
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &outer_r, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		TRect_SetXYWH(&padding_r, x, y, image->fInnerRect.fWidth, image->fInnerRect.fHeight);

		/* start on-demand docode */
		if (TRect_IntersectRect(&padding_r, in_view_r, slim_nil)) {
			TPageDepot_AutoLoadImage(depot, image->fPageImage);
			TPageDepot_StartImageDecode(depot, image->fPageImage);
		}

		/* draw background */
		if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &outer_r, disp_style_ex->fBackgroundColor);
		if (disp_style_ex->fBackgroundImage){
			TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &outer_r, &padding_r,
					SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
		}

		/* draw image */
		TPageDepot_DrawImage(depot, in_cookie->fAWSDC, image->fPageImage, x, y);

		/* draw border */
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0 || style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 ||
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0 || style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0) {
			TRect_InsetEdges(&padding_r,
				-style_ex->fPadding[SLIM_STYLE_TOP], -style_ex->fPadding[SLIM_STYLE_RIGHT],
				-style_ex->fPadding[SLIM_STYLE_BOTTOM], -style_ex->fPadding[SLIM_STYLE_LEFT]);
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &outer_r, &padding_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}

	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

	TPageEditor_DrawReplacedFocusOutline(self, in_cookie, &outer_r);
}

#ifdef SLIM_CONFIG_USE_CANVAS
static void
TPageEditor_DrawCanvasElement(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_view_r)
{
	TPageDepot *depot;
	TEditorItem_Canvas *canvas;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int x, y;
	TRect outer_r, padding_r;

	depot = TPageEditor_PageDepot(self);
	canvas = &in_cookie->fLeaf->uCanvas;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);

	/* precalc geometries */
	x = in_cookie->fLeafX + canvas->fInnerRect.fX;
	y = in_cookie->fLeafY + canvas->fInnerRect.fY;
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, canvas->fRect.fWidth, canvas->fRect.fHeight);
	TRect_InsetEdges(&outer_r,
		style_ex->fMargin[SLIM_STYLE_TOP], style_ex->fMargin[SLIM_STYLE_RIGHT],
		style_ex->fMargin[SLIM_STYLE_BOTTOM], style_ex->fMargin[SLIM_STYLE_LEFT]);

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		/* draw outline */
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &outer_r, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		TRect_SetXYWH(&padding_r, x, y, canvas->fInnerRect.fWidth, canvas->fInnerRect.fHeight);

		/* draw background */
		if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &outer_r, disp_style_ex->fBackgroundColor);
		}
		if (disp_style_ex->fBackgroundImage) {
			TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &outer_r, &padding_r,
					SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
		}

		/* draw canvas */
		TPageDepot_DrawCanvas(depot, in_cookie->fAWSDC, canvas->fPageCanvas, x, y, canvas->fInnerRect.fWidth, canvas->fInnerRect.fHeight);

		/* draw border */
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0 || style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 ||
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0 || style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0) {
			TRect_InsetEdges(&padding_r,
				-style_ex->fPadding[SLIM_STYLE_TOP], -style_ex->fPadding[SLIM_STYLE_RIGHT],
				-style_ex->fPadding[SLIM_STYLE_BOTTOM], -style_ex->fPadding[SLIM_STYLE_LEFT]);
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &outer_r, &padding_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}

	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

	TPageEditor_DrawReplacedFocusOutline(self, in_cookie, &outer_r);
}
#endif /* #ifdef SLIM_CONFIG_USE_CANVAS */

static void
TPageEditor_DrawInput(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	TEditorItem_Input *input;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int x, y;
	TRect outer_r, padding_r;
	TPageInput_Common *page_input;
	TPageEventTarget *evt;
	TAWSControl focused_control;
	slim_pix dummy_pix;
	slim_bool need_notify;

	input = &in_cookie->fLeaf->uInput;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);

	/* precalc geometries */
	x = in_cookie->fLeafX + input->fInnerRect.fX;
	y = in_cookie->fLeafY + input->fInnerRect.fY;
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, input->fRect.fWidth, input->fRect.fHeight);
	TRect_InsetEdges(&outer_r,
		style_ex->fMargin[SLIM_STYLE_TOP], style_ex->fMargin[SLIM_STYLE_RIGHT],
		style_ex->fMargin[SLIM_STYLE_BOTTOM], style_ex->fMargin[SLIM_STYLE_LEFT]);

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		/* draw outline */
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &outer_r, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		TRect_SetXYWH(&padding_r, x, y, input->fInnerRect.fWidth, input->fInnerRect.fHeight);

		/* draw background */
		if (padding_r.fWidth != outer_r.fWidth || padding_r.fHeight != outer_r.fHeight) {
			if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
				TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &outer_r, disp_style_ex->fBackgroundColor);
			if (disp_style_ex->fBackgroundImage){
				TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &outer_r, &padding_r,
						SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
			}
		}

		/* draw input */
		if (input->fPageInput) {
			page_input = TPageDepot_LockItem(TPageEditor_PageDepot(self), input->fPageInput);
			need_notify = page_input->fInputFlag & SLIM_PAGEINPUT_FLAG_PENDING_NTFYFOCUS;
			page_input->fInputFlag &= ~SLIM_PAGEINPUT_FLAG_PENDING_NTFYFOCUS;
			if (page_input->fAWSControl){
				if (self->fPane == self->fPane->fBrowserWindow->fFocusedPane &&
					self->fPane->fFocusedEventTarget) {
					evt = TPageDepot_LocateItem(TPageEditor_PageDepot(self), self->fPane->fFocusedEventTarget);
					focused_control = TPageEditor_ElementAWSControl(self, evt->fEditorElement, &dummy_pix);
					TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), self->fPane->fFocusedEventTarget);
				} else {
					focused_control = slim_nil;
				}

				TBrowserPane_AWSMoveControlTo(self->fPane,
						page_input->fAWSControl, page_input->fInputType, padding_r.fX, padding_r.fY);
				TBrowserPane_AWSShowControl(self->fPane, in_cookie->fAWSDC, page_input->fAWSControl, page_input->fInputType, slim_true);
				if (page_input->fAWSControl == focused_control) {
					if (need_notify) {
						TBrowserPane_AWSNotifyFocus(self->fPane,
							self->fPane->fBrowserWindow->fAWSWindow,
							self->fPane->fAWSPane, focused_control,
							slim_nil, slim_nil, slim_nil);	/* Ugh!: blur */
					}
				}
				page_input->fInputFlag |= SLIM_PAGEINPUT_FLAG_VISIBLE_VIEWABLE;
			}
			TPageDepot_UnlockItem(TPageEditor_PageDepot(self), input->fPageInput);
		}

		/* draw border */
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0 || style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 ||
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0 || style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0) {
			TRect_InsetEdges(&padding_r,
				-style_ex->fPadding[SLIM_STYLE_TOP], -style_ex->fPadding[SLIM_STYLE_RIGHT],
				-style_ex->fPadding[SLIM_STYLE_BOTTOM], -style_ex->fPadding[SLIM_STYLE_LEFT]);
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &outer_r, &padding_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}

	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

	if (TPageEditor_PageDepot(self)->fClass->fFlag & SLIM_DEPOT_DRAWOL_INPUTINANCHOR)
		TPageEditor_DrawReplacedFocusOutline(self, in_cookie, &outer_r);
}

static void
TPageEditor_DrawIFrame(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	TEditorItem_IFrame *iframe;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int x, y;
	TRect outer_r, padding_r, r;
	TBrowserPane *pane, *frame_pane;
	TPageDepot *depot;
	TPageFrame *page_frame;

	depot = TPageEditor_PageDepot(self);
	iframe = &in_cookie->fLeaf->uIFrame;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);

	/* precalc geometries */
	x = in_cookie->fLeafX + iframe->fInnerRect.fX;
	y = in_cookie->fLeafY + iframe->fInnerRect.fY;
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, iframe->fRect.fWidth, iframe->fRect.fHeight);
	TRect_InsetEdges(&outer_r,
		style_ex->fMargin[SLIM_STYLE_TOP], style_ex->fMargin[SLIM_STYLE_RIGHT],
		style_ex->fMargin[SLIM_STYLE_BOTTOM], style_ex->fMargin[SLIM_STYLE_LEFT]);

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		/* draw outline */
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &outer_r, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		TRect_SetXYWH(&padding_r, x, y, iframe->fInnerRect.fWidth, iframe->fInnerRect.fHeight);

		pane = self->fPane;
		/* draw background */
		if (padding_r.fWidth != outer_r.fWidth || padding_r.fHeight != outer_r.fHeight) {
			if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
				TBrowserPane_AWSFillRect(pane, in_cookie->fAWSDC, &outer_r, disp_style_ex->fBackgroundColor);
			}
			if (disp_style_ex->fBackgroundImage){
				TPageDepot_DrawBackgroundImage(depot, in_cookie->fAWSDC, &outer_r, &padding_r,
						SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
			}
		}

		/* draw iframe */
		page_frame = TPageDepot_LockItem(depot, iframe->fPageFrame);
		frame_pane = page_frame->fBrowserPane;
		if (frame_pane != slim_nil) {
			if (frame_pane != TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(frame_pane))) {
				TBrowserPane_AWSMoveInsidePaneTo(frame_pane, padding_r.fX, padding_r.fY);
			}
			TBrowserPane_AWSGetClipRect(pane, in_cookie->fAWSDC, &r);
			TBrowserPane_AWSShowInsidePane(frame_pane, in_cookie->fAWSDC, slim_true);
			TBrowserPane_AWSSetClipRect(pane, in_cookie->fAWSDC, &r);
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE;
		}
		TPageDepot_UnlockItem(depot, iframe->fPageFrame);

		/* draw border */
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0 || style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 ||
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0 || style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0) {
			TRect_InsetEdges(&padding_r,
				-style_ex->fPadding[SLIM_STYLE_TOP], -style_ex->fPadding[SLIM_STYLE_RIGHT],
				-style_ex->fPadding[SLIM_STYLE_BOTTOM], -style_ex->fPadding[SLIM_STYLE_LEFT]);
			TBrowserPane_AWSDrawBorder(pane, in_cookie->fAWSDC, &outer_r, &padding_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}

	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

	if (depot->fClass->fFlag & SLIM_DEPOT_DRAWOL_IFRAMEINANCHOR) {
		TPageEditor_DrawReplacedFocusOutline(self, in_cookie, &outer_r);
	}
}

static void
TPageEditor_DrawEmbed(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	TEditorItem_Embed *embed;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int x, y;
	TRect outer_r, padding_r;
	TPageDepot *depot;

	depot = TPageEditor_PageDepot(self);
	embed = &in_cookie->fLeaf->uEmbed;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);

	/* precalc geometries */
	x = in_cookie->fLeafX + embed->fInnerRect.fX;
	y = in_cookie->fLeafY + embed->fInnerRect.fY;
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, embed->fRect.fWidth, embed->fRect.fHeight);
	TRect_InsetEdges(&outer_r,
		style_ex->fMargin[SLIM_STYLE_TOP], style_ex->fMargin[SLIM_STYLE_RIGHT],
		style_ex->fMargin[SLIM_STYLE_BOTTOM], style_ex->fMargin[SLIM_STYLE_LEFT]);

	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		/* draw outline */
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, &outer_r, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		TRect_SetXYWH(&padding_r, x, y, embed->fInnerRect.fWidth, embed->fInnerRect.fHeight);

		/* draw background */
		if (padding_r.fWidth != outer_r.fWidth || padding_r.fHeight != outer_r.fHeight) {
			if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
				TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &outer_r, disp_style_ex->fBackgroundColor);
			if (disp_style_ex->fBackgroundImage){
				TPageDepot_DrawBackgroundImage(depot, in_cookie->fAWSDC, &outer_r, &padding_r,
						SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
			}
		}

		/* draw embed window */
		TPageDepot_DrawEmbed(depot, in_cookie->fAWSDC, embed->fPageEmbed, &padding_r);

		/* draw border */
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0 || style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 ||
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0 || style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0) {
			TRect_InsetEdges(&padding_r,
				-style_ex->fPadding[SLIM_STYLE_TOP], -style_ex->fPadding[SLIM_STYLE_RIGHT],
				-style_ex->fPadding[SLIM_STYLE_BOTTOM], -style_ex->fPadding[SLIM_STYLE_LEFT]);
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, &outer_r, &padding_r,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}

	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

	if (depot->fClass->fFlag & SLIM_DEPOT_DRAWOL_EMBEDINANCHOR)
		TPageEditor_DrawReplacedFocusOutline(self, in_cookie, &outer_r);
}

static void
TPageEditor_DrawInlineBG(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_outer, TRect *in_inner,
		slim_bool in_firstline)
{
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TEditorStyle_BGImageBlock *bgimg_style;

	disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) {
		SLIM_ASSERT(disp_style_ex->fOutlineWidth > 0);
		TPageEditor_DrawOutline(self, in_cookie->fAWSDC, in_outer, disp_style_ex->fOutlineWidth,
			disp_style_ex->fOutlineColor, disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
	} else {
		bgimg_style = SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex);
		if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
			TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, in_outer, disp_style_ex->fBackgroundColor);
		}
		if (disp_style_ex->fBackgroundImage &&
			self->fOmitDrawBGBoxPix != in_cookie->fInlinePix &&
				(in_firstline
					|| bgimg_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT
					|| bgimg_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT_X)){
			TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, in_outer, in_inner,
					SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
		}
		if (in_outer->fX != in_inner->fX || in_outer->fY != in_inner->fY ||
			in_outer->fWidth != in_inner->fWidth || in_outer->fHeight != in_inner->fHeight) {
			TBrowserPane_AWSDrawBorder(self->fPane, in_cookie->fAWSDC, in_outer, in_inner,
				disp_style_ex->fBorderColor, disp_style_ex->fBorderStyle);
		}
		if (disp_style_ex->fOutlineWidth > 0) {
			in_cookie->fHasInlineOutline = slim_true;
		}
	}
	TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
}

static void
TPageEditor_DrawInlineBGWithGaps(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_outer, TRect *in_inner,
								 slim_pix in_bggap_pix, slim_bool in_firstline)
{
	slim_pix bggap_pix;
	slim_int diff, left, right;
	TEditorItem_InlineBGGap *bggap;
	TRect outer_r, padding_r;

	SLIM_ASSERT(in_bggap_pix != slim_pix_nil);

	bggap_pix = in_bggap_pix;
	diff = in_inner->fX - in_outer->fX;

	bggap = TPageEditor_LocateItem(self, bggap_pix);
	left = bggap->fLeft;
	right = bggap->fRight;
	TPageEditor_UnlocateItem(self, bggap_pix);

	/*
	 * +------------------|  |---
	 * |                  |  |
	 * |          +-------|  |---
	 * |<- diff ->|       |  |
	 * |          +-------|  |---
	 * |                  |  |
	 * +------------------|  |---
	 * |                  |  |
	 * |<----- left ----->|  |
	 * |<----- right ------->|
	 */
	TRect_SetXYWH(&outer_r, in_outer->fX, in_outer->fY, left, in_outer->fHeight);
	TRect_SetXYWH(&padding_r, in_inner->fX, in_inner->fY, left - diff, in_inner->fHeight);
	TPageEditor_DrawInlineBG(self, in_cookie, &outer_r, &padding_r, in_firstline);

	bggap_pix = TPageEditor_NextItem(self, bggap_pix);
	while (bggap_pix != slim_pix_nil) {
		bggap = TPageEditor_LocateItem(self, bggap_pix);
		left = bggap->fLeft;
		TPageEditor_UnlocateItem(self, bggap_pix);

		/*
		 * +------------------|  |-----|  |---
		 * |                  |  |     |  |
		 * |          +-------|  |-----|  |---
		 * |<- diff ->|       |  |     |  |
		 * |          +-------|  |-----|  |---
		 * |                  |  |     |  |
		 * +------------------|  |-----|  |---
		 * |                     |     |
		 * |<----- right ------->|     |
		 * |<----- left -------------->|
		 */
		TRect_SetXYWH(&outer_r, in_outer->fX + right, in_outer->fY, left - right, in_outer->fHeight);
		TRect_SetXYWH(&padding_r, in_outer->fX + right, in_inner->fY, left - right, in_inner->fHeight);
		TPageEditor_DrawInlineBG(self, in_cookie, &outer_r, &padding_r, in_firstline);
		bggap = TPageEditor_LocateItem(self, bggap_pix);
		right = bggap->fRight;
		TPageEditor_UnlocateItem(self, bggap_pix);

		bggap_pix = TPageEditor_NextItem(self, bggap_pix);
	}

	/*
	 * +------------------|  |--|  |--------+
	 * |                  |  |  |  |        |
	 * |          +-------|  |--|  |-----+  |
	 * |<- diff ->|       |  |  |  |     |  |
	 * |          +-------|  |--|  |-----+  |
	 * |                  |  |  |  |        |
	 * +------------------|  |--|  |--------+
	 * |                        |  |
	 * |<----- left ----------->|  |
	 * |<----- right ------------->|
	 */
	TRect_SetXYWH(&outer_r, in_outer->fX + right, in_outer->fY, in_outer->fWidth - right, in_outer->fHeight);
	TRect_SetXYWH(&padding_r, in_outer->fX + right, in_inner->fY, in_inner->fWidth - right + diff, in_inner->fHeight);
	TPageEditor_DrawInlineBG(self, in_cookie, &outer_r, &padding_r, in_firstline);
}

static void
TPageEditor_DrawOpenInlineBG(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	slim_pix bggap_pix;
	TEditorItem_CloseInline *close;
	TEditorStyle_InlineEx *style_ex;
	TRect outer_r, padding_r;
	slim_bool single_line = slim_false;

	if (in_cookie->fInline->fDisplayStyleEx == slim_pix_nil)	/* Ugh!: */
		return;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
	outer_r.fX += style_ex->fMargin[SLIM_STYLE_LEFT];
	outer_r.fWidth -= style_ex->fMargin[SLIM_STYLE_LEFT];
	if (in_cookie->fLeaf->uOpenInline.fCloseInline
		&& in_cookie->fLeaf->uOpenInline.fBGRight != SLIM_INT_MIN) {
		close = TPageEditor_LocateItem(self, in_cookie->fLeaf->uOpenInline.fCloseInline);
		if (close->fBGLeft == SLIM_INT_MAX)
			single_line = slim_true;	/* inline is on single line */
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uOpenInline.fCloseInline);
	}
	padding_r = outer_r;
	TRect_InsetEdges(&padding_r, style_ex->fBorderWidth[SLIM_STYLE_TOP],
		single_line ? style_ex->fBorderWidth[SLIM_STYLE_RIGHT] : 0,
		style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
	bggap_pix = TPageEditor_FirstChild(self, in_cookie->fLeafPix);
	if (bggap_pix == slim_pix_nil) {
		TPageEditor_DrawInlineBG(self, in_cookie, &outer_r, &padding_r, slim_true);
	} else {
		TPageEditor_DrawInlineBGWithGaps(self, in_cookie, &outer_r, &padding_r, bggap_pix, slim_true);
	}
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
}

static void
TPageEditor_DrawWrappedInlineBG(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	slim_pix bggap_pix;
	TEditorStyle_InlineEx *style_ex;
	TRect outer_r, padding_r;

	if (in_cookie->fInline->fDisplayStyleEx == slim_pix_nil)	/* Ugh!: */
		return;
	style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
	TRect_SetXYWH(&outer_r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
	if (in_cookie->fLeaf->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK)
		outer_r.fWidth -= style_ex->fMargin[SLIM_STYLE_RIGHT];
	padding_r = outer_r;
	TRect_InsetEdges(&padding_r,
		style_ex->fBorderWidth[SLIM_STYLE_TOP], 0, style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], 0);
	if (in_cookie->fLeaf->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK)
		padding_r.fWidth -= style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	bggap_pix = TPageEditor_FirstChild(self, in_cookie->fLeafPix);
	if (bggap_pix == slim_pix_nil) {
		TPageEditor_DrawInlineBG(self, in_cookie, &outer_r, &padding_r, slim_false);
	} else {
		TPageEditor_DrawInlineBGWithGaps(self, in_cookie, &outer_r, &padding_r, bggap_pix, slim_false);
	}
	TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
}

static void
TPageEditor_DrawSymbolMarker(TPageEditor *self, TPageEditorDraw *in_cookie)
{
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TRect r;
	TColor symbol_color, bg_color;
	slim_char buf[13];
	slim_int len;
	TAWSFont awsfont;

	if (in_cookie->fLeaf->uMarker.fSymbol == SLIM_STYLE_ENUM_NONE)
		return;
	if (!(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINK)
			|| (in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINKSTOP)
			|| !(TPageEditor_PageDepot(self)->fFlag & SLIM_DEPOT_BLINKOFF)
			|| (self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)){
		/* Ugh!: should symbols blink also? */
		TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY,
				in_cookie->fLeaf->uMarker.fRect.fWidth, in_cookie->fLeaf->uMarker.fRect.fHeight);
		if (in_cookie->fLeaf->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_INSIDE) {
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fAnonInlinePix);
			bg_color = disp_style_ex->fOpaqueBGColor;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fAnonInlinePix);
		} else if (in_cookie->fInline->fDisplayStyleEx) {
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
			bg_color = disp_style_ex->fOpaqueBGColor;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		} else {
			bg_color = SLIM_COLOR_WHITE;
		}
		symbol_color = TPageEditor_GetTextColor(self, &in_cookie->fInline->fDisplayStyle,
			in_cookie->fInline->fDisplayStyle.fColor, bg_color);
		switch (in_cookie->fLeaf->uMarker.fSymbol){
		case SLIM_STYLE_ENUM_DISC:
		case SLIM_STYLE_ENUM_CIRCLE:
		case SLIM_STYLE_ENUM_SQUARE:
			style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
			awsfont = style_ex->fAWSFont;
			if (!awsfont) {
				awsfont = TPageDepot_DefaultAWSFont(TPageEditor_PageDepot(self));
			}
			TBrowserPane_AWSDrawSymbolMarker(self->fPane, in_cookie->fAWSDC, awsfont,
					in_cookie->fLeaf->uMarker.fSymbol, &r, symbol_color);
			TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
			break;
		default:
			symbol_color = TPageEditor_GetTextColor(self, &in_cookie->fInline->fDisplayStyle,
				in_cookie->fInline->fDisplayStyle.fColor, bg_color);
			style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
			awsfont = style_ex->fAWSFont;
			if (!awsfont) {
				awsfont = TPageDepot_DefaultAWSFont(TPageEditor_PageDepot(self));
			}
			TPageEditor_NumericMarkerText(self, in_cookie->fLeaf->uMarker.fSymbol,
					in_cookie->fLeaf->uMarker.fValue, awsfont, style_ex->fDirection, buf, &len);
			TBrowserPane_AWSDrawText(self->fPane, in_cookie->fAWSDC,
					awsfont, buf, len, SLIM_CHARSET_ISO_8859_1,
					in_cookie->fLeafX, in_cookie->fLeafY, 
					in_cookie->fLeafWidth, in_cookie->fLeafHeight, symbol_color, 
					slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi));
			TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
			break;
		}
	}
}

static void
TPageEditor_DrawMarker(TPageEditor *self, TPageEditorDraw *in_cookie, TRect *in_view_r)
{
	TPageDepot *depot;
	TEditorItem_Marker *marker;
	TRect marker_r;
	slim_int x, y;

	depot = TPageEditor_PageDepot(self);
	marker = &in_cookie->fLeaf->uMarker;

	x = in_cookie->fLeafX;
	y = in_cookie->fLeafY;
	TRect_SetXYWH(&marker_r, x, y, marker->fRect.fWidth, marker->fRect.fHeight);

	/* start on-demand loaing and docoding */
	if (TRect_IntersectRect(&marker_r, in_view_r, slim_nil)) {
		TPageDepot_AutoLoadImage(depot, marker->fPageImage);
		TPageDepot_StartImageDecode(depot, marker->fPageImage);
	}
	if (!marker->fPageImage ||
		TPageDepot_DrawItemImage(depot, in_cookie->fAWSDC, marker->fPageImage, x, y) == SLIM_E_NOTFOUND) {
		/* if URL is invalid or image cannot be retrieved, default is symbol marker */
		TPageEditor_DrawSymbolMarker(self, in_cookie);
	}
}

static void
TPageEditor_DrawLineItem(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix, TRect *in_r)
{
	TBrowserPane *pane;
	TEditorItem_Text *text;
	TEditorItem_CloseInline *close;
	TEditorItem_Line *line;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TPageFrame *page_frame;
	slim_int visibility, outline_width, offset, length;
	slim_pix parent, test_inline_pix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	parent = slim_pix_nil;
#endif

	SLIM_PIX_UNINITIALIZE(parent);

	if (in_cookie->fSelectStart.fPix == in_pix) {
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
	}
	in_cookie->fLeafPix = in_pix;
	in_cookie->fLeaf = TPageEditor_LockItem(self, in_pix);

	/* if the item is of open-inline-related type, get current inline context and relativity offset */
	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		test_inline_pix = in_cookie->fLeaf->uOpenInline.fInline;
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		test_inline_pix = in_cookie->fLeaf->uLineBGMark.fInline;
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		close = TPageEditor_LocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		test_inline_pix = close->fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		test_inline_pix = in_cookie->fLeaf->uReplaced.fInline;
		break;
	default:
		test_inline_pix = slim_pix_nil;
		break;
	}
	if (test_inline_pix != slim_pix_nil) {
		inline_item = TPageEditor_LocateItem(self, test_inline_pix);
		in_cookie->fCurrentInlineContext = inline_item->fInlineContext;
		TPageEditor_UnlocateItem(self, test_inline_pix);
		if (in_cookie->fCurrentInlineContext != in_cookie->fInlineContext &&
			(in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) == SLIM_FLAG_NONE) {
			in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
		}
	} else {
		SLIM_ASSERT((in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) == SLIM_FLAG_NONE);
	}

	if (in_cookie->fCurrentInlineContext != in_cookie->fInlineContext)
		goto escape2;

	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_SELECT_RECALC) {
			TPageEditor_RecalcSelectContext(self, in_pix, in_cookie);
		}
		in_cookie->fLeafX = in_cookie->fLeaf->uTextFragmentBase.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uTextFragmentBase.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uTextFragmentBase.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uTextFragmentBase.fHeight;
		parent = TEditorItem_ParentItem(in_cookie->fLeaf);
		text = TPageEditor_LocateItem(self, parent);
		in_cookie->fInlinePix = text->fInline;
		TPageEditor_UnlocateItem(self, parent);
		offset = in_cookie->fLeaf->uTextFragmentBase.fText.off;
		if (in_cookie->fLeaf->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
			offset = TPageEditor_CalcTextFragOutlineOffset(self, in_cookie->fLeafPix, offset);
		}
		length = in_cookie->fLeaf->uTextFragmentBase.fText.len;

		if (in_cookie->fSelectStart.fPix == parent) {
			if (in_cookie->fSelectStart.fOffset < offset) {
				in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
			} else if (in_cookie->fSelectStart.fOffset <= offset + length) {
				in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_START|SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
			}
		}
		if (in_cookie->fSelectEnd.fPix == parent) {
			if (in_cookie->fSelectEnd.fOffset < offset) {
				in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
			} else if (in_cookie->fSelectEnd.fOffset <= offset + length) {
				in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_END;
			}
		}
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_MARKER:
		in_cookie->fLeafX = in_cookie->fLeaf->uInlineBase.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uInlineBase.fRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uInlineBase.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uInlineBase.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uInlineBase.fInline;
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		in_cookie->fLeafX = in_cookie->fLeaf->uOpenInline.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uOpenInline.fRect.fY;
		if (in_cookie->fLeaf->uOpenInline.fCloseInline
			&& in_cookie->fLeaf->uOpenInline.fBGRight != SLIM_INT_MIN)
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fBGRight - in_cookie->fLeafX;
		else
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uOpenInline.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uOpenInline.fInline;
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		close = TPageEditor_LocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		in_cookie->fLeafX = close->fBGLeft;
		in_cookie->fLeafY = close->fRect.fY;
		in_cookie->fLeafWidth = close->fRect.fX + close->fRect.fWidth - close->fBGLeft;
		in_cookie->fLeafHeight = close->fRect.fHeight;
		in_cookie->fInlinePix = close->fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		line = TPageEditor_LocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		in_cookie->fLeafX = line->fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uLineBGMark.fY;
		in_cookie->fLeafWidth = line->fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uLineBGMark.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uLineBGMark.fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		break;
	case SLIM_EDITOR_TYPEID_FLOATMARK:
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
		/* through */
	default:
		goto escape2;
	}
	in_cookie->fLeafX += in_cookie->fParaX;
	in_cookie->fLeafY += in_cookie->fParaY;

	in_cookie->fInline = TPageEditor_LockItem(self, in_cookie->fInlinePix);

	if (in_cookie->fInline->fDisplayStyleEx){
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		visibility = disp_style_ex->fVisibility;
		outline_width = disp_style_ex->fOutlineWidth;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
			switch (in_cookie->fLeaf->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_INPUT:
				if (in_cookie->fLeaf->uInput.fPageInput)
					TPageDepot_HidePageInput(TPageEditor_PageDepot(self), in_cookie->fLeaf->uInput.fPageInput);
				break;
			case SLIM_EDITOR_TYPEID_IFRAME:
				page_frame = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_cookie->fLeaf->uIFrame.fPageFrame);
				pane = page_frame->fBrowserPane;
				TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_cookie->fLeaf->uIFrame.fPageFrame);
				if (pane) {
					if (pane == TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(pane)))
						TBrowser_WindowDeselectPane(TBrowserPane_Browser(pane), TBrowserPane_BrowserWindow(pane));
					TPageDepot_HidePageFrame(TPageEditor_PageDepot(self), in_cookie->fLeaf->uIFrame.fPageFrame);
				}
				break;
			case SLIM_EDITOR_TYPEID_EMBED:
				if (in_cookie->fLeaf->uEmbed.fPageEmbed)
					TPageDepot_HidePageEmbed(TPageEditor_PageDepot(self), in_cookie->fLeaf->uEmbed.fPageEmbed);
				break;
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_SELECT_END)
					in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
				in_cookie->fDrawFlag &= ~(SLIM_EDITORDRAW_FLAG_SELECT_START|SLIM_EDITORDRAW_FLAG_SELECT_END);

				if (in_cookie->fSelectStart.fPix == parent && TPageEditor_NextItem(self, in_pix) == slim_pix_nil)
					in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
				if (in_cookie->fSelectEnd.fPix == parent && TPageEditor_NextItem(self, in_pix) == slim_pix_nil)
					in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
				break;
			}
			goto escape;
		}
		if ((in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE) && outline_width <= 0){
			goto escape;
		}
	} else {
		if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE){
			goto escape;
		}
	}

	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		if (in_cookie->fLeaf->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
			TPageEditor_DrawText(self, in_cookie,
								 in_cookie->fEditorContentString + in_cookie->fLeaf->uTextFragment_Editor.fText.off,
								 in_cookie->fLeaf->uTextFragment_Editor.fText.len);
		} else {
			TPageEditor_DrawText(self, in_cookie,
								 in_cookie->fContentString + in_cookie->fLeaf->uTextFragment.fText.off,
								 in_cookie->fLeaf->uTextFragment.fText.len);
		}
		if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_SELECT_END)
			in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
		in_cookie->fDrawFlag &= ~(SLIM_EDITORDRAW_FLAG_SELECT_START|SLIM_EDITORDRAW_FLAG_SELECT_END);

		if (in_cookie->fSelectStart.fPix == parent && TPageEditor_NextItem(self, in_pix) == slim_pix_nil)
			in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
		if (in_cookie->fSelectEnd.fPix == parent && TPageEditor_NextItem(self, in_pix) == slim_pix_nil)
			in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
		TPageEditor_DrawImage(self, in_cookie, in_r);
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		TPageEditor_DrawCanvasElement(self, in_cookie, in_r);
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:
		TPageEditor_DrawInput(self, in_cookie);
		break;
	case SLIM_EDITOR_TYPEID_IFRAME:
		TPageEditor_DrawIFrame(self, in_cookie);
		break;
	case SLIM_EDITOR_TYPEID_EMBED:
		TPageEditor_DrawEmbed(self, in_cookie);
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		TPageEditor_DrawOpenInlineBG(self, in_cookie);
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		TPageEditor_DrawWrappedInlineBG(self, in_cookie);
		break;
	case SLIM_EDITOR_TYPEID_MARKER:
		TPageEditor_DrawMarker(self, in_cookie, in_r);
		break;
	}

escape:
	TPageEditor_UnlockItem(self, in_cookie->fInlinePix);

escape2:
	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_CLOSEINLINE:
		test_inline_pix = in_cookie->fLeaf->uCloseInline.fInline;
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		test_inline_pix = in_cookie->fLeaf->uReplaced.fInline;
		break;
	default:
		test_inline_pix = slim_pix_nil;
		break;
	}
	if (test_inline_pix != slim_pix_nil){
		parent = TPageEditor_ParentItem(self, test_inline_pix);
		inline_item = TPageEditor_LocateItem(self, parent);
		in_cookie->fCurrentInlineContext = inline_item->fInlineContext;
		TPageEditor_UnlocateItem(self, parent);
	}

	TPageEditor_UnlockItem(self, in_pix);
	if (in_cookie->fSelectEnd.fPix == in_pix)
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
}


static void
TPageEditor_DrawInlineOutline(TPageEditor *self, TRect *in_r, TPageEditorDraw *in_cookie)
{
	slim_pix pix, last_item_pix, last_lbg_pix, last_cbg_pix, parent_inline_pix;
	slim_int lbg_num = 0; /* number of LineBGMark */
	slim_int cbg_num = 0; /* number of CloseInlineBGMark */
	slim_int i, nest = 0;

	in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE;
	last_item_pix = last_lbg_pix = last_cbg_pix = parent_inline_pix = slim_pix_nil;
	pix = in_cookie->fLine->fStartItem;

	/* draw outline at CloseInline or replaced element */
	while (pix) {
		in_cookie->fLeafPix = pix;
		in_cookie->fLeaf = TPageEditor_LockItem(self, pix);
		switch (in_cookie->fLeaf->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			/* recover error if some CloseInlines are lacked */
			{
				TEditorItem *parent_candidate;
				slim_pix parent_candidate_inline_pix;
				/* (1) get parent inline pix */
				parent_inline_pix = TPageEditor_ParentItem(self, in_cookie->fLeaf->uOpenInline.fInline);
				while (nest > lbg_num + cbg_num) { /* check unclosed OpenInline */
					SLIM_ASSERT(last_item_pix != slim_pix_nil);
					/* (2) get parent candidate inline pix */
					parent_candidate = TPageEditor_LocateItem(self, last_item_pix);
					SLIM_ASSERT(parent_candidate->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
					parent_candidate_inline_pix = parent_candidate->uOpenInline.fInline;
					TPageEditor_UnlocateItem(self, last_item_pix);
					/* (3) if (1 == 2), it is OK. */
					if (parent_candidate_inline_pix == parent_inline_pix)
						break;
					/* (4) if (1 != 2), CloseInline is lacked. recovery the error. */
					TPageEditor_DrawLineItem(self, in_cookie, last_item_pix, in_r);
					in_cookie->fInline = TPageEditor_LocateItem(self, parent_inline_pix);
					last_item_pix = in_cookie->fInline->fParagraphItem;
					TPageEditor_UnlocateItem(self, parent_inline_pix);
					nest--;
				}
			}
			last_item_pix = pix;
			nest++;
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			/* recover error if some CloseInlines are lacked */
			{
				TEditorItem *open_candidate;
				slim_pix inline_pix, open_candidate_inline_pix;
				/* (1) get inline pix */
				inline_pix = in_cookie->fLeaf->uCloseInline.fInline;
				while (nest > lbg_num + cbg_num) { /* check unclosed OpenInline */
					SLIM_ASSERT(last_item_pix != slim_pix_nil);
					/* (2) get open candidate inline pix */
					open_candidate = TPageEditor_LocateItem(self, last_item_pix);
					SLIM_ASSERT(open_candidate->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
					open_candidate_inline_pix = open_candidate->uOpenInline.fInline;
					TPageEditor_UnlocateItem(self, last_item_pix);
					/* (3) if (1 == 2), it is OK. */
					if (open_candidate_inline_pix == inline_pix)
						break;
					/* (4) if (1 != 2), CloseInline is lacked. recovery the error. */
					TPageEditor_DrawLineItem(self, in_cookie, last_item_pix, in_r);
					parent_inline_pix = TPageEditor_ParentItem(self, open_candidate_inline_pix);
					in_cookie->fInline = TPageEditor_LocateItem(self, parent_inline_pix);
					last_item_pix = in_cookie->fInline->fParagraphItem;
					TPageEditor_UnlocateItem(self, parent_inline_pix);
					nest--;
				}
			}
			if (nest > lbg_num + cbg_num) { /* draw OpenInline - CloseInline */
				SLIM_ASSERT(last_item_pix != slim_pix_nil);
				TPageEditor_DrawLineItem(self, in_cookie, last_item_pix, in_r);
				parent_inline_pix = TPageEditor_ParentItem(self, in_cookie->fLeaf->uCloseInline.fInline);
				in_cookie->fInline = TPageEditor_LocateItem(self, parent_inline_pix);
				last_item_pix = in_cookie->fInline->fParagraphItem;
				TPageEditor_UnlocateItem(self, parent_inline_pix);
			} else { /* draw CloseInlineBGMark - CloseInline */
				SLIM_ASSERT(nest == lbg_num + cbg_num);
				SLIM_ASSERT(last_cbg_pix != slim_pix_nil);
				cbg_num--;
				TPageEditor_DrawLineItem(self, in_cookie, last_cbg_pix, in_r);
				last_cbg_pix = TPageEditor_ParagraphPrevItem(self, last_cbg_pix);
				if (last_cbg_pix == last_lbg_pix)
					last_cbg_pix = slim_pix_nil;
			}
			nest--;
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
			last_cbg_pix = pix;
			cbg_num++;
			nest++;
			break;
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			last_lbg_pix = pix;
			lbg_num++;
			nest++;
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
			TPageEditor_DrawLineItem(self, in_cookie, pix, in_r);
			break;
		default:
			/* do nothing */
			break;
		}
		TPageEditor_UnlockItem(self, pix);
		if (pix == in_cookie->fLine->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
	SLIM_ASSERT(cbg_num == 0);

	/* Draw delayed outline */
	if (nest > lbg_num) { /* draw OpenInline */
		for (i = nest - lbg_num; i > 0; i--) {
			SLIM_ASSERT(last_item_pix != slim_pix_nil);
			nest--;
			TPageEditor_DrawLineItem(self, in_cookie, last_item_pix, in_r);
			in_cookie->fLeaf = TPageEditor_LockItem(self, last_item_pix);
			parent_inline_pix = TPageEditor_ParentItem(self, in_cookie->fLeaf->uOpenInline.fInline);
			TPageEditor_UnlockItem(self, last_item_pix);
			in_cookie->fInline = TPageEditor_LocateItem(self, parent_inline_pix);
			last_item_pix = in_cookie->fInline->fParagraphItem;
			TPageEditor_UnlocateItem(self, parent_inline_pix);
		}
	}
	while (last_lbg_pix != slim_pix_nil) { /* draw LineBGMark */
		lbg_num--;
		nest--;
		TPageEditor_DrawLineItem(self, in_cookie, last_lbg_pix, in_r);
		if (last_lbg_pix == in_cookie->fLine->fStartItem)
			break;
		last_lbg_pix = TPageEditor_ParagraphPrevItem(self, last_lbg_pix);
	}
	SLIM_ASSERT(lbg_num == 0 && nest == 0);
	in_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_DRAW_OUTLINE;
}

static void
TPageEditor_DrawLine(TPageEditor *self, TRect *in_r, TPageEditorDraw *in_cookie)
{
	slim_pix pix;
	TRect r;

#ifdef SLIM_CONFIG_DEBUG
	if (0) {
		TRect tmp_r;
		tmp_r = in_cookie->fLine->fRect;
		tmp_r.fX += in_cookie->fParaX;
		tmp_r.fY += in_cookie->fParaY;
		TBrowserPane_AWSFrameRect(self->fPane, in_cookie->fAWSDC, &tmp_r, 0, SLIM_COLOR_RED);
	}
#endif 

	TRect_SetXYWH(&r, in_cookie->fParaX, in_cookie->fParaY + in_cookie->fLine->fRect.fY,
		in_cookie->fParagraph->fRect.fWidth, in_cookie->fLine->fRect.fHeight);

#ifdef SLIM_CONFIG_DEBUG
	if (0) {
		TBrowserPane_AWSFrameRect(self->fPane, in_cookie->fAWSDC, &r, 0, SLIM_COLOR_GREEN);
	}
#endif 

	TRect_InsetEdges(&r, -in_cookie->fMaxLineUnderhangHeight, -in_cookie->fOverhangWidth,
		-in_cookie->fMaxLineOverhangHeight, -in_cookie->fUnderhangWidth);
	if (r.fWidth < 0)
		r.fWidth = 0;
	if (!TRect_IntersectRect(&r, in_r, slim_nil)) {
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
		return;
	}
	in_cookie->fHasInlineOutline = slim_false;
	in_cookie->fCurrentInlineContext = slim_pix_nil;
	pix = in_cookie->fLine->fStartItem;
	while (pix){
		TPageEditor_DrawLineItem(self, in_cookie, pix, in_r);
		if (pix == in_cookie->fLine->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
	if (in_cookie->fHasInlineOutline)
		TPageEditor_DrawInlineOutline(self, in_r, in_cookie);
}

static void
TPageEditor_DrawParagraph(TPageEditor *self, TRect *in_r, TPageEditorDraw *in_cookie)
{
	slim_pix line_pix, block_pix;
	TEditorItem_Block *block;
	TEditorParagraphInfoEx *info_ex;
	TRect r;

	if (TPageEditor_FirstChild(self, in_cookie->fParagraphPix) == slim_pix_nil)
		return;
	TRect_SetXYWH(&r, in_cookie->fParaX, in_cookie->fParaY,
		in_cookie->fParagraph->fRect.fWidth, in_cookie->fParagraph->fRect.fHeight);
	if (in_cookie->fParagraph->fInfoEx) {
		info_ex = TPageEditor_LocateItem(self, in_cookie->fParagraph->fInfoEx);
		TRect_InsetEdges(&r, -info_ex->fUnderhangHeight, -info_ex->fOverhangWidth,
			-info_ex->fOverhangHeight, -info_ex->fUnderhangWidth);
		TPageEditor_UnlocateItem(self, in_cookie->fParagraph->fInfoEx);
	}
	if (r.fWidth < 0)
		r.fWidth = 0;
	if (!TRect_IntersectRect(&r, in_r, slim_nil)) {
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
		return;
	}

	block_pix = TPageEditor_ParentItem(self, in_cookie->fParagraphPix);
	block = TPageEditor_LocateItem(self, block_pix);
	in_cookie->fAnonInlinePix = block->fAnonInline;
	TPageEditor_UnlocateItem(self, block_pix);
	if (in_cookie->fParagraph->fInfoEx) {
		info_ex = TPageEditor_LocateItem(self, in_cookie->fParagraph->fInfoEx);
		in_cookie->fUnderhangWidth = info_ex->fUnderhangWidth;
		in_cookie->fOverhangWidth = info_ex->fOverhangWidth;
		in_cookie->fMaxLineUnderhangHeight = info_ex->fMaxLineUnderhangHeight;
		in_cookie->fMaxLineOverhangHeight = info_ex->fMaxLineOverhangHeight;
		TPageEditor_UnlocateItem(self, in_cookie->fParagraph->fInfoEx);
	} else {
		in_cookie->fUnderhangWidth = in_cookie->fOverhangWidth = 0;
		in_cookie->fMaxLineUnderhangHeight = in_cookie->fMaxLineOverhangHeight = 0;
	}

	line_pix = TPageEditor_FirstChild(self, in_cookie->fParagraph->fLineList);
	while (line_pix){
		in_cookie->fLinePix = line_pix;
		in_cookie->fLine = TPageEditor_LockItem(self, line_pix);
		TPageEditor_DrawLine(self, in_r, in_cookie);
		TPageEditor_UnlockItem(self, line_pix);
		line_pix = TPageEditor_NextItem(self, line_pix);
	}
	if (in_cookie->fParagraph->fParaFlag & SLIM_EDITOR_PARA_HASISOLATEDITEM)
		in_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
}

TColor
PageEditor_RandomColor(void)
{
	return SLIM_COLOR_RGB(slim_random(256), slim_random(256), slim_random(256));
}

void
PageEditor_IntersectRectByClip(TRect *inout_rect, TEditorItem_Block *in_block, TEditorStyle_BlockDisplayEx *in_disp_style_ex, slim_bool in_new)
{
	slim_int n;
	slim_int *clip;

	/* the origin of inout_rect and in_disp_style_ex->fClip is
	 * (in_block->fRect.fX, in_block->fRect.fY) */

	/* Left */
	clip = in_disp_style_ex->fClip;
	n = clip[SLIM_STYLE_LEFT];
	if (n == SLIM_INT_MIN) n = 0;
	if (in_new) {
		inout_rect->fX = n;
	} else if (n > inout_rect->fX) {
		inout_rect->fWidth -= n - inout_rect->fX;
		inout_rect->fX = n;
	}

	/* Top */
	n = clip[SLIM_STYLE_TOP];
	if (n == SLIM_INT_MIN) n = 0;
	if (in_new) {
		inout_rect->fY = n;
	} else if (n > inout_rect->fY) {
		inout_rect->fHeight -= n - inout_rect->fY;
		inout_rect->fY = n;
	}

	/* Right */
	n = clip[SLIM_STYLE_RIGHT];
	if (n == SLIM_INT_MAX)
		n = in_block->fRect.fWidth;
	n -= inout_rect->fX;
	if (n < 0) n = 0;
	if (in_new || n < inout_rect->fWidth) {
		inout_rect->fWidth = n;
	}

	/* Bottom */
	n = clip[SLIM_STYLE_BOTTOM];
	if (n == SLIM_INT_MAX)
		n = in_block->fRect.fHeight;
	n -= inout_rect->fY;
	if (n < 0) n = 0;
	if (in_new || n < inout_rect->fHeight) {
		inout_rect->fHeight = n;
	}

	if (TRect_IsEmpty(inout_rect))
		TRect_SetXYWH(inout_rect, 0, 0, 0, 0);
}

static void
TPageEditor_DrawOpenBlock(TPageEditor *self, TRect *in_r, TTreeTraverse *in_trav,
	slim_pix in_pix, TEditorItem_Block *in_block, TPageEditorDraw *inout_cookie)
{
	TRect r;
	TEditorStyle_BlockEx *style_ex;
	TEditorBlockInfoEx *block_info_ex;
	slim_bool draw;

	/* check if the block is visible through the rectangle in_r */
	/* Ugh!: visiblie rect and block rect are possibly different! */
	r = in_block->fRect;
	TRect_Offset(&r, inout_cookie->fBlockX, inout_cookie->fBlockY);
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		TRect_Offset(&r, style_ex->fRelX, style_ex->fRelY);
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}
	if (in_block->fInfoEx){
		block_info_ex = TPageEditor_LocateItem(self, in_block->fInfoEx);
		TRect_InsetEdges(&r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
			-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
		TPageEditor_UnlocateItem(self, in_block->fInfoEx);
	}

	if ((in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT) && in_pix != inout_cookie->fBlockContextBlock){
		TTreeTraverse_SkipDescendants(in_trav);
		if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)
			inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
	}else if ((in_block->fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED) &&
		((in_block->fBlockFlag & SLIM_EDITOR_BLOCK_DRAWDESCENDANTS) || (TRect_IntersectRect(&r, in_r, slim_nil)))){
		if (inout_cookie->fTopNormalBlockPix == slim_pix_nil) {
			draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND);
		} else {
			draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND);
		}
		if (draw)
			TPageEditor_DrawBlock(self, inout_cookie, in_pix, in_block);
	}else{
		TTreeTraverse_SkipDescendants(in_trav);
		if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)
			inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
	}

#ifdef SLIM_CONFIG_DEBUG
if (self->fClass->fFlag & SLIM_EDITOR_FLAG_DEBUG_RANDOMBGCOLOR) {
	TRect r;
	if (inout_cookie->fTopNormalBlockPix == slim_pix_nil) {
		draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND);
	} else {
		draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND);
	}
	if (draw) {
		r = in_block->fRect;
		TRect_Offset(&r, inout_cookie->fBlockX, inout_cookie->fBlockY);
		TBrowserPane_AWSFillRect(self->fPane, inout_cookie->fAWSDC, &r, PageEditor_RandomColor());
	}
}
#endif

	inout_cookie->fBlockX += in_block->fRect.fX;
	inout_cookie->fBlockY += in_block->fRect.fY;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		inout_cookie->fBlockX += style_ex->fRelX;
		inout_cookie->fBlockY += style_ex->fRelY;
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}
}

static void
TPageEditor_DrawCloseBlock(TPageEditor *self, TRect *in_r,
	slim_pix in_pix, TEditorItem_Block *in_block, TPageEditorDraw *inout_cookie)
{
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TRect r;

	if ((in_block->fBlockFlag & SLIM_EDITOR_BLOCK_HAS_OUTLINE) &&
		(inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)) {
		TRect_SetXYWH(&r, inout_cookie->fBlockX, inout_cookie->fBlockY, in_block->fRect.fWidth, in_block->fRect.fHeight);
		disp_style_ex = TPageEditor_LockBlockDisplayStyleEx(self, in_pix);
		TPageEditor_DrawOutline(self, inout_cookie->fAWSDC, &r, disp_style_ex->fOutlineWidth, disp_style_ex->fOutlineColor,
				disp_style_ex->fOutlineStyle, disp_style_ex->fOutlineOffset);
		TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
	}
	inout_cookie->fBlockX -= in_block->fRect.fX;
	inout_cookie->fBlockY -= in_block->fRect.fY;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		inout_cookie->fBlockX -= style_ex->fRelX;
		inout_cookie->fBlockY -= style_ex->fRelY;
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}
}

static void
TPageEditor_PrepareDrawContext(TPageEditor *self, slim_pix in_pix,
							   TAWSDrawContext in_aws_dc, TPageOutline *in_outline,
							   slim_bool in_block_context, slim_pix in_inline_context_pix,
							   TRect *in_r, slim_decimal_fixed_point in_opacity, TPageEditorDraw *out_cookie)
{
	TEditorItem *item;
	TRect r, saved_r;
	slim_int br;
	slim_pix pix;
	slim_bool clipped;

	out_cookie->fAWSDC = in_aws_dc;
	out_cookie->fContentString = TPageOutline_LockContentString(in_outline, 0);
	out_cookie->fEditorContentString = TPageEditor_LockContentString(self, 0);
	out_cookie->fCharSet = TPageOutline_ContentStringCharSet(in_outline);
	out_cookie->fClipRoot = slim_pix_nil;
	out_cookie->fInlineContext = in_inline_context_pix;
	out_cookie->fOpacity = SLIM_STYLE_OPACITY_OPAQUE;

	if (in_block_context && in_inline_context_pix == slim_pix_nil) {
		out_cookie->fBlockContextBlock = in_pix;
		pix = TPageEditor_ParentItem(self, in_pix);
	} else {
		out_cookie->fBlockContextBlock = slim_pix_nil;
		pix = in_pix;
	}

	TPageEditor_InitSelectContext(self, in_pix, out_cookie);

#ifdef SLIM_CONFIG_USE_PLATE
	if (in_opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		/* TBrowserPane_AWSGetClipRect() modifies TPageLayout::fClipRect with a new offscreen's DC,
		   so that TPageLayout::fClipRect should always be restored after tidying the offscreen. */
		if (TRect_IsEmpty(in_r)) {
			TRect_SetRect(&out_cookie->fSavedClipRect, &self->fPageLayout->fClipRect);
			out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_EMPTY_CLIP;
		} else {
			TBrowserPane_AWSGetClipRect(self->fPane, in_aws_dc, &out_cookie->fSavedClipRect);
			if (!TRect_IsEqual(in_r, &out_cookie->fSavedClipRect)) {
				TBrowserPane_AWSSetClipRect(self->fPane, in_aws_dc, in_r);
				out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP;
			}
		}
		if (TBrowserPane_PrepareTranslucentDrawContext(self->fPane, in_r, in_opacity, &out_cookie->fAWSDC)) {
			out_cookie->fOpacity = in_opacity;
		} else {
			if (out_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_EMPTY_CLIP) {
				out_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_EMPTY_CLIP;
			} else if (out_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP) {
				TBrowserPane_AWSSetClipRect(self->fPane, out_cookie->fAWSDC, &out_cookie->fSavedClipRect);
				out_cookie->fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP;
			}
		}
	}
#endif

	clipped = TPageEditor_TransCoordToView(self, pix, &out_cookie->fBlockX, &out_cookie->fBlockY, &r);
	if (clipped) {
		TBrowserPane_AWSGetClipRect(self->fPane, out_cookie->fAWSDC, &saved_r);
		TRect_IntersectRect(&r, &saved_r, &r);
		if (TRect_IsEmpty(&r)) {
			out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_EMPTY_CLIP;
		} else if (!TRect_IsEqual(&r, &saved_r)) {
			TBrowserPane_AWSSetClipRect(self->fPane, out_cookie->fAWSDC, &r);
			if (out_cookie->fOpacity == SLIM_STYLE_OPACITY_OPAQUE) {
				TRect_SetRect(&out_cookie->fSavedClipRect, &saved_r);
				out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP;
			}
		}
	}

	if (in_block_context &&
		((out_cookie->fSelectStart.fPix != slim_pix_nil && out_cookie->fSelectStart.fOffset == 0) ||
		 (out_cookie->fSelectEnd.fPix != slim_pix_nil && out_cookie->fSelectEnd.fOffset == 0))) {
		br = 0;
		while (pix != slim_pix_nil) {
			switch (TPageEditor_ItemTypeID(self, pix)) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
				br = 1;
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				item = TPageEditor_LocateItem(self, pix);
				if (!SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase))
					br = 2;
				TPageEditor_UnlocateItem(self, pix);
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (out_cookie->fSelectStart.fPix == pix && out_cookie->fSelectStart.fOffset == 0)
					out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
				if (out_cookie->fSelectEnd.fPix == pix && out_cookie->fSelectEnd.fOffset == 0)
					out_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
				break;
			default:
				break;
			}
			if (br != 0)
				break;
			pix = TPageEditor_ParentItem(self, pix);
		}
	}
}

static void
TPageEditor_TidyDrawContext(TPageEditor *self, TPageOutline *in_outline, TPageEditorDraw *in_cookie)
{
#ifdef SLIM_CONFIG_USE_PLATE
	if (in_cookie->fOpacity != SLIM_STYLE_OPACITY_OPAQUE) {
		TBrowserPane_TidyTranslucentDrawContext(self->fPane, in_cookie->fOpacity, &in_cookie->fAWSDC);
	}
#endif
	TPageEditor_UnlockContentString(self);
	TPageOutline_UnlockContentString(in_outline);
	if (in_cookie->fClipRoot != slim_pix_nil)
		TDataArena_RemoveItem(&self->fPane->fBrowserWindow->fApp->fDataArena, in_cookie->fClipRoot);
	if (in_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_NEED_RESTORE_CLIP) {
		TBrowserPane_AWSSetClipRect(self->fPane, in_cookie->fAWSDC, &in_cookie->fSavedClipRect);
#ifdef SLIM_CONFIG_USE_PLATE
	} else if (in_cookie->fOpacity != SLIM_STYLE_OPACITY_OPAQUE) {
		/* TBrowserPane_AWSGetClipRect() modifies TPageLayout::fClipRect with a new offscreen's DC,
		   so that TPageLayout::fClipRect should always be restored after tidying the offscreen. */
		TRect_SetRect(&self->fPageLayout->fClipRect, &in_cookie->fSavedClipRect);
#endif
	}
}

static void
TPageEditor_DrawInlineContextBlock(TPageEditor *self, slim_pix in_block_pix, slim_pix in_inline_pix, TRect *in_r,
		TPageEditorDraw *inout_cookie)
{
	TPageEditorTraverse trav;
	TEditorItem *item;
	TEditorItem_InlineContext *inline_ctx;
	TRect r;
	slim_pix pix;
	slim_int x, y, dir;

	inline_ctx = TPageEditor_LocateItem(self, inout_cookie->fInlineContext);
	TRect_SetRect(&r, &inline_ctx->fBoundRect);
	TPageEditor_UnlocateItem(self, inout_cookie->fInlineContext);
	TPageEditor_InlineRelativeOffsetToParagraph(self, in_inline_pix, &x, &y);
	x += inout_cookie->fBlockX;
	y += inout_cookie->fBlockY;
	TRect_Offset(&r, x, y);
	if (!TRect_IntersectRect(&r, in_r, slim_nil))
		return;

	TPageEditorTraverse_Initialize(&trav, in_block_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_block_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
				inout_cookie->fParaX = x + item->uParagraph.fRect.fX;
				inout_cookie->fParaY = y + item->uParagraph.fRect.fY;
				inout_cookie->fParagraphPix = pix;
				inout_cookie->fParagraph = &item->uParagraph;
				TPageEditor_DrawParagraph(self, in_r, inout_cookie);
			}
			TPageEditor_UnlockItem(self, pix);
			TPageEditorTraverse_SkipDescendants(&trav);
		}
	}
}

static void
TPageEditor_DrawContextBaseBlock(TPageEditor *self, slim_pix in_block_pix, TRect *in_r, TPageEditorDraw *inout_cookie)
{
	TPageEditorTraverse trav;
	TEditorItem *item;
	slim_pix pix;
	slim_int dir;
	slim_bool draw;

	SLIM_ASSERT(in_block_pix != slim_pix_nil);
	if (in_block_pix == slim_pix_nil)
		return;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	inout_cookie->fTopNormalBlockPix = slim_pix_nil;

	TPageEditorTraverse_Initialize(&trav, in_block_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_block_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (dir == SLIM_DOWN){
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)){
					inout_cookie->fBlockX += item->uFloatBase.fX;
					inout_cookie->fBlockY += item->uFloatBase.fY;
				}else{
					TPageEditorTraverse_SkipDescendants(&trav);
				}
			}else{
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)){
					inout_cookie->fBlockX -= item->uFloatBase.fX;
					inout_cookie->fBlockY -= item->uFloatBase.fY;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (dir == SLIM_DOWN){
				if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND) {
					if (inout_cookie->fSelectStart.fPix == pix && inout_cookie->fSelectStart.fOffset == 0)
						inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
					if (inout_cookie->fSelectEnd.fPix == pix && inout_cookie->fSelectEnd.fOffset == 0)
						inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
				}
				TPageEditor_DrawOpenBlock(self, in_r, &trav, pix, &item->uBlock, inout_cookie);
				if (inout_cookie->fTopNormalBlockPix == slim_pix_nil) {
					if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) == SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
						if (inout_cookie->fDrawFlag & (SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND | SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND)) {
							inout_cookie->fTopNormalBlockPix = pix;
						} else if (trav.fDirection == SLIM_DOWN) {
							TPageEditorTraverse_SkipDescendants(&trav);
						}
					} else {
						/* use SLIM_EDITOR_BOX_{MCELL,SCELL} block as fTopNormalBlockPix */
					}
				}
			}else{
				if (inout_cookie->fTopNormalBlockPix == pix)
					inout_cookie->fTopNormalBlockPix = slim_pix_nil;
				TPageEditor_DrawCloseBlock(self, in_r, pix, &item->uBlock, inout_cookie);
				if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND) {
					if (inout_cookie->fSelectStart.fPix == pix && inout_cookie->fSelectStart.fOffset == 1)
						inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_OPEN;
					if (inout_cookie->fSelectEnd.fPix == pix && inout_cookie->fSelectEnd.fOffset == 1)
						inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_CLOSE;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (dir == SLIM_DOWN){
				if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND) {
					inout_cookie->fParaX = inout_cookie->fBlockX + item->uParagraph.fRect.fX;
					inout_cookie->fParaY = inout_cookie->fBlockY + item->uParagraph.fRect.fY;
					inout_cookie->fParagraphPix = pix;
					inout_cookie->fParagraph = &item->uParagraph;
					TPageEditor_DrawParagraph(self, in_r, inout_cookie);
				}
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			if (dir == SLIM_DOWN){
				if (inout_cookie->fTopNormalBlockPix == slim_pix_nil) {
					draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND);
				} else {
					draw = (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND);
				}
				if (draw)
					TPageEditor_DrawTable(self, inout_cookie, pix);
				inout_cookie->fBlockX += item->uTable.fRect.fX;
				inout_cookie->fBlockY += item->uTable.fRect.fY;
				if (!(inout_cookie->fDrawFlag & (SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND | SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND))) {
					TPageEditorTraverse_SkipDescendants(&trav);
				}
			}else{
				inout_cookie->fBlockX -= item->uTable.fRect.fX;
				inout_cookie->fBlockY -= item->uTable.fRect.fY;
				if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND) {
					TPageEditor_DrawCloseTable(self, inout_cookie, pix, &item->uTable);
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (dir == SLIM_DOWN){
				TPageEditor_DrawOpenTCell(self, inout_cookie, &trav, pix, &item->uTCell);
				inout_cookie->fBlockX += item->uTCell.fRect.fX;
				inout_cookie->fBlockY += item->uTCell.fRect.fY;
			}else{
				inout_cookie->fBlockX -= item->uTCell.fRect.fX;
				inout_cookie->fBlockY -= item->uTCell.fRect.fY;
				TPageEditor_DrawCloseTCell(self, inout_cookie, pix, &item->uTCell);
				if (!(item->uTCell.fCellFlag & SLIM_TCELL_FLAG_FORMATTED)) {
					TPageEditor_TraverseSkipTCells(self, &trav, pix, &inout_cookie->fBlockX, &inout_cookie->fBlockY);
					if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND)
						inout_cookie->fDrawFlag |= SLIM_EDITORDRAW_FLAG_SELECT_RECALC;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN){
				inout_cookie->fBlockX += item->uTCaption.fRect.fX;
				inout_cookie->fBlockY += item->uTCaption.fRect.fY;
			}else{
				inout_cookie->fBlockX -= item->uTCaption.fRect.fX;
				inout_cookie->fBlockY -= item->uTCaption.fRect.fY;
				if (inout_cookie->fDrawFlag & SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND) {
					TPageEditor_DrawCloseTCaption(self, inout_cookie, pix, &item->uTCaption);
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_MARQUEE:
		case SLIM_EDITOR_TYPEID_SCROLL:
			if (dir == SLIM_DOWN) {
				TPageEditor_DrawOpenScroll(self, inout_cookie, &trav, pix, &item->uScroll);
				inout_cookie->fBlockX -= item->uScroll.fScrollRect.fX;
				inout_cookie->fBlockY -= item->uScroll.fScrollRect.fY;
			} else {
				inout_cookie->fBlockX += item->uScroll.fScrollRect.fX;
				inout_cookie->fBlockY += item->uScroll.fScrollRect.fY;
				TPageEditor_DrawCloseScroll(self, inout_cookie, pix, &item->uScroll);
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
}

static slim_pix
TPageEditor_DrawFloatContextsX(TPageEditor *self, slim_pix in_pix, TAWSDrawContext in_aws_dc,
							   TRect *in_r, TPageEditorFocusOutlineInfo *in_focus_outline_info,
							   slim_bool in_checkinlineblock, slim_pix *out_startotherblock)
{
	slim_pix pix, floatbase_pix = slim_pix_nil;
	slim_bool isbreak = slim_false, isinlineblock;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;

	if (out_startotherblock != slim_nil) {
		*out_startotherblock = slim_pix_nil;
	}

	pix = in_pix;
	while (pix != slim_pix_nil) {
		ctx = TPageEditor_LocateItem(self, pix);
		if (ctx->fType->fID != SLIM_EDITOR_TYPEID_FLOATCONTEXT
			|| (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT) {
			isbreak = slim_true;
		} else {
			floatbase_pix = ((TEditorItem_FloatContext *)ctx)->fFloatBase;
		}
		TPageEditor_UnlocateItem(self, pix);

		if (isbreak) {
			break;
		}

		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		isinlineblock = SLIM_EDITOR_FLOATBASE_ISINLINEBLOCK(floatbase);
		TPageEditor_UnlocateItem(self, floatbase_pix);

		if ((in_checkinlineblock && isinlineblock)
			||(!in_checkinlineblock && !isinlineblock)) {
			TPageEditor_DrawContext(self, pix, in_aws_dc, in_r, in_focus_outline_info);
		} else {
			if (out_startotherblock != slim_nil) {
				if (*out_startotherblock == slim_pix_nil) {
					*out_startotherblock = pix;
				}
			}
		}

		pix = TPageEditor_NextItem(self, pix);
	}

	return pix;
}

#define TPageEditor_DrawInlineBlocks(self, pix, dc, r, fo_info) (TPageEditor_DrawFloatContextsX((self), (pix), (dc), (r), (fo_info), slim_true, slim_nil))
#define TPageEditor_DrawFloats(self, pix, dc, r, fo_info, startib) (TPageEditor_DrawFloatContextsX((self), (pix), (dc), (r), (fo_info), slim_false, (startib)))

static void
TPageEditor_ContextRect(TPageEditor *self, slim_pix in_ctx_pix, TPageEditorFocusOutlineInfo *in_focus_outline_info,
						TRect *out_r)
{
	TPageEditorTraverse trav;
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TRect ctx_r, clip_r, area_r;
	slim_int dir, off_x, off_y, ext;
	slim_pix pix, block_pix, inline_pix;
	slim_bool clipped;
	slim_pix top_descendant_ctx_pix = slim_pix_nil;
	slim_bool traversing_in_target_ctx = slim_false;
	slim_bool traversing_in_target_elem = slim_false;

	TRect_SetXYWH(out_r, 0, 0, 0, 0);
	TPageEditorTraverse_Initialize(&trav, in_ctx_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_ctx_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			inline_pix = slim_pix_nil;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
				SLIM_ASSERT(item->uContext.fFloatBase != slim_pix_nil);
				block_pix = TPageEditor_FirstChild(self, item->uContext.fFloatBase);
				break;
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				SLIM_ASSERT(item->uFloatContext.fFloatBase != slim_pix_nil);
				block_pix = TPageEditor_FirstChild(self, item->uFloatContext.fFloatBase);
				break;
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
				block_pix = item->uBlockContext.fBlockPix;
				break;
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
				block_pix = item->uInlineContext.fBlockPix;
				inline_pix = item->uInlineContext.fInlinePix;
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				TPageEditorTraverse_SkipDescendants(&trav);
				/* fall through */
			default:
				block_pix = slim_pix_nil;
				break;
			}
			if (block_pix != slim_pix_nil) {
				block = TPageEditor_LocateItem(self, block_pix);
				SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
				if (inline_pix == slim_pix_nil) {
					TRect_SetXYWH(&ctx_r, 0, 0, block->fRect.fWidth, block->fRect.fHeight);
					if (block->fInfoEx) {
						block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
						TRect_InsetEdges(&ctx_r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
							-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
						TPageEditor_UnlocateItem(self, block->fInfoEx);
					}
				} else {
					SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_INLINECONTEXT);
					item = TPageEditor_LocateItem(self, pix);
					TRect_SetRect(&ctx_r, &item->uInlineContext.fBoundRect);
					TPageEditor_UnlocateItem(self, pix);
					TPageEditor_InlineRelativeOffsetToParagraph(self, inline_pix, &off_x, &off_y);
					TRect_Offset(&ctx_r, off_x, off_y);
				}
				TPageEditor_UnlocateItem(self, block_pix);
				clipped = TPageEditor_TransCoordToView(self, block_pix, &off_x, &off_y, &clip_r);
				TRect_Offset(&ctx_r, off_x, off_y);

				/* expand for focus outline */
				if (pix == in_focus_outline_info->fFocusOutlineContextPix) {
					traversing_in_target_ctx = slim_true;
					ext = SLIM_MAX(in_focus_outline_info->fFocusOutlineWidth,
						in_focus_outline_info->fFocusOutlineExtent);
					if (in_focus_outline_info->fFocusTargetIsAreaInstance) {
						if (TPageDepot_FocusTargetPixOutlineRect(TPageEditor_PageDepot(self),
								in_focus_outline_info->fFocusOutlineTargetPix, &area_r)) {
							TRect_Offset(&area_r, -self->fPageLayout->fDisplayLeft,
								-self->fPageLayout->fDisplayTop);
							TRect_Inset(&area_r, -ext, -ext);
							TRect_UnionRect(&ctx_r, &area_r, &ctx_r);
						}
					} else if (ext > 0) {
						TRect_Inset(&ctx_r, -ext, -ext);
					}
					if (clipped) {
						ext = in_focus_outline_info->fFocusOutlineWidth;
						if (ext > 0) {
							if (TRect_IntersectRect(&ctx_r, &clip_r, slim_nil)) {
								TRect_Inset(&clip_r, -ext * 2, -ext * 2);
								TRect_IntersectRect(&ctx_r, &clip_r, &ctx_r);
								TRect_UnionRect(out_r, &ctx_r, out_r);
							}
						} else {
							if (TRect_IntersectRect(&ctx_r, &clip_r, &ctx_r)) {
								TRect_UnionRect(out_r, &ctx_r, out_r);
							}
						}
					} else {
						TRect_UnionRect(out_r, &ctx_r, out_r);
					}
				} else {
					if (in_focus_outline_info->fFocusOutlineExtent > 0) {
						if (top_descendant_ctx_pix == slim_pix_nil &&
							(traversing_in_target_ctx || pix == in_ctx_pix)) {
							if (TPageEditor_IsAncestorOf(self, in_focus_outline_info->fFocusOutlineElementPix,
								item->uContextBase.fElementPix)) {
								top_descendant_ctx_pix = pix;
								traversing_in_target_elem = slim_true;
							} else if (traversing_in_target_ctx) {
								top_descendant_ctx_pix = pix;
							}
						}
						if (traversing_in_target_elem) {
							TRect_Inset(&ctx_r, -in_focus_outline_info->fFocusOutlineExtent,
								-in_focus_outline_info->fFocusOutlineExtent);
						}
					}
					if (!clipped || TRect_IntersectRect(&ctx_r, &clip_r, &ctx_r)) {
						TRect_UnionRect(out_r, &ctx_r, out_r);
					}
				} 
			}
			TPageEditor_UnlocateItem(self, pix);
		} else {
			if (pix == top_descendant_ctx_pix) {
				top_descendant_ctx_pix = slim_pix_nil;
				traversing_in_target_elem = slim_false;
			}
			if (pix == in_focus_outline_info->fFocusOutlineContextPix)
				traversing_in_target_ctx = slim_false;
		}
	}
}

void
TPageEditor_DrawContext(TPageEditor *self, slim_pix in_ctx_pix, TAWSDrawContext in_aws_dc,
						TRect *in_r, TPageEditorFocusOutlineInfo *in_focus_outline_info)
{
	TPageEditorDraw cookie;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatMark *floatmark;
	TPageOutline *outline;
	TRect ctx_r;
	slim_int type, state;
	slim_pix pix, floatbase_pix, base_block_pix, inline_context_inline, start_inlineblock_pix = slim_pix_nil;
	slim_decimal_fixed_point opacity;
	slim_bool draw = slim_true, base_block_drawn = slim_false;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	floatbase_pix = slim_pix_nil;
	base_block_pix = slim_pix_nil;
#endif

	SLIM_PIX_UNINITIALIZE(floatbase_pix);
	SLIM_PIX_UNINITIALIZE(base_block_pix);

	if (in_ctx_pix == slim_pix_nil)
		return;
	ctx = TPageEditor_LocateItem(self, in_ctx_pix);
	type = ctx->fType->fID;
	inline_context_inline = slim_pix_nil;
	switch (type) {
	case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
		floatbase_pix = slim_pix_nil;
		base_block_pix = ((TEditorItem_BlockContext *)ctx)->fBlockPix;
		break;
	case SLIM_EDITOR_TYPEID_INLINECONTEXT:
		floatbase_pix = slim_pix_nil;
		base_block_pix = ((TEditorItem_InlineContext *)ctx)->fBlockPix;
		inline_context_inline = ((TEditorItem_InlineContext *)ctx)->fInlinePix;
		break;
	case SLIM_EDITOR_TYPEID_CONTEXT:
		floatbase_pix = ((TEditorItem_Context *)ctx)->fFloatBase;
		SLIM_ASSERT(floatbase_pix != slim_pix_nil);
		if (floatbase_pix == slim_pix_nil) {
			TPageEditor_UnlocateItem(self, in_ctx_pix);
			return;
		}
		break;
	case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
		floatbase_pix = ((TEditorItem_FloatContext *)ctx)->fFloatBase;
		SLIM_ASSERT(floatbase_pix != slim_pix_nil);
		if (floatbase_pix == slim_pix_nil) {
			TPageEditor_UnlocateItem(self, in_ctx_pix);
			return;
		}
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		if (SLIM_EDITOR_FLOATBASE_ISFLOATING(floatbase)) {
			/* skip drawing unaligned float and descendants */
			floatmark = TPageEditor_LocateItem(self, floatbase->fMark);
			draw = (floatmark->fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED);
			TPageEditor_UnlocateItem(self, floatbase->fMark);
		}
		TPageEditor_UnlocateItem(self, floatbase_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	opacity = ctx->fOpacity;
	TPageEditor_UnlocateItem(self, in_ctx_pix);
	if (!draw || opacity == SLIM_STYLE_OPACITY_TRANSPARENT)
		return;
	if (floatbase_pix != slim_pix_nil) {
		base_block_pix = TPageEditor_FirstChild(self, floatbase_pix);
	}

	if (opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		TPageEditor_ContextRect(self, in_ctx_pix, in_focus_outline_info, &ctx_r);
		TRect_IntersectRect(&ctx_r, in_r, &ctx_r);
	} else {
		TRect_SetRect(&ctx_r, in_r);
	}

	outline = TPageEditor_PageOutline(self);
	if (outline == slim_nil)
		return;

	if (type == SLIM_EDITOR_TYPEID_BLOCKCONTEXT) {
		TPageEditor_PrepareDrawContext(self, base_block_pix, in_aws_dc, outline,
			slim_true, slim_pix_nil, &ctx_r, opacity, &cookie);
	} else if (type == SLIM_EDITOR_TYPEID_INLINECONTEXT) {
		TPageEditor_PrepareDrawContext(self, base_block_pix, in_aws_dc, outline,
			slim_true, in_ctx_pix, &ctx_r, opacity, &cookie);
	} else {
		TPageEditor_PrepareDrawContext(self, floatbase_pix, in_aws_dc, outline,
			slim_false, slim_pix_nil, &ctx_r, opacity, &cookie);
	}
	draw = !(cookie.fDrawFlag & SLIM_EDITORDRAW_FLAG_EMPTY_CLIP);

	/* draw lower stack */ 
	state = SLIM_EDITOR_DRAW_LOWERCTX;
	pix = TPageEditor_FirstChild(self, in_ctx_pix);
	while (pix != slim_pix_nil) {
		if (pix == floatbase_pix) {
			state = SLIM_EDITOR_DRAW_BACKGROUND;
		} else {
			ctx = TPageEditor_LocateItem(self, pix);
			if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATCONTEXT
				&& (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) == SLIM_EDITOR_CONTEXT_Z_FLOAT)
				state = SLIM_EDITOR_DRAW_FLOAT;
			else if (ctx->fZOrder < 0)
				state = SLIM_EDITOR_DRAW_LOWERCTX;
			else
				state = SLIM_EDITOR_DRAW_UPPERCTX;
			TPageEditor_UnlocateItem(self, pix);
			if (state >= SLIM_EDITOR_DRAW_BACKGROUND) {
				if (state == SLIM_EDITOR_DRAW_BACKGROUND)
					pix = TPageEditor_NextItem(self, pix);
				break;
			} else {
				if (!base_block_drawn) {
					/* draw stacking context background and border */
					base_block_drawn = slim_true;
					if (inline_context_inline == slim_pix_nil && draw) {
						cookie.fDrawFlag |= SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND;
						TPageEditor_DrawContextBaseBlock(self, base_block_pix, in_r, &cookie);
						cookie.fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND;
					}
				}
				TPageEditor_DrawContext(self, pix, cookie.fAWSDC, in_r, in_focus_outline_info);
			}
		}
		pix = TPageEditor_NextItem(self, pix);
	}

	if (inline_context_inline == slim_pix_nil && draw) {
		if (!base_block_drawn) {
			/* draw stacking context background and border */
			base_block_drawn = slim_true;
			cookie.fDrawFlag |= SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND;
		}
		/* draw descendants background and border */
		cookie.fDrawFlag |= SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND;
		TPageEditor_DrawContextBaseBlock(self, base_block_pix, in_r, &cookie);
		cookie.fDrawFlag &= ~(SLIM_EDITORDRAW_FLAG_DRAW_CTXBACKGROUND | SLIM_EDITORDRAW_FLAG_DRAW_BACKGROUND);
	}

	/* draw floats */
	if (state == SLIM_EDITOR_DRAW_FLOAT) {
		pix = TPageEditor_DrawFloats(self, pix, cookie.fAWSDC, in_r,
			in_focus_outline_info, &start_inlineblock_pix);
		state = SLIM_EDITOR_DRAW_UPPERCTX;
	}

	/* draw foreground */
	if (draw) {
		cookie.fDrawFlag |= SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND;
		if (inline_context_inline == slim_pix_nil)
			TPageEditor_DrawContextBaseBlock(self, base_block_pix, in_r, &cookie);
		else
			TPageEditor_DrawInlineContextBlock(self, base_block_pix, inline_context_inline, in_r, &cookie);
		cookie.fDrawFlag &= ~SLIM_EDITORDRAW_FLAG_DRAW_FOREGROUND;
	}

	/* draw inline-blocks */
	if (start_inlineblock_pix != slim_pix_nil) {
		TPageEditor_DrawInlineBlocks(self, start_inlineblock_pix,
			cookie.fAWSDC, in_r, in_focus_outline_info);
	}

	/* draw focus outline */
	
	if (in_ctx_pix == in_focus_outline_info->fFocusOutlineContextPix &&
		in_focus_outline_info->fFocusOutlineWidth > 0 && draw) {
#ifdef SLIM_CONFIG_USE_HBBTV
		/* focus outline is drawn only if the element is visible */
		TPageEventTarget *event_target;
		slim_bool visible = slim_true;
		if (in_focus_outline_info->fFocusOutlineTargetPix) {
			event_target = TPageDepot_LocateItem(self->fPageDepot, in_focus_outline_info->fFocusOutlineTargetPix);
			visible = TPageDepot_IsFocusTargetVisible(self->fPageDepot, (TPageFocusTarget *)event_target);
			TPageDepot_UnlocateItem(self->fPageDepot, in_focus_outline_info->fFocusOutlineTargetPix);
		}
		if (visible)
#endif
		TPageEditor_DrawFocusOutline(self, cookie.fAWSDC, in_r, in_focus_outline_info);
	}

	/* draw upper stack */
	while (pix != slim_pix_nil) {
		TPageEditor_DrawContext(self, pix, cookie.fAWSDC, in_r, in_focus_outline_info);
		pix = TPageEditor_NextItem(self, pix);
	}

	TPageEditor_TidyDrawContext(self, outline, &cookie);
}

#if defined STB_PATCHES_135
slim_bool bg_image;
#endif /* STB_PATCHES_135 */

void
TPageEditor_DrawCanvas(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r)
{
	TEditorItem_Context *context;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TRect canvas_r, base_r;
#ifdef SLIM_CONFIG_USE_PREMULT_COLOR
	TAWSPane aws_pane;
	TRect clean_r;
#endif /* SLIM_CONFIG_USE_PREMULT_COLOR */
	slim_pix block_pix;

#ifdef STB_PATCHES_150
	disp_style_ex = &self->fPageLayout->fCanvasStyle;

    if (disp_style_ex->fBackgroundImage != slim_pix_nil) {

	    if ((self->fPageLayout->fCanvasBackgroundColor != SLIM_COLOR_TRANSPARENT) && (SLIM_COLOR_PEEK_ALPHA(self->fPageLayout->fCanvasBackgroundColor)!=0) )

		TBrowserPane_AWSFillRect(self->fPane, in_aws_dc, in_r, self->fPageLayout->fCanvasBackgroundColor);

    }
    else
#endif /*STB_PATCHES_150*/

#ifndef  STB_PATCHES_171
	/* do not optimize, paint the canvas even if it is transparent - there might be a video in the background */
	if (self->fPageLayout->fCanvasBackgroundColor != SLIM_COLOR_TRANSPARENT)
#endif
		{
#ifdef SLIM_CONFIG_USE_PREMULT_COLOR
		/* Get the frame rectangle */
		aws_pane = TBrowserPane_AWSPane(self->fPane);
		TPWSPane_GetViewRect(aws_pane, &clean_r);
		/* Add the frames rectangle to clean at the right position and the right size*/
		/* Recalculate size */
		clean_r.fWidth = in_r->fWidth;
		clean_r.fHeight = in_r->fHeight;
		/* Recalculate position */
		clean_r.fX += in_r->fX;
		clean_r.fY += in_r->fY;
		if(!((self->fPageLayout->fCanvasBackgroundColor) & 0xFF000000)!= 0xFF000000) {
			waveCleanBuffer(in_aws_dc, &clean_r);
		}
#endif

#ifdef STB_PATCHES_175
		/* clear the main surface on which DirectFB is blitting everything all the time 
		   so that we can see the video in the second video plane for example */
		waveClearBuffer(slim_nil, in_r, SLIM_COLOR_TRANSPARENT);
#endif

		TBrowserPane_AWSFillRect(self->fPane, in_aws_dc, in_r, self->fPageLayout->fCanvasBackgroundColor);
	}
#ifdef STB_PATCHES_135
	bg_image=slim_false;
#endif /* STB_PATCHES_135 */


	disp_style_ex = &self->fPageLayout->fCanvasStyle;
	TPageDepot_AutoLoadImage(TPageEditor_PageDepot(self), disp_style_ex->fBackgroundImage);
	TPageDepot_StartImageDecode(TPageEditor_PageDepot(self), disp_style_ex->fBackgroundImage);
	if (disp_style_ex->fBackgroundImage != slim_pix_nil) {
		TPageLayout_ContentRect(self->fPageLayout, &canvas_r);
		if (self->fContextRoot != slim_pix_nil) {
			context = TPageEditor_LocateItem(self, self->fContextRoot);
			block_pix = TPageEditor_LastChild(self, context->fFloatBase);
			block = TPageEditor_LocateItem(self, block_pix);
			TRect_SetRect(&base_r, &block->fRect);
			if (block->fStyleEx != slim_pix_nil) {
				style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
				TRect_InsetEdges(&base_r,
					style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
					style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
				TPageEditor_UnlocateBlockStyleEx(self, block_pix);
			}
			TPageEditor_UnlocateItem(self, block_pix);
			TPageEditor_UnlocateItem(self, self->fContextRoot);
		} else {
			TRect_SetRect(&base_r, &canvas_r);
		}
		TRect_Offset(&base_r, -self->fPageLayout->fDisplayLeft, -self->fPageLayout->fDisplayTop);
		TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_aws_dc, &canvas_r, &base_r,
			SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
	}
}


#ifdef SLIM_CONFIG_USE_DRAWATONCE
	void
	TPageEditor_RealDraw(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r)
#else
	void
	TPageEditor_DrawAll(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r)
#endif /* DRAWATONCE */
{
	TPageEditorFocusOutlineInfo info;
	TRect r;

#ifdef SLIM_CONFIG_USE_DRAWATONCE	
	slim_bool IsFocusRectOK = self->fPane->fBrowserWindow->fCheckAutoFocusRect;
	slim_bool IsIFrame = slim_false;
#endif

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
TBrowserWindow *window;
#endif

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	self->fEditorFlag &= ~SLIM_EDITOR_DRAW_DELAYED;
#endif

	if (self->fContextRoot == slim_pix_nil)
		return;

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
#ifdef EBL_DRAWATONCE_PATCH
#ifdef SLIM_CONFIG_USE_DRAWATONCE
	if (!self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce){ 
		window = TBrowserPane_BrowserWindow(self->fPane);
		if ((self->fPane->fRewindFlag & SLIM_PANE_REWIND) || (window->fWindowFlag & SLIM_BRWIN_FLAG_REWIND)) {
			self->fPane->fRewindFlag &= ~SLIM_PANE_REWIND;
			window->fWindowFlag |= SLIM_BRWIN_FLAG_REWIND;
			return;
		}
	}
#else
	window = TBrowserPane_BrowserWindow(self->fPane);
	if ((self->fPane->fRewindFlag & SLIM_PANE_REWIND) || (window->fWindowFlag & SLIM_BRWIN_FLAG_REWIND)) {
		self->fPane->fRewindFlag &= ~SLIM_PANE_REWIND;
		window->fWindowFlag |= SLIM_BRWIN_FLAG_REWIND;
		return;
	}
#endif
#else
	window = TBrowserPane_BrowserWindow(self->fPane);
	if ((self->fPane->fRewindFlag & SLIM_PANE_REWIND) || (window->fWindowFlag & SLIM_BRWIN_FLAG_REWIND)) {
		self->fPane->fRewindFlag &= ~SLIM_PANE_REWIND;
		window->fWindowFlag |= SLIM_BRWIN_FLAG_REWIND;
		return;
	}
#endif
#endif

#ifndef SLIM_CONFIG_USE_DRAWATONCE
	SLIM_ASSERT(in_r != slim_nil);
	switch (TPageEditor_ItemTypeID(self, self->fContextRoot)){
	case SLIM_EDITOR_TYPEID_CONTEXT:
		if (self->fPane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_FRAMESET_NEST)) {
			break;
		}
		
#endif /* NOT DRAWATONCE */

		SLIM_ASSERT(!(self->fEditorFlag & SLIM_EDITOR_DRAWING));
		self->fEditorFlag |= SLIM_EDITOR_DRAWING;
		TPageLayout_ContentRect(self->fPageLayout, &r);
		
#ifdef SLIM_CONFIG_USE_DRAWATONCE
		if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce)
		{
			IsIFrame = TBrowserPane_IsIFrameRoot(self->fPane->fBrowserWindow->fRootPane) 
					|| TBrowserPane_IsFrameSet(self->fPane->fBrowserWindow->fRootPane) 
					|| TBrowserPane_IsIFrameParent(self->fPane->fBrowserWindow->fRootPane);
					
				if(!IsIFrame)
				{
		
					if (!self->fPane->fBrowserWindow->fCheckAutoFocusRect)
					{
						/* check scrollbar */
						TPLPlate	root_pane;
						TPL 		*pwscontext;
						TPLPlate	r_scrollbar;
						TPLPlate	b_scrollbar;
						iTPLPlate	 *r_scrollbarInfo = slim_nil;
						iTPLPlate	 *b_scrollbarInfo = slim_nil;
						slim_bool	show_r_scrollbar = slim_false;
						slim_bool	show_b_scrollbar = slim_false;
		
						pwscontext = (TPL *)TBrowserWindow_GetPWSContext
												(self->fPane->fBrowserWindow)->fImplementation;
						root_pane = TPL_GetRootPane(pwscontext);
		
						r_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
						b_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);
		
						if (!IsIFrame)
						{
							if(r_scrollbar)
							{
								r_scrollbarInfo = TPLPlate_Locate(r_scrollbar);
								if( r_scrollbarInfo->fFlag & PLATE_FLAG_SHOW )
								{
									show_r_scrollbar = slim_true;
									/* ANDRE vscrollbar_w = TPageLayout_VScrollBarWidth(self->fPageLayout); */
								}
								TPLPlate_Unlocate(r_scrollbar);
							}
							if(b_scrollbar)
							{
								b_scrollbarInfo = TPLPlate_Locate(b_scrollbar);
								if( b_scrollbarInfo->fFlag & PLATE_FLAG_SHOW )
								{
									show_b_scrollbar = slim_true;
									/* ANDRE hscrollbar_h = TPageLayout_HScrollBarHeight(self->fPageLayout); */
								}
								TPLPlate_Unlocate(b_scrollbar);
							}
							/* should we also check the width and height? wrong with www.necd.de */
							IsFocusRectOK = r.fX == in_r->fX && r.fY == in_r->fY/* && r.fWidth + vscrollbar_w == in_r->fWidth && r.fHeight + hscrollbar_h == in_r->fHeight*/;	
						}
					}
			}
				else
			{
				IsFocusRectOK = r.fX == in_r->fX && r.fY == in_r->fY;
			}
		}
		else
		{
			IsFocusRectOK = slim_true;
		}
		
		if (IsFocusRectOK || IsIFrame)
		{
#endif

		TRect_SetRect(&self->fPageLayout->fDrawRect, in_r);
		TRect_SetRect(&self->fPageLayout->fClipRect, in_r);
		TPageEditor_PrepareFocusOutlineInfo(self, slim_pix_nil, slim_true, &info);
		TPageEditor_DrawCanvas(self, in_aws_dc, in_r);
		TPageEditor_DrawContext(self, self->fContextRoot, in_aws_dc, in_r, &info);
		TRect_SetRect(&self->fPageLayout->fDrawRect, &r);
		TRect_SetRect(&self->fPageLayout->fClipRect, &r);
		
#ifdef SLIM_CONFIG_USE_DRAWATONCE
			self->fPane->fBrowserWindow->fCheckAutoFocusRect = slim_true;
		
		}
#endif

		self->fEditorFlag &= ~SLIM_EDITOR_DRAWING;

#ifndef SLIM_CONFIG_USE_DRAWATONCE
		break;
	default:
		break;
	}
#endif
}


#ifdef SLIM_CONFIG_USE_DRAWATONCE
void TPageEditor_DrawAll(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r)
{
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	self->fEditorFlag &= ~SLIM_EDITOR_DRAW_DELAYED;
#endif
	if (self->fContextRoot == slim_pix_nil)
		return;
	SLIM_ASSERT(in_r != slim_nil);
	switch (TPageEditor_ItemTypeID(self, self->fContextRoot)){
	case SLIM_EDITOR_TYPEID_CONTEXT:
		
		if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce)
		{ 
			if (self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE)
			{
				TPageEditor_RealDraw(self, in_aws_dc, in_r);
			}
		}else{
			TPageEditor_RealDraw(self, in_aws_dc, in_r);
		}
		
		break;
	default:
		break;
	}
}
#endif /* DRAWATONCE */


void
TPageEditor_Draw(TPageEditor *self, TRect *in_r)
{
	TAWSDrawContext aws_dc;
	TRect r;

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	self->fEditorFlag &= ~SLIM_EDITOR_DRAW_DELAYED;
#endif
	if (TBrowserWindow_IsPlateMode(self->fPane->fBrowserWindow)) {
		TPWSContext_NotifyPaneInvalRect(self->fPane->fBrowserWindow->fPlateWindowContext, self->fPane, in_r);
		return;
	}
#endif

	if (in_r)
		TRect_SetRect(&r, in_r);
	else
		TPageLayout_ContentRect(self->fPageLayout, &r);
	aws_dc = TBrowserPane_AWSGetDrawContext(self->fPane, &r);
	if (aws_dc == slim_nil)
		return;
	SLIM_LOG_FUNCENTER(TPageEditor, DrawAll, 0, ("(%d,%d):(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight));
	TPageEditor_DrawAll(self, aws_dc, &r);
	SLIM_LOG_FUNCEXIT((""));
	TBrowserPane_AWSReleaseDrawContext(self->fPane, aws_dc);
}

static slim_pix
TPageEditor_FindItemLineItemAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix,
	slim_int in_x, slim_int in_y, TRect *out_item_r)
{
	TRect r;
	TEditorItem_Text *text;
	TEditorItem_CloseInline *close;
	TEditorItem_Line *line;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int visibility;
	slim_pix parent, inline_context_pix;

	in_cookie->fLeaf = TPageEditor_LocateItem(self, in_pix);
	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		in_cookie->fLeafX = in_cookie->fLeaf->uTextFragmentBase.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uTextFragmentBase.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uTextFragmentBase.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uTextFragmentBase.fHeight;
		parent = TEditorItem_ParentItem(in_cookie->fLeaf);
		text = TPageEditor_LocateItem(self, parent);
		in_cookie->fInlinePix = text->fInline;
		TPageEditor_UnlocateItem(self, parent);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		in_cookie->fLeafX = in_cookie->fLeaf->uReplaced.fRect.fX + in_cookie->fLeaf->uReplaced.fInnerRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uReplaced.fRect.fY + in_cookie->fLeaf->uReplaced.fInnerRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uReplaced.fInnerRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uReplaced.fInnerRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uReplaced.fInline;
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		in_cookie->fLeafX = in_cookie->fLeaf->uOpenInline.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uOpenInline.fRect.fY;
		if (in_cookie->fLeaf->uOpenInline.fCloseInline
			&& in_cookie->fLeaf->uOpenInline.fBGRight != SLIM_INT_MIN)
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fBGRight - in_cookie->fLeafX;
		else
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uOpenInline.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uOpenInline.fInline;
		style_ex = TPageEditor_LocateInlineStyleEx(self, in_cookie->fInlinePix);
		in_cookie->fLeafX += style_ex->fMargin[SLIM_STYLE_LEFT];
		in_cookie->fLeafWidth -= style_ex->fMargin[SLIM_STYLE_LEFT];
		TPageEditor_UnlocateInlineStyleEx(self, in_cookie->fInlinePix);
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		close = TPageEditor_LocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		in_cookie->fLeafX = close->fBGLeft;
		in_cookie->fLeafY = close->fRect.fY;
		in_cookie->fLeafWidth = close->fRect.fX + close->fRect.fWidth - close->fBGLeft;
		in_cookie->fLeafHeight = close->fRect.fHeight;
		in_cookie->fInlinePix = close->fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		style_ex = TPageEditor_LocateInlineStyleEx(self, in_cookie->fInlinePix);
		in_cookie->fLeafWidth -= style_ex->fMargin[SLIM_STYLE_RIGHT];
		TPageEditor_UnlocateInlineStyleEx(self, in_cookie->fInlinePix);
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		line = TPageEditor_LocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		in_cookie->fLeafX = line->fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uLineBGMark.fY;
		in_cookie->fLeafWidth = line->fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uLineBGMark.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uLineBGMark.fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		break;
	default:
		TPageEditor_UnlocateItem(self, in_pix);
		return slim_pix_nil;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	/* if the context of the item is not same as the current finding context, return */
	inline_item = TPageEditor_LocateItem(self, in_cookie->fInlinePix);
	inline_context_pix = inline_item->fInlineContext;
	TPageEditor_UnlocateItem(self, in_cookie->fInlinePix);
	if (in_cookie->fInlineContext != inline_context_pix)
		return slim_pix_nil;

	in_cookie->fLeafX += in_cookie->fParaX;
	in_cookie->fLeafY += in_cookie->fParaY;

	in_cookie->fInline = TPageEditor_LocateItem(self, in_cookie->fInlinePix);
	if (in_cookie->fInline->fDisplayStyleEx){
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		visibility = disp_style_ex->fVisibility;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	} else {
		visibility = SLIM_STYLE_ENUM_VISIBLE;
	}
	TPageEditor_UnlocateItem(self, in_cookie->fInlinePix);
	if (visibility != SLIM_STYLE_ENUM_VISIBLE)
		return slim_pix_nil;

	TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
	if (TRect_IsPointIn(&r, in_x, in_y)){
#ifdef SLIM_CONFIG_DEBUG
#if 0
TAWSDrawContext aws_dc;
aws_dc = (*self->fAWSInterface->fGetDrawContextProc)(self->fAWSPane, slim_nil);
if (aws_dc) { 
	(*self->fAWSInterface->fFrameRectProc)(self->fAWSPane, aws_dc, &r, 0, SLIM_COLOR_RED);
	(*self->fAWSInterface->fNotifyElementProc)(self->fAWSPane, in_pix);
}
{
	slim_pix pix;
	TEditorItem_TCell *tcell;
	TRect tcell_rect;
	pix = TPageEditor_FindAncestor(self, in_pix, SLIM_EDITOR_TYPEID_TCELL);
	while(pix) {
		tcell = TPageEditor_LockItem(self, pix);
		tcell_rect = tcell->fRect;
		TPageEditor_UnlockItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
		TPageEditor_TransCoordToDoc(self, pix, &tcell_rect.fX, &tcell_rect.fY);
		TRect_Offset(&tcell_rect, -self->fPageLayout->fDisplayLeft, -self->fPageLayout->fDisplayTop);
		(*self->fAWSInterface->fFrameRectProc)(self->fAWSPane, aws_dc, &tcell_rect, 0, SLIM_COLOR_RED);
		pix = TPageEditor_FindAncestor(self, pix, SLIM_EDITOR_TYPEID_TCELL);
	}
}
(*self->fAWSInterface->fReleaseDrawContextProc)(self->fAWSPane, aws_dc);
#endif
#endif
		if (out_item_r)
			*out_item_r = r;
		return in_pix;
	}
	return slim_pix_nil;
}

static slim_pix
TPageEditor_FindItemLineAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_int in_x, slim_int in_y,
	TRect *out_item_r)
{
	slim_pix pix, found_pix;

	pix = in_cookie->fLine->fEndItem;
	while (pix){
		found_pix = TPageEditor_FindItemLineItemAtXY(self, in_cookie, pix, in_x, in_y, out_item_r);
		if (found_pix)
			return found_pix;
		if (pix == in_cookie->fLine->fStartItem)
			break;
		pix = TPageEditor_ParagraphPrevItem(self, pix);
	}

	return slim_pix_nil;
}

static slim_pix
TPageEditor_FindItemParagraphAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_int in_x, slim_int in_y,
	TRect *out_item_r)
{
	slim_pix line_pix, found_pix;

	if (TPageEditor_FirstChild(self, in_cookie->fParagraphPix) == slim_pix_nil)
		return slim_pix_nil;
	line_pix = TPageEditor_LastChild(self, in_cookie->fParagraph->fLineList);
	while (line_pix){
		in_cookie->fLinePix = line_pix;
		in_cookie->fLine = TPageEditor_LocateItem(self, line_pix);
		found_pix = TPageEditor_FindItemLineAtXY(self, in_cookie, in_x, in_y, out_item_r);
		TPageEditor_UnlocateItem(self, line_pix);
		if (found_pix)
			return found_pix;
		line_pix = TPageEditor_PrevItem(self, line_pix);
	}
	return slim_pix_nil;
}

struct TFindItemInfo_ {
	TRect fRect;
};
typedef struct TFindItemInfo_ TFindItemInfo;

enum {
	SLIM_EDITOR_FIND_TYPE_INLINE,
	SLIM_EDITOR_FIND_TYPE_BLOCK,
	SLIM_EDITOR_FIND_TYPES
};

static slim_pix
TPageEditor_FindItemDescendantsAtXY(TPageEditor *self, slim_pix in_root_pix, slim_int in_x, slim_int in_y, slim_int in_type, TPageEditorDraw *inout_cookie, TFindItemInfo *inout_info)
{
	TTreeTraverse trav;
	slim_pix pix, found_pix = slim_pix_nil;
	slim_int dir, visibility;
	TEditorItem *item;
	TRect block_r, hang_r, clip_r;
	TEditorBlockInfoEx *block_info_ex;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorStyle_TCellEx *tcell_style_ex;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;

	TPageEditorTraverse_Initialize(&trav, in_root_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_root_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (dir == SLIM_DOWN) {
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)) {
					inout_cookie->fBlockX += item->uFloatBase.fX;
					inout_cookie->fBlockY += item->uFloatBase.fY;
				} else {
					TTreeTraverse_SkipDescendants(&trav);
				}
			} else {
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)) {
					inout_cookie->fBlockX -= item->uFloatBase.fX;
					inout_cookie->fBlockY -= item->uFloatBase.fY;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (dir == SLIM_DOWN) {
				if ((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT)
					&& pix != inout_cookie->fBlockContextBlock) {
					TPageEditorTraverse_SkipDescendants(&trav);
					break;
				}

				inout_cookie->fBlockX += item->uBlock.fRect.fX;
				inout_cookie->fBlockY += item->uBlock.fRect.fY;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					inout_cookie->fBlockX += style_ex->fRelX;
					inout_cookie->fBlockY += style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				TRect_SetXYWH(&block_r, inout_cookie->fBlockX, inout_cookie->fBlockY,
					item->uBlock.fRect.fWidth, item->uBlock.fRect.fHeight);
				TRect_SetRect(&hang_r, &block_r);
				if (item->uBlock.fInfoEx) {
					block_info_ex = TPageEditor_LocateItem(self, item->uBlock.fInfoEx);
					TRect_InsetEdges(&hang_r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
									 -block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
					TPageEditor_UnlocateItem(self, item->uBlock.fInfoEx);
				}

				if (!TRect_IsPointIn(&hang_r, in_x, in_y)) {
					TTreeTraverse_SkipDescendants(&trav);
					break;
				} else if ((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BUTTON)
					&& TRect_IsPointIn(&block_r, in_x, in_y)) {
					if (item->uBlock.fDisplayStyleEx) {
						disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, pix);
						visibility = disp_style_ex->fVisibility;
						TPageEditor_UnlocateBlockDisplayStyleEx(self, pix);
					} else {
						visibility = SLIM_STYLE_ENUM_VISIBLE;
					}
					if (visibility == SLIM_STYLE_ENUM_VISIBLE) {
						if (in_type == SLIM_EDITOR_FIND_TYPE_BLOCK && pix != in_root_pix) {
							found_pix = pix;
							goto found;
						}
						TTreeTraverse_SkipDescendants(&trav);
						break;
					}
				}
			} else {
				if ((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT)
					&& pix != inout_cookie->fBlockContextBlock)
					break;

				TRect_SetXYWH(&block_r, inout_cookie->fBlockX, inout_cookie->fBlockY,
					item->uBlock.fRect.fWidth, item->uBlock.fRect.fHeight);
				inout_cookie->fBlockX -= item->uBlock.fRect.fX;
				inout_cookie->fBlockY -= item->uBlock.fRect.fY;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					inout_cookie->fBlockX -= style_ex->fRelX;
					inout_cookie->fBlockY -= style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}

				if (in_type != SLIM_EDITOR_FIND_TYPE_BLOCK
					|| pix == in_root_pix
					|| item->uBlock.fBlockType == SLIM_EDITOR_BOX_ROOT
					|| (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BUTTON)
					|| !TRect_IsPointIn(&block_r, in_x, in_y))
					break;
				if (item->uBlock.fDisplayStyleEx) {
					disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, pix);
					visibility = disp_style_ex->fVisibility;
					TPageEditor_UnlocateBlockDisplayStyleEx(self, pix);
				} else {
					visibility = SLIM_STYLE_ENUM_VISIBLE;
				}
				if (visibility == SLIM_STYLE_ENUM_VISIBLE) {
					found_pix = pix;
					goto found;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (dir == SLIM_DOWN) {
				if (in_type == SLIM_EDITOR_FIND_TYPE_INLINE) {
					inout_cookie->fParaX = inout_cookie->fBlockX + item->uParagraph.fRect.fX;
					inout_cookie->fParaY = inout_cookie->fBlockY + item->uParagraph.fRect.fY;
					inout_cookie->fParagraphPix = pix;
					inout_cookie->fParagraph = &item->uParagraph;
					found_pix = TPageEditor_FindItemParagraphAtXY(self, inout_cookie, in_x, in_y, &inout_info->fRect);
					if (found_pix)
						goto found;
				}
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			if (dir == SLIM_DOWN) {
				inout_cookie->fBlockX += item->uTable.fRect.fX;
				inout_cookie->fBlockY += item->uTable.fRect.fY;
			} else {
				inout_cookie->fBlockX -= item->uTable.fRect.fX;
				inout_cookie->fBlockY -= item->uTable.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (dir == SLIM_DOWN) {
				inout_cookie->fBlockX += item->uTCell.fRect.fX;
				inout_cookie->fBlockY += item->uTCell.fRect.fY;
				if (item->uTCell.fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN) {
					TRect_SetXYWH(&block_r, inout_cookie->fBlockX, inout_cookie->fBlockY,
						item->uTCell.fRect.fWidth, item->uTCell.fRect.fHeight);
					tcell_style_ex = TPageEditor_LocateTCellStyleEx(self, pix);
					TRect_InsetEdges(&block_r, tcell_style_ex->fBorderWidth[SLIM_STYLE_TOP],
						tcell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT], tcell_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM],
						tcell_style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
					TPageEditor_UnlocateTCellStyleEx(self, pix);
					if (!TRect_IsPointIn(&block_r, in_x, in_y)) {
						TPageEditorTraverse_SkipDescendants(&trav);
					}
				}
			} else {
				inout_cookie->fBlockX -= item->uTCell.fRect.fX;
				inout_cookie->fBlockY -= item->uTCell.fRect.fY;
				if (!(item->uTCell.fCellFlag & SLIM_TCELL_FLAG_FORMATTED)) {
					TPageEditor_TraverseSkipTCells(self, &trav, pix, &inout_cookie->fBlockX, &inout_cookie->fBlockY);
				} else if (in_type == SLIM_EDITOR_FIND_TYPE_BLOCK) {
					visibility = SLIM_STYLE_ENUM_VISIBLE;
					if (item->uTCell.fDisplayStyleEx) {
						tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, pix);
						visibility = tcell_disp_style_ex->fVisibility;
						TPageEditor_UnlocateTCellDisplayStyleEx(self, pix);
					}
					if (visibility == SLIM_STYLE_ENUM_VISIBLE) {
						block_r = item->uTCell.fRect;
						TRect_Offset(&block_r, inout_cookie->fBlockX, inout_cookie->fBlockY);
						if (TRect_IsPointIn(&block_r, in_x, in_y)) {
							found_pix = TPageEditor_LastChild(self, pix);
							found_pix = TPageEditor_LastChild(self, found_pix);
							goto found;
						}
					}
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN) {
				inout_cookie->fBlockX += item->uTCaption.fRect.fX;
				inout_cookie->fBlockY += item->uTCaption.fRect.fY;
			} else {
				inout_cookie->fBlockX -= item->uTCaption.fRect.fX;
				inout_cookie->fBlockY -= item->uTCaption.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_MARQUEE:
		case SLIM_EDITOR_TYPEID_SCROLL:
			if (dir == SLIM_DOWN) {
				TRect_SetRect(&clip_r, &item->uScroll.fClientRect);
				TRect_Offset(&clip_r, inout_cookie->fBlockX, inout_cookie->fBlockY);
				inout_cookie->fBlockX -= item->uScroll.fScrollRect.fX;
				inout_cookie->fBlockY -= item->uScroll.fScrollRect.fY;
				if (!TRect_IsPointIn(&clip_r, in_x, in_y)) {
					TPageEditorTraverse_SkipDescendants(&trav);
				}
			} else {
				inout_cookie->fBlockX += item->uScroll.fScrollRect.fX;
				inout_cookie->fBlockY += item->uScroll.fScrollRect.fY;
			}
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_pix_nil;
found:
	if (found_pix) {
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
			SLIM_ASSERT(in_type == SLIM_EDITOR_FIND_TYPE_BLOCK);
			TRect_SetRect(&inout_info->fRect, &item->uBlock.fRect);
			if (item->uBlock.fStyleEx) {
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				TRect_InsetEdges(&inout_info->fRect,
					style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP],
					style_ex->fBorderWidth[SLIM_STYLE_RIGHT] + style_ex->fPadding[SLIM_STYLE_RIGHT],
					style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] + style_ex->fPadding[SLIM_STYLE_BOTTOM],
					style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT]);
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					TRect_Offset(&inout_info->fRect, style_ex->fRelX, style_ex->fRelY);
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
			}
			TRect_Offset(&inout_info->fRect, inout_cookie->fBlockX, inout_cookie->fBlockY);
		}
	}
	TPageEditor_UnlocateItem(self, pix);
	return found_pix;
}

static slim_pix
TPageEditor_FindInlineContextItemDescendantsAtXY(TPageEditor *self,
		slim_pix in_root_pix, slim_pix in_inline_pix, slim_int in_x, slim_int in_y,
		TPageEditorDraw *inout_cookie, TFindItemInfo *inout_info)
{
	TTreeTraverse trav;
	slim_pix pix, found_pix;
	slim_int x, y, dir;
	TEditorItem *item;
	TEditorItem_InlineContext *inline_ctx;
	TRect r;

	inline_ctx = TPageEditor_LocateItem(self, inout_cookie->fInlineContext);
	TRect_SetRect(&r, &inline_ctx->fBoundRect);
	TPageEditor_UnlocateItem(self, inout_cookie->fInlineContext);
	TPageEditor_InlineRelativeOffsetToParagraph(self, in_inline_pix, &x, &y);
	x += inout_cookie->fBlockX;
	y += inout_cookie->fBlockY;
	TRect_Offset(&r, x, y);
	if (!TRect_IsPointIn(&r, in_x, in_y))
		return slim_pix_nil;

	TPageEditorTraverse_Initialize(&trav, in_root_pix, SLIM_DOWN);
	TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_root_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
				inout_cookie->fParaX = x + item->uParagraph.fRect.fX;
				inout_cookie->fParaY = y + item->uParagraph.fRect.fY;
				inout_cookie->fParagraphPix = pix;
				inout_cookie->fParagraph = &item->uParagraph;
				found_pix = TPageEditor_FindItemParagraphAtXY(self, inout_cookie, in_x, in_y, &inout_info->fRect);
				if (found_pix != slim_pix_nil) {
					TPageEditor_UnlocateItem(self, pix);
					return found_pix;
				}
			}
			TPageEditor_UnlocateItem(self, pix);
			TPageEditorTraverse_SkipDescendants(&trav);
		}
	}
	return slim_pix_nil;
}

static slim_bool
TPageEditor_PrepareFindItemContextAtXY(TPageEditor *self, slim_pix in_pix,
		slim_bool in_block_context, slim_pix in_inline_context_pix,
		slim_int in_x, slim_int in_y, TPageEditorDraw *out_cookie)
{
	TRect clip_r;
	slim_pix pix;
	slim_bool clipped;

	out_cookie->fInlineContext = in_inline_context_pix;
	if (in_block_context) {
		out_cookie->fBlockContextBlock = in_pix;
		pix = TPageEditor_ParentItem(self, in_pix);
	} else {
		out_cookie->fBlockContextBlock = slim_pix_nil;
		pix = in_pix;
	}
	clipped = TPageEditor_TransCoordToView(self, pix, &out_cookie->fBlockX, &out_cookie->fBlockY, &clip_r);
	if (clipped) {
		return TRect_IsPointIn(&clip_r, in_x, in_y);
	}
	return slim_true;
}

static slim_bool
TPageEditor_IsPointInBaseBlock(TPageEditor *self, slim_pix in_base_block_pix, slim_int in_x, slim_int in_y,
							   TPageEditorDraw *in_cookie, TFindItemInfo *inout_info)
{
	TEditorItem_Block *block_item;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	slim_int visibility;
	TRect block_r;
	slim_bool is_point_in;

	if (in_base_block_pix == slim_pix_nil)
		return slim_false;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_base_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, in_base_block_pix);
	visibility = disp_style_ex->fVisibility;
	TPageEditor_UnlocateBlockDisplayStyleEx(self, in_base_block_pix);
	if (visibility != SLIM_STYLE_ENUM_VISIBLE)
		return slim_false;

	block_item = TPageEditor_LocateItem(self, in_base_block_pix);
	TRect_SetRect(&block_r, &block_item->fRect);
	TRect_Offset(&block_r, in_cookie->fBlockX, in_cookie->fBlockY);
	if (block_item->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_base_block_pix);
		TRect_Offset(&block_r, style_ex->fRelX, style_ex->fRelY);
		TPageEditor_UnlocateBlockStyleEx(self, in_base_block_pix);
	}
	is_point_in = TRect_IsPointIn(&block_r, in_x, in_y);
	if (is_point_in) {
		TRect_SetRect(&inout_info->fRect, &block_r);
		if (block_item->fStyleEx) {
			style_ex = TPageEditor_LocateBlockStyleEx(self, in_base_block_pix);
			TRect_InsetEdges(&inout_info->fRect,
				style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP],
				style_ex->fBorderWidth[SLIM_STYLE_RIGHT] + style_ex->fPadding[SLIM_STYLE_RIGHT],
				style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] + style_ex->fPadding[SLIM_STYLE_BOTTOM],
				style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateBlockStyleEx(self, in_base_block_pix);
		}
	}
	TPageEditor_UnlocateItem(self, in_base_block_pix);
	return is_point_in;
}

static slim_bool
TPageEditor_FindItemContextAtXY(TPageEditor *self, slim_pix in_ctx_pix, slim_int in_x, slim_int in_y,
	TFindItemInfo *inout_info, slim_pix *out_pix);

static slim_bool
TPageEditor_FindItemFloatContextsXAtXY(TPageEditor *self, slim_pix in_last_ctx_pix, slim_int in_x, slim_int in_y,
	TFindItemInfo *inout_info, slim_pix *out_pix, slim_bool in_checkinlineblock, slim_pix *out_startotherblock)
{
	slim_pix pix, floatbase_pix = slim_pix_nil;
	slim_bool iscontinue, isinlineblock;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;

	if (out_startotherblock != slim_nil) {
		*out_startotherblock = slim_pix_nil;
	}

	pix = in_last_ctx_pix;
	while (pix != slim_pix_nil) {
		ctx = TPageEditor_LocateItem(self, pix);
		if (TPageEditor_ItemTypeID(self, pix) != SLIM_EDITOR_TYPEID_FLOATCONTEXT
			|| (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT) {
			iscontinue = slim_true;
		} else {
			floatbase_pix = ((TEditorItem_FloatContext *)ctx)->fFloatBase;
			iscontinue = slim_false;
		}
		TPageEditor_UnlocateItem(self, pix);

		if (iscontinue) {
			pix = TPageEditor_PrevItem(self, pix);
			continue;
		}

		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		isinlineblock = SLIM_EDITOR_FLOATBASE_ISINLINEBLOCK(floatbase);
		TPageEditor_UnlocateItem(self, floatbase_pix);

		if ((in_checkinlineblock && isinlineblock)
			||(!in_checkinlineblock && !isinlineblock)) {
			if (TPageEditor_FindItemContextAtXY(self, pix, in_x, in_y, inout_info, out_pix)) {
				return slim_true;
			}
		} else {
			if (out_startotherblock != slim_nil) {
				if (*out_startotherblock == slim_pix_nil) {
					*out_startotherblock = pix;
				}
			}
		}

		pix = TPageEditor_PrevItem(self, pix);
	}

	return slim_false;
}

#define TPageEditor_FindItemInlineBlocksAtXY(self, last_ctx, x, y, info, pix, startfloat) (TPageEditor_FindItemFloatContextsXAtXY((self), (last_ctx), (x), (y), (info), (pix), slim_true, (startfloat)))
#define TPageEditor_FindItemFloatsAtXY(self, last_ctx, x, y, info, pix) (TPageEditor_FindItemFloatContextsXAtXY((self), (last_ctx), (x), (y), (info), (pix), slim_false, slim_nil))

static slim_bool
TPageEditor_FindItemContextAtXY(TPageEditor *self, slim_pix in_ctx_pix,
								slim_int in_x, slim_int in_y,
								TFindItemInfo *inout_info, slim_pix *out_pix)
{
	TPageEditorDraw cookie;
	slim_pix ctx_pix, pix, floatbase_pix, base_block_pix;
	slim_pix inline_context_inline, start_float_pix = slim_pix_nil;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatMark *floatmark;
	slim_int br, type;
	slim_bool search = slim_true;

	SLIM_PIX_UNINITIALIZE(floatbase_pix);

	ctx = TPageEditor_LocateItem(self, in_ctx_pix);
	type = ctx->fType->fID;
	floatbase_pix = inline_context_inline = slim_pix_nil;
	switch (type) {
	case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
		base_block_pix = ((TEditorItem_BlockContext *)ctx)->fBlockPix;
		break;
	case SLIM_EDITOR_TYPEID_INLINECONTEXT:
		base_block_pix = ((TEditorItem_InlineContext *)ctx)->fBlockPix;
		inline_context_inline = ((TEditorItem_InlineContext *)ctx)->fInlinePix;
		break;
	case SLIM_EDITOR_TYPEID_CONTEXT:
		floatbase_pix = ((TEditorItem_Context *)ctx)->fFloatBase;
		SLIM_ASSERT(floatbase_pix != slim_pix_nil);
		if (floatbase_pix == slim_pix_nil) {
			TPageEditor_UnlocateItem(self, in_ctx_pix);
			return slim_false;
		}
		base_block_pix = TPageEditor_FirstChild(self, floatbase_pix);
		break;
	case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
		floatbase_pix = ((TEditorItem_FloatContext *)ctx)->fFloatBase;
		SLIM_ASSERT(floatbase_pix != slim_pix_nil);
		if (floatbase_pix == slim_pix_nil) {
			TPageEditor_UnlocateItem(self, in_ctx_pix);
			return slim_false;
		}
		base_block_pix = TPageEditor_FirstChild(self, floatbase_pix);
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		if (SLIM_EDITOR_FLOATBASE_ISFLOATING(floatbase)) {
			/* skip drawing unaligned float and descendants */
			floatmark = TPageEditor_LocateItem(self, floatbase->fMark);
			search = (floatmark->fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED);
			TPageEditor_UnlocateItem(self, floatbase->fMark);
		}
		TPageEditor_UnlocateItem(self, floatbase_pix);
		break;
	default:
		base_block_pix = slim_pix_nil;
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, in_ctx_pix);
	if (!search)
		return slim_false;

	/* contexts which have positive or "auto" z-index */
	ctx_pix = TPageEditor_LastChild(self, in_ctx_pix);
	br = 0;
	while (ctx_pix != slim_pix_nil) {
		ctx = TPageEditor_LocateItem(self, ctx_pix);
		if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE) {
			br = 1;
		} else if (ctx->fZOrder < 0) {
			br = 2;
		}
		TPageEditor_UnlocateItem(self, ctx_pix);
		if (br){
			if (br == 1)
				ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
			break;
		}

		if (ctx->fType->fID != SLIM_EDITOR_TYPEID_FLOATCONTEXT
			|| (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT) {
			if (TPageEditor_FindItemContextAtXY(self, ctx_pix, in_x, in_y, inout_info, out_pix))
				return slim_true;
		}
		ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
	}

	/* inline-blocks */
	pix = TPageEditor_LastChild(self, in_ctx_pix);
	if (TPageEditor_FindItemInlineBlocksAtXY(self, pix, in_x, in_y, inout_info, out_pix, &start_float_pix)) {
		return slim_true;
	}

	switch (type) {
	case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
		search = TPageEditor_PrepareFindItemContextAtXY(self, base_block_pix,
			slim_true, slim_pix_nil, in_x, in_y, &cookie);
		break;
	case SLIM_EDITOR_TYPEID_INLINECONTEXT:
		search = TPageEditor_PrepareFindItemContextAtXY(self, base_block_pix,
			slim_false, in_ctx_pix, in_x, in_y, &cookie);
		break;
	default:
		search = TPageEditor_PrepareFindItemContextAtXY(self, floatbase_pix,
			slim_false, slim_pix_nil, in_x, in_y, &cookie);
		break;
	}

	/* inline descendants in normal flow */
	if (search) {
		SLIM_ASSERT(base_block_pix != slim_pix_nil);
		if (base_block_pix == slim_pix_nil) {
			return slim_false;
		}
		if (type == SLIM_EDITOR_TYPEID_INLINECONTEXT) {
			pix = TPageEditor_FindInlineContextItemDescendantsAtXY(self, base_block_pix,
				inline_context_inline, in_x, in_y, &cookie, inout_info);
		} else {
			pix = TPageEditor_FindItemDescendantsAtXY(self, base_block_pix,
				in_x, in_y, SLIM_EDITOR_FIND_TYPE_INLINE, &cookie, inout_info);
		}
		if (pix != slim_pix_nil)  {
			*out_pix = pix;
			return slim_true;
		}
	}

	/* float contexts */
	if (start_float_pix != slim_pix_nil) {
		if (TPageEditor_FindItemFloatsAtXY(self, start_float_pix, in_x, in_y, inout_info, out_pix)) {
			return slim_true;
		}
	}

	/* block descendants in normal flow */
	if (search && type != SLIM_EDITOR_TYPEID_INLINECONTEXT) {
		pix = TPageEditor_FindItemDescendantsAtXY(self, base_block_pix,
			in_x, in_y, SLIM_EDITOR_FIND_TYPE_BLOCK, &cookie, inout_info);
		if (pix != slim_pix_nil) {
			*out_pix = pix;
			return slim_true;
		}
	}

	/* contexts which have negative z-index */
	while (ctx_pix != slim_pix_nil) {
		if (TPageEditor_FindItemContextAtXY(self, ctx_pix, in_x, in_y, inout_info, out_pix))
			return slim_true;
		ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
	}

	/* base block of the context */
	if (search && inline_context_inline == slim_pix_nil
		&& TPageEditor_IsPointInBaseBlock(self, base_block_pix, in_x, in_y, &cookie, inout_info)) {
		*out_pix = base_block_pix;
		return slim_true;
	}

	return slim_false;
}

slim_pix
TPageEditor_FindItemAtXY(TPageEditor *self, slim_int in_x, slim_int in_y, TRect *out_item_r)
{
	slim_pix pix;
	TFindItemInfo info;
	TEditorItem *item;
	TEditorStyle_BlockEx *style_ex;

	if (self->fContextRoot == slim_pix_nil)
		return slim_pix_nil;
	switch (TPageEditor_ItemTypeID(self, self->fContextRoot)){
	case SLIM_EDITOR_TYPEID_CONTEXT:
		slim_memset(&info, 0, sizeof(TFindItemInfo));
		if (!TPageEditor_FindItemContextAtXY(self, self->fContextRoot, in_x, in_y, &info, &pix))
			pix = slim_pix_nil;
		if (pix != slim_pix_nil) {
			if (out_item_r)
				*out_item_r = info.fRect;
		} else {
			pix = TPageEditor_ElementBoxPix(self, self->fElementRoot); /* root block */
			if (out_item_r && pix != slim_pix_nil) {
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_BLOCK);
				item = TPageEditor_LocateItem(self, pix);
				TRect_SetRect(out_item_r, &item->uBlock.fRect);
				if (item->uBlock.fStyleEx) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					TRect_InsetEdges(out_item_r, style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
						style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
					TRect_InsetEdges(out_item_r, style_ex->fPadding[SLIM_STYLE_TOP], style_ex->fPadding[SLIM_STYLE_RIGHT],
						style_ex->fPadding[SLIM_STYLE_BOTTOM], style_ex->fPadding[SLIM_STYLE_LEFT]);
					if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
						TRect_Offset(out_item_r, style_ex->fRelX, style_ex->fRelY);
					}
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				TPageEditor_UnlocateItem(self, pix);
				TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, pix), &out_item_r->fX, &out_item_r->fY);
				TRect_Offset(out_item_r, -self->fPageLayout->fDisplayLeft, -self->fPageLayout->fDisplayTop);
			}
		}
		break;
	default:
		pix = slim_pix_nil;
	}
	return pix;
}

struct TFindCaretInfo_ {
	slim_int fItemType;
	TRect fItemRect;
	slim_pix fParagraphItem;
	slim_pix fInline;
	slim_pix fLine;
	slim_int fLineOffsetX;
	slim_pix fLineInYRange;
	TRect fLineInYRangeRect;
	slim_int fLineInYRangeDistX;
	slim_pix fParagraph;
	slim_pix fBlock;
	slim_pix fSkipPix;
	slim_int fSkipPixDist;
};
typedef struct TFindCaretInfo_ TFindCaretInfo;

#define TRect_IsPointInXRange(r, x, y) (((x) >= (r)->fX) && ((x) < (r)->fX + (r)->fWidth))
#define TRect_IsPointInYRange(r, x, y) (((y) >= (r)->fY) && ((y) < (r)->fY + (r)->fHeight))

static void
TPageEditor_FindCaretLineItemAtX(TPageEditor *self, slim_pix in_pix, slim_int in_offset_x, slim_int in_x, TFindCaretInfo *out_info)
{
	TRect r;
	TEditorItem_Text *text;
	TEditorItem *leaf;
	slim_int leaf_x, leaf_width;
	slim_pix parent, inline_pix;

	leaf = TPageEditor_LocateItem(self, in_pix);
	switch (leaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		leaf_x = leaf->uTextFragmentBase.fX;
		leaf_width = leaf->uTextFragmentBase.fWidth;
		parent = TEditorItem_ParentItem(leaf);
		text = TPageEditor_LocateItem(self, parent);
		inline_pix = text->fInline;
		TPageEditor_UnlocateItem(self, parent);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
		leaf_x = leaf->uImage.fRect.fX + leaf->uImage.fInnerRect.fX;
		leaf_width = leaf->uImage.fInnerRect.fWidth;
		inline_pix = leaf->uReplaced.fInline;
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		leaf_x = leaf->uCanvas.fRect.fX + leaf->uCanvas.fInnerRect.fX;
		leaf_width = leaf->uCanvas.fInnerRect.fWidth;
		inline_pix = leaf->uReplaced.fInline;
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		leaf_x = leaf->uReplaced.fRect.fX;
		leaf_width = leaf->uReplaced.fRect.fWidth;
		inline_pix = leaf->uReplaced.fInline;
		break;
	default:
		TPageEditor_UnlocateItem(self, in_pix);
		return;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	leaf_x += in_offset_x;

	TRect_SetXYWH(&r, leaf_x, 0, leaf_width, 0);
	if (TRect_IsPointInXRange(&r, in_x, 0)){
		out_info->fItemType = leaf->uObject.fType->fID;
		out_info->fItemRect = r;
		out_info->fInline = inline_pix;
		out_info->fParagraphItem = in_pix;
	}
}

static void
TPageEditor_FindCaretLineAtX(TPageEditor *self, slim_pix in_line_pix, slim_int in_offset_x, slim_int in_x,
	TFindCaretInfo *out_info)
{
	slim_pix pix;
	TEditorItem_Line *line;

	line = TPageEditor_LocateItem(self, in_line_pix);
	pix = line->fEndItem;
	while (pix){
		TPageEditor_FindCaretLineItemAtX(self, pix, in_offset_x, in_x, out_info);
		if (out_info->fParagraphItem){
			out_info->fLine = in_line_pix;
			TPageEditor_UnlocateItem(self, in_line_pix);
			return;
		}
		if (pix == line->fStartItem)
			break;
		pix = TPageEditor_ParagraphPrevItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_line_pix);
	/* return something ? */
}

static slim_int
TRect_L1DistFromXY(TRect *self, slim_int in_x, slim_int in_y)
{
	slim_int dist = 0, right, bottom;

	if (in_x < self->fX) {
		dist += self->fX - in_x;
	} else {
		right = self->fX + self->fWidth - 1;
		if (in_x > right)
			dist += in_x - right;
	}

	if (in_y < self->fY) {
		dist += self->fY - in_y;
	} else {
		bottom = self->fY + self->fHeight - 1;
		if (in_y > bottom)
			dist += in_y - bottom;
	}
	return dist;
}

static void
TPageEditor_FindCaretLineItemAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_pix in_pix,
	slim_int in_x, slim_int in_y, TFindCaretInfo *out_info)
{
	TRect r;
	TEditorItem_Text *text;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int visibility, rel_x, rel_y, dist;
	slim_pix parent;

	in_cookie->fLeaf = TPageEditor_LocateItem(self, in_pix);
	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		in_cookie->fLeafX = in_cookie->fLeaf->uTextFragmentBase.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uTextFragmentBase.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uTextFragmentBase.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uTextFragmentBase.fHeight;
		parent = TEditorItem_ParentItem(in_cookie->fLeaf);
		text = TPageEditor_LocateItem(self, parent);
		in_cookie->fInlinePix = text->fInline;
		TPageEditor_UnlocateItem(self, parent);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
		in_cookie->fLeafX = in_cookie->fLeaf->uImage.fRect.fX + in_cookie->fLeaf->uImage.fInnerRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uImage.fRect.fY + in_cookie->fLeaf->uImage.fInnerRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uImage.fInnerRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uImage.fInnerRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uReplaced.fInline;
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		in_cookie->fLeafX = in_cookie->fLeaf->uCanvas.fRect.fX + in_cookie->fLeaf->uCanvas.fInnerRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uCanvas.fRect.fY + in_cookie->fLeaf->uCanvas.fInnerRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uCanvas.fInnerRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uCanvas.fInnerRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uReplaced.fInline;
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		in_cookie->fLeafX = in_cookie->fLeaf->uReplaced.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uReplaced.fRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uReplaced.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uReplaced.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uReplaced.fInline;
		break;
	default:
		TPageEditor_UnlocateItem(self, in_pix);
		return;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	in_cookie->fLeafX += in_cookie->fParaX;
	in_cookie->fLeafY += in_cookie->fParaY;

	/* if visibility is not visible, nothing is found */
	in_cookie->fInline = TPageEditor_LocateItem(self, in_cookie->fInlinePix);
	if (in_cookie->fInline->fDisplayStyleEx){
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		visibility = disp_style_ex->fVisibility;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
	} else {
		visibility = SLIM_STYLE_ENUM_VISIBLE;
	}
	TPageEditor_UnlocateItem(self, in_cookie->fInlinePix);
	if (visibility != SLIM_STYLE_ENUM_VISIBLE)
		return;

	TPageEditor_InlineRelativeOffsetToParagraph(self, in_cookie->fInlinePix, &rel_x, &rel_y);
	TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
	TRect_Offset(&r, rel_x, rel_y);
	if (TRect_IsPointIn(&r, in_x, in_y)){
		out_info->fItemType = in_cookie->fLeaf->uObject.fType->fID;
		out_info->fItemRect = r;
		out_info->fInline = in_cookie->fInlinePix;
		out_info->fParagraphItem = in_pix;
	} else if ((in_cookie->fLeaf->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
			   || (in_cookie->fLeaf->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
		if (in_y >= r.fY + r.fHeight) {
			dist = TRect_L1DistFromXY(&r, in_x, in_y);
			if ((out_info->fSkipPix == slim_pix_nil) || (dist < out_info->fSkipPixDist)) {
				out_info->fSkipPix = in_pix;
				out_info->fSkipPixDist = dist;
			}
		}
	}
}

static void
TPageEditor_FindCaretLineAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_int in_x, slim_int in_y,
	TFindCaretInfo *out_info)
{
	slim_pix pix;
	TRect r;
	slim_int dist;

	pix = in_cookie->fLine->fEndItem;
	while (pix){
		TPageEditor_FindCaretLineItemAtXY(self, in_cookie, pix, in_x, in_y, out_info);
		if (out_info->fParagraphItem){
			out_info->fLine = in_cookie->fLinePix;
			return;
		}
		if (pix == in_cookie->fLine->fStartItem)
			break;
		pix = TPageEditor_ParagraphPrevItem(self, pix);
	}
	r = in_cookie->fLine->fRect;
	TRect_Offset(&r, in_cookie->fParaX, in_cookie->fParaY);
	if (TRect_IsPointIn(&r, in_x, in_y)){
		out_info->fItemType = SLIM_EDITOR_TYPEID_LINE;
		out_info->fLine = in_cookie->fLinePix;
		out_info->fLineOffsetX = in_cookie->fParaX;
	}else if (TRect_IsPointInYRange(&r, in_x, in_y)){
		dist = (in_x < r.fX) ? (r.fX - in_x) : (in_x - (r.fX + r.fWidth));
		if (out_info->fLineInYRange == slim_pix_nil || dist < out_info->fLineInYRangeDistX) {
			out_info->fLineInYRange = in_cookie->fLinePix;
			out_info->fLineInYRangeRect = r;
			out_info->fLineInYRangeDistX = dist;
		}
	} else if (in_y >= r.fY + r.fHeight) {
		dist = TRect_L1DistFromXY(&r, in_x, in_y);
		if ((out_info->fSkipPix == slim_pix_nil) || (dist < out_info->fSkipPixDist)) {
			out_info->fSkipPix = in_cookie->fLinePix;
			out_info->fSkipPixDist = dist;
		}

	}
}

static void
TPageEditor_FindCaretParagraphAtXY(TPageEditor *self, TPageEditorDraw *in_cookie, slim_int in_x, slim_int in_y,
	TFindCaretInfo *out_info)
{
	slim_pix line_pix;
	TRect r;

	if (TPageEditor_FirstChild(self, in_cookie->fParagraphPix) == slim_pix_nil)
		return;
	line_pix = TPageEditor_LastChild(self, in_cookie->fParagraph->fLineList);
	while (line_pix){
		in_cookie->fLinePix = line_pix;
		in_cookie->fLine = TPageEditor_LocateItem(self, line_pix);
		TPageEditor_FindCaretLineAtXY(self, in_cookie, in_x, in_y, out_info);
		TPageEditor_UnlocateItem(self, line_pix);
		if (out_info->fParagraphItem){
			out_info->fParagraph = in_cookie->fParagraphPix;
			return;
		}
		line_pix = TPageEditor_PrevItem(self, line_pix);
	}
	if (out_info->fLine) {
		out_info->fParagraph = in_cookie->fParagraphPix;
		return;
	}
	TRect_SetXYWH(&r, in_cookie->fParaX, in_cookie->fParaY,
		in_cookie->fParagraph->fRect.fWidth, in_cookie->fParagraph->fRect.fHeight);
	if (TRect_IsPointIn(&r, in_x, in_y)){
		out_info->fItemType = SLIM_EDITOR_TYPEID_PARAGRAPH;
		out_info->fParagraph = in_cookie->fParagraphPix;
	}
}

static void
TPageEditor_FindCaretFloatBaseAtXY(TPageEditor *self, slim_pix in_pix, slim_int in_x, slim_int in_y,
	TFindCaretInfo *out_info)
{
	TPageEditorDraw cookie;
	slim_pix pix, root_block_pix;
	slim_int dir, block_nest, dist;
	TTreeTraverse trav;
	TEditorItem *item;
	TRect r;
	TEditorBlockInfoEx *block_info_ex;
	TEditorStyle_BlockEx *style_ex;
	slim_bool is_root;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);

	cookie.fBlockX = -self->fPageLayout->fDisplayLeft;
	cookie.fBlockY = -self->fPageLayout->fDisplayTop;
	TPageEditor_TransCoordToDoc(self, in_pix, &cookie.fBlockX, &cookie.fBlockY);

	root_block_pix = TPageEditor_ElementBoxPix(self, self->fElementRoot);
	is_root = (TPageEditor_FirstChild(self, in_pix) == root_block_pix);
	block_nest = is_root ? 1 : 0;
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;){
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (dir == SLIM_DOWN){
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)){
					cookie.fBlockX += item->uFloatBase.fX;
					cookie.fBlockY += item->uFloatBase.fY;
				}else{
					TTreeTraverse_SkipDescendants(&trav);
				}
			}else{
				if (SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase)){
					cookie.fBlockX -= item->uFloatBase.fX;
					cookie.fBlockY -= item->uFloatBase.fY;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (dir == SLIM_DOWN){
				/* check if the block is visible through the rectangle in_r */
				/* Ugh!: visiblie rect and block rect are possibly different! */
#if 1
				/*
					If considering position:relative strictly,
					below lines should be commented out.
				*/
				r = item->uBlock.fRect;
				TRect_Offset(&r, cookie.fBlockX, cookie.fBlockY);
				if (item->uBlock.fInfoEx){
					block_info_ex = TPageEditor_LocateItem(self, item->uBlock.fInfoEx);
					TRect_InsetEdges(&r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
						-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
					TPageEditor_UnlocateItem(self, item->uBlock.fInfoEx);
				}
				if (block_nest == 0) {
					/* check for float or absolute block */
					if (!TRect_IsPointIn(&r, in_x, in_y)) {
						TTreeTraverse_SkipDescendants(&trav);
					} else {
						out_info->fSkipPix = slim_pix_nil;
					}
				} else {
					if (!TRect_IsPointInYRange(&r, in_x, in_y)) {
						if (in_y >= r.fY + r.fHeight) {
							dist = TRect_L1DistFromXY(&r, in_x, in_y);
							if ((out_info->fSkipPix == slim_pix_nil) || (dist < out_info->fSkipPixDist)) {
								out_info->fSkipPix = pix;
								out_info->fSkipPixDist = dist;
							}
						}
						TTreeTraverse_SkipDescendants(&trav);
					}
				}
#endif
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					cookie.fBlockX += style_ex->fRelX;
					cookie.fBlockY += style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				cookie.fBlockX += item->uBlock.fRect.fX;
				cookie.fBlockY += item->uBlock.fRect.fY;
				block_nest++;
			}else{
				cookie.fBlockX -= item->uBlock.fRect.fX;
				cookie.fBlockY -= item->uBlock.fRect.fY;
				block_nest--;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					cookie.fBlockX -= style_ex->fRelX;
					cookie.fBlockY -= style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				r = item->uBlock.fRect;
				TRect_Offset(&r, cookie.fBlockX, cookie.fBlockY);
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					TRect_Offset(&r, style_ex->fRelX, style_ex->fRelY);
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				if (item->uBlock.fInfoEx){
					block_info_ex = TPageEditor_LocateItem(self, item->uBlock.fInfoEx);
					TRect_InsetEdges(&r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
						-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
					TPageEditor_UnlocateItem(self, item->uBlock.fInfoEx);
				}
				if (TRect_IsPointIn(&r, in_x, in_y)){
					out_info->fItemType = SLIM_EDITOR_TYPEID_BLOCK;
					out_info->fBlock = pix;
					goto found;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (dir == SLIM_DOWN){
				cookie.fParaX = cookie.fBlockX + item->uParagraph.fRect.fX;
				cookie.fParaY = cookie.fBlockY + item->uParagraph.fRect.fY;
				cookie.fParagraphPix = pix;
				cookie.fParagraph = &item->uParagraph;
				TPageEditor_FindCaretParagraphAtXY(self, &cookie, in_x, in_y, out_info);
				if (out_info->fParagraph){
					out_info->fBlock = TEditorItem_ParentItem(item);
					goto found;
				}
				TTreeTraverse_SkipDescendants(&trav);
			}
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			if (dir == SLIM_DOWN){
				cookie.fBlockX += item->uTable.fRect.fX;
				cookie.fBlockY += item->uTable.fRect.fY;
			}else{
				cookie.fBlockX -= item->uTable.fRect.fX;
				cookie.fBlockY -= item->uTable.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (dir == SLIM_DOWN){
				cookie.fBlockX += item->uTCell.fRect.fX;
				cookie.fBlockY += item->uTCell.fRect.fY;
			}else{
				cookie.fBlockX -= item->uTCell.fRect.fX;
				cookie.fBlockY -= item->uTCell.fRect.fY;
#if 0
				if (!(item->uTCell.fCellFlag & SLIM_TCELL_FLAG_FORMATTED)) {
					TPageEditor_TraverseSkipTCells(self, &trav, pix, &cookie.fBlockX, &cookie.fBlockY);
				}
#endif
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN){
				cookie.fBlockX += item->uTCaption.fRect.fX;
				cookie.fBlockY += item->uTCaption.fRect.fY;
			}else{
				cookie.fBlockX -= item->uTCaption.fRect.fX;
				cookie.fBlockY -= item->uTCaption.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_MARQUEE:
		case SLIM_EDITOR_TYPEID_SCROLL:
			if (dir == SLIM_DOWN) {
				cookie.fBlockX -= item->uScroll.fScrollRect.fX;
				cookie.fBlockY -= item->uScroll.fScrollRect.fY;
			} else {
				cookie.fBlockX += item->uScroll.fScrollRect.fX;
				cookie.fBlockY += item->uScroll.fScrollRect.fY;
			}
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	if (is_root) {
		out_info->fItemType = SLIM_EDITOR_TYPEID_BLOCK;
		out_info->fBlock = root_block_pix;
	}
	return;
found:
	TPageEditor_UnlocateItem(self, pix);
}

static void
TPageEditor_FindCaretContextAtXY(TPageEditor *self, slim_pix in_ctx_pix, slim_int in_x, slim_int in_y,
	TFindCaretInfo *out_info)
{
	slim_pix ctx_pix, floatbase_pix;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatMark *floatmark;
	slim_int br;
	slim_bool skip = slim_false;

	ctx = TPageEditor_LocateItem(self, in_ctx_pix);
	switch (ctx->fType->fID) {
	case SLIM_EDITOR_TYPEID_CONTEXT:
		floatbase_pix = ((TEditorItem_Context *)ctx)->fFloatBase;
		break;
	case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
		floatbase_pix = ((TEditorItem_FloatContext *)ctx)->fFloatBase;
		break;
	default:
		TPageEditor_UnlocateItem(self, in_ctx_pix);
		return;
	}
	SLIM_ASSERT(floatbase_pix != slim_pix_nil);
	if (floatbase_pix == slim_pix_nil) {
		TPageEditor_UnlocateItem(self, in_ctx_pix);
		return;
	}
	if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATCONTEXT) {
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		if (SLIM_EDITOR_FLOATBASE_ISFLOATING(floatbase)) {
			/* skip drawing unaligned float and descendants */
			floatmark = TPageEditor_LocateItem(self, floatbase->fMark);
			skip = !(floatmark->fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED);
			TPageEditor_UnlocateItem(self, floatbase->fMark);
		}
		TPageEditor_UnlocateItem(self, floatbase_pix);
	}
	TPageEditor_UnlocateItem(self, in_ctx_pix);
	if (skip)
		return;

	ctx_pix = TPageEditor_LastChild(self, in_ctx_pix);
	br = 0;
	while (ctx_pix){
		ctx = TPageEditor_LocateItem(self, ctx_pix);
		if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE){
			br = 1;
		}else if (ctx->fZOrder < 0 && ctx->fType->fID != SLIM_EDITOR_TYPEID_BLOCKCONTEXT){
			br = 2;
		}
		TPageEditor_UnlocateItem(self, ctx_pix);
		if (br){
			if (br == 1)
				ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
			break;
		}
		TPageEditor_FindCaretContextAtXY(self, ctx_pix, in_x, in_y, out_info);
		if (out_info->fBlock)
			return;
		ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
	}
	TPageEditor_FindCaretFloatBaseAtXY(self, floatbase_pix, in_x, in_y, out_info);
	if (out_info->fBlock)
		return;
	while (ctx_pix){
		TPageEditor_FindCaretContextAtXY(self, ctx_pix, in_x, in_y, out_info);
		if (out_info->fBlock)
			return;
		ctx_pix = TPageEditor_PrevItem(self, ctx_pix);
	}
}

static void
TPageEditor_MakeCaretPosForLine(TPageEditor *self, slim_pix in_line_pix, slim_bool in_head, TEditorCaretPos *out_pos)
{
	TEditorItem_Line *line;
	TEditorItem *item;
	slim_pix pix, found_pix;
	slim_int offset;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_line_pix) == SLIM_EDITOR_TYPEID_LINE);
	SLIM_INT_UNINITIALIZE(offset);

	found_pix = slim_pix_nil;
	line = TPageEditor_LocateItem(self, in_line_pix);
	if (in_head){
		pix = line->fStartItem;
		while (pix){
			item = TPageEditor_LocateItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
				found_pix = TEditorItem_ParentItem(item);
				offset = item->uTextFragment.fText.off;
				break;
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				found_pix = TEditorItem_ParentItem(item);
				offset = item->uTextFragment_Editor.fOutlineText.off;
				break;
			case SLIM_EDITOR_TYPEID_IMAGE:
			case SLIM_EDITOR_TYPEID_CANVAS:
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
			case SLIM_EDITOR_TYPEID_LINEBREAK:
				found_pix = pix;
				offset = 0;
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (found_pix != slim_pix_nil || pix == line->fEndItem)
				break;
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	}else{
		/* Ugh!: should write TPageEditor_ParagraphPrevItem() */
		pix = line->fStartItem;
		while (pix){
			item = TPageEditor_LocateItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
				found_pix = TEditorItem_ParentItem(item);
				offset = item->uTextFragment.fText.off + item->uTextFragment.fText.len;
				break;
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				found_pix = TEditorItem_ParentItem(item);
				offset = item->uTextFragment_Editor.fOutlineText.off + item->uTextFragment_Editor.fOutlineText.len;
				break;
			case SLIM_EDITOR_TYPEID_IMAGE:
			case SLIM_EDITOR_TYPEID_CANVAS:
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
			case SLIM_EDITOR_TYPEID_LINEBREAK:
				found_pix = pix;
				offset = 0;
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (pix == line->fEndItem)
				break;
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	}
	TPageEditor_UnlocateItem(self, in_line_pix);
	if (found_pix != slim_pix_nil) {
		out_pos->fPix = found_pix;
		out_pos->fOffset = offset;
	} else {
		SLIM_DP(("no item in line"));
	}
}

/* Return the offset position counting from the 1st character of 1st line's left most character.
   For example, offset 3 means the 3rd character. */
slim_int
TPageEditor_GetTextFragmentOffsetAtX(TPageEditor *self, slim_pix in_inline_pix, slim_int in_x, TEditorItem_TextFragmentBase *in_text_fragment, slim_int in_text_fragment_rect_x)
{
	slim_int offset, len, charset, n, w, ww;
	slim_pix page_font_pix;
	slim_char *s, *ends;
	TPageOutline *outline;
	TPageDepot *depot;
	TPageFont *page_font;
	TEditorStyle_InlineEx *style_ex;
	TI18NCharLenInfo chlen_info;
	slim_bool is_contstr_editor;

	outline = TPageEditor_PageOutline(self);
	offset = -1;
	is_contstr_editor = (in_text_fragment->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
	if (is_contstr_editor) {
		s = TPageEditor_LockContentString(self, in_text_fragment->fText.off);
	} else {
		s = TPageOutline_LockContentString(outline, in_text_fragment->fText.off);
	}
	ends = s + in_text_fragment->fText.len;
	charset = TPageOutline_ContentStringCharSet(outline);
	len = 0;
	w = in_text_fragment_rect_x;
	depot = TPageEditor_PageDepot(self);
	style_ex = TPageEditor_LocateInlineStyleEx(self, in_inline_pix);
	page_font_pix = style_ex->fPageFont;
	TPageEditor_UnlocateInlineStyleEx(self, in_inline_pix);
	if (page_font_pix == slim_pix_nil) {
		page_font_pix = TPageDepot_DefaultPageFont(depot);
	}
	page_font = TPageDepot_LockItem(depot, page_font_pix);
	TI18NCharLenInfo_Init(&chlen_info, charset);
	while (s < ends) {
		n = slim_i18n_fastcharlen(s, ends - s, &chlen_info);
		if (n == 0) {
			break; /* Ugh! */
		}
		n = SLIM_ABS(n);
		ww = TPageDepot_GetCharsWidth(depot, page_font, s, n, charset, &chlen_info);
		s += n;
		len += n;
		if (w <= in_x && in_x < w + ww) {
			offset = in_text_fragment->fText.off + len;
			if (in_x < w + ww / 2) {
				offset -= n;
			}
			break;
		}
		w += ww;
	}
	TPageDepot_UnlockItem(depot, page_font_pix);
	if (is_contstr_editor) {
		TPageEditor_UnlockContentString(self);
	} else {
		TPageOutline_UnlockContentString(outline);
	}
	return offset;
}

void
TPageEditor_FindCaretAtXY(TPageEditor *self, slim_int in_x, slim_int in_y, TEditorCaretPos *out_pos)
{
	TFindCaretInfo info;
	slim_int caret;
	TEditorItem *item;
	TEditorItem_TextFragmentBase *text_frag;
	TPageOutline *outline;

	TEditorCaretPos_Initialize(out_pos);
	if (self->fContextRoot == slim_pix_nil || self->fElementRoot == slim_pix_nil) {
		return;
	}
	outline = TPageEditor_PageOutline(self);
	if (!outline) {
		return;
	}

	slim_memset(&info, 0, sizeof(info));
	info.fItemType = SLIM_EDITOR_TYPEID_NONE;
	switch (TPageEditor_ItemTypeID(self, self->fContextRoot)) {
	case SLIM_EDITOR_TYPEID_CONTEXT:
		TPageEditor_FindCaretContextAtXY(self, self->fContextRoot, in_x, in_y, &info);
		if (info.fItemType == SLIM_EDITOR_TYPEID_LINE) {
			TPageEditor_FindCaretLineAtX(self, info.fLine, info.fLineOffsetX, in_x, &info);
		}
		break;
	}
	switch (info.fItemType) {
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		text_frag = TPageEditor_LockItem(self, info.fParagraphItem);
		caret = TPageEditor_GetTextFragmentOffsetAtX(self, info.fInline, in_x, text_frag, info.fItemRect.fX);
		if (text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
			caret = TPageEditor_CalcTextFragOutlineOffset(self, info.fParagraphItem, caret);
		}
		TPageEditor_UnlockItem(self, info.fParagraphItem);
		if (caret != -1) {
			out_pos->fPix = TPageEditor_ParentItem(self, info.fParagraphItem);
			out_pos->fOffset = caret;
		}
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		out_pos->fPix = info.fParagraphItem;
		out_pos->fOffset = 0;
		break;
	}
	if (!TEditorCaretPos_IsValid(out_pos) && info.fLineInYRange) {
		TPageEditor_MakeCaretPosForLine(self, info.fLineInYRange, in_x < info.fLineInYRangeRect.fX, out_pos);
	}
	if (!TEditorCaretPos_IsValid(out_pos) && (info.fItemType == SLIM_EDITOR_TYPEID_BLOCK ||
		info.fItemType == SLIM_EDITOR_TYPEID_PARAGRAPH)) {
		if (info.fSkipPix == slim_pix_nil) {
			out_pos->fPix = info.fBlock;
			out_pos->fOffset = 0;
		} else {
			item = TPageEditor_LocateItem(self, info.fSkipPix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
				out_pos->fPix = TPageEditor_ParentItem(self, info.fSkipPix);
				out_pos->fOffset = item->uTextFragment.fText.off + item->uTextFragment.fText.len;
				break;
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				out_pos->fPix = TPageEditor_ParentItem(self, info.fSkipPix);
				out_pos->fOffset = item->uTextFragment_Editor.fOutlineText.off + item->uTextFragment_Editor.fOutlineText.len;
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				out_pos->fPix = info.fSkipPix;
				out_pos->fOffset = 1;
				break;
			case SLIM_EDITOR_TYPEID_LINE:
				TPageEditor_MakeCaretPosForLine(self, info.fSkipPix, slim_false, out_pos);
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
			TPageEditor_UnlocateItem(self, info.fSkipPix);
		}
	}

	return;
}
