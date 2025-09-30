/*
	wave_compo_tab.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */
#define	TABCOMPO_TMARGIN 0
#define	TABCOMPO_BMARGIN 0
#define	TABCOMPO_LMARGIN 2
#define	TABCOMPO_RMARGIN 2
#define	TABCOMPO_TAB_TMARGIN 3
#define	TABCOMPO_TAB_BMARGIN 2
#define	TABCOMPO_TAB_LMARGIN 2
#define	TABCOMPO_TAB_RMARGIN 2
#define	TABCOMPO_TAB_IMARGIN 1
#define	TABCOMPO_TABCHILD_TMARGIN	1
#define	TABCOMPO_TABCHILD_BMARGIN	1
#define	TABCOMPO_TABCHILD_LMARGIN	1
#define	TABCOMPO_TABCHILD_RMARGIN	1

/* type */
typedef TOpaqueList TTabChildrenList;

struct TTabCompoAuxData_ {
	TTabCompoStyle *fStyle;
	TTabChildrenList fChildren;
	slim_int fFlag;

	slim_int fTabChild_Active;
	slim_int fMouseDownChild;
	TRect fMouseDownRect;
};
typedef struct TTabCompoAuxData_ TTabCompoAuxData;

struct TTabCompoContext_ {
	TWndClassHandle fTabCompoClassHandle;
	TWndClass fTabCompoClass;
	TTabCompoStyle fTabCompoClassStyle;
	TWndClassHandle fTabChildCompoClassHandle;
	TWndClass fTabChildCompoClass;
};
typedef struct TTabCompoContext_ TTabCompoContext;


/* variable */

/* function */
#define TTabCompo_LockAuxData(self, ctx)		((TTabCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fTabCompoClass)))
#define TTabCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TTabCompo_LocateAuxData(self, ctx)	((TTabCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fTabCompoClass)))
#define TTabCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

#define TTabChildrenList_Initialize(l) 				TOpaqueList_Initialize((l))
#define TTabChildrenList_Finalize(l)				TOpaqueList_Finalize((l))
#define TTabChildrenList_First(l)					TOpaqueList_First((l))
#define TTabChildrenList_Next(l, pix)				TOpaqueList_Next((l), (pix))
#define TTabChildrenList_Prev(l, pix)				TOpaqueList_Prev((l), (pix))
#define TTabChildrenList_GetItem(l, pix)			((TWnd)TOpaqueList_GetItem((l), (pix)))
#define TTabChildrenList_SetItem(l, pix, wt)		TOpaqueList_SetItem((l), (pix), (wt))
#define TTabChildrenList_Remove(l, pix)				TOpaqueList_Remove((l), (pix))
#define TTabChildrenList_Append(l, wt)				TOpaqueList_Append((l), (wt))
#define TTabChildrenList_Prepend(l, wt)				TOpaqueList_Prepend((l), (wt))
#define TTabChildrenList_InsertBefore(l, pix, wt)	TOpaqueList_InsertBefore((l), (pix), (wt))
#define TTabChildrenList_Length(l)					TOpaqueList_Length((l))
#define TTabChildrenList_Nth(l, n)					TOpaqueList_Nth((l), (n))

/* class's event handler function */
static slim_bool
TTabCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandleInitialize);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	pAuxData->fStyle = TWave_TabCompo_ClassStyle(TWnd_Wave(self));
	TTabChildrenList_Initialize(&pAuxData->fChildren);
	pAuxData->fTabChild_Active = -1;
	pAuxData->fFlag = 0;
	TTabCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
}

static slim_bool
TTabCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandleFinalize);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	TTabChildrenList_Finalize(&pAuxData->fChildren);
	TTabCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
}

static slim_bool
TTabCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandleFramePaint);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);

	TWnd_FrameRectX(self, &r, self);
	TGraphics_SetColor(in_g, TTabCompo_LocateAuxData(self, ctx)->fStyle->fTabBackgroundColor);
	TTabCompo_UnlocateAuxData(self, ctx);
	TGraphics_FillRect(in_g, &r);

	return slim_true;

}

static slim_bool
TTabCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TRect r, tab;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandlePaint);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);

	if (TTabCompo_IsTabShowing(self)) { /* calc tab rect */
		TFontMetrics met;

		TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
		TWnd_ContentRect(self, &r);
		TGraphics_SetColor(in_g, pAuxData->fStyle->fFrameColor);
		TGraphics_FillRect(in_g, &r);
		TRect_Offset0(&r);
		TRect_InsetEdgesA(&r, pAuxData->fStyle->fMargin);
		if (pAuxData->fFlag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
			r.fY += r.fHeight - (met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin));
		r.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin);
	} else
		TRect_SetXYWH(&r, 0, 0, 0, 0);
	TRect_SetRect(&tab, &r);

	{ /* frame child */
		TRect frame;

		TWnd_ContentRect(self, &frame);
		TRect_Offset0(&frame);
		TRect_InsetEdgesA(&frame, pAuxData->fStyle->fMargin);
		if (!(pAuxData->fFlag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB))
			frame.fY += r.fHeight;
		frame.fHeight -= r.fHeight;

		TGraphics_SetColor(in_g, pAuxData->fStyle->fFrameColor);
		TGraphics_FillRect(in_g, &frame);
		TRect_Inset(&frame, 1, 1);
		TGraphics_Fill3DRect(in_g, &frame, slim_true, 1);
	}

	{ /* draw */
		slim_int i, width;
		slim_pix pix;
		TRect r2, round, ar;
		TWnd ac;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
		slim_char charset;
#endif

		TRect_SetRect(&in_g->fClipRect, &tab);

		TRect_SetXYWH(&round, 0, 0, 4, 4);
		TGraphics_SetColor(in_g, pAuxData->fStyle->fTabBackgroundColor);
		TGraphics_FillRect(in_g, &r);

		/* draw tabs */
		r.fX += pAuxData->fStyle->fFirstTabOffset;
		pix = TTabChildrenList_First(&pAuxData->fChildren);
		i = 0;
		ac = slim_nil;
#ifdef WAVE_CONFIG_USE_RTL
		bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		charset = TWnd_Charset(self);
#endif
		while (pix != slim_pix_nil) {
			TString caption = TWnd_Title(TTabChildrenList_GetItem(&pAuxData->fChildren, pix));
			slim_char *p;
			slim_int len, tabstat, inc;
			TRect oc;

			if (caption) {
				p = TString_Lock(caption);
				len = TString_Length(caption);
			} else {
				p = SLIM_T(" ");
				len = slim_strlen(p);
			}
#ifdef WAVE_CONFIG_USE_RTL
			slim_bidi_make_display_text(p, len, charset, bidi_flag, &bidi_text);
			if (bidi_text) {
				p = TString_Lock(bidi_text);
				len = slim_strlen(p);
			}
#endif
			width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), p, 0, len);

			TRect_SetRect(&r2, &r);
			r2.fWidth = WAVE_EDGE_WIDTH(pAuxData->fStyle->fTabMargin) + width;
			if (pAuxData->fStyle->fMinTabWidth > 0
				&& r2.fWidth < pAuxData->fStyle->fMinTabWidth)
				r2.fWidth = pAuxData->fStyle->fMinTabWidth;
			if (pAuxData->fStyle->fMaxTabWidth > 0
				&& r2.fWidth > pAuxData->fStyle->fMaxTabWidth)
				r2.fWidth = pAuxData->fStyle->fMaxTabWidth;
			if (pAuxData->fFlag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
				r2.fY -= round.fHeight / 2;
			r2.fHeight += round.fHeight / 2;
			inc = r2.fWidth + pAuxData->fStyle->fTabMargin[4];

			tabstat = 0;
			TRect_SetRect(&in_g->fClipRect, &tab);
			if (pAuxData->fTabChild_Active == i) {
				in_g->fClipRect.fHeight++;
				if (TWave_FocusWnd(TWnd_Wave(self)) == self)
					tabstat = 2;
				else
					tabstat = 1;

				TRect_SetRect(&ar, &r);
				ac = TTabChildrenList_GetItem(&pAuxData->fChildren, pix);
			}
			TGraphics_SetColor(in_g, pAuxData->fStyle->fTabBorderColor);
			TGraphics_FrameRect(in_g, &r2, pAuxData->fStyle->fTabBorder);
			TRect_Inset(&r2, pAuxData->fStyle->fTabBorder, pAuxData->fStyle->fTabBorder);
			TGraphics_SetColor(in_g, pAuxData->fStyle->fTabColor[tabstat]);
			TGraphics_Fill3DRect(in_g, &r2, slim_true, 1);

			TRect_Inset(&r2, -pAuxData->fStyle->fTabBorder, -pAuxData->fStyle->fTabBorder);
			TRect_InsetEdgesA(&r2, pAuxData->fStyle->fTabMargin);
			TGraphics_SetColor(in_g, pAuxData->fStyle->fCaptionColor[tabstat]);
			TGraphics_ClipRect(in_g, &oc);
			TGraphics_SetClipRect(in_g, &r2);
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				r2.fX += r2.fWidth - width;
				r2.fWidth = width;
			}
#endif
			TGraphics_DrawChars(in_g, p, 0, len, r2.fX, r2.fY);
			TGraphics_SetClipRect(in_g, &oc);
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
				bidi_text = slim_nil;
			}
#endif
			if (caption)
				TString_Unlock(caption);

			r.fX += inc;
			pix = TTabChildrenList_Next(&pAuxData->fChildren, pix);
			if (pAuxData->fTabChild_Active == i)
				in_g->fClipRect.fHeight--;
			i++;
		}

		if (pAuxData->fStyle->fTabMargin[SLIM_EDGES] < 0 && ac != slim_nil) {
			slim_int tabstat, len;
			slim_char *p;
			TString caption = TWnd_Title(ac);

			if (caption) {
				p = TString_Lock(caption);
				len = TString_Length(caption);
			} else {
				p = SLIM_T(" ");
				len = slim_strlen(p);
			}
#ifdef WAVE_CONFIG_USE_RTL
			slim_bidi_make_display_text(p, len, charset, bidi_flag, &bidi_text);
			if (bidi_text) {
				p = TString_Lock(bidi_text);
				len = slim_strlen(p);
			}
#endif
			width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), p, 0, len);
			TRect_SetRect(&in_g->fClipRect, &ar);
			if (TWave_FocusWnd(TWnd_Wave(self)) == self)
				tabstat = 2;
			else
				tabstat = 1;

			TRect_SetRect(&r2, &ar);
			r2.fWidth = WAVE_EDGE_WIDTH(pAuxData->fStyle->fTabMargin) + width;
			if (pAuxData->fStyle->fMinTabWidth > 0
				&& r2.fWidth < pAuxData->fStyle->fMinTabWidth)
				r2.fWidth = pAuxData->fStyle->fMinTabWidth;
			if (pAuxData->fStyle->fMaxTabWidth > 0
				&& r2.fWidth > pAuxData->fStyle->fMaxTabWidth)
				r2.fWidth = pAuxData->fStyle->fMaxTabWidth;
			r2.fHeight += round.fHeight / 2;
			if (pAuxData->fFlag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
				r2.fY -= round.fHeight / 2;
			TGraphics_SetColor(in_g, pAuxData->fStyle->fTabBorderColor);
			TGraphics_FrameRect(in_g, &r2, pAuxData->fStyle->fTabBorder);
			TRect_Inset(&r2, pAuxData->fStyle->fTabBorder, pAuxData->fStyle->fTabBorder);
			TGraphics_SetColor(in_g, pAuxData->fStyle->fTabColor[tabstat]);
			TGraphics_Fill3DRect(in_g, &r2, slim_true, 1);

			TRect_SetRect(&r2, &ar);
			r2.fX += pAuxData->fStyle->fTabMargin[SLIM_EDGE_LEFT];
			r2.fY += pAuxData->fStyle->fTabMargin[SLIM_EDGE_TOP];
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				r2.fX += r2.fWidth - width - pAuxData->fStyle->fTabMargin[SLIM_EDGE_RIGHT];
			}
#endif
			TGraphics_SetColor(in_g, pAuxData->fStyle->fCaptionColor[tabstat]);
			TGraphics_DrawChars(in_g, p, 0, len, r2.fX, r2.fY);
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
				bidi_text = slim_nil;
			}
#endif
			if (caption)
				TString_Unlock(caption);
		}
	}

	TTabCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTabCompo_HandleLayout(TWnd self, slim_int in_flag, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TRect r, tabRect;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandleLayout);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	pAuxData->fFlag = in_flag;

	if (TTabCompo_IsTabShowing(self)) {
		TGraphics g;
		TFontMetrics met;

		TWnd_CreateTemporaryGraphics(self, &g);
		TGraphics_FontMetrics(&g, TGraphics_Font(&g), &met);
		TWnd_ContentRect(self, &r);
		TRect_Offset0(&r);
		TRect_InsetEdgesA(&r, pAuxData->fStyle->fMargin);
		TRect_SetRect(&tabRect, &r);
		tabRect.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin);
		r.fHeight -= met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin);
		if (!(in_flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB))
			r.fY += met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin);
		else
			tabRect.fY += r.fHeight;
		tabRect.fHeight += pAuxData->fStyle->fTabChildMargin[SLIM_EDGE_TOP];
		tabRect.fX += pAuxData->fStyle->fFirstTabOffset;

	} else {
		TWnd_ContentRect(self, &r);
		TRect_Offset0(&r);
		TRect_SetXYWH(&tabRect, 0, 0, 0, 0);
	}
	TRect_SetRect((TRect *)in_event->fKeyChar, &tabRect);

	TRect_InsetEdgesA(&r, pAuxData->fStyle->fTabChildMargin);

	{ /* reshape all children */
		slim_pix pix;

		pix = TTabChildrenList_First(&pAuxData->fChildren);
		while (pix != slim_pix_nil) {
			TWnd_Reshape(TTabChildrenList_GetItem(&pAuxData->fChildren, pix), &r);
			pix = TTabChildrenList_Next(&pAuxData->fChildren, pix);
		}
	}

	TTabCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTabCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TRect r;
	TGraphics g;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_HandleMouseDown);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&g, 0, sizeof(TGraphics));
#endif

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);

	if (TTabCompo_IsTabShowing(self)) { /* calc tab rect */
		TFontMetrics met;

		TWnd_CreateTemporaryGraphics(self, &g);
		TGraphics_FontMetrics(&g, TGraphics_Font(&g), &met);
		TWnd_ContentRect(self, &r);
		TRect_Offset0(&r);
		TRect_InsetEdgesA(&r, pAuxData->fStyle->fMargin);
		if (pAuxData->fFlag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
			r.fY += r.fHeight - (met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin));
		r.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(pAuxData->fStyle->fTabMargin);
	} else
		TRect_SetXYWH(&r, 0, 0, 0, 0);

	/* in tab rect? */
	if (r.fX > in_x || r.fY > in_y || r.fX + r.fWidth < in_x || r.fY + r.fHeight < in_y) {
		TTabCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	{ /* check each tab */
		slim_int i, max, width;
		slim_pix pix;
		TRect r2, round;

		TRect_SetXYWH(&round, 0, 0, 4, 4);
		max = TTabChildrenList_Length(&pAuxData->fChildren);

		r.fX += pAuxData->fStyle->fFirstTabOffset;
		pix = TTabChildrenList_First(&pAuxData->fChildren);
		for (i = 0; i < max && pix != slim_pix_nil; i++) {
			TString caption = TWnd_Title(TTabChildrenList_GetItem(&pAuxData->fChildren, pix));
			slim_char *p;
			slim_int len;

			if (caption) {
				len = TString_Length(caption);
				p = TString_Lock(caption);
				width = TGraphics_CharsWidth(&g, TGraphics_Font(&g), p, 0, len);
				TString_Unlock(caption);
			} else {
				p = SLIM_T(" ");
				len = slim_strlen(p);
				width = TGraphics_CharsWidth(&g, TGraphics_Font(&g), p, 0, len);
			}

			TRect_SetRect(&r2, &r);
			r2.fWidth = pAuxData->fStyle->fTabMargin[SLIM_EDGE_LEFT] + width + pAuxData->fStyle->fTabMargin[SLIM_EDGE_RIGHT];
			if (pAuxData->fStyle->fMinTabWidth > 0
				&& r2.fWidth < pAuxData->fStyle->fMinTabWidth)
				r2.fWidth = pAuxData->fStyle->fMinTabWidth;
			if (pAuxData->fStyle->fMaxTabWidth > 0
				&& r2.fWidth > pAuxData->fStyle->fMaxTabWidth)
				r2.fWidth = pAuxData->fStyle->fMaxTabWidth;
			r2.fHeight += round.fHeight / 2;

			if (r2.fX <= in_x && r2.fX + r2.fWidth >= in_x
				&& r2.fY <= in_y && r2.fY + r2.fHeight >= in_y) {
				/* Hit tab rect */
				TWnd_SetCapture(self);
				TRect_SetRect(&pAuxData->fMouseDownRect, &r2);
				pAuxData->fMouseDownChild = i;
				break;
			}

			/* MouseDown at magin? */
			if (r2.fX > in_x)
				break;

			r.fX += r2.fWidth + pAuxData->fStyle->fTabMargin[4];
			pix = TTabChildrenList_Next(&pAuxData->fChildren, pix);
		}
	}

	TTabCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTabCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TTabCompoAuxData *pAuxData;
	TRect r;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_HandleMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	if (TWave_CaptureWnd(TWnd_Wave(self)) != self)
		return slim_false;

	TWave_ReleaseCapture(TWnd_Wave(self));
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	TRect_SetRect(&r, &pAuxData->fMouseDownRect);
	if (r.fX <= in_x && r.fX + r.fWidth >= in_x
		&& r.fY <= in_y && r.fY + r.fHeight >= in_y) {
		/* Hit tab rect */
		TTabCompo_TabChild_ActivateNth(self, pAuxData->fMouseDownChild);
	}

	TTabCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTabCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	slim_int newActivePage;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_HandleKeyPress);
	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	if (in_modifier & (SLIM_SHIFT_MASK | SLIM_CTRL_MASK | SLIM_META_MASK | SLIM_ALT_MASK))
		return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
	switch (in_keycode) {
	case SLIM_VK_HOME:
		TTabCompo_TabChild_ActivateNth(self, 0);
		return slim_true;

	case SLIM_VK_END:
		TTabCompo_TabChild_ActivateNth(self, -1);
		return slim_true;

	case SLIM_VK_RIGHT:
		newActivePage = TTabCompo_TabChild_Active(self, slim_nil) + 1;
		if (newActivePage >= TTabCompo_TabChildren(self))
			newActivePage = 0;
		TTabCompo_TabChild_ActivateNth(self, newActivePage);
		return slim_true;
	case SLIM_VK_LEFT:
		newActivePage = TTabCompo_TabChild_Active(self, slim_nil) - 1;
		if (newActivePage < 0)
			newActivePage = TTabCompo_TabChildren(self) - 1;
		TTabCompo_TabChild_ActivateNth(self, newActivePage);
		return slim_true;
	case SLIM_VK_DOWN:
		{
			TWnd child;
			TTabCompo_TabChild_Active(self, &child);
			TWnd_SetFocus(child);
		}
		return slim_true;
	default:
		break;
	}
	return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
}

static slim_bool
TTabChildCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_HandleInitialize);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
}

static slim_bool
TTabChildCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	slim_int newActivePage;

	SLIM_ENTER(TTabChildCompo_HandleKeyPress);
	switch (in_keycode) {
	case SLIM_VK_TAB:
		if (in_modifier & SLIM_CTRL_MASK) {
			self = TWnd_Parent(self);
			newActivePage = TTabCompo_TabChild_Active(self, slim_nil) + 1;
			if (newActivePage >= TTabCompo_TabChildren(self))
				newActivePage = 0;
			TTabCompo_TabChild_ActivateNth(self, newActivePage);
			return slim_true;
		}
	}
	return slim_false;
}

static slim_bool
TTabCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	TWave *wave;

	SLIM_ENTER(TTabCompo_HandleLostFocus);
	
	wave = TWnd_Wave(self);
	if (TWave_CaptureWnd(wave) == self){
		TWave_ReleaseCapture(wave);
	}

	/* Invalidate tab */
	if (in_event->fTarget == self)
		TTabCompo_Layout(self, TTabCompo_LayoutFlag(self));

	return slim_true;
}

static slim_bool
TTabCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TTabCompo_HandleGotFocus);

	/* Invalidate tab */
	if (in_event->fTarget == self)
		TTabCompo_Layout(self, TTabCompo_LayoutFlag(self));

	return slim_true;
}

static slim_bool
TTabChildCompo_HandlePageActivate(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTabChildCompo_HandlePageActivate);
	/* nop */
	return slim_true;
}

static slim_bool
TTabChildCompo_HandlePageDeactivate(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTabChildCompo_HandlePageDeactivate);
	/* nop */
	return slim_true;
}

static slim_bool
TTabChildCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TTabCompoStyle *style;
	SLIM_ENTER(TTabChildCompo_HandlePaint);


	TWnd_ContentRect(self, &r);
	style = TTabCompo_Style(TWnd_Parent(self));
	TGraphics_SetColor(in_g, style->fFrameColor);
	TGraphics_FillRect(in_g, &r);

	return slim_true;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TTabCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	slim_int n;
	TTabCompoAuxData *auxdata;
	TTabCompoContext *ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);

	SLIM_ENTER(TTabCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TTabCompo_HandleUpdateGuidance : %08x", self)); */

	auxdata = TTabCompo_LocateAuxData(self, ctx);
	n = TTabChildrenList_Length(&auxdata->fChildren);
	TTabCompo_UnlocateAuxData(self, ctx);

	/* If someone already set guidance information, preserve this */
	if (n > 0) {
		inout_event->fKeyCode |= (SLIM_GUIDANCE_LEFT | SLIM_GUIDANCE_DOWN | SLIM_GUIDANCE_RIGHT);
		inout_event->fKeyChar |= (SLIM_GUIDANCE_LEFT | SLIM_GUIDANCE_DOWN | SLIM_GUIDANCE_RIGHT);
		inout_event->fModifiers = WAVE_COMPO_TYPE_TAB;
		inout_event->fArg = self;
	}
	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TTabCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TTabCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TTabCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTabCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TTabCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TTabCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TTabCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TTabCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TTabCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TTabCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, TABCOMPO_EVENT_LAYOUT, in_event, TTabCompo_HandleLayout);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TTabCompo_HandleUpdateGuidance);
#endif
	default:
		ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
		return WAVE_BASE_WBP(self, &ctx->fTabCompoClass, in_event);
	}
}

static slim_bool
TTabChildCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TTabChildCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TTabChildCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTabChildCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, TABCOMPO_EVENT_PAGE_ACTIVATE, in_event, TTabChildCompo_HandlePageActivate);
	WAVE_HANDLE_EVENT(self, TABCOMPO_EVENT_PAGE_DEACTIVATE, in_event, TTabChildCompo_HandlePageDeactivate);
	default:
		ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
		return WAVE_BASE_WBP(self, &ctx->fTabChildCompoClass, in_event);
	}
}

slim_bool
TTabCompo_IsTabShowing(TWnd self)
{
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;
	slim_bool ret;

	SLIM_ENTER(TTabCompo_IsTabShowing);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	if (!(pAuxData->fFlag & WAVE_TABCOMPO_FLAG_AUTOHIDE_TAB)
		|| TTabChildrenList_Length(&pAuxData->fChildren) > 1) {
		ret = slim_true;
	} else {
		ret = slim_false;
	}

	TTabCompo_UnlockAuxData(self, ctx);

	return ret;
}

/* API */

TWndClass *
TWave_TabCompo_RegisterClass(TWave *in_wave)
{
	TTabCompoStyle *compostyle;
	TTabCompoContext *ctx;
	SLIM_ENTER(TWave_TabCompo_RegisterClass);

	ctx = (TTabCompoContext *)slim_memory_alloc(sizeof(TTabCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TAB, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fTabCompoClassStyle;
	compostyle->fFrameColor = SLIM_COLOR_BLACK;
	compostyle->fTabBackgroundColor = SLIM_COLOR_LIGHTGRAY;
	compostyle->fTabColor[0] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fTabColor[1] = SLIM_COLOR_ORANGE;
	compostyle->fTabColor[2] = SLIM_COLOR_ORANGE;
	compostyle->fCaptionColor[0] = SLIM_COLOR_BLACK;
	compostyle->fCaptionColor[1] = SLIM_COLOR_BLACK;
	compostyle->fCaptionColor[2] = SLIM_COLOR_BLACK;
	compostyle->fTabBorderColor = SLIM_COLOR_BLACK;

	compostyle->fMargin[SLIM_EDGE_LEFT] = TABCOMPO_LMARGIN;
	compostyle->fMargin[SLIM_EDGE_TOP] = TABCOMPO_TMARGIN;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = TABCOMPO_RMARGIN;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = TABCOMPO_BMARGIN;
	compostyle->fTabMargin[SLIM_EDGE_LEFT] = TABCOMPO_TAB_LMARGIN;
	compostyle->fTabMargin[SLIM_EDGE_TOP] = TABCOMPO_TAB_TMARGIN;
	compostyle->fTabMargin[SLIM_EDGE_RIGHT] = TABCOMPO_TAB_RMARGIN;
	compostyle->fTabMargin[SLIM_EDGE_BOTTOM] = TABCOMPO_TAB_BMARGIN;
	compostyle->fTabMargin[4] = TABCOMPO_TAB_IMARGIN;
	compostyle->fTabChildMargin[SLIM_EDGE_LEFT] = TABCOMPO_TABCHILD_LMARGIN;
	compostyle->fTabChildMargin[SLIM_EDGE_TOP] = TABCOMPO_TABCHILD_TMARGIN;
	compostyle->fTabChildMargin[SLIM_EDGE_RIGHT] = TABCOMPO_TABCHILD_RMARGIN;
	compostyle->fTabChildMargin[SLIM_EDGE_BOTTOM] = TABCOMPO_TABCHILD_BMARGIN;
	compostyle->fTabBorder = 1;

	compostyle->fFirstTabOffset = 0;
	compostyle->fMinTabWidth = -1;
	compostyle->fMaxTabWidth = -1;

	ctx->fTabCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fTabCompoClass, -1,
									sizeof(TTabCompoAuxData), TTabCompo_WndBehaviorProc);
	ctx->fTabCompoClass.fClassStyle = (slim_opaque)compostyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fTabCompoClassHandle, SLIM_T("TabCompo"));
	ctx->fTabChildCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fTabChildCompoClass, -1,
										0, TTabChildCompo_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, ctx->fTabChildCompoClassHandle, SLIM_T("TabCompoChild"));
	return &ctx->fTabCompoClass;
}

void
TWave_TabCompo_UnregisterClass(TWave *in_wave)
{
	TTabCompoContext *ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TAB, slim_nil);
}

TTabCompoStyle *
TWave_TabCompo_ClassStyle(TWave *in_wave)
{
	TTabCompoContext *ctx;
	SLIM_ENTER(TWave_TabCompo_ClassStyle);

	ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	return (TTabCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fTabCompoClassHandle);
}

TTabCompoStyle *
TWave_TabCompo_ClassDefaultStyle(TWave *in_wave)
{
	TTabCompoContext *ctx;
	SLIM_ENTER(TWave_TabCompo_ClassDefaultStyle);

	ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	return (TTabCompoStyle *)&ctx->fTabCompoClassStyle;
}

TWnd
TWave_TabCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	SLIM_ENTER(TWave_TabCompo_New);
	return TWave_TabCompo_NewWithFlag(in_wave, in_parent, in_bounds, 0, 0);
}

TWnd
TWave_TabCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret;
	TTabCompoContext *ctx;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_CLIPSIBLINGS;
	slim_int flag;

	SLIM_ENTER(TWave_TabCompo_NewWithFlag);

	ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fTabCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_TAB);
	return ret;
}

slim_int
TTabCompo_TabChild_NewNth(TWnd self, TWnd *out_wnd, slim_int in_n)
{
	TWnd child;
	TRect r;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;
	slim_int ret;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ENTER(TTabCompo_TabChild_New);

	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil)
		return -1;

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	list = &pAuxData->fChildren;

	/* If there are siblings,  use that bound rectangle for this child window */
	if (TTabChildrenList_Length(list) > 0) {
		TWnd child = TWnd_FirstChild(self);

		if (child)
			TWnd_FrameRectX(child, &r, self);
		else
			TRect_SetXYWH(&r, 0, 0, 1, 1);
	} else
		TRect_SetXYWH(&r, 0, 0, 1, 1);
	ret = -1;
	child = TWave_Wnd_New(TWnd_Wave(self), self, &ctx->fTabChildCompoClass, slim_nil, 0, WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_CLIPSIBLINGS, &r, slim_nil);
	if (child) {
		TWnd_SetForegroundColor(child, TWnd_ForegroundColor(self));
		TWnd_SetBackgroundColor(child, TWnd_BackgroundColor(self));
		if (in_n < 0) {
			ret = TTabChildrenList_Length(list);
			pix = TTabChildrenList_Append(list, child);
		} else {
			pix = TTabChildrenList_InsertBefore(list, TTabChildrenList_Nth(list, in_n), child);
			ret = in_n;
		}
		if (pix == slim_pix_nil){
			TWnd_Delete(child);
			child = slim_nil;
			ret = -1;
		}
	}
	if (out_wnd)
		*out_wnd = child;
	TTabCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTabCompo_TabChild_Replace(TWnd self, slim_int in_index, TWnd in_wnd)
{
	slim_bool ret;
	slim_pix pix;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_New);

	SLIM_ASSERT(self != slim_nil && in_wnd != slim_nil);
	if (self == slim_nil || in_wnd == slim_nil)
		return slim_false;

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);

	ret = slim_false;
	pix = TTabChildrenList_Nth(&pAuxData->fChildren, in_index);
	if (pix) {
		TTabChildrenList_SetItem(&pAuxData->fChildren, pix, in_wnd);
		TWnd_AddChild(self, in_wnd, -1);
		ret = slim_true;
	}
	
	TTabCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTabCompo_TabChild_Delete(TWnd self, TWnd in_child)
{
	TTabCompoAuxData *pAuxData;
	slim_int i;
	slim_pix pix;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_Delete);

	SLIM_ASSERT(self != slim_nil && in_child != slim_nil);
	if (self == slim_nil || in_child == slim_nil)
		return slim_false;

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	pix = TTabChildrenList_First(&pAuxData->fChildren);
	for (i = 0; pix != slim_pix_nil; i++) {
		if (TTabChildrenList_GetItem(&pAuxData->fChildren, pix) == in_child) {
			if (pAuxData->fTabChild_Active == i) {
				if (i == 0) {
					if (TTabChildrenList_Length(&pAuxData->fChildren) > 0) {
						TTabCompo_TabChild_ActivateNth(self, 1);
						pAuxData->fTabChild_Active = 0;
					} else
						pAuxData->fTabChild_Active = -1;
				} else {
					TTabCompo_TabChild_ActivateNth(self, i - 1);
				}
			} else {
				if (pAuxData->fTabChild_Active > i)
					pAuxData->fTabChild_Active--;
			}
			TTabChildrenList_Remove(&pAuxData->fChildren, pix);
			TWnd_Delete(in_child);
			break;
		}
		pix = TTabChildrenList_Next(&pAuxData->fChildren, pix);
	}
	TTabCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTabCompo_TabChild_DeleteNth(TWnd self, slim_int in_nth)
{
	slim_pix pix;
	slim_bool ret;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_DeleteNth);

	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil)
		return slim_false;
	ret = slim_false;
	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	pix = TTabChildrenList_Nth(&pAuxData->fChildren, in_nth);
	if (pix) {
		TWnd child;
		if (pAuxData->fTabChild_Active == in_nth) {
			if (in_nth == 0) {
				if (TTabChildrenList_Length(&pAuxData->fChildren) > 0) {
					TTabCompo_TabChild_ActivateNth(self, 1);
					pAuxData->fTabChild_Active = 0;
				} else
					pAuxData->fTabChild_Active = -1;
			} else {
				TTabCompo_TabChild_ActivateNth(self, in_nth + 1);
				pAuxData->fTabChild_Active = in_nth;
			}
		}
		child = TTabChildrenList_GetItem(&pAuxData->fChildren, pix);
		TTabChildrenList_Remove(&pAuxData->fChildren, pix);
		TWnd_Delete(child);
		ret = slim_true;
	}
	TTabCompo_UnlockAuxData(self, ctx);

	return ret;
}

TWnd
TTabCompo_TabChild_Nth(TWnd self, slim_int in_nth)
{
	slim_pix pix;
	TWnd ret;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_Nth);

	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil)
		return slim_nil;

	ret = slim_nil;
	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);
	pix = TTabChildrenList_Nth(&pAuxData->fChildren, in_nth);
	if (pix)
		ret = TTabChildrenList_GetItem(&pAuxData->fChildren, pix);
	TTabCompo_UnlockAuxData(self, ctx);

	return ret;
}

TTabCompoStyle *
TTabCompo_Style(TWnd self)
{
	TTabCompoAuxData *auxdata;
	TTabCompoStyle *compostyle;
	TTabCompoContext *ctx;
	SLIM_ENTER(TTabCompo_Style);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	auxdata = TTabCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TTabCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TTabCompoStyle *
TTabCompo_SetStyle(TWnd self, TTabCompoStyle *in_style)
{
	TTabCompoAuxData *auxdata;
	TTabCompoStyle *compostyle;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_SetStyle);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	auxdata = TTabCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TTabCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TWndClassHandle
TWave_TabCompo_ClassHandle(TWave *in_wave)
{
	TTabCompoContext *ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	return ctx->fTabCompoClassHandle;
}

TWndClassHandle
TWave_TabChildCompo_ClassHandle(TWave *in_wave)
{
	TTabCompoContext *ctx = (TTabCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TAB);
	return ctx->fTabChildCompoClassHandle;
}

slim_bool
TTabCompo_Layout(TWnd self, slim_int in_flag)
{
	TEvent e;
	TRect tabRect;

	SLIM_ENTER(TTabCompo_Layout);

	e.fID = TABCOMPO_EVENT_LAYOUT;
	e.fTarget = self;
	e.fArg = (slim_opaque)in_flag;
	e.fKeyChar = (slim_int)&tabRect;

	TWnd_SendEvent(self, &e);

	TWnd_InvalRect(self, &tabRect);

	return slim_true;
}

slim_int
TTabCompo_LayoutFlag(TWnd self)
{
	slim_int ret;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_LayoutFlag);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	ret = TTabCompo_LocateAuxData(self, ctx)->fFlag;
	TTabCompo_UnlocateAuxData(self, ctx);
	return ret;
}

slim_bool
TTabCompo_TabChild_ActivateNth(TWnd self, slim_int in_no)
{
	slim_int nChild, active;
	TWnd newActive, oldActive;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_ActivateNth);

	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil)
		return slim_false;

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LockAuxData(self, ctx);

	/* first,  get new active window */
	nChild = TTabChildrenList_Length(&pAuxData->fChildren);
	if (in_no == -1)
		in_no = nChild - 1;
	if (in_no < 0 || in_no >= nChild) {
		TTabCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}
	newActive = TTabChildrenList_GetItem(&pAuxData->fChildren, TTabChildrenList_Nth(&pAuxData->fChildren, in_no));

	/* next,  get old active window */
	oldActive = slim_nil;
	active = pAuxData->fTabChild_Active;
	if (active != -1)
		oldActive = TTabChildrenList_GetItem(&pAuxData->fChildren, TTabChildrenList_Nth(&pAuxData->fChildren, active));

	/* call deactivate/active event to them */
	if (newActive != oldActive) {
		TEvent e;

		if (oldActive != slim_nil) {
			e.fID = TABCOMPO_EVENT_PAGE_DEACTIVATE;
			e.fTarget = oldActive;
			e.fArg = 0;

			if (!TWnd_SendEvent(oldActive, &e)) {
				/* TabChild didn't agree. */
				TTabCompo_UnlockAuxData(self, ctx);
				return slim_false;
			}
			TWnd_Hide(oldActive);
		}

		pAuxData->fTabChild_Active = in_no;

		/* Call PageActive proc to newActive */
		e.fID = TABCOMPO_EVENT_PAGE_ACTIVATE;
		e.fTarget = newActive;
		e.fArg = 0;

		TWnd_SendEvent(newActive, &e);
		TWnd_Show(newActive);

		/* Invalidate tab */
		{
			TRect r;

			TWnd_ContentRectX(self, &r, self);
			TWnd_InvalRect(self, &r);
		}
	}

	TTabCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_int
TTabCompo_TabChild_Active(TWnd self, TWnd *out_child)
{
	slim_int ret;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChild_Active);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LocateAuxData(self, ctx);
	ret = pAuxData->fTabChild_Active;
	if (TTabChildrenList_Length(&pAuxData->fChildren) == 0)
		ret = -1;
	else {
		if (out_child)
			*out_child = TTabChildrenList_GetItem(&pAuxData->fChildren, TTabChildrenList_Nth(&pAuxData->fChildren, ret));
	}
	TTabCompo_UnlocateAuxData(self, ctx);
	return ret;
}

slim_int
TTabCompo_TabChildren(TWnd self)
{
	slim_int ret;
	TTabCompoAuxData *pAuxData;
	TTabCompoContext *ctx;

	SLIM_ENTER(TTabCompo_TabChildren);

	ctx = (TTabCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TAB);
	pAuxData = TTabCompo_LocateAuxData(self, ctx);
	ret = TTabChildrenList_Length(&pAuxData->fChildren);
	TTabCompo_UnlocateAuxData(self, ctx);
	return ret;
}
