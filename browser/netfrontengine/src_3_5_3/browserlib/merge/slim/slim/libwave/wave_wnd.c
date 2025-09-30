/*
	wave_wnd.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

#define	WAVE_CONFIG_MAX_REGION_COMPLEXITY	16

/* macro */

#define WAVE_BORDERHIT_NOWHERE		0x0000
#define WAVE_BORDERHIT_TOP			0x0001
#define WAVE_BORDERHIT_BOTTOM		0x0002
#define WAVE_BORDERHIT_LEFT			0x0004
#define WAVE_BORDERHIT_RIGHT		0x0008

/* type */

struct TWndScrollRepeatArg_ {
	slim_int fInitial;
	slim_int fType;
	slim_int fHorizontal;
};
typedef struct TWndScrollRepeatArg_ TWndScrollRepeatArg;


static void	TWnd_ScrollEndRepeat(TWnd self);
static void TWnd_ScrollEndKnobDrag(TWnd self);

/* variable */

/* function */

#define WndTree_Initialize(t)		(t = slim_nil, slim_true)
#define WndTree_Finalize(t)			(t = slim_nil)
#define TWnd_PeekWnd(self, member) ((TWnd)slim_handle_peek_handle((self),SLIM_OFFSETOF(iTWnd,member)))
#define TWnd_PeekPtr(self, member) (slim_handle_peek_ptr((self),SLIM_OFFSETOF(iTWnd,member)))
#define TWnd_Delete0(self) (slim_handle_free(self))
#define TWnd_Lock(self) ((iTWnd *)slim_handle_lock(self))
#define TWnd_Unlock(self) (slim_handle_unlock(self))
#define TWnd_Locate(self) ((iTWnd *)slim_handle_locate(self))
#define TWnd_Unlocate(self) (slim_handle_unlocate(self))
#define WndTree_NextSibling(wnd) TWnd_PeekWnd((wnd),fNextSibling)
#define WndTree_PrevSibling(wnd) TWnd_PeekWnd((wnd),fPrevSibling)
#define WndTree_FirstChild(wnd) TWnd_PeekWnd((wnd),fChildren)
#define WndTree_Parent(wnd) TWnd_PeekWnd((wnd),fParent)
#define WndTree_SetRoot(wave, wnd) (wave->fWndTree = wnd)
#define WndTree_Root(wave)	(wave->fWndTree)


static TWnd
Wnd_New0(TWave *in_wave, slim_int auxlen)
{
	TWnd ret;
	iTWnd *iWnd;

	SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
	ret = slim_handle_alloc(SLIM_OFFSETOF(iTWnd, fAuxData) + (auxlen));
	SLIM_FROM_POP();
	if (ret) {
		iWnd = TWnd_Locate(ret);
		iWnd->fParent = slim_nil;
		iWnd->fChildren = slim_nil;
		iWnd->fPrevSibling = slim_nil;
		iWnd->fNextSibling = slim_nil;
		TWnd_Unlocate(ret);
	}
	return ret;
}

static TWnd
WndTree_LastChild(TWnd wnd)
{
	TWnd next, ret = TWnd_Locate(wnd)->fChildren;
	TWnd_Unlocate(wnd);

	if (ret == slim_nil)
		return ret;
	while ((next = WndTree_NextSibling(ret)) != slim_nil)
		ret = next;
	return ret;
}

static TWnd
WndTree_LastSibling(TWnd wnd)
{
	TWnd next, ret = wnd;

	if (ret == slim_nil)
		return ret;
	while ((next = WndTree_NextSibling(ret)) != slim_nil)
		ret = next;
	return ret;
}

static void
WndTree_ChainChildBefore(TWnd parent, TWnd prev, TWnd wnd)
{
	iTWnd *iPrev, *iWnd;

	iPrev = TWnd_Lock(prev);
	iWnd = TWnd_Locate(wnd);
	iWnd->fNextSibling = prev;
	iWnd->fPrevSibling = iPrev->fPrevSibling;
	iWnd->fParent = parent;
	TWnd_Unlocate(wnd);
	if (iPrev->fPrevSibling) {
		TWnd_Locate(iPrev->fPrevSibling)->fNextSibling = wnd;
		TWnd_Unlocate(iPrev->fPrevSibling);
	} else {
		TWnd_Locate(parent)->fChildren = wnd;
		TWnd_Unlocate(parent);
	}
	iPrev->fPrevSibling = wnd;
	TWnd_Unlock(prev);
}

static void
WndTree_ChainChildLast(TWnd parent, TWnd wnd)
{
	iTWnd *iWnd;
	TWnd prev;

	prev = WndTree_LastChild(parent);
	if (prev) {
		TWnd_Locate(prev)->fNextSibling = wnd;
		TWnd_Unlocate(prev);
	} else {
		TWnd_Locate(parent)->fChildren = wnd;
		TWnd_Unlocate(parent);
	}
	iWnd = TWnd_Locate(wnd);
	iWnd->fNextSibling = slim_nil;
	iWnd->fPrevSibling = prev;
	iWnd->fParent = parent;
	TWnd_Unlocate(wnd);
}


static void
WndTree_ChainSiblingLast(TWnd prev, TWnd wnd)
{
	iTWnd *iWnd;

	prev = WndTree_LastSibling(prev);
	if (prev) {
		TWnd_Locate(prev)->fNextSibling = wnd;
		TWnd_Unlocate(prev);

		iWnd = TWnd_Locate(wnd);
		iWnd->fNextSibling = slim_nil;
		iWnd->fPrevSibling = prev;
		iWnd->fParent = WndTree_Parent(prev);
		TWnd_Unlocate(wnd);
	}
}

static void
WndTree_Unchain(TWnd wnd)
{
	iTWnd *iWnd;

	iWnd = TWnd_Lock(wnd);
	if (iWnd->fParent) {
		if (iWnd->fPrevSibling) {
			TWnd_Locate(iWnd->fPrevSibling)->fNextSibling = iWnd->fNextSibling;
			TWnd_Unlocate(iWnd->fPrevSibling);
			if (iWnd->fNextSibling) {
				TWnd_Locate(iWnd->fNextSibling)->fPrevSibling = iWnd->fPrevSibling;
				TWnd_Unlocate(iWnd->fNextSibling);
			}
		} else {
			TWnd_Locate(iWnd->fParent)->fChildren = iWnd->fNextSibling;
			TWnd_Unlocate(iWnd->fParent);
			if (iWnd->fNextSibling) {
				TWnd_Locate(iWnd->fNextSibling)->fPrevSibling = slim_nil;
				TWnd_Unlocate(iWnd->fNextSibling);
			}
		}
	} else {
		TWnd root = slim_nil;
		if (iWnd->fNextSibling) {
			root = iWnd->fNextSibling;
			TWnd_Locate(iWnd->fNextSibling)->fPrevSibling = iWnd->fPrevSibling;
			TWnd_Unlocate(iWnd->fNextSibling);
		}
		if (iWnd->fPrevSibling) {
			root = iWnd->fPrevSibling;
			TWnd_Locate(iWnd->fPrevSibling)->fNextSibling = iWnd->fNextSibling;
			TWnd_Unlocate(iWnd->fPrevSibling);
		}
		WndTree_SetRoot(TWnd_Wave(wnd), root);
	}
	iWnd->fParent = slim_nil;
	iWnd->fNextSibling = slim_nil;
	iWnd->fPrevSibling = slim_nil;
	TWnd_Unlock(wnd);
}

static slim_bool
WndTree_IsChained(TWnd wnd)
{
	iTWnd *iWnd;
	slim_bool ret;

	ret = slim_false;
	iWnd = TWnd_Locate(wnd);
	if (iWnd->fParent || iWnd->fPrevSibling || iWnd->fNextSibling)
		ret = slim_true;
	TWnd_Unlocate(wnd);
	return ret;
}

#if 0
static slim_bool
WndTree_IsChild(TWnd wnd, TWnd parent)
{
	slim_bool ret;

	ret = (TWnd_Locate(wnd)->fParent == parent) ? slim_true : slim_false;
	TWnd_Unlocate(wnd);
	return ret;
}

static slim_bool
WndTree_IsParent(TWnd wnd, TWnd child)
{
	slim_bool ret;

	ret = (TWnd_Locate(child)->fParent == wnd) ? slim_true : slim_false;
	TWnd_Unlocate(child);
	return ret;
}
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef SLIM_CONFIG_DEBUG
static slim_bool
WndTree_IsDescendant(TWnd wnd, TWnd ancestor)
{
	TWnd cur;
	slim_bool ret;

	ret = slim_false;
	cur = wnd;
	while ((cur = WndTree_Parent(cur)) != slim_nil) {
		if (cur == ancestor) {
			ret = slim_true;
			break;
		}
	}
	return ret;
}
#endif
#else
static slim_bool
WndTree_IsDescendant(TWnd wnd, TWnd ancestor)
{
	TWnd cur;
	slim_bool ret;
	
	ret = slim_false;
	cur = wnd;
	while ((cur = WndTree_Parent(cur)) != slim_nil) {
		if (cur == ancestor) {
			ret = slim_true;
			break;
		}
	}
	return ret;
}
#endif

static slim_bool
WndTree_IsAncestor(TWnd wnd, TWnd descendant)
{
	TWnd cur;
	slim_bool ret;

	ret = slim_false;
	cur = descendant;
	while ((cur = WndTree_Parent(cur)) != slim_nil) {
		if (wnd == cur) {
			ret = slim_true;
			break;
		}
	}
	return ret;
}

static slim_bool
WndTree_IsSibling(TWnd wnd, TWnd sibling)
{
	TWnd cur;

	cur = WndTree_Parent(sibling);
	if (cur != slim_nil) {
		sibling = WndTree_FirstChild(cur);
	} else {
		while ((cur = WndTree_PrevSibling(sibling)) != slim_nil)
			sibling = cur;
	}
	while (sibling != slim_nil) {
		if (wnd == sibling)
			return slim_true;
		sibling = WndTree_NextSibling(sibling);
	}
	return slim_false;
}

static TWnd
WndTree_NthChild(TWnd in_wnd, slim_int in_n)
{
	/* returns the TWnd of n-th child. the first child is 0-th. if in_n < 0 then return slim_nil. */

	TWnd child;

	SLIM_ENTER(WndTree_NthChild);

	if (in_n < 0) {
		return slim_nil;
	}
	for (child = WndTree_FirstChild(in_wnd); child != slim_nil && in_n > 0; in_n--) {
		child = WndTree_NextSibling(child);
	}
	return child;
}

TScreen *
TWnd_ScreenX(TWnd self)
{
	return (TScreen *)slim_handle_peek_handle((self),SLIM_OFFSETOF(iTWnd,fScreen));
}

static void 
TWnd_SetScreenChildren(TWnd self, TScreen *in_screen)
{
	TWnd wnd;

	wnd = TWnd_FirstChild(self);
	while (wnd != slim_nil){
		TWnd_SetScreenChildren(wnd, in_screen);
		wnd = TWnd_NextSibling(wnd);
	}
	TWnd_Locate(self)->fScreen = in_screen;
	TWnd_Unlocate(self);
}


void
TWnd_SetScreen(TWnd self, TScreen *in_screen)
{
	slim_bool changed;
	iTWnd *iself;

	changed = slim_false;
	iself = TWnd_Locate(self);
	if (iself->fScreen != in_screen){
		changed = slim_true;
		iself->fScreen = in_screen;
	}
	TWnd_Unlocate(self);

	if (changed){
		TWnd_SetScreenChildren(self, in_screen);
	}
}

static TRegion
TWnd_CalcVisibleRegion(TWnd self, slim_bool in_content)
{
	/* coordinate of visible_rgn is based on desktop. */

	TRegion visible_rgn;
	TWnd wnd, sibling, child, desktop;
	TRect r0, r1;

	SLIM_ENTER(TWnd_CalcVisibleRegion);

	SLIM_ASSERT(TWnd_IsShowing(self));
	visible_rgn = Region_New();
	if (visible_rgn == slim_nil) {
		return slim_nil;
	}

	desktop = TWnd_DesktopWnd(self);
	/* add base rect to visible_rgn */
	if (in_content) {
		TWnd_ContentRectX(self, &r0, desktop);
	} else {
		TWnd_FrameRectX(self, &r0, desktop);
	}
	if (!TRegion_AddRect(visible_rgn, &r0)) {
		goto error_exit;
	}
	/* clip in area of ancestor. */
	/* and subtract area of front self's and ancestor's siblings. (in the case of ClipSiblings) */
	wnd = self;
	while (wnd != desktop) {
		if (wnd == slim_nil) {
			break;
		}
		if ((TWnd_Flag(wnd) & WAVE_WNDFLAG_CLIPSIBLINGS) != 0) {
			for (sibling = WndTree_NextSibling(wnd); sibling != slim_nil; sibling = WndTree_NextSibling(sibling)) {
				if ((TWnd_Flag(sibling) & (WAVE_WNDFLAG_SHOWING | WAVE_WNDFLAG_TRANSPARENT)) == WAVE_WNDFLAG_SHOWING) {
					TWnd_FrameRectX(sibling, &r1, desktop);
					if (TRect_IntersectRect(&r0, &r1, &r1)) { /* for efficiency */
						if (!TRegion_SubRect(visible_rgn, &r1)) {
							goto error_exit;
						}
					}
				}
			}
		}
		wnd = WndTree_Parent(wnd);
		if (wnd == desktop) {
			break;
		}
		TWnd_ContentRectX(wnd, &r1, desktop);
		if (!TRect_IsRectIn(&r1, &r0)) { /* for efficiency */
			if (!TRegion_IntersectRect(visible_rgn, &r1)) {
				goto error_exit;
			}
		}
	}

	/* subtract area of self's children. (in the case of ClipChildren) */
	if (in_content && (TWnd_Flag(self) & WAVE_WNDFLAG_CLIPCHILDREN) != 0) {
		for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
			if (TWnd_IsShowing(child) && !(TWnd_Flag(child) & WAVE_WNDFLAG_TRANSPARENT)) {
				TWnd_FrameRectX(child, &r1, desktop);
				if (TRect_IntersectRect(&r0, &r1, &r1)) { /* for efficiency */
					if (!TRegion_SubRect(visible_rgn, &r1)) {
						goto error_exit;
					}
				}
			}
		}
	}

	return visible_rgn;

error_exit:
	TRegion_Delete(visible_rgn);
	return slim_nil;
}

static TRegion
TWnd_CalcVisibleRegionIgnoreChildren(TWnd self, slim_bool in_content)
{
	/* coordinate of visible_rgn is based on desktop. */

	TRegion visible_rgn;
	TWnd wnd, sibling, desktop;
	TRect r0, r1;

	SLIM_ENTER(TWnd_CalcVisibleRegion);

	SLIM_ASSERT(TWnd_IsShowing(self));
	visible_rgn = Region_New();
	if (visible_rgn == slim_nil) {
		return slim_nil;
	}

	desktop = TWnd_DesktopWnd(self);
	/* add base rect to visible_rgn */
	if (in_content) {
		TWnd_ContentRectX(self, &r0, desktop);
	} else {
		TWnd_FrameRectX(self, &r0, desktop);
	}
	if (!TRegion_AddRect(visible_rgn, &r0)) {
		goto error_exit;
	}
	/* clip in area of ancestor. */
	/* and subtract area of front self's and ancestor's siblings. (in the case of ClipSiblings) */
	wnd = self;
	while (wnd != desktop) {
		if (wnd == slim_nil) {
			break;
		}
		if ((TWnd_Flag(wnd) & WAVE_WNDFLAG_CLIPSIBLINGS) != 0) {
			for (sibling = WndTree_NextSibling(wnd); sibling != slim_nil; sibling = WndTree_NextSibling(sibling)) {
				if (TWnd_IsShowing(sibling)) {
					TWnd_FrameRectX(sibling, &r1, desktop);
					if (TRect_IntersectRect(&r0, &r1, &r1)) { /* for efficiency */
						if (!TRegion_SubRect(visible_rgn, &r1)) {
							goto error_exit;
						}
					}
				}
			}
		}
		wnd = WndTree_Parent(wnd);
		TWnd_ContentRectX(wnd, &r1, desktop);
		if (!TRect_IsRectIn(&r1, &r0)) { /* for efficiency */
			if (!TRegion_IntersectRect(visible_rgn, &r1)) {
				goto error_exit;
			}
		}
	}

	return visible_rgn;

error_exit:
	TRegion_Delete(visible_rgn);
	return slim_nil;
}

static void
TWnd_BeginFramePaint(TWnd self, TGraphics *out_g)
{
	TRect r;
	TRegion visible_rgn;

	SLIM_ENTER(TWnd_BeginFramePaint);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_CreateFrameGraphics(self, out_g);
	visible_rgn = out_g->fVisibleRegion;
	if (visible_rgn != slim_nil) {
		TWnd_ContentRectX(self, &r, TWnd_DesktopWnd(self));
		if (!TRegion_SubRect(visible_rgn, &r)) {
			TRegion_MakeEmpty(visible_rgn);
				/* in the case of error, nothing is drawn. */
		}
	}
	if (visible_rgn != slim_nil && !TRegion_IntersectRegion(visible_rgn, TWnd_UpdateRegion(self))) {
		TRegion_MakeEmpty(visible_rgn);
			/* in the case of error, nothing is drawn. */
	}
}

static void
TWnd_EndFramePaint(TWnd self, TGraphics *in_g)
{
	TRect r;
	TRegion update_rgn;

	SLIM_ENTER(TWnd_EndFramePaint);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_DisposeGraphics(self, in_g);
	TWnd_ContentRectX(self, &r, TWnd_DesktopWnd(self));
	update_rgn = TWnd_UpdateRegion(self);
	if (!TRegion_IntersectRect(update_rgn, &r)) {
		TRegion_MakeEmpty(update_rgn);
	}
}

static void
TWnd_BeginPaint(TWnd self, TGraphics *out_g)
{
	TRegion visible_rgn;

	SLIM_ENTER(TWnd_BeginPaint);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_CreateGraphics(self, out_g);
	visible_rgn = out_g->fVisibleRegion;
	if (visible_rgn != slim_nil && !TRegion_IntersectRegion(visible_rgn, TWnd_UpdateRegion(self))) {
		TRegion_MakeEmpty(visible_rgn);
			/* in the case of error, nothing is drawn. */
	}
}

static void
TWnd_EndPaint(TWnd self, TGraphics *in_g)
{
	SLIM_ENTER(TWnd_EndPaint);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_DisposeGraphics(self, in_g);
	TRegion_MakeEmpty(TWnd_UpdateRegion(self));
}

static slim_bool
TWnd_NeedFramePaint(TWnd self)
{
	TRect r, *rp;
	TRegion update_rgn;
	TRegionVisit rgn_visit;
	slim_bool need;

	SLIM_ENTER(TWnd_NeedFramePaint);

	need = slim_false;
	TWnd_ContentRectX(self, &r, TWnd_DesktopWnd(self));
	update_rgn = TWnd_UpdateRegion(self);
	if (TRegion_BeginVisit(update_rgn, &rgn_visit)) {
		rp = TRegion_VisitFirst(update_rgn, &rgn_visit);
		while (rp != slim_nil) {
			if (!TRect_IsRectIn(&r, rp)) {
				need = slim_true;
				break;
			}
			rp = TRegion_VisitNext(update_rgn, &rgn_visit);
		}
		TRegion_EndVisit(update_rgn, &rgn_visit);
	} else {
		/* update_rgn is empty. */
	}
	return need;
}

static void
TWnd_ShowX(TWnd self)
{
	TWnd child, desktop;
	TEvent e;
	TScreen *screen;
	TRect r;

	SLIM_ENTER(TWnd_ShowX);

	SLIM_ASSERT(!TWnd_IsShowing(self));
	if (!TWnd_IsVisible(self)) {
		return;
	}

	TWnd_OrFlag(self, WAVE_WNDFLAG_SHOWING);

	e.fID = SLIM_EVENT_SHOW;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);
	SLIM_ASSERT(TWnd_IsShowing(self));

	desktop = TWnd_DesktopWnd(self);
	screen = TWnd_Screen(desktop);
	for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
		if (TWnd_Flag(child) & WAVE_WNDFLAG_PEEPHOLE) {
			TWnd_FrameRectX(child, &r, desktop);
			TScreen_UnmaskRect(screen, &r);
		}
		TWnd_ShowX(child); /* recurse */
	}
}

static void
TWnd_HideX(TWnd self)
{
	TWnd child;
	TEvent e;

	SLIM_ENTER(TWnd_HideX);

	if (!TWnd_IsVisible(self)) {
		return;
	}
	SLIM_ASSERT(TWnd_IsShowing(self));

	for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
		TWnd_HideX(child); /* recurse */
	}
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_SHOWING);

	e.fID = SLIM_EVENT_HIDE;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);
	SLIM_ASSERT(!TWnd_IsShowing(self));
}

static void
TWnd_InvalBehind(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on content of self. */

	TWnd parent, sibling;
	TRect r0, r1;

	SLIM_ENTER(TWnd_InvalBehind);

	SLIM_ASSERT(self != TWnd_DesktopWnd(self));
	SLIM_ASSERT(TWnd_IsShowing(self));
	TRect_SetRect(&r0, in_r);
	parent = WndTree_Parent(self);
	SLIM_ASSERT(parent != slim_nil);
	TWnd_TransRect(self, &r0, parent);
	TWnd_InvalRect(parent, &r0);

	for (sibling = WndTree_PrevSibling(self); sibling != slim_nil; sibling = WndTree_PrevSibling(sibling)) {
		if (TWnd_IsShowing(sibling)) {
			TWnd_FrameRectX(sibling, &r1, parent);
			if (TRect_IntersectRect(&r0, &r1, &r1)) {
				TWnd_TransRect(parent, &r1, sibling);
				TWnd_InvalRectX(sibling, &r1);
			}
		}
	}
}

static void
TWnd_MoveChildren(TWnd self, slim_int in_dx, slim_int in_dy)
{
	TWnd child;
	iTWnd *ichild;
	TScreen *screen;

	SLIM_ENTER(TWnd_MoveChildren);

	screen = TWnd_Screen(self);
	for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
		TRect r[2];
		slim_bool peephole = slim_false;

		ichild = TWnd_Locate(child);
		TRect_Offset(&ichild->fContentRect, in_dx, in_dy);
		TRegion_Offset(ichild->fUpdateRegion, in_dx, in_dy);
		if (ichild->fFlag & WAVE_WNDFLAG_PEEPHOLE) {
			TRect_SetRect(&r[0], &ichild->fFrameRect);
			TRect_Offset(&ichild->fFrameRect, in_dx, in_dy);
			TRect_SetRect(&r[1], &ichild->fFrameRect);
			peephole = slim_true;
		} else {
			TRect_Offset(&ichild->fFrameRect, in_dx, in_dy);
		}
		TWnd_Unlocate(child);
		if (peephole) {
			TScreen_UnmaskRect(screen, &r[0]);
			TScreen_MaskRect(screen, &r[1]);
		}
		TWnd_MoveChildren(child, in_dx, in_dy); /* recurse */
	}
}

static TWnd
TWnd_FocusOwner(TWnd self)
{
	TWnd focusowner;

	SLIM_ENTER(TWnd_FocusOwner);

	SLIM_ASSERT(!TWnd_IsChild(self));
	focusowner = TWnd_Locate(self)->fFocusOwner;
	TWnd_Unlocate(self);
	return focusowner;
}

static void
TWnd_SetFocusOwner(TWnd self, TWnd in_wnd)
{
	SLIM_ENTER(TWnd_SetFocusOwner);

	SLIM_ASSERT(SLIM_IF_THEN(in_wnd != slim_nil, self == in_wnd || WndTree_IsAncestor(self, in_wnd)));
	TWnd_Locate(self)->fFocusOwner = in_wnd;
	TWnd_Unlocate(self);
}

static TWnd
TWnd_CheckFocusOwner(TWnd self, TWnd in_wnd)
{
	TWnd wnd;

	SLIM_ENTER(TWnd_CheckFocusOwner);

	SLIM_ASSERT(!TWnd_IsChild(self));
	if (self == in_wnd) {
		return slim_nil;
	}
	SLIM_ASSERT(WndTree_IsAncestor(self, in_wnd));
	wnd = TWnd_IsEnabled(self) ? self : slim_nil;
	while (self != (in_wnd = WndTree_Parent(in_wnd))) {
		if (TWnd_IsEnabled(in_wnd) && TWnd_IsShowing(in_wnd)) {
			wnd = in_wnd;
			break;
		}
	}
	return wnd;
}

static void
Wnd_SendFocusEvents(TWave *in_wave, TWnd in_lost, TWnd in_got)
{
	TEvent e;
	TWnd frame;

	SLIM_ENTER(Wnd_SendFocusEvents);

	in_wave->fFocusWnd = in_got;

	if (in_lost != slim_nil) {
		if (in_wave->fScrollState.fWnd == in_lost && in_wave->fScrollState.fDragging)
			TWnd_ScrollEndKnobDrag(in_lost);
		if (in_wave->fScrollState.fWnd == in_lost && in_wave->fScrollState.fRepeating)
			TWnd_ScrollEndRepeat(in_lost);

		frame = TWnd_ParentFrame(in_lost);
		SLIM_ASSERT(frame != slim_nil);
		if (TWnd_FocusOwner(frame) == in_lost) {
			e.fID = SLIM_EVENT_LOSTFOCUS;
			e.fTarget = in_lost;
			e.fArg = (slim_opaque)in_got;
			/*SLIM_DP(("POST LOSTFOCUS EVENT : lost=%u got=%u", in_lost, in_got));*/
			TWnd_SendEvent(in_lost, &e);
		}
	}
	if (in_got != slim_nil) {
		if (in_wave->fFocusWnd == in_got) {
			frame = TWnd_ParentFrame(in_got);
			SLIM_ASSERT(frame != slim_nil);
			TWnd_SetFocusOwner(frame, in_got);
			e.fID = SLIM_EVENT_GOTFOCUS;
			e.fTarget = in_got;
			e.fArg = (slim_opaque)in_lost;
			/*SLIM_DP(("POST GOTFOCUS EVENT : lost=%u got=%u", in_lost, in_got));*/
			TWnd_SendEvent(in_got, &e);

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
			/* SLIM_DP(("*** POST SLIM_EVENT_UPDATEGUIDANCE : %08x", in_got)); */
			e.fID = SLIM_EVENT_UPDATEGUIDANCE;
			e.fTarget = in_got;
			e.fKeyCode = SLIM_GUIDANCE_NONE;
			e.fKeyChar = SLIM_GUIDANCE_NONE;
			TWnd_SendEvent(in_got, &e);
#endif
		}
	}
}

static void
Wnd_SendActivateEvents(TWave *in_wave, TWnd in_inactive, TWnd in_active)
{
	TEvent e;
	TWnd focus;

	SLIM_ENTER(Wnd_SendActivateEvents);

	in_wave->fActiveWnd = in_active;

	if (in_inactive != slim_nil) {
		e.fID = SLIM_EVENT_FRAMEDEACTIVATE;
		e.fTarget = in_inactive;
		e.fArg = (slim_opaque)in_active;
		/*SLIM_DP(("POST FRAME DEACTIVATE EVENT : lost=%u got=%u", in_inactive, in_active));*/
		TWnd_SendEvent(in_inactive, &e);
		if (in_wave->fActiveWnd == in_active) {
			e.fID = SLIM_EVENT_DEACTIVATE;
			/*SLIM_DP(("POST DEACTIVATE EVENT : lost=%u got=%u", in_inactive, in_active));*/
			TWnd_SendEvent(in_inactive, &e);
		}
	}
	/* fix focus window. */
	focus = slim_nil;
	if (TWave_ActiveWnd(in_wave) != slim_nil) {
		focus = TWnd_FocusOwner(TWave_ActiveWnd(in_wave));
		if (focus)
			TWnd_SetFocus(focus);
	}
	if (in_active != slim_nil) {
		if (in_wave->fActiveWnd == in_active) {
			e.fID = SLIM_EVENT_FRAMEACTIVATE;
			e.fTarget = in_active;
			e.fArg = (slim_opaque)in_inactive;
			/*SLIM_DP(("POST FRAME ACTIVATE EVENT : lost=%u got=%u", in_inactive, in_active));*/
			TWnd_SendEvent(in_active, &e);
			if (in_wave->fActiveWnd == in_active) {
				e.fID = SLIM_EVENT_ACTIVATE;
				/*SLIM_DP(("POST ACTIVATE EVENT : lost=%u got=%u", in_inactive, in_active));*/
				TWnd_SendEvent(in_active, &e);
			}
		}
	}
}

/* API */

slim_bool
TWave_Wnd_Initialize(TWave *in_wave)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	slim_bool result;
#endif
	TWndClass *desktop_class;
	SLIM_ENTER(TWave_Wnd_Initialize);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
	result = WndTree_Initialize(in_wave->fWndTree);
	SLIM_FROM_POP();

	if (!result)
		return slim_false;
#endif
	in_wave->fActiveDesktopWnd = slim_nil;
	in_wave->fActiveWnd = slim_nil;
	in_wave->fFocusWnd = slim_nil;
	in_wave->fCaptureWnd = slim_nil;
	in_wave->fFrameCaptureWnd = slim_nil;
	in_wave->fScrollState.fDragging = slim_false;
	if (!TWave_WndClass_Initialize(in_wave)) {
		WndTree_Finalize(in_wave->fWndTree);
		return slim_false;
	}

	/* register desktop window class */
	desktop_class = TWave_DesktopWnd_RegisterClass(in_wave);
	if (desktop_class == slim_nil) {
		TWave_WndClass_Finalize(in_wave);
		WndTree_Finalize(in_wave->fWndTree);
 		return slim_false;
	}

	WndTree_SetRoot(in_wave, slim_nil);

	return slim_true;
}

void
TWave_Wnd_Finalize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Wnd_Finalize);

	TWave_DesktopWnd_UnregisterClass(in_wave);
	TWave_WndClass_Finalize(in_wave);
	WndTree_Finalize(in_wave->fWndTree);
}

TWnd
TWave_Wnd_New(TWave *in_wave, TWnd in_parent, TWndClass *in_class, slim_char *in_title, slim_int in_titlelen, slim_int in_flag,
		TRect *in_bounds, slim_opaque in_auxarg)
{
	TWnd obj;
	iTWnd *iobj;
	TEvent e;
	TRect bounds;
	slim_opaque arg;

	SLIM_ENTER(TWave_Wnd_New);

	arg = in_auxarg;
	TRect_SetRect(&bounds, in_bounds);

	/* argument check */
	SLIM_ASSERT(SLIM_POWEROF2(in_flag & (WAVE_WNDFLAG_CHILD|WAVE_WNDFLAG_DESKTOP|WAVE_WNDFLAG_FLOATING)));
		/* in other words, only 1 of the above flags or 0 must be effective. */
	SLIM_ASSERT((in_flag & (WAVE_WNDFLAG_SHOWING|WAVE_WNDFLAG_MODAL)) == 0);
		/* above flags are condition, not attribute. so must not be effective here. */
	SLIM_ASSERT(SLIM_IF_THEN((in_flag & WAVE_WNDFLAG_DESKTOP) == 0, in_wave->fActiveDesktopWnd != slim_nil));
		/* if desktop doesn't exist, other windows can't be made. */

	/* flag adjustment */
	if ((in_flag & WAVE_WNDFLAG_DESKTOP) != 0) {
		in_flag |= WAVE_WNDFLAG_CLIPCHILDREN;
	}
	if ((in_flag & WAVE_WNDFLAG_CHILD) == 0) {
		in_flag |= WAVE_WNDFLAG_CLIPSIBLINGS;
		in_flag &= ~WAVE_WNDFLAG_VISIBLE;
	}
	if ((in_flag & WAVE_WNDFLAG_SCROLL_ALIGNMENT) == 0) {
		/* inherit class scroll aligment */
		TGUIStyle *style = TWave_GUIStyle_SystemStyle(in_wave);
		slim_int mask = WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE | WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE;
		in_flag &= ~mask;
		in_flag |= (style->fScroll.fScrollBarAlignment & mask);
	}

	if (in_wave->fActiveDesktopWnd == slim_nil) {
		SLIM_ASSERT(in_class != slim_nil);
	}

	/* do create */
	obj = Wnd_New0(in_wave, in_class->fAuxDataSize);
	if (obj == slim_nil) {
		return slim_nil;
	}

	iobj = TWnd_Lock(obj);

	iobj->fUpdateRegion = slim_nil;
	iobj->fTitle = slim_nil;

	TRect_SetRect(&iobj->fBoundRect, &bounds);
	TRect_SetXYWH(&iobj->fFrameRect, 0, 0, 0, 0);
	TRect_SetXYWH(&iobj->fContentRect, 0, 0, 0, 0);
	SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
	iobj->fUpdateRegion = Region_New();
	SLIM_FROM_POP();
	iobj->fFlag = in_flag;
	iobj->fID = -1;
	iobj->fTitle = slim_nil;
	if (in_title != slim_nil) {
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
		iobj->fTitle = String_NewSS(in_title, in_titlelen);
		SLIM_FROM_POP();
	}
	iobj->fScreen = (in_parent != slim_nil) ? TWnd_Screen(in_parent) : in_wave->fPrimaryScreen;
	iobj->fClass = TWave_WndClass_LookupByClassPointer(in_wave, in_class);
	iobj->fFocusOwner = slim_nil;
	iobj->fFont = (in_parent != slim_nil) ? TWnd_Font(in_parent) : SLIM_SYSTEM_FONT;
	iobj->fCharset = in_wave->fCharset;
	iobj->fForegroundColor = SLIM_COLOR_BLACK;
#ifdef SLIM_CONFIG_SUPPORT_ALPHA_PEER
	iobj->fBackgroundColor = SLIM_COLOR_TRANSPARENT|0x00FFFFFF;
#else
	iobj->fBackgroundColor = SLIM_COLOR_LIGHTGRAY;
#endif
	iobj->fSkinID = -1;
	iobj->fUserBehaviorProc = slim_nil;
	iobj->fUserData = (slim_opaque)0;
	iobj->fModalResult = 0;
	iobj->fStyle = TWave_GUIStyle_SystemStyle(in_wave);
	iobj->fAccelerators = slim_nil;
	iobj->fScrollVPosMin = 0;
	iobj->fScrollHPosMin = 0;
	iobj->fScrollVPosMax = WAVE_SCROLL_DEFAULT_RES;
	iobj->fScrollHPosMax = WAVE_SCROLL_DEFAULT_RES;
	iobj->fScrollHDenom = WAVE_SCROLL_DEFAULT_RES;
	iobj->fScrollVDenom = WAVE_SCROLL_DEFAULT_RES;
	iobj->fScrollHit = WAVE_SCROLLHIT_NOWHERE;
	iobj->fBorderTop = 0;
	iobj->fBorderBottom = 0;
	iobj->fBorderLeft = 0;
	iobj->fBorderRight = 0;
	iobj->fBorderColor = SLIM_COLOR_LIGHTGRAY;
	slim_memset(iobj->fAuxData, 0, in_class->fAuxDataSize);

	if ((in_title != slim_nil && iobj->fTitle == slim_nil) || iobj->fUpdateRegion == slim_nil) {
		TWnd_Unlock(obj);
		goto error_exit;
	}
	TWnd_Unlock(obj);

	e.fID = SLIM_EVENT_INITIALIZE;
	e.fTarget = obj;
	e.fArg = arg;
	if (!TWnd_SendEvent(obj, &e)) {
		goto error_exit;
	}

	TRect_SetRect(&iobj->fFrameRect, &iobj->fBoundRect);

	if (in_parent != slim_nil)
		TWnd_AddChild(in_parent, obj, -1);

	TWnd_CalcContentRect(obj);

	return obj;

error_exit:
	iobj = TWnd_Lock(obj);
	if (iobj->fUpdateRegion != slim_nil) {
		TRegion_Delete(iobj->fUpdateRegion);
	}
	if (iobj->fTitle != slim_nil) {
		TString_Delete(iobj->fTitle);
	}
	TWnd_Unlock(obj);
	TWnd_Delete0(obj);
	return slim_nil;
}

void
TWnd_Delete(TWnd self)
{
	TWnd child, frame, wnd;
	TEvent e;
	TString title;
	TWave *wave;

	SLIM_ENTER(TWnd_Delete);

	wave = TWnd_Wave(self);
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) {
		TWnd_ScrollEndKnobDrag(self);
	}
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fRepeating) {
		TWnd_ScrollEndRepeat(self);
	}
	if (TWave_FrameCaptureWnd(wave) == self) {
		TWave_ReleaseFrameCapture(wave);
	}
	if (TWave_CaptureWnd(wave) == self) {
		TWave_ReleaseCapture(wave);
	}
	if (TWnd_IsShowing(self)) {
		TWnd_Hide(self);
	} else {
		frame = TWnd_ParentFrame(self);
		if (frame != slim_nil && TWnd_FocusOwner(frame) == self) {
			wnd = TWnd_CheckFocusOwner(frame, self);
			TWnd_SetFocusOwner(frame, wnd);
		}
	}
	if (wave->fActiveWnd == self)
		wave->fActiveWnd = slim_nil;
	if (wave->fFocusWnd == self)
		wave->fFocusWnd = slim_nil;

	while ((child = WndTree_FirstChild(self)) != slim_nil) {
		TWnd_Delete(child); /* recurse */
	}

	e.fID = SLIM_EVENT_FINALIZE;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);

	TRegion_Delete(TWnd_UpdateRegion(self));
	title = TWnd_Title(self);
	if (title != slim_nil) {
		TString_Delete(title);
	}

	TWnd_SetAccelerators(self, slim_nil);

	if (TWnd_Flag(self) & WAVE_WNDFLAG_DESKTOP) {
		TWave_DesktopWnd_Remove(wave, self);
		TScreen_SetDesktopWnd(TWnd_Screen(self), slim_nil);
	} else {
		if (WndTree_IsChained(self)) {
			WndTree_Unchain(self);
		}
	}

	TWnd_Delete0(self);
}

slim_bool
TWave_DesktopWnd_Add(TWave *in_wave, TWnd self)
{
	TWnd root;
	
	SLIM_ENTER(TWave_DesktopWnd_Add);
	
	root = WndTree_Root(in_wave);
	if (root == slim_nil) {
		WndTree_SetRoot(in_wave, self);
		TWave_SetActiveDesktopWnd(in_wave, self);
	} else {
		WndTree_ChainSiblingLast(root, self);
	}
	return slim_true;
}

slim_bool
TWave_DesktopWnd_Remove(TWave *in_wave, TWnd self)
{
	TWnd root;

	SLIM_ENTER(TWave_DesktopWnd_Remove);

	root = WndTree_Root(in_wave);
	if (!WndTree_IsSibling(root, self))
		return slim_false;

	WndTree_Unchain(self);

	if (TWave_ActiveDesktopWnd(in_wave) == self)
		TWave_SetActiveDesktopWnd(in_wave, WndTree_Root(in_wave));

	return slim_true;
}

TWnd
TWave_FirstDesktopWnd(struct TWave_ *in_wave)
{
	SLIM_ENTER(TWave_FirstDesktopWnd);

	return WndTree_Root(in_wave);
}

TWnd
TWave_NextDesktopWnd(struct TWave_ *in_wave, TWnd self)
{
	SLIM_ENTER(TWave_NextDesktopWnd);

	if (TWnd_DesktopWnd(self) != self)
		return slim_nil;

	return WndTree_NextSibling(self);
}

void
TWave_SetActiveDesktopWnd(struct TWave_ *in_wave, TWnd self)
{
	TWnd wnd;

	SLIM_ENTER(TWave_SetActiveDesktopWnd);

	if (self && self != TWnd_DesktopWnd(self))
		return;

	if (in_wave->fActiveDesktopWnd) {
		TWnd_Locate(in_wave->fActiveDesktopWnd)->fFlag &= ~WAVE_WNDFLAG_ACTIVE_DESKTOP;
		TWnd_Unlocate(in_wave->fActiveDesktopWnd);
	}
	/* set new active desktop */
	in_wave->fActiveDesktopWnd = self;
	if (self) {
		TWnd_Locate(self)->fFlag |= WAVE_WNDFLAG_ACTIVE_DESKTOP;
		TWnd_Unlocate(self);
	}

	/* update frame capture window */
	wnd = TWave_FrameCaptureWnd(in_wave);
	if (wnd && TWnd_DesktopWnd(wnd) != self) {
		TWave_ReleaseFrameCapture(in_wave);
	}
	/* update capture window */
	wnd = TWave_CaptureWnd(in_wave);
	if (wnd && TWnd_DesktopWnd(wnd) != self) {
		TWave_ReleaseCapture(in_wave);
	}
}

void
TWnd_TransRect(TWnd self, TRect *inout_r, TWnd in_to)
{
	iTWnd *iself, *itownd;
	slim_int dx, dy;

	SLIM_ENTER(TWnd_TransRect);

	iself = TWnd_Locate(self);
	if (in_to) {
		itownd = TWnd_Locate(in_to);
		dx = iself->fContentRect.fX - itownd->fContentRect.fX;
		dy = iself->fContentRect.fY - itownd->fContentRect.fY;
		TWnd_Unlocate(in_to);
	} else {
		dx = iself->fContentRect.fX;
		dy = iself->fContentRect.fY;
	}
	TWnd_Unlocate(self);
	TRect_Offset(inout_r, dx, dy);
}

void
TWnd_TransPoint(TWnd self, slim_int *inout_x, slim_int *inout_y, TWnd in_to)
{
	iTWnd *iself, *itownd;

	SLIM_ENTER(TWnd_TransPoint);

	iself = TWnd_Locate(self);
	itownd = TWnd_Locate(in_to);
	*inout_x += iself->fContentRect.fX - itownd->fContentRect.fX;
	*inout_y += iself->fContentRect.fY - itownd->fContentRect.fY;
	TWnd_Unlocate(in_to);
	TWnd_Unlocate(self);
}

void
TWnd_BoundRect(TWnd self, TRect *out_bounds)
{
	SLIM_ENTER(TWnd_BoundRect);

	TRect_SetRect(out_bounds, &TWnd_Locate(self)->fBoundRect);
	TWnd_Unlocate(self);
}

void
TWnd_CalcContentRect(TWnd self)
{
	iTWnd *iself;
	TEvent e;
	TRect ra[SLIM_MAX(2, WAVE_SCROLLRECTS)];

	SLIM_ENTER(TWnd_CalcContentRect);

	iself = TWnd_Lock(self);
	e.fID = SLIM_EVENT_CALCCONTENTRECT;
	e.fTarget = self;
	e.fArg = (slim_opaque)&ra[0];
	TRect_SetRect(&ra[0], &iself->fFrameRect);
	TWnd_SendEvent(self, &e);
	TRect_SetRect(&iself->fContentRect, &ra[1]);

	/* Scrollbar */
	{
		TEvent e;
		slim_int ret;

		e.fID = SLIM_EVENT_CALCSCROLLRECTS;
		e.fTarget = self;
		e.fKeyCode = slim_false;
		e.fKeyChar = (slim_int)&iself->fContentRect;
		e.fModifiers = (slim_int)&ret;
		e.fArg = (slim_opaque)ra;
		TWnd_SendEvent(self, &e);
	}
	
	/* Border */
	iself->fContentRect.fX += iself->fBorderLeft;
	iself->fContentRect.fWidth -= iself->fBorderLeft + iself->fBorderRight;
	iself->fContentRect.fY += iself->fBorderTop;
	iself->fContentRect.fHeight -= iself->fBorderTop + iself->fBorderBottom;

	/* Ugh!: correct to 0 if minus. all right? */
	if (iself->fContentRect.fWidth < 0) {
		iself->fContentRect.fWidth = 0;
	}
	/* Ugh!: correct to 0 if minus. all right? */
	if (iself->fContentRect.fHeight < 0) {
		iself->fContentRect.fHeight = 0;
	}

	TWnd_Unlock(self);
}

void
TWnd_ContentRect(TWnd self, TRect *out_r)
{
	SLIM_ENTER(TWnd_ContentRect);

	TRect_SetRect(out_r, &TWnd_Locate(self)->fContentRect);
	TWnd_Unlocate(self);
	TRect_Offset0(out_r); /* the same as TWnd_TransRect(TWave_DesktopWnd(TWnd_Wave(self)), out_r, self) */
}

void
TWnd_ContentRectX(TWnd self, TRect *out_r, TWnd in_ref)
{
	SLIM_ENTER(TWnd_ContentRectX);

	TRect_SetRect(out_r, &TWnd_Locate(self)->fContentRect);
	TWnd_Unlocate(self);
	if (TWnd_DesktopWnd(self) != in_ref) {
		TWnd_TransRect(TWnd_DesktopWnd(self), out_r, in_ref);
	}
}

void
TWnd_ContentLocX(TWnd self, slim_int *out_x, slim_int *out_y, TWnd in_ref)
{
	iTWnd *iself;

	SLIM_ENTER(TWnd_ContentLocX);

	iself = TWnd_Locate(self);
	*out_x = iself->fContentRect.fX;
	*out_y = iself->fContentRect.fY;
	TWnd_Unlocate(self);
	if (TWnd_DesktopWnd(self) != in_ref) {
		TWnd_TransPoint(TWnd_DesktopWnd(self), out_x, out_y, in_ref);
	}
}

void
TWnd_FrameRectX(TWnd self, TRect *out_r, TWnd in_ref)
{
	SLIM_ENTER(TWnd_FrameRectX);

	TRect_SetRect(out_r, &TWnd_Locate(self)->fFrameRect);
	TWnd_Unlocate(self);
	if (TWnd_DesktopWnd(self) != in_ref) {
		TWnd_TransRect(TWnd_DesktopWnd(self), out_r, in_ref);
	}
}

void
TWnd_FrameLocX(TWnd self, slim_int *out_x, slim_int *out_y, TWnd in_ref)
{
	iTWnd *iself;

	SLIM_ENTER(TWnd_FrameLocX);

	iself = TWnd_Locate(self);
	*out_x = iself->fFrameRect.fX;
	*out_y = iself->fFrameRect.fY;
	TWnd_Unlocate(self);
	if (TWnd_DesktopWnd(self) != in_ref) {
		TWnd_TransPoint(TWnd_DesktopWnd(self), out_x, out_y, in_ref);
	}
}

TRegion
TWnd_UpdateRegion(TWnd self)
{
	TRegion rgn;

	SLIM_ENTER(TWnd_UpdateRegion);

	rgn = TWnd_Locate(self)->fUpdateRegion;
	TWnd_Unlocate(self);
	return rgn;
}

slim_int
TWnd_Flag(TWnd self)
{
	slim_int flag;

	SLIM_ENTER(TWnd_Flag);

	flag = TWnd_Locate(self)->fFlag;
	TWnd_Unlocate(self);
	return flag;
}

void
TWnd_OrFlag(TWnd self, slim_int in_flag)
{
	SLIM_ENTER(TWnd_OrFlag);

	TWnd_Locate(self)->fFlag |= in_flag;
	TWnd_Unlocate(self);
}

void
TWnd_AndFlag(TWnd self, slim_int in_flag)
{
	SLIM_ENTER(TWnd_AndFlag);

	TWnd_Locate(self)->fFlag &= in_flag;
	TWnd_Unlocate(self);
}

slim_bool
TWnd_IsVisible(TWnd self)
{
	slim_bool visible;

	SLIM_ENTER(TWnd_IsVisible);

	visible = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_VISIBLE) != 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return visible;
}

slim_bool
TWnd_IsShowing(TWnd self)
{
	slim_bool showing;

	SLIM_ENTER(TWnd_IsShowing);

	showing = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_SHOWING) != 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return showing;
}

slim_bool
TWnd_IsChild(TWnd self)
{
	slim_bool child;

	SLIM_ENTER(TWnd_IsChild);

	child = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_CHILD) != 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return child;
}

slim_bool
TWnd_IsFloating(TWnd self)
{
	slim_bool floating;

	SLIM_ENTER(TWnd_IsFloating);

	floating = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_FLOATING) != 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return floating;
}

slim_bool
TWnd_IsEnabled(TWnd self)
{
	slim_bool enabled;

	SLIM_ENTER(TWnd_IsEnabled);

	enabled = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_DISABLED) == 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return enabled;
}

slim_bool
TWnd_IsModal(TWnd self)
{
	slim_bool modal;

	SLIM_ENTER(TWnd_IsModal);

	modal = ((TWnd_Locate(self)->fFlag & WAVE_WNDFLAG_MODAL) != 0) ? slim_true : slim_false;
	TWnd_Unlocate(self);
	return modal;
}

TString
TWnd_Title(TWnd self)
{
	TString title;

	SLIM_ENTER(TWnd_Title);

	title = TWnd_Locate(self)->fTitle;
	TWnd_Unlocate(self);
	return title; /* must not delete this. */
}

void
TWnd_ReplaceTitle(TWnd self, slim_char *in_s, slim_int in_len)
{
	iTWnd *iself;
	TString newtitle, oldtitle;

	SLIM_ENTER(TWnd_ReplaceTitle);

	if (in_s != slim_nil) {
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
		newtitle = String_NewSS(in_s, in_len);
		SLIM_FROM_POP();
	} else {
		newtitle = slim_nil;
	}
	iself = TWnd_Locate(self);
	oldtitle = iself->fTitle;
	iself->fTitle = newtitle;
	TWnd_Unlocate(self);
	if (oldtitle != slim_nil) {
		TString_Delete(oldtitle);
	}
}

void
TWnd_SetID(TWnd self, slim_int in_id)
{
	TWnd_Locate(self)->fID = in_id;
	TWnd_Unlocate(self);
	return;
}

slim_int
TWnd_ID(TWnd self)
{
	slim_int ret = TWnd_Locate(self)->fID;
	TWnd_Unlocate(self);
	return ret;
}


WndBehaviorProc
TWnd_UserBehaviorProc(TWnd self)
{
	WndBehaviorProc proc;

	SLIM_ENTER(TWnd_UserBehaviorProc);

	proc = TWnd_Locate(self)->fUserBehaviorProc;
	TWnd_Unlocate(self);
	return proc;
}

WndBehaviorProc
TWnd_SetUserBehaviorProc(TWnd self, WndBehaviorProc in_proc)
{
	iTWnd *iself;
	WndBehaviorProc old_proc;

	SLIM_ENTER(TWnd_SetUserBehaviorProc);

	iself = TWnd_Locate(self);
	old_proc = iself->fUserBehaviorProc;
	iself->fUserBehaviorProc = in_proc;
	TWnd_Unlocate(self);
	return old_proc;
}


TFont
TWnd_Font(TWnd self)
{
	TFont font;

	SLIM_ENTER(TWnd_Font);

	font = TWnd_Locate(self)->fFont;
	TWnd_Unlocate(self);
	return font;
}

void
TWnd_SetFont(TWnd self, TFont in_font)
{
	SLIM_ENTER(TWnd_SetFont);

	TWnd_Locate(self)->fFont = in_font;
	TWnd_Unlocate(self);
}

slim_int
TWnd_Charset(TWnd self)
{
	slim_int charset;

	SLIM_ENTER(TWnd_Charset);

	charset = TWnd_Locate(self)->fCharset;
	TWnd_Unlocate(self);
	return charset;
}

void
TWnd_SetCharset(TWnd self, slim_int in_charset)
{
	iTWnd *iself;
	slim_char *fontfamily;

	SLIM_ENTER(TWnd_SetCharset);

	iself = TWnd_Lock(self);
	if (iself->fCharset != in_charset) {
		TGraphics g;
		TWave *wave;

		TWnd_CreateTemporaryGraphics(self, &g);
		wave = TWnd_Wave(self);
		fontfamily = (wave->fFontFamily) ? TString_Lock(wave->fFontFamily) : slim_nil;
		iself->fFont = TGraphics_FindFont(&g, fontfamily, &wave->fFontStyle, in_charset);
		if (wave->fFontFamily)
			TString_Unlock(wave->fFontFamily);
	}
	iself->fCharset = in_charset;
	TWnd_Unlock(self);
}

TColor
TWnd_ForegroundColor(TWnd self)
{
	TColor color;

	SLIM_ENTER(TWnd_ForegroundColor);

	color = TWnd_Locate(self)->fForegroundColor;
	TWnd_Unlocate(self);
	return color;
}

void
TWnd_SetForegroundColor(TWnd self, TColor in_color)
{
	SLIM_ENTER(TWnd_SetForegroundColor);

	TWnd_Locate(self)->fForegroundColor = in_color;
	TWnd_Unlocate(self);
}

TColor
TWnd_BackgroundColor(TWnd self)
{
	TColor color;

	SLIM_ENTER(TWnd_BackgroundColor);

	color = TWnd_Locate(self)->fBackgroundColor;
	TWnd_Unlocate(self);
	return color;
}

void
TWnd_SetBackgroundColor(TWnd self, TColor in_color)
{
	SLIM_ENTER(TWnd_SetBackgroundColor);

	TWnd_Locate(self)->fBackgroundColor = in_color;
	TWnd_Unlocate(self);
}

slim_opaque
TWnd_UserData(TWnd self)
{
	slim_opaque udata;

	SLIM_ENTER(TWnd_UserData);

	udata = TWnd_Locate(self)->fUserData;
	TWnd_Unlocate(self);
	return udata;
}

void
TWnd_SetUserData(TWnd self, slim_opaque in_udata)
{
	SLIM_ENTER(TWnd_SetUserData);

	TWnd_Locate(self)->fUserData = in_udata;
	TWnd_Unlocate(self);
}

slim_int
TWnd_SkinID(TWnd self)
{
	slim_int id;

	SLIM_ENTER(TWnd_SkinID);

	id = TWnd_Locate(self)->fSkinID;
	TWnd_Unlocate(self);
	return id;
}

void
TWnd_SetSkinID(TWnd self, slim_int in_id)
{
	slim_int old;
	iTWnd *itwnd;
	TEvent e;
	SLIM_ENTER(TWnd_SetSkinID);

	itwnd = TWnd_Locate(self);
	old = itwnd->fSkinID;
	itwnd->fSkinID = in_id;
	TWnd_Unlocate(self);

	if (in_id != old) {
		slim_memset(&e, 0, sizeof(e));
		e.fID = SLIM_EVENT_SKIN_CHANGED;
		e.fTarget = self;
		TWnd_SendEvent(self, &e);

		TWnd_CalcContentRect(self);
	}
}

TGUIStyle *
TWnd_Style(TWnd self)
{
	TGUIStyle *style;

	SLIM_ENTER(TWnd_Style);

	style = TWnd_Locate(self)->fStyle;
	TWnd_Unlocate(self);
	return style;
}

void
TWnd_SetStyle(TWnd self, TGUIStyle *in_style)
{
	SLIM_ENTER(TWnd_SetStyle);

	TWnd_Locate(self)->fStyle = in_style;
	TWnd_Unlocate(self);
}

void *
TWnd_LockAuxData(TWnd self, TWndClass *in_class)
{
	slim_int offset;
	slim_byte *base;

	SLIM_ENTER(TWnd_LockAuxData);

	if (in_class == slim_nil) {
		in_class = WAVE_WNDCLASS_GENERIC(TWnd_Wave(self));
	}

	offset = (in_class == WAVE_WNDCLASS_GENERIC(TWnd_Wave(self))) ? 0 : TWave_WndClass_ClassPointer(TWnd_Wave(self), in_class->fBaseClass)->fAuxDataSize;
	base = (slim_byte *)(&TWnd_Lock(self)->fAuxData[0]);
	return (void *)(&base[offset]);
}

void
TWnd_UnlockAuxData(TWnd self)
{
	SLIM_ENTER(TWnd_UnlockAuxData);

	TWnd_Unlock(self);
}

void *
TWnd_LocateAuxData(TWnd self, TWndClass *in_class)
{
	slim_int offset;
	slim_byte *base;

	SLIM_ENTER(TWnd_LocateAuxData);

	if (in_class == slim_nil) {
		in_class = WAVE_WNDCLASS_GENERIC(TWnd_Wave(self));
	}

	offset = (in_class == WAVE_WNDCLASS_GENERIC(TWnd_Wave(self))) ? 0 : TWave_WndClass_ClassPointer(TWnd_Wave(self), in_class->fBaseClass)->fAuxDataSize;
	base = (slim_byte *)(&TWnd_Locate(self)->fAuxData[0]);
	return (void *)(&base[offset]);
}

void
TWnd_UnlocateAuxData(TWnd self)
{
	SLIM_ENTER(TWnd_UnlocateAuxData);

	TWnd_Unlocate(self);
}

void
TWnd_CreateGraphics(TWnd self, TGraphics *out_g)
{
	SLIM_ENTER(TWnd_CreateGraphics);

	TGraphics_Initialize(out_g);
	out_g->fScreen = TWnd_Screen(self);
	out_g->fFont = TWnd_Font(self);
	out_g->fCharset = TWnd_Charset(self);
	out_g->fColor = TWnd_ForegroundColor(self);
	out_g->fFontMetrics.fHeight = -1;
	out_g->fVisibleRegion = slim_nil;
	if (TWnd_IsShowing(self)) {
		TWnd_ContentLocX(self, &out_g->fXOrigin, &out_g->fYOrigin, TWnd_DesktopWnd(self));
		
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_GRAPHICS);
		out_g->fVisibleRegion = TWnd_CalcVisibleRegion(self, slim_true);
			/* ignore an error. the same as not-showing. */
		SLIM_FROM_POP();

		TWnd_FrameRectX(self, &out_g->fClipRect, TWnd_DesktopWnd(self));
		if (TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE) {
			TScreen_UnmaskRect(out_g->fScreen, &out_g->fClipRect);
			if (out_g->fVisibleRegion &&
					TScreen_MaskRegion(out_g->fScreen, out_g->fVisibleRegion)) {
				TRegion_Delete(out_g->fVisibleRegion);
				out_g->fVisibleRegion = slim_nil;
			}
		}
		TWnd_ContentRect(self, &out_g->fClipRect);
	}
}

void
TWnd_CreateTemporaryGraphics(TWnd self, TGraphics *out_g)
{
	SLIM_ENTER(TWnd_CreateTemporaryGraphics);

	TGraphics_Initialize(out_g);
	out_g->fScreen = TWnd_Screen(self);
	out_g->fFont = TWnd_Font(self);
	out_g->fCharset = TWnd_Charset(self);
	out_g->fColor = TWnd_ForegroundColor(self);
	out_g->fFontMetrics.fHeight = -1;
	out_g->fVisibleRegion = slim_nil;
}

void
TWnd_CreateFrameGraphics(TWnd self, TGraphics *out_g)
{
	SLIM_ENTER(TWnd_CreateFrameGraphics);

	TGraphics_Initialize(out_g);
	out_g->fScreen = TWnd_Screen(self);
	out_g->fFont = TWnd_Font(self);
	out_g->fCharset = TWnd_Charset(self);
	out_g->fColor = TWnd_ForegroundColor(self);
	out_g->fFontMetrics.fHeight = -1;
	out_g->fVisibleRegion = slim_nil;
	if (TWnd_IsShowing(self)) {
		TWnd_FrameLocX(self, &out_g->fXOrigin, &out_g->fYOrigin, TWnd_DesktopWnd(self));
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_GRAPHICS);
		out_g->fVisibleRegion = TWnd_CalcVisibleRegion(self, slim_false);
			/* ignore an error. the same as not-showing. */
		SLIM_FROM_POP();
		TWnd_FrameRectX(self, &out_g->fClipRect, TWnd_DesktopWnd(self));

		if (TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE) {
			TScreen_UnmaskRect(out_g->fScreen, &out_g->fClipRect);
			if (out_g->fVisibleRegion &&
					TScreen_MaskRegion(out_g->fScreen, out_g->fVisibleRegion)) {
				TRegion_Delete(out_g->fVisibleRegion);
				out_g->fVisibleRegion = slim_nil;
			}
		}

		TRect_Offset0(&out_g->fClipRect);
	}
}

void
TWnd_DisposeGraphics(TWnd self, TGraphics *in_g)
{
	SLIM_ENTER(TWnd_DisposeGraphics);

	if (in_g->fVisibleRegion != slim_nil) {
		TRegion_Delete(in_g->fVisibleRegion);
	}
}

void
TWnd_Disable(TWnd self)
{
	TWnd frame, wnd;
	TEvent e;

	SLIM_ENTER(TWnd_Disable);

	/* if self is already disabled, do nothing. */
	if (!TWnd_IsEnabled(self)) {
		return;
	}
	TWnd_OrFlag(self, WAVE_WNDFLAG_DISABLED);

	frame = TWnd_ParentFrame(self);
	if (frame != slim_nil && TWnd_FocusOwner(frame) == self) {
		wnd = TWnd_CheckFocusOwner(frame, self);
		if (frame == TWave_ActiveWnd(TWnd_Wave(self))) {
			TWnd_SetFocus(wnd);
		} else {
			TWnd_SetFocusOwner(frame, wnd);
		}
	}

	e.fID = SLIM_EVENT_DISABLE;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);
}

void
TWnd_Enable(TWnd self)
{
	TEvent e;

	SLIM_ENTER(TWnd_Enable);

	/* if self is already enabled, do nothing. */
	if (TWnd_IsEnabled(self)) {
		return;
	}
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_DISABLED);

	e.fID = SLIM_EVENT_ENABLE;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);
}

static void
TWnd_ShowWindow(TWnd self, slim_bool in_activate)
{
	TRect r;
	TWnd parent;

	SLIM_ENTER(TWnd_Show);

	parent = WndTree_Parent(self);
	if (!TWnd_IsChild(self)) {
		SLIM_ASSERT(SLIM_IF_THEN(parent == slim_nil, !TWnd_IsShowing(self)));
		if (TWnd_IsShowing(self)) {
			if (self == TWnd_DesktopWnd(self) || !in_activate) {
				return;
			}
			TWnd_Activate(self);
			return;
		}
		if (self != TWnd_DesktopWnd(self) && parent == slim_nil) {
			if (in_activate)
				TWnd_AddChild(TWnd_DesktopWnd(self), self, -1);
			else
				TWnd_AddChild(TWnd_DesktopWnd(self), self, 0);
		}
		TWnd_OrFlag(self, WAVE_WNDFLAG_VISIBLE);
		TWnd_ShowX(self);
		if (!(TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE)) {
			TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
			TScreen_UnmaskRect(TWnd_Screen(self), &r);
		}
		TWnd_FrameRectX(self, &r, self);
		TWnd_InvalRectX(self, &r);
		if (!in_activate)
			return;
		if (TWnd_FocusOwner(self) == slim_nil && TWnd_IsEnabled(self)) {
			TWnd_SetFocusOwner(self, self);
		}
		TWnd_Activate(self);
	} else if (!TWnd_IsShowing(self)) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_VISIBLE);
		if (parent != slim_nil && TWnd_IsShowing(parent)) {
			TWnd_ShowX(self);
			TWnd_FrameRectX(self, &r, self);
			TWnd_InvalRectX(self, &r);
		}
	}
}

void
TWnd_Show(TWnd self)
{
	TWnd_ShowWindow(self, slim_true);
}

void
TWnd_ShowNoActivate(TWnd self)
{
	TWnd_ShowWindow(self, slim_false);
}

void
TWnd_Hide(TWnd self)
{
	TWnd wnd, frame, focusowner;
	TWave *wave;
	TRect r;

	SLIM_ENTER(TWnd_Hide);

	wave = TWnd_Wave(self);
	if (self == TWnd_DesktopWnd(self)) {
		return;
	}
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) {
		TWnd_ScrollEndKnobDrag(self);
	}
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fRepeating) {
		TWnd_ScrollEndRepeat(self);
	}
	if (TWave_FrameCaptureWnd(wave) == self) {
		TWave_ReleaseFrameCapture(wave);
	}
	if (TWave_CaptureWnd(wave) == self) {
		TWave_ReleaseCapture(wave);
	}
	if (!TWnd_IsChild(self)) {
		if (!TWnd_IsShowing(self)) {
			SLIM_ASSERT(!TWnd_IsVisible(self));
			return;
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE) {
			TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
			TScreen_UnmaskRect(TWnd_Screen(self), &r);
		}
		TWnd_FrameRectX(self, &r, self);
		TWnd_InvalBehind(self, &r);
		TWnd_HideX(self);
		TWnd_AndFlag(self, ~WAVE_WNDFLAG_VISIBLE);

		if (TWave_ActiveWnd(wave) == self) {
			for (wnd = WndTree_LastChild(TWnd_DesktopWnd(self)); wnd != slim_nil; wnd = WndTree_PrevSibling(wnd)) {
				if (wnd != self && TWnd_IsShowing(wnd)) {
					break;
				}
			}
			if (wnd)
				TWnd_Activate(wnd);
		}
	} else {
		if (!TWnd_IsShowing(self)) {
			TWnd_AndFlag(self, ~WAVE_WNDFLAG_VISIBLE);
			return;
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE) {
			TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
			TScreen_UnmaskRect(TWnd_Screen(self), &r);
		}
		SLIM_ASSERT(TWnd_IsVisible(self));
		TWnd_FrameRectX(self, &r, self);
		TWnd_InvalBehind(self, &r);
		TWnd_HideX(self);
		TWnd_AndFlag(self, ~WAVE_WNDFLAG_VISIBLE);

		frame = TWnd_ParentFrame(self);
		SLIM_ASSERT(frame != slim_nil);
		focusowner = TWnd_FocusOwner(frame);
		if (focusowner == self || (focusowner != slim_nil && WndTree_IsAncestor(self, focusowner))) {
			wnd = TWnd_CheckFocusOwner(frame, self);
			if (frame == TWave_ActiveWnd(wave)) {
				TWnd_SetFocus(wnd);
			} else {
				TWnd_SetFocusOwner(frame, wnd);
			}
		}
	}
}

slim_bool
TWnd_Inside(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on content of self. */

	TRect r;

	SLIM_ENTER(TWnd_Inside);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_FrameRectX(self, &r, self);
	return TRect_IsPointIn(&r, in_x, in_y);
}

slim_bool
TWnd_InsideContent(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on content of self. */

	TRect r;

	SLIM_ENTER(TWnd_InsideContent);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TWnd_ContentRect(self, &r);
	return TRect_IsPointIn(&r, in_x, in_y);
}

TWnd
TWnd_FindAtPosition(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on content of self. */

	TWnd wnd, child;
	slim_int x, y;

	SLIM_ENTER(TWnd_FindAtPosition);

	if (!TWnd_IsShowing(self) || !TWnd_Inside(self, in_x, in_y)) {
		return slim_nil;
	}

	wnd = self;
	if (TWnd_InsideContent(self, in_x, in_y)) {
		for (child = WndTree_LastChild(self); child != slim_nil; child = WndTree_PrevSibling(child)) {
			/* (in_x, in_y) is local to content of self. now convert it to local to content of child. */
			x = in_x;
			y = in_y;
			TWnd_TransPoint(self, &x, &y, child);
			if (TWnd_IsShowing(child) && TWnd_Inside(child, x, y)) {
				wnd = TWnd_FindAtPosition(child, x, y); /* recurse */
				SLIM_ASSERT(wnd != slim_nil);
				break;
			}
		}
	} else {
		/* in the frame area of self. */
	}
	return wnd;
}

TWnd
TWnd_FindNeedPaint(TWnd self)
{
	TWnd wnd, child;

	SLIM_ENTER(TWnd_FindNeedPaint);

	if (!TWnd_IsShowing(self)) {
		return slim_nil;
	}
	if (!TRegion_IsEmpty(TWnd_UpdateRegion(self))) {
		return self;
	}

	for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
	/*for (child = WndTree_LastChild(self); child != slim_nil; child = WndTree_PrevSibling(child)) {*/
		wnd = TWnd_FindNeedPaint(child); /* recurse */
		if (wnd != slim_nil) {
			return wnd;
		}
	}
	return slim_nil;
}

void
TWave_DesktopWnd_SetNeedPaint(TWave *in_wave, TWnd self, slim_bool in_flag)
{
	iTWnd *wnd;
	TWnd desktop;

	SLIM_ENTER(TWave_DesktopWnd_SetNeedPaint);

	desktop = TWnd_DesktopWnd(self);
	SLIM_ASSERT(desktop != slim_nil);

	wnd = TWnd_Locate(desktop);
	if (in_flag)
		wnd->fFlag |= WAVE_WNDFLAG_NEEDPAINT;
	else
		wnd->fFlag &= ~WAVE_WNDFLAG_NEEDPAINT;
	TWnd_Unlocate(desktop);
}

slim_bool
TWave_DesktopWnd_NeedPaint(TWave *in_wave, TWnd self)
{
	TWnd desktop;
	slim_bool flag;

	SLIM_ENTER(TWave_DesktopWnd_NeedPaint);

	desktop = TWnd_DesktopWnd(self);
	SLIM_ASSERT(desktop != slim_nil);

	flag = (TWnd_Locate(desktop)->fFlag & WAVE_WNDFLAG_NEEDPAINT) ? slim_true : slim_false;
	TWnd_Unlocate(desktop);

	return flag;
}

TWnd
TWave_DesktopWnd_FindNeedPaint(TWave *in_wave)
{
	TWnd desktop;

	SLIM_ENTER(TWave_DesktopWnd_FindNeedPaint);

	desktop = TWave_FirstDesktopWnd(in_wave);
	while (desktop != slim_nil) {
		if (TWave_DesktopWnd_NeedPaint(in_wave, desktop))
			break;
		desktop = TWave_NextDesktopWnd(in_wave, desktop);
	}
	return desktop;
}

/*
RETURN VALUE:
  slim_true  need propergate.
  slim_false don't propergate.
*/
static slim_bool
TWnd_InvalRectOne(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on desktop */
	TRegionVisit visit;
	TRegion update;
	slim_bool empty;
	TRect r, cr, *rp;
	TWnd desktop;

	empty = slim_false;
	desktop = TWnd_DesktopWnd(self);
	TWnd_FrameRectX(self, &cr, desktop);

	if (TRect_IntersectRect(&cr, in_r, &r)){
		update = TWnd_UpdateRegion(self);
		if (TRegion_Length(update) == 1){
			if (TRegion_BeginVisit(update, &visit)) {
				rp = TRegion_VisitFirst(update, &visit);
				if (TRect_IsRectIn(rp, &r)) {
					TRegion_EndVisit(update, &visit);
					return slim_true;
				}
				if (TRect_IsRectIn(&r, rp)) {
					empty = slim_true;
				}
				TRegion_EndVisit(update, &visit);
			}
		}
		if (!empty && TRect_IsEqual(&cr, &r)){
			empty = slim_true;
		}

		if (empty){
			TRegion_MakeEmpty(update);
		}
		return TRegion_AddRect(update, &r); /* mem error. stop propergate. */		
	}
	return slim_false;
}

static slim_bool
TWnd_InvalRectChildren(TWnd self, TRect *in_r, slim_bool in_force_inval)
{
	/* coordinate of in_r is based on desktop */
	TWnd child;
	slim_int flag;

	SLIM_ENTER(TWnd_InvalRectChildren);

	flag = TWnd_Flag(self);

	if (!(flag & WAVE_WNDFLAG_SHOWING)){
		return slim_false;
	}

	if (!in_force_inval && !(flag & WAVE_WNDFLAG_TRANSPARENT)){
		return slim_false;
	}

	if (TWnd_InvalRectOne(self, in_r)){
		/* invalidate child windows */
		child = TWnd_LastChild(self);
		while (child){
			in_force_inval |= TWnd_InvalRectChildren(child, in_r, in_force_inval);
			child = TWnd_PrevSibling(child);
		}
		return slim_true;
	}
	return slim_false;
}

static void
TWnd_InvalRectLow(TWnd self, TRect *in_r, slim_bool in_force_inval)
{
	/* coordinate of in_r is based on content of self. */
	TRect r, cr;
	TWnd desktop, child, sibling, parent, wnd;

	SLIM_ENTER(TWnd_InvalRectLow);

	if (!TWnd_IsShowing(self)){
		return;
	}

	desktop = TWnd_DesktopWnd(self);

	TRect_SetRect(&r, in_r);
	TWnd_TransRect(self, &r, desktop);

	/* propagate to parent window */
	parent = self;
	while (parent != desktop){
		TWnd_FrameRectX(parent, &cr, desktop);
		if (!TRect_IntersectRect(&cr, &r, &r)){
			/* frame rect is clipped by parent windows */
			return;
		}
		if (!(TWnd_Flag(parent) & WAVE_WNDFLAG_TRANSPARENT)){
			/*  stop propagate. */
			break;
		}
		parent = TWnd_Parent(parent);
	}

#ifdef WAVE_CONFIG_MAX_REGION_COMPLEXITY
	{
		TRegion update;

		update = TWnd_UpdateRegion(parent);
		if (TRegion_Length(update) > WAVE_CONFIG_MAX_REGION_COMPLEXITY) {
			/* It's too complex.  For effeciency,  update window frame instead. */
			TRegion_MakeEmpty(update);
			TWnd_FrameRectX(parent, &r, desktop);
			if (!TRegion_AddRect(update, &r)){
				return; /* mem error. stop invalidate rect. */
			}
		}
	}
#endif

	/* calc visible invalidate area. */
	wnd = parent;
	while (wnd != slim_nil){
		TWnd_FrameRectX(wnd, &cr, desktop);
		if (!TRect_IntersectRect(&cr, &r, &r)){
			/* frame rect is clipped by parent windows */
			return;
		}
		wnd = TWnd_Parent(wnd);
	}

	/* propagate to parent's younger brother window */
	if (parent != desktop){
		wnd = TWnd_Parent(parent);
		while (wnd != desktop){
			sibling = TWnd_NextSibling(wnd);
			while (sibling){
				if ((TWnd_Flag(sibling) & (WAVE_WNDFLAG_TRANSPARENT | WAVE_WNDFLAG_SHOWING))
					 == (WAVE_WNDFLAG_TRANSPARENT | WAVE_WNDFLAG_SHOWING)){
					TWnd_FrameRectX(sibling, &cr, desktop);
					if (TRect_IntersectRect(&r, &cr, &cr)){
						parent = wnd;
						break;
					}
				}
				sibling = TWnd_NextSibling(sibling);
			}
			wnd = TWnd_Parent(wnd);
		}
	}


	/* invalidate self */
	if (TWnd_InvalRectOne(parent, &r)){
		if (parent != desktop){
			/* invalidate younger brother. (don't need propagate elder brother) */
			sibling = TWnd_LastChild(TWnd_Parent(parent));
			while (sibling != parent){
				in_force_inval |= TWnd_InvalRectChildren(sibling, &r, in_force_inval);
				sibling = TWnd_PrevSibling(sibling);
			}
		}

		/* invalidate child windows */
		child = TWnd_LastChild(parent);
		while (child){
			in_force_inval |= TWnd_InvalRectChildren(child, &r, in_force_inval);
			child = TWnd_PrevSibling(child);
		}
		TWave_DesktopWnd_SetNeedPaint(TWnd_Wave(self), self, slim_true);
	}
}

void
TWnd_InvalRect(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on content of self. */
	SLIM_ENTER(TWnd_InvalRect);

	TWnd_InvalRectLow(self, in_r, slim_true);
}

void
TWnd_InvalRectX(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on content of self. */
	SLIM_ENTER(TWnd_InvalRectX);

	TWnd_InvalRectLow(self, in_r, slim_true);
}

void
TWnd_ValidateRect(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on content of self. */

	TRect r;

	SLIM_ENTER(TWnd_ValidateRect);

	TRect_SetRect(&r, in_r);
	TWnd_TransRect(self, &r, TWnd_DesktopWnd(self));
	SLIM_VERIFY(TRegion_SubRect(TWnd_UpdateRegion(self), &r)); /* Ugh!: mem error */
}

static void
TWnd_UpdateOne(TWnd self)
{
	TEvent e;
	TGraphics g;

	e.fTarget = self;
	e.fArg = (slim_opaque)&g;
	if (TWnd_NeedFramePaint(self)) {
		e.fID = SLIM_EVENT_FRAMEPAINT;
		TWnd_BeginFramePaint(self, &g);
		TWnd_SendEvent(self, &e);
		TWnd_EndFramePaint(self, &g);
	}
	if (!TRegion_IsEmpty(TWnd_UpdateRegion(self))) {
		e.fID = SLIM_EVENT_PAINT;
		TWnd_BeginPaint(self, &g);
		TWnd_SendEvent(self, &e);
		TWnd_EndPaint(self, &g);
	}	
}

static void
TWnd_UpdateChildren(TWnd self)
{
	TWnd child;

	SLIM_ENTER(TWnd_UpdateChildren);
	
	TWnd_UpdateOne(self);

	/* update child windows */
	child = TWnd_FirstChild(self);
	while (child){
		TWnd_UpdateChildren(child);
		child = TWnd_NextSibling(child);
	}
}

void
TWnd_Update(TWnd self)
{
	TWnd parent, sibling;

	SLIM_ENTER(TWnd_Update);

	if (TWnd_Flag(self) & WAVE_WNDFLAG_TRANSPARENT){
		parent = TWnd_Parent(self);
		if (parent){
			/* update parent windows */
			TWnd_Update(parent);

			/* update prev siblings */
			sibling = TWnd_FirstChild(parent);
			while (sibling && sibling != self){
				TWnd_UpdateChildren(sibling);
				sibling = TWnd_NextSibling(sibling);
			}
		}
	}
	TWnd_UpdateOne(self);
}

void
TWnd_UpdateX(TWnd self)
{
	SLIM_ENTER(TWnd_UpdateX);

	TWave_Event_FlushPaintEvent(TWnd_Wave(self));
}

void
TWnd_Move(TWnd self, slim_int in_x, slim_int in_y)
{
	TRect r;

	SLIM_ENTER(TWnd_Move);

	TWnd_BoundRect(self, &r);
	if (r.fX != in_x || r.fY != in_y) {
		r.fX = in_x;
		r.fY = in_y;
		TWnd_Reshape(self, &r);
	}
}

void
TWnd_Offset(TWnd self, slim_int in_dx, slim_int in_dy)
{
	TRect r;

	SLIM_ENTER(TWnd_Offset);

	TWnd_BoundRect(self, &r);
	if (in_dx != 0 || in_dy != 0) {
		r.fX += in_dx;
		r.fY += in_dy;
		TWnd_Reshape(self, &r);
	}
}

void
TWnd_Resize(TWnd self, slim_int in_width, slim_int in_height)
{
	TRect r;

	SLIM_ENTER(TWnd_Resize);

	TWnd_BoundRect(self, &r);
	if (r.fWidth == in_width && r.fHeight == in_height)
		return;
	r.fWidth = in_width;
	r.fHeight = in_height;

	/* Ugh!: correct to 0 if minus. all right? */
	if (r.fWidth < 0) {
		r.fWidth  = 0;
	}
	if (r.fHeight < 0) {
		r.fHeight = 0;
	}

	TWnd_Reshape(self, &r);
}

void
TWnd_Reshape(TWnd self, TRect *in_r)
{
	/* coordinate of in_r is based on content of parent. */

	iTWnd *iself;
	TRect bound[2]; /* [0] is old bound rect, [1] is new bound rect. */
	TRect ra[4];
	slim_int dx, dy, n;
	TWnd parent;
	TEvent e;

	SLIM_ENTER(TWnd_Reshape);

	SLIM_ASSERT(self != TWnd_DesktopWnd(self));
	parent = WndTree_Parent(self);
	SLIM_ASSERT(parent != slim_nil);
	TWnd_FrameRectX(self, &bound[0], parent);
	/* if neither a position nor size is changed, do nothing. */
	if (TRect_IsEqual(&bound[0], in_r)) {
		return;
	}
	if (TWnd_IsShowing(self)) {
		TScreen_UnmaskRect(TWnd_Screen(self), &bound[0]);
		/* invalidate each window's area that intersect self in rear than self. */
		n = TRect_SubRect(&bound[0], in_r, ra);
		while (n-- > 0) {
			TWnd_TransRect(parent, &ra[n], self);
			TWnd_InvalBehind(self, &ra[n]);
		}
	}
	/* adjust self's size. */
	iself = TWnd_Lock(self);
	TRect_SetRect(&iself->fBoundRect, in_r);
	TRect_SetRect(&iself->fFrameRect, in_r);
	TRect_SetRect(&bound[1], in_r);
	TWnd_TransRect(parent, &iself->fFrameRect, TWnd_DesktopWnd(self));
	TWnd_CalcContentRect(self);
	TWnd_Unlock(self);
	/* adjust position of self's descendant. */
	dx = bound[1].fX - bound[0].fX;
	dy = bound[1].fY - bound[0].fY;
	if (dx != 0 || dy != 0) {
		TWnd_MoveChildren(self, dx, dy);
	}
	/* send reshape event. */
	e.fID = SLIM_EVENT_RESHAPE;
	e.fTarget = self;
	e.fArg = (slim_opaque)&bound[0]; /* coordinate of bound[0] and bound[1] are based on content of parent. */
	TWnd_SendEvent(self, &e);

	if (TWnd_IsShowing(self)) {
		/* invalidate self and self's descendant. */
		TWnd_TransRect(parent, &bound[1], self);
		TWnd_InvalRectX(self, &bound[1]); /* Ugh!: be more efficient by thinking visible. */
	}
}

void
TWnd_AddChild(TWnd self, TWnd in_child, slim_int in_pos)
{
	TWnd wnd;
	iTWnd *ichild;

	SLIM_ENTER(TWnd_AddChild);

	/* can not add child to desktop. */
	SLIM_ASSERT(SLIM_IF_THEN(TWnd_IsChild(in_child), self != TWnd_DesktopWnd(self)));
	/* can add not-child only to desktop. */
	SLIM_ASSERT(SLIM_IF_THEN(!TWnd_IsChild(in_child), self == TWnd_DesktopWnd(self)));
	/* check loop related to parent and child. */
	SLIM_ASSERT(!WndTree_IsDescendant(self, in_child));

	/* if in_child has parent, remove in_child from parent. */
	/* (remove it surely even if parent is self. because position may change.) */
	wnd = WndTree_Parent(in_child);
	if (wnd != slim_nil) {
		TWnd_RemoveChild(wnd, in_child);
	}
	/* add in_child to self. */
	wnd = WndTree_NthChild(self, in_pos);
	if (wnd != slim_nil) {
		WndTree_ChainChildBefore(self, wnd, in_child);
	} else {
		WndTree_ChainChildLast(self, in_child);
	}
	TWnd_SetScreen(in_child, TWnd_Screen(self));

	/* calculate Frame/Content rect */
	ichild = TWnd_Lock(in_child);
	TRect_SetRect(&ichild->fFrameRect, &ichild->fBoundRect);
	TWnd_TransRect(self, &ichild->fFrameRect, TWnd_DesktopWnd(self));
	TWnd_Unlock(in_child);
	TWnd_CalcContentRect(in_child);

	/* show in_child, if self is showing and in_child is visible. */
	if (TWnd_IsShowing(self) && TWnd_IsVisible(in_child)) {
#ifndef SLIM_CONFIG_USE_HBBTV
		TWnd_Show(in_child);
#else
		/*TWnd_Show(in_child); we need to be able to show explicitly */
#endif /*SLIM_CONFIG_USE_HBBTV*/
	}
}

void
TWnd_RemoveChild(TWnd self, TWnd in_child)
{
	SLIM_ENTER(TWnd_RemoveChild);

	SLIM_ASSERT(WndTree_Parent(in_child) == self);
	if (TWnd_IsShowing(in_child)) {
		SLIM_ASSERT(TWnd_IsVisible(self));
		TWnd_Hide(in_child);
		/* hold in_child's visible, when self isn't desktop(in other words, in_child isn't parent-frame). */
		/* because in_child should be showed when it is added to showing-parent. */
		if (self != TWnd_DesktopWnd(self)) {
			SLIM_ASSERT(TWnd_IsChild(in_child));
			TWnd_OrFlag(in_child, WAVE_WNDFLAG_VISIBLE);
		}
	}
	WndTree_Unchain(in_child);
}

void
TWnd_Activate(TWnd self)
{
	TRect frame, r;
	TWnd sibling;
	slim_bool floatingself;

	SLIM_ENTER(TWnd_Activate);

	/* if self is already active window, do nothing. */
	if (self == TWave_ActiveWnd(TWnd_Wave(self))) {
		return;
	}
	/* desktop can't become active window. */
	if (self == TWnd_DesktopWnd(self)) {
		return;
	}
	/* exchange active desktop */
	TWave_SetActiveDesktopWnd(TWnd_Wave(self), TWnd_DesktopWnd(self));

	if (self != slim_nil) {
		SLIM_ASSERT(TWnd_IsShowing(self));
		SLIM_ASSERT(!TWnd_IsChild(self));
		/* invalidate self's area that intersect siblings in front than self. include self's descendant, too. */
		TWnd_FrameRectX(self, &frame, TWnd_DesktopWnd(self));
		floatingself = TWnd_IsFloating(self);
		if (floatingself && TWnd_Flag(self) & WAVE_WNDFLAG_PEEPHOLE)
			TScreen_MaskRect(TWnd_Screen(self), &frame);
		for (sibling = WndTree_NextSibling(self); sibling != slim_nil; sibling = WndTree_NextSibling(sibling)) {
			if (floatingself || !TWnd_IsFloating(sibling)) {
				if (TWnd_IsShowing(sibling)) {
					TWnd_FrameRectX(sibling, &r, TWnd_DesktopWnd(self));
					if (TRect_IntersectRect(&frame, &r, &r)) {
						TWnd_TransRect(TWnd_DesktopWnd(self), &r, self);
						TWnd_InvalRectX(self, &r);
					}
				}
			}
		}
		/* move self to the front so far as it is possible. */
		WndTree_Unchain(self);
		sibling = slim_nil;
		if (!floatingself) {
			for (sibling = WndTree_FirstChild(TWnd_DesktopWnd(self)); sibling != slim_nil; sibling = WndTree_NextSibling(sibling)) {
				if (TWnd_IsFloating(sibling)) {
					break;
				}
			}
		}
		if (sibling != slim_nil) {
			WndTree_ChainChildBefore(TWnd_DesktopWnd(self), sibling, self);
		} else {
			WndTree_ChainChildLast(TWnd_DesktopWnd(self), self);
		}
	} else {
		/* taking active away from everybody.... */
	}
	/* send inactive-active activate event pair. */
	Wnd_SendActivateEvents(TWnd_Wave(self), TWave_ActiveWnd(TWnd_Wave(self)), self);
}

void
TWnd_SetFocus(TWnd self)
{
	TWnd frame;

	SLIM_ENTER(TWnd_SetFocus);

	/* if self is already focus window, do nothing. */
	if (self == TWave_FocusWnd(TWnd_Wave(self))) {
		return;
	}
	/* desktop can't become focus window. */
	if (self == TWnd_DesktopWnd(self)) {
		return;
	}
	/* exchange active desktop */
	TWave_SetActiveDesktopWnd(TWnd_Wave(self), TWnd_DesktopWnd(self));

	if (self != slim_nil) {
		/* not-showing or not-enabled window can't become focus window. */
		SLIM_ASSERT(TWnd_IsShowing(self) && TWnd_IsEnabled(self));
		/* if self's parentframe is not active, just set up self as focusowner. */ 
		frame = TWnd_ParentFrame(self);
		SLIM_ASSERT(frame != slim_nil);
		if (frame != TWave_ActiveWnd(TWnd_Wave(self))) {
			TWnd_SetFocusOwner(frame, self);
			return;
		}
	} else {
		/* taking focus away from everybody... */
	}
	/* send lost-got focus event pair. */
	Wnd_SendFocusEvents(TWnd_Wave(self), TWave_FocusWnd(TWnd_Wave(self)), self);
}

slim_bool
TWnd_SendEvent(TWnd self, TEvent *in_event)
{
	TEvent e;
	TWnd parent;
	WndBehaviorProc proc;
	slim_handle accel;

	SLIM_ENTER(TWnd_SendEvent);

	slim_memcpy(&e, in_event, sizeof(e));	
	while (self != slim_nil) {
		accel = TWnd_Accelerators(self);
		if (accel){
			/* pre translate key event */
			TWnd_HandleAccelerators(self, &e, slim_handle_locate(accel));
			slim_handle_unlocate(accel);
		}
		
		/* Ugh!!: inline version of TWnd_UserBehaviorProc() for speed */
		proc = TWnd_Locate(self)->fUserBehaviorProc;
		TWnd_Unlocate(self);
		if (proc == slim_nil) {
			proc = TWnd_ClassBehaviorProc(self);
		}
		if ((*proc)(self, &e)) {
			return slim_true;
		}

		/* the followings are non-bubbling events. */
		if (e.fID == SLIM_EVENT_INITIALIZE) {
			return slim_false;
		}
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_FINALIZE);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_CALCCONTENTRECT);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_ACTIVATE);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_DEACTIVATE);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_FRAMEACTIVATE);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_FRAMEDEACTIVATE);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_PAINT);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_FRAMEPAINT);
		SLIM_ASSERT(in_event->fID != SLIM_EVENT_BEGINDIALOG);

		parent = WndTree_Parent(self);
		if (parent != slim_nil) {
			/* (e.fX, e.fY) is local to content of self. now convert it to local to content of parent. */
			TWnd_TransPoint(self, &e.fX, &e.fY, parent);
		}
		self = parent;
	}
	return slim_false;
}

slim_bool
TWnd_SendSysEvent(TWnd self, TEvent *in_event)
{
	TEvent e;
	TWnd wnd, active;
	slim_int x, y;
	TGraphics g;

	SLIM_ENTER(TWnd_SendSysEvent);

	SLIM_ASSERT(self == in_event->fTarget);
	active = TWave_ActiveWnd(TWnd_Wave(self));
	slim_memcpy(&e, in_event, sizeof(e));
	switch (in_event->fID) {
	case SLIM_EVENT_PAINT:
		e.fArg = (slim_opaque)&g;
		in_event->fArg = (slim_opaque)&g;
		if (TWnd_NeedFramePaint(self)) {
			e.fID = SLIM_EVENT_FRAMEPAINT;
			TWnd_BeginFramePaint(self, &g);
			TWnd_SendEvent(self, &e);
			TWnd_EndFramePaint(self, &g);
		}
		if (!TRegion_IsEmpty(TWnd_UpdateRegion(self))) {
			TWnd_BeginPaint(self, &g);
			TWnd_SendEvent(self, in_event);
			TWnd_EndPaint(self, &g);
		}
		return slim_true;
	case SLIM_EVENT_MOUSEDOWN:
		wnd = TWnd_ParentFrame(self);
		SLIM_ASSERT(SLIM_IF_THEN(wnd == slim_nil, TWnd_DesktopWnd(self) == self));
		if (active != wnd && active != slim_nil && TWnd_IsModal(active)) {
			return slim_true;
		}
		if (TWnd_IsEnabled(self) && TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event)) {
			TWnd_SetFocus(self);
		}
		if (wnd != slim_nil && active != wnd) {
			TWnd_Activate(wnd);
		}
		if (TWnd_InsideContent(self, in_event->fX, in_event->fY)) {
			TWnd_SendEvent(self, in_event);
		} else {
			e.fID = SLIM_EVENT_FRAMEMOUSEDOWN;
			/* (event.fX, event.fY) is local to conten of event.fTarget, now convert it to local to frame of event.fTarget. */
			TWnd_FrameLocX(self, &x, &y, self);
			e.fX -= x;
			e.fY -= y;
			TWnd_SendEvent(self, &e);
		}
		return slim_true;
	case SLIM_EVENT_MOUSEUP:
		wnd = TWnd_ParentFrame(self);
		SLIM_ASSERT(SLIM_IF_THEN(wnd == slim_nil, TWnd_DesktopWnd(self) == self));
		if (active != wnd && active != slim_nil && TWnd_IsModal(active)) {
			return slim_true;
		}
		if (TWave_FrameCaptureWnd(TWnd_Wave(self)) ||
			!TWnd_InsideContent(self, in_event->fX, in_event->fY)) {
			e.fID = SLIM_EVENT_FRAMEMOUSEUP;
			/* (event.fX, event.fY) is local to conten of event.fTarget. now convert it to local to frame of event.fTarget. */
			TWnd_FrameLocX(self, &x, &y, self);
			e.fX -= x;
			e.fY -= y;
			TWnd_SendEvent(self, &e);
		} else {
			TWnd_SendEvent(self, in_event);
		}
		return slim_true;
	case SLIM_EVENT_MOUSEMOVE:
		if (in_event->fArg != 0) {
			if (TWave_CaptureWnd(TWnd_Wave(self)) != slim_nil) {
				if ((TWnd)in_event->fArg == self) {
					e.fID = SLIM_EVENT_MOUSEEXIT;
					e.fTarget = (TWnd)in_event->fArg;
					e.fX = in_event->fX;
					e.fY = in_event->fY;
					TWnd_SendEvent(e.fTarget, &e);
				} else {
					e.fID = SLIM_EVENT_MOUSEENTER;
					e.fTarget = self;
					e.fX = in_event->fX;
					e.fY = in_event->fY;
					TWnd_SendEvent(e.fTarget, &e);
				}
			} else {
				e.fID = SLIM_EVENT_MOUSEEXIT;
				e.fTarget = (TWnd)in_event->fArg;
				e.fX = in_event->fX;
				e.fY = in_event->fY;
				TWnd_SendEvent(e.fTarget, &e);
				e.fID = SLIM_EVENT_MOUSEENTER;
				e.fTarget = self;
				e.fX = in_event->fX;
				e.fY = in_event->fY;
				TWnd_SendEvent(e.fTarget, &e);
			}
		}
		if (TWave_FrameCaptureWnd(TWnd_Wave(self)) ||
			!TWnd_InsideContent(self, in_event->fX, in_event->fY)) {
			e.fID = SLIM_EVENT_FRAMEMOUSEMOVE;
			/* (event.fX, event.fY) is local to conten of event.fTarget. now convert it to local to frame of event.fTarget. */
			TWnd_FrameLocX(self, &x, &y, self);
			e.fX -= x;
			e.fY -= y;
			TWnd_SendEvent(self, &e);
		} else {
			TWnd_SendEvent(self, in_event);
		}
		return slim_true;
	case SLIM_EVENT_MOUSEWHEEL:
		wnd = TWnd_ParentFrame(self);
		SLIM_ASSERT(SLIM_IF_THEN(wnd == slim_nil, TWnd_DesktopWnd(self) == self));
		if (active != wnd && active != slim_nil && TWnd_IsModal(active)) {
			return slim_true;
		}
		if (TWave_FrameCaptureWnd(TWnd_Wave(self))) {
			e.fID = SLIM_EVENT_FRAMEMOUSEWHEEL;
			/* (event.fX, event.fY) is local to conten of event.fTarget, now convert it to local to frame of event.fTarget. */
			TWnd_FrameLocX(self, &x, &y, self);
			e.fX -= x;
			e.fY -= y;
			TWnd_SendEvent(self, &e);
		} else {
			TWnd_SendEvent(self, in_event);
		}
		return slim_true;
	case SLIM_EVENT_KEYPRESS:
	case SLIM_EVENT_KEYRELEASE:
		TWnd_SendEvent(self, in_event);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
		if (in_event->fID == SLIM_EVENT_KEYRELEASE) {
			/* update guidance */
			/* SLIM_DP(("*** POST SLIM_EVENT_UPDATEGUIDANCE : %08x", self)); */
			e.fID = SLIM_EVENT_UPDATEGUIDANCE;
			e.fTarget = self;
			e.fKeyCode = SLIM_GUIDANCE_NONE;
			e.fKeyChar = SLIM_GUIDANCE_NONE;
			TWnd_SendEvent(self, &e);
		}
#endif
		return slim_true;
	}

	return slim_false;
}

void
TWnd_PostEvent(TWnd self, TEvent *in_event)
{
	TEvent e;

	SLIM_ENTER(TWnd_PostEvent);

	e = *in_event;
	e.fTarget = self;
	TWave_Event_AppendEvent(TWnd_Wave(self), &e);
}

void
TWnd_SetCapture(TWnd self)
{
	SLIM_ENTER(TWnd_SetCapture);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == slim_nil);
	SLIM_ASSERT(TWave_FrameCaptureWnd(TWnd_Wave(self)) == slim_nil);
	SLIM_ASSERT(TWnd_IsShowing(self));
	TWave_CaptureWnd(TWnd_Wave(self)) = self;
}

void
TWnd_SetFrameCapture(TWnd self)
{
	SLIM_ENTER(TWnd_SetFrameCapture);

	SLIM_ASSERT(TWave_FrameCaptureWnd(TWnd_Wave(self)) == slim_nil);
	SLIM_ASSERT(TWnd_IsShowing(self));
	TWave_FrameCaptureWnd(TWnd_Wave(self)) = self;
}

void
TWave_ReleaseCapture(TWave *in_wave)
{
	SLIM_ENTER(TWave_ReleaseCapture);

	SLIM_ASSERT(in_wave->fCaptureWnd);
	in_wave->fCaptureWnd = slim_nil;
}

void
TWave_ReleaseFrameCapture(TWave *in_wave)
{
	SLIM_ENTER(TWave_ReleaseFrameCapture);

	SLIM_ASSERT(in_wave->fFrameCaptureWnd);
	in_wave->fFrameCaptureWnd = slim_nil;
}

void
TWave_CancelModalState(TWave *in_wave, slim_bool in_state, slim_opaque in_result)
{
	in_wave->fCancelModalState = in_state;
	in_wave->fCancelModalStateResult = in_result;
}

slim_opaque
TWnd_DoModal(TWnd self)
{
	TEvent e;
	slim_opaque ret;
	TWave *wave;
	slim_int idle;

	SLIM_ENTER(TWnd_DoModal);

	wave = TWnd_Wave(self);
	idle = (TWave_ModalProgressProc(wave) == slim_nil) ? -1 : 0;
	TWnd_BeginDialog(self);
	while (TWnd_IsModal(self)) {
		if (wave->fCancelModalState) {
			TWnd_EndDialog(self, wave->fCancelModalStateResult);
			break;
		}
		if (TWave_Event_GetNextEvent(wave, &e, idle)){
			TWave_Event_DeliverEvent(wave, &e);
			idle = (TWave_ModalProgressProc(wave) == slim_nil) ? -1 : 0;
		} else if (TWave_ModalProgressProc(wave)) {
			idle = (*TWave_ModalProgressProc(wave))(wave, (wave)->fModalProgressArg);
		}
	}
	TWnd_Hide(self);
	ret = TWnd_Locate(self)->fModalResult;
	TWnd_Unlocate(self);
	return ret;
}

slim_bool
TWnd_BeginDialog(TWnd self)
{
	TEvent e;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWave *wave;
#endif

	SLIM_ENTER(TWnd_BeginDialog);

	SLIM_ASSERT(!TWnd_IsShowing(self));
	TWnd_OrFlag(self, WAVE_WNDFLAG_MODAL);
	TWnd_Show(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	wave = TWnd_Wave(self);
#else
	TWnd_Wave(self);
#endif

	e.fID = SLIM_EVENT_BEGINDIALOG;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);

	return slim_true;
}

void
TWnd_EndDialog(TWnd self, slim_opaque in_result)
{
	TEvent e;
	SLIM_ENTER(TWnd_EndDialog);

	TWnd_Hide(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_MODAL);
	TWnd_Locate(self)->fModalResult = in_result;
	TWnd_Unlocate(self);

	e.fID = SLIM_EVENT_ENDDIALOG;
	e.fTarget = self;
	e.fArg = in_result;
	TWnd_SendEvent(self, &e);
}

slim_opaque
TWnd_ModalResult(TWnd self)
{
	slim_opaque ret;
	ret = TWnd_Locate(self)->fModalResult;
	TWnd_Unlocate(self);

	return ret;
}

TWnd
TWnd_ParentFrame(TWnd self)
{
	SLIM_ENTER(TWnd_ParentFrame);

	if (self == TWnd_DesktopWnd(self)) {
		return slim_nil;
	}
	while (TWnd_IsChild(self)) {
		self = WndTree_Parent(self);
		if (self == slim_nil) {
			return slim_nil;
		}
	}
	return self;
}

TWnd
TWnd_Parent(TWnd self)
{
	SLIM_ENTER(TWnd_Parent);

	return WndTree_Parent(self);
}

TWnd
TWnd_FirstChild(TWnd self)
{
	SLIM_ENTER(TWnd_FirstChild);

	return WndTree_FirstChild(self);
}

TWnd
TWnd_LastChild(TWnd self)
{
	SLIM_ENTER(TWnd_LastChild);

	return WndTree_LastChild(self);
}

TWnd
TWnd_NextSibling(TWnd self)
{
	SLIM_ENTER(TWnd_NextSibling);

	return WndTree_NextSibling(self);
}

TWnd
TWnd_PrevSibling(TWnd self)
{
	SLIM_ENTER(TWnd_PrevSibling);

	return WndTree_PrevSibling(self);
}

/* the followings relate to scrollbar. */

/* function */

static slim_bool
TWnd_ScrollSetPosWithDenomX(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max, slim_int in_denom, slim_bool in_invalall)
{
	iTWnd *iself;
	TRect ra[WAVE_SCROLLRECTS];
	slim_bool needinval;

	SLIM_ENTER(TWnd_ScrollSetPosWithDenomX);

	needinval = slim_false;
	iself = TWnd_Locate(self);

	SLIM_ASSERT( in_min >= 0 && in_min <= in_denom && in_max >= 0 && in_max <= in_denom);
	
	if (in_denom <= 0) {
		SLIM_DP(("[WAVE Warning] The arg in_denom of TWnd_ScrollPosWithDenomX() need to be bigger than 0"));
		return slim_false;
	}

	if (in_horizontal) {
		SLIM_ASSERT((iself->fFlag & WAVE_WNDFLAG_HSCROLL) != 0);
		if (iself->fScrollHPosMin != in_min || iself->fScrollHPosMax != in_max || iself->fScrollHDenom != in_denom) {
			iself->fScrollHPosMin = in_min;
			iself->fScrollHPosMax = in_max;
			iself->fScrollHDenom = in_denom;
			needinval = slim_true;
		}
	} else {
		SLIM_ASSERT((iself->fFlag & WAVE_WNDFLAG_VSCROLL) != 0);
		if (iself->fScrollVPosMin != in_min || iself->fScrollVPosMax != in_max || iself->fScrollVDenom != in_denom) {
			iself->fScrollVPosMin = in_min;
			iself->fScrollVPosMax = in_max;
			iself->fScrollVDenom = in_denom;
			needinval = slim_true;
		}
	}
	TWnd_Unlocate(self);
	if (needinval && TWnd_IsShowing(self)) {
		if (TWnd_ScrollBarRects(self, in_horizontal, slim_true, &ra[0])) {
			TWnd_InvalRect(self, &ra[WAVE_SCROLLRECT_SHAFT]);
			if (in_invalall) {
				TWnd_InvalRect(self, &ra[WAVE_SCROLLRECT_LESSBUTTON]);
				TWnd_InvalRect(self, &ra[WAVE_SCROLLRECT_MOREBUTTON]);
			}
		}
	}
	return needinval;
}

static slim_bool
TWnd_ScrollSetPosX(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max, slim_bool in_invalall)
{
	slim_int denom;

	SLIM_ENTER(TWnd_ScrollSetPosX);
	
	if (in_horizontal) {
		denom = TWnd_ScrollHRes(self);
	} else {
		denom = TWnd_ScrollVRes(self);
	}
	
	return TWnd_ScrollSetPosWithDenomX(self, in_horizontal, in_min, in_max, denom, in_invalall);
}

static slim_bool
TWnd_ScrollCanScroll(TWnd self, slim_bool in_horizontal)
{
	slim_int min, max, denom;

	SLIM_ENTER(TWnd_ScrollCanScroll);

	TWnd_ScrollPosWithDenom(self, in_horizontal, &min, &max, &denom);
	if (min == 0 && (max == 0 || max == denom)) {
		return slim_false;
	}
	return slim_true;
}

static void
TWnd_ScrollStartKnobDrag(TWnd self, slim_bool in_horizontal, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on frame of self. */

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	iTWnd *iself;
#endif
	TWave *wave;
	TRect ra[WAVE_SCROLLRECTS];
	slim_int minpos, maxpos, denom;

	SLIM_ENTER(TWnd_ScrollStartKnobDrag);

	wave = TWnd_Wave(self);
	/* flush pending paint event to prepare CopyArea scheme */
	TWave_Event_FlushPaintEvent(TWnd_Wave(self));
	SLIM_ASSERT(!wave->fScrollState.fDragging);
	TWnd_SetFrameCapture(self);
	wave->fScrollState.fDragging = slim_true;
	wave->fScrollState.fWnd = self;
	wave->fScrollState.fHorizontal = in_horizontal;
	SLIM_VERIFY(TWnd_ScrollBarRects(self, in_horizontal, slim_false, &ra[0]));
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	iself = TWnd_Locate(self);
#else
	TWnd_Locate(self);
#endif
	if (in_horizontal) {
		TWnd_ScrollPosWithDenom(self, in_horizontal, &minpos, &maxpos, &denom);
		wave->fScrollState.fStartMinPos = minpos;
		wave->fScrollState.fStartMaxPos = maxpos;
		wave->fScrollState.fStartPoint = in_x;
		wave->fScrollState.fStartLessShaftSize = ra[WAVE_SCROLLRECT_LESSSHAFT].fWidth;
		wave->fScrollState.fShaftSize = ra[WAVE_SCROLLRECT_SHAFT].fWidth;
		wave->fScrollState.fVirtualKnobSize = ra[WAVE_SCROLLRECT_VIRTUALKNOB].fWidth;
	} else {
		TWnd_ScrollPosWithDenom(self, in_horizontal, &minpos, &maxpos, &denom);
		wave->fScrollState.fStartMinPos = minpos;
		wave->fScrollState.fStartMaxPos = maxpos;
		wave->fScrollState.fStartPoint = in_y;
		wave->fScrollState.fStartLessShaftSize = ra[WAVE_SCROLLRECT_LESSSHAFT].fHeight;
		wave->fScrollState.fShaftSize = ra[WAVE_SCROLLRECT_SHAFT].fHeight;
		wave->fScrollState.fVirtualKnobSize = ra[WAVE_SCROLLRECT_VIRTUALKNOB].fHeight;
	}
	TWnd_Unlocate(self);
}

static void
TWnd_ScrollEndKnobDrag(TWnd self)
{
	TEvent e;
	slim_int min, max;
	TWave *wave;

	SLIM_ENTER(TWnd_ScrollEndKnobDrag);

	wave = TWnd_Wave(self);
	SLIM_ASSERT(wave->fScrollState.fWnd == self && wave->fScrollState.fDragging);
	SLIM_ASSERT(TWave_FrameCaptureWnd(TWnd_Wave(self)) == self);
	TWave_ReleaseFrameCapture(TWnd_Wave(self));
	wave->fScrollState.fDragging = slim_false;
	wave->fScrollState.fWnd = slim_nil;
	TWnd_ScrollPos(self, wave->fScrollState.fHorizontal, &min, &max);
	e.fID = SLIM_EVENT_SCROLLABSOLUTE;
	e.fTarget = self;
	e.fKeyCode = (slim_int)wave->fScrollState.fHorizontal;
	e.fArg = (slim_opaque)min;
	TWnd_SendEvent(self, &e);
}

static void
TWnd_ScrollCancelKnobDrag(TWnd self)
{
	TWave *wave;
	SLIM_ENTER(TWnd_ScrollCancelKnobDrag);

	wave = TWnd_Wave(self);
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) {
		SLIM_ASSERT(TWave_FrameCaptureWnd(TWnd_Wave(self)) == self);
		TWave_ReleaseFrameCapture(TWnd_Wave(self));
		wave->fScrollState.fDragging = slim_false;
		TWnd_ScrollSetPosX(self, wave->fScrollState.fHorizontal,
				wave->fScrollState.fStartMinPos, wave->fScrollState.fStartMaxPos, slim_false);
	}
}

static void
TWnd_ScrollMoveKnobDrag(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on frame of self. */

	slim_int diff, minpos, maxpos, denom, size;
	TWave *wave;

	SLIM_ENTER(TWnd_ScrollMoveKnobDrag);

	wave = TWnd_Wave(self);
	SLIM_ASSERT(wave->fScrollState.fDragging && wave->fScrollState.fWnd == self);
	TWnd_ScrollPosWithDenom(self, wave->fScrollState.fHorizontal, &maxpos, &minpos, &denom); 
	if (wave->fScrollState.fHorizontal) {
		diff = in_x - wave->fScrollState.fStartPoint;
	} else {
		diff = in_y - wave->fScrollState.fStartPoint;
	}
	size = wave->fScrollState.fStartLessShaftSize + diff;
	diff = wave->fScrollState.fStartMaxPos - wave->fScrollState.fStartMinPos;
	if (size <= 0) {
		minpos = 0;
		maxpos = diff;
	} else if (size + wave->fScrollState.fVirtualKnobSize >= wave->fScrollState.fShaftSize) {
		maxpos = denom;
		minpos = denom - diff;
	} else {
		minpos = Wnd_ScrollRatio(denom, size, wave->fScrollState.fShaftSize);
		maxpos = minpos + diff;
	}
	TWnd_ScrollSetPosWithDenomX(self, wave->fScrollState.fHorizontal, minpos, maxpos, denom, slim_false);

	TWnd_ScrollPos(self, wave->fScrollState.fHorizontal, &minpos, &maxpos);
	{ /* send scroll event */
		TEvent e;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
		slim_memset(&e, 0, sizeof(TEvent));
#endif
		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = (slim_int)wave->fScrollState.fHorizontal;
		e.fArg = (slim_opaque)minpos;
		TWnd_PostEvent(self, &e);
	}
}

/* API */

slim_bool
TWnd_ScrollBarRects(TWnd self, slim_bool in_horizontal, slim_bool in_content, TRect *out_r)
{
	TEvent e;
	slim_int ret;
	SLIM_ENTER(TWnd_ScrollBarRects);

	e.fID = SLIM_EVENT_CALCSCROLLRECTS;
	e.fTarget = self;
	e.fKeyCode = in_horizontal;
	e.fKeyChar = (slim_int)slim_nil;
	e.fModifiers = (slim_int)&ret;
	e.fArg = (slim_opaque)out_r;

	ret = 0;
	TWnd_SendEvent(self, &e);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if (ret) {
		if (in_content) {
			slim_int i;
			TRect frame;

			TWnd_FrameRectX(self, &frame, self);
			for (i = 0; i < WAVE_SCROLLRECTS; i++)
				TRect_Offset(&out_r[i], frame.fX, frame.fY);
		}
		return slim_true;
	}
#endif
	return slim_false;
}

void
TWnd_ScrollDraw(TWnd self, TGraphics *in_g)
{
	TEvent e;
	SLIM_ENTER(TWnd_ScrollBarRects);

	e.fID = SLIM_EVENT_SCROLLPAINT;
	e.fTarget = self;
	e.fArg = (slim_opaque)in_g;

	TWnd_SendEvent(self, &e);

	return;
}

void
TWnd_ScrollPosWithDenom(TWnd self, slim_bool in_horizontal, slim_int *out_min, slim_int *out_max, slim_int *out_denom)
{
	iTWnd *iself;

	SLIM_ENTER(TWnd_ScrollPosWithDenom);

	iself = TWnd_Locate(self);
	if (in_horizontal) {
		SLIM_ASSERT((iself->fFlag & WAVE_WNDFLAG_HSCROLL) != 0);
		*out_min = iself->fScrollHPosMin;
		*out_max = iself->fScrollHPosMax;
		*out_denom = iself->fScrollHDenom;
	} else {
		SLIM_ASSERT((iself->fFlag & WAVE_WNDFLAG_VSCROLL) != 0);
		*out_min = iself->fScrollVPosMin;
		*out_max = iself->fScrollVPosMax;
		*out_denom = iself->fScrollVDenom;
	}
	TWnd_Unlocate(self);
}

void
TWnd_ScrollPos(TWnd self, slim_bool in_horizontal, slim_int *out_min, slim_int *out_max)
{
	slim_int denom = 0;

	SLIM_ENTER(TWnd_ScrollPos);
	
	TWnd_ScrollPosWithDenom(self, in_horizontal, out_min, out_max, &denom);

	if (in_horizontal) {
		if (denom != TWnd_ScrollHRes(self)) {
			*out_min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), *out_min, denom);
			*out_max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), *out_max, denom);
		}
	} else {
		if (denom != TWnd_ScrollVRes(self)) {
			*out_min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), *out_min, denom);
			*out_max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), *out_max, denom);
		}
	}
}

void
TWnd_ScrollSetPosWithDenom(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max, slim_int in_denom)
{
	SLIM_ENTER(TWnd_ScrollSetPosWithDenom);
	
	TWnd_ScrollSetPosWithDenomX(self, in_horizontal, in_min, in_max, in_denom, slim_true);
}

void
TWnd_ScrollSetPos(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max)
{
	SLIM_ENTER(TWnd_ScrollSetPos);

	TWnd_ScrollSetPosX(self, in_horizontal, in_min, in_max, slim_true);
}

void
TWnd_ScrollShow(TWnd self, slim_int in_which, slim_bool in_show)
{
	iTWnd *iself;
	TRect r;
	slim_int flag;
	slim_bool changed;

	SLIM_ENTER(TWnd_ScrollShow);

	SLIM_ASSERT((in_which & ~(WAVE_WNDFLAG_VSCROLL | WAVE_WNDFLAG_HSCROLL)) == 0);
	iself = TWnd_Locate(self);
	flag = iself->fFlag;
	if (in_show) {
		iself->fFlag |= in_which;
	} else {
		iself->fFlag &= ~in_which;
	}
	if (flag != iself->fFlag){
		changed = slim_true;
	}else{
		changed = slim_false;
	}
	TWnd_Unlocate(self);

	if (changed) {
		TWnd_ScrollCancelMode(self);
		TWnd_CalcContentRect(self);
		if (TWnd_IsShowing(self)) {
			TWnd_FrameRectX(self, &r, self);
			TWnd_InvalRect(self, &r);
		}
	}
}

slim_int
TWnd_ScrollHit(TWnd self)
{
	slim_int ret;
	SLIM_ENTER(TWnd_ScrollHit)

	ret = TWnd_Locate(self)->fScrollHit;
	TWnd_Unlocate(self);
	return ret;
}

slim_bool
TWnd_ScrollIsKnobDragging(TWnd self)
{
	TWave *wave;
	SLIM_ENTER(TWnd_ScrollIsKnobDragging);

	wave = TWnd_Wave(self);
	return (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) ? slim_true : slim_false;
}

void
TWnd_ScrollCancelMode(TWnd self)
{
	TWnd_ScrollCancelKnobDrag(self);
}

static void
TWnd_ScrollRepeatProc(TWnd self, slim_opaque in_arg)
{
	TEvent e;
	TRect ra[WAVE_SCROLLRECTS];
	TWndScrollRepeatArg *arg = (TWndScrollRepeatArg *)in_arg;
	TGUIStyle *style = TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
	slim_bool ok;
	slim_int x, y;
	iTWnd *iself;

	SLIM_ENTER(TWnd_ScrollRepeatProc);
	TWave_Event_GetMousePos(TWnd_Wave(self), &x, &y);

	/* desktop coordinate to self's frame coordinate */
	iself = TWnd_Locate(self);
	x -= iself->fFrameRect.fX;
	y -= iself->fFrameRect.fY;
	TWnd_Unlocate(self);

	TWnd_ScrollBarRects(self, arg->fHorizontal, slim_false, ra);
	e.fID = arg->fType;
	ok = slim_false;
	switch (e.fID) {
	case SLIM_EVENT_SCROLLLINEUP:
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_LESSBUTTON], x, y))
			ok = slim_true;
		break;
	case SLIM_EVENT_SCROLLLINEDOWN:
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_MOREBUTTON], x, y))
			ok = slim_true;
		break;
	case SLIM_EVENT_SCROLLPAGEUP:
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_LESSSHAFT], x, y))
			ok = slim_true;
		break;
	case SLIM_EVENT_SCROLLPAGEDOWN:
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_MORESHAFT], x, y))
			ok = slim_true;
		break;
	}

	if (ok) {
		/* send scroll event. */
		e.fKeyCode = arg->fHorizontal;
		e.fTarget = self;
		TWnd_SendEvent(self, &e);
	}

	if (arg->fInitial)
		TWnd_SetTimer(self, style->fScroll.fScrollRepeatDelay, TWnd_ScrollRepeatProc, in_arg);
	arg->fInitial = slim_false;
}

static void
TWnd_ScrollStartRepeat(TWnd self, slim_int in_horizontal, slim_int in_type, TRect *in_r)
{
	TWndScrollRepeatArg *arg;
	TGUIStyle *style = TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
	TWave *wave;

	SLIM_ENTER(TWnd_ScrollStartRepeat);
	wave = TWnd_Wave(self);
	arg = slim_memory_alloc(sizeof(TWndScrollRepeatArg));
	if (arg) {
		TWnd_SetFrameCapture(self);
		wave->fScrollState.fRepeating = slim_true;
		wave->fScrollState.fWnd = self;
		wave->fScrollState.fHorizontal = in_horizontal;
		TRect_SetRect(&wave->fScrollState.fRepeatingRect, in_r);
		arg->fInitial = slim_true;
		arg->fHorizontal = in_horizontal;
		arg->fType = in_type;
		TWnd_SetTimer(self, style->fScroll.fScrollRepeatInitialDelay, TWnd_ScrollRepeatProc, (slim_opaque)arg);
	}
}

static void
TWnd_ScrollEndRepeat(TWnd self)
{
	iTWnd *iself;
	slim_opaque arg;
	TWave *wave;

	SLIM_ENTER(TWnd_ScrollEndRepeat);
	wave = TWnd_Wave(self);
	arg = TWnd_KillTimer(self, TWnd_ScrollRepeatProc);
	if (arg)
		slim_memory_free(arg);
		
	TWave_ReleaseFrameCapture(TWnd_Wave(self));
	wave->fScrollState.fRepeating = slim_false;
	wave->fScrollState.fWnd = slim_nil;
	iself = TWnd_Locate(self);
	iself->fScrollHit = WAVE_SCROLLHIT_NOWHERE;
	TWnd_Unlocate(self);
	TWnd_InvalRect(self, &wave->fScrollState.fRepeatingRect);
}

slim_bool
TWnd_ScrollFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on frame of self. */

	iTWnd *iself;
	TRect ra[WAVE_SCROLLRECTS], *rp;
	slim_int detail;
	slim_bool horizontal;
	TEvent e;

	SLIM_ENTER(TWnd_ScrollFrameMouseDown);

	if (TWnd_ScrollBarRects(self, slim_true, slim_false, &ra[0])) {
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_BAR], in_x, in_y)) {
			horizontal = slim_true;
			goto check_detail;
		}
	}
	if (TWnd_ScrollBarRects(self, slim_false, slim_false, &ra[0])) {
		if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_BAR], in_x, in_y)) {
			horizontal = slim_false;
			goto check_detail;
		}
	}
	return slim_false;
check_detail:
	if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_LESSBUTTON], in_x, in_y)) {
		detail = WAVE_SCROLLHIT_LESSLINE;
		e.fID = SLIM_EVENT_SCROLLLINEUP;
		rp = &ra[WAVE_SCROLLRECT_LESSBUTTON];
	} else if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_MOREBUTTON], in_x, in_y)) {
		detail = WAVE_SCROLLHIT_MORELINE;
		e.fID = SLIM_EVENT_SCROLLLINEDOWN;
		rp = &ra[WAVE_SCROLLRECT_MOREBUTTON];
	} else if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_LESSSHAFT], in_x, in_y)) {
		detail = WAVE_SCROLLHIT_LESSPAGE;
		e.fID = SLIM_EVENT_SCROLLPAGEUP;
		rp = &ra[WAVE_SCROLLRECT_LESSSHAFT];
	} else if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_MORESHAFT], in_x, in_y)) {
		detail = WAVE_SCROLLHIT_MOREPAGE;
		e.fID = SLIM_EVENT_SCROLLPAGEDOWN;
		rp = &ra[WAVE_SCROLLRECT_MORESHAFT];
	} else if (TRect_IsPointIn(&ra[WAVE_SCROLLRECT_VIRTUALKNOB], in_x, in_y)) {
		TWnd_ScrollStartKnobDrag(self, horizontal, in_x, in_y);
		return slim_true;
	} else {
		return slim_false;
	}
	if (TWnd_ScrollCanScroll(self, horizontal)) {
		/* draw transient highlight. */
		iself = TWnd_Locate(self);
		TRect_Offset(rp, iself->fFrameRect.fX - iself->fContentRect.fX, iself->fFrameRect.fY - iself->fContentRect.fY);
		iself->fScrollHit = detail | (horizontal ? WAVE_SCROLLHIT_HORIZONTAL : WAVE_SCROLLHIT_VERTICAL);
		TWnd_Unlocate(self);
		TWnd_InvalRect(self, rp);
		TWnd_Update(self);
		/* send scroll event. */
		e.fKeyCode = (slim_int)horizontal;
		e.fTarget = self;
		TWnd_SendEvent(self, &e);
		TWnd_ScrollStartRepeat(self, horizontal, e.fID, rp);
	}
	return slim_true;
}

slim_bool
TWnd_ScrollMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta)
{
	/* coordinate of (in_x, in_y) is based on frame of self. */
	slim_int flag;
	slim_bool horizontal;
	TEvent e;

	SLIM_ENTER(TWnd_ScrollMouseWheel);

	horizontal = slim_false;
	flag = TWnd_Flag(self);
	if (!(flag & WAVE_WNDFLAG_VSCROLL)) {
		if (flag & WAVE_WNDFLAG_HSCROLL)
			horizontal = slim_true;
		else
			return slim_false;
	}
	if (!TWnd_ScrollCanScroll(self, horizontal))
		return slim_true;

	if (in_delta > 0)
		e.fID = SLIM_EVENT_SCROLLLINEUP;
	else
		e.fID = SLIM_EVENT_SCROLLLINEDOWN;

	/* send scroll event. */
	e.fKeyCode = (slim_int)horizontal;
	e.fTarget = self;
	TWnd_SendEvent(self, &e);

	return slim_true;
}

slim_bool
TWnd_ScrollFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y)
{
	TWave *wave;
	SLIM_ENTER(TWnd_ScrollFrameMouseMove);

	wave = TWnd_Wave(self);
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) {
		TWnd_ScrollMoveKnobDrag(self, in_x, in_y);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TWnd_ScrollFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y)
{
	TWave *wave;
	SLIM_ENTER(TWnd_ScrollFrameMouseUp);

	wave = TWnd_Wave(self);
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fDragging) {
		TWnd_ScrollEndKnobDrag(self);
		return slim_true;
	}
	if (wave->fScrollState.fWnd == self && wave->fScrollState.fRepeating) {
		TWnd_ScrollEndRepeat(self);
		return slim_true;
	}
	return slim_false;
}

/*
	border
*/

#if 0
static void
TWnd_BorderMoveKnobDrag(TWnd self, slim_int in_x, slim_int in_y)
{
	/* coordinate of (in_x, in_y) is based on frame of self. */
	/* not based on frameset. */
	TWave *wave;

	SLIM_ENTER(TWnd_BorderMoveKnobDrag);

	wave = TWnd_Wave(self);
	wave->fBorderState.fX = in_x;
	wave->fBorderState.fY = in_y;
}

static void
TWnd_BorderEndKnobDrag(TWnd self)
{
	TRect r;
	TWnd parent, sibling;
	slim_int v_line, h_line, dx, dy, min_w, min_h;
	slim_bool changed;
	TWave *wave;

	SLIM_ENTER(TWnd_BorderEndKnobDrag);

	wave = TWnd_Wave(self);
	SLIM_ASSERT(wave->fBorderState.fWnd == self && wave->fBorderState.fDragging);
	SLIM_ASSERT(TWave_FrameCaptureWnd(TWnd_Wave(self)) == self);
	TWave_ReleaseFrameCapture(TWnd_Wave(self));
	wave->fBorderState.fDragging = slim_false;

	/* BoundRect is based on a frameset */
	TWnd_BoundRect(self, &r);
	h_line = SLIM_INT_MIN;
	if (wave->fBorderState.fHit & WAVE_BORDERHIT_TOP) {
		h_line = r.fY;
	} else if (wave->fBorderState.fHit & WAVE_BORDERHIT_BOTTOM) {
		h_line = r.fY + r.fHeight;
	}
	v_line = SLIM_INT_MIN;
	if (wave->fBorderState.fHit & WAVE_BORDERHIT_LEFT) {
		v_line = r.fX;
	} else if (wave->fBorderState.fHit & WAVE_BORDERHIT_RIGHT) {
		v_line = r.fX + r.fWidth;
	}
	/* fX, fY, fStartX, fStartY is based on a frame */
	dx = wave->fBorderState.fX - wave->fBorderState.fStartX;
	dy = wave->fBorderState.fY - wave->fBorderState.fStartY;

	/* check reshape size */
	parent = TWnd_Parent(self);
	if (parent) {
		sibling = TWnd_FirstChild(parent);
	} else {
		sibling = self;
	}
	SLIM_ASSERT(sibling);
	do {
		TWnd_BoundRect(sibling, &r);
		min_w = 16; /* Ugh!: scroll bar and border ? */
		min_h = 16;
		if (wave->fBorderState.fHit & (WAVE_BORDERHIT_TOP | WAVE_BORDERHIT_BOTTOM)) {
			if (r.fY == h_line) {
				/* change border top */
				if (dy > r.fHeight - min_h)
					dy = r.fHeight - min_h; 
			} else if (r.fY + r.fHeight == h_line) {
				/* change border bottom */
				if (dy < -(r.fHeight - min_h))
					dy = -(r.fHeight - min_h);
			}
		}
		if (wave->fBorderState.fHit & (WAVE_BORDERHIT_LEFT | WAVE_BORDERHIT_RIGHT)) {
			if (r.fX == v_line) {
				/* change border left */
				if (dx > r.fWidth - min_w)
					dx = r.fWidth - min_w;
			} else if (r.fX + r.fWidth == v_line) {
				/* change border right */
				if (dx < -(r.fWidth - min_w))
					dx = -(r.fWidth - min_w);
			}
		}
		sibling = TWnd_NextSibling(sibling);
	} while(sibling);

	/* reshape siblings */
	parent = TWnd_Parent(self);
	if (parent) {
		sibling = TWnd_FirstChild(parent);
	} else {
		sibling = self;
	}
	SLIM_ASSERT(sibling);
	do {
		TWnd_BoundRect(sibling, &r);
		changed = slim_false;
		if (wave->fBorderState.fHit & (WAVE_BORDERHIT_TOP | WAVE_BORDERHIT_BOTTOM)) {
			if (r.fY == h_line) {
				/* changed border top */
				r.fY += dy;
				r.fHeight -= dy;
				changed = slim_true;
			} else if (r.fY + r.fHeight == h_line) {
				/* changed border bottom */
				r.fHeight += dy;
				changed = slim_true;
			}
		}
		if (wave->fBorderState.fHit & (WAVE_BORDERHIT_LEFT | WAVE_BORDERHIT_RIGHT)) {
			if (r.fX == v_line) {
				/* changed border left */
				r.fX += dx;
				r.fWidth -= dx;
				changed = slim_true;
			} else if (r.fX + r.fWidth == v_line) {
				/* changed border right */
				r.fWidth += dx;
				changed = slim_true;
			}
		}
		if (changed)
			TWnd_Reshape(sibling, &r);
		sibling = TWnd_NextSibling(sibling);
	} while(sibling);
}
#endif

static void
Wnd_BorderDraw(TGraphics *in_g, slim_bool in_horizontal, TRect *in_r, TColor in_color,
			   TGUIStyle *in_style)
{
	TRect r;
	slim_int border[5], b, i;
	TColor c[5];

	if (in_r->fWidth <= 0 || in_r->fHeight <= 0)
		return;
	r = *in_r;

	b = (in_horizontal) ? r.fHeight : r.fWidth;
	border[0] = (b > 0) ? 1 : 0;
	border[1] = (b > 2) ? 1 : 0;
	border[2] = (b > 4) ? b - 4 : 0;
	border[3] = (b > 3) ? 1 : 0;
	border[4] = (b > 1) ? 1 : 0;
	c[0] = SLIM_COLOR_LIGHTGRAY;
	c[1] = SLIM_COLOR_WHITE;
	c[2] = in_color;
	c[3] = SLIM_COLOR_GRAY;
	c[4] = SLIM_COLOR_BLACK;

	if (in_horizontal) {
		for(i = 0; i < 5; i++) {
			r.fHeight = border[i];
			TGraphics_SetColor(in_g, c[i]);
			TGraphics_FillRect(in_g, &r);
			r.fY += r.fHeight;
		}
	} else {
		for(i = 0; i < 5; i++) {
			r.fWidth = border[i];
			TGraphics_SetColor(in_g, c[i]);
			TGraphics_FillRect(in_g, &r);
			r.fX += r.fWidth;
		}
	}
}

/* API */

void
TWnd_BorderSetTBLR(TWnd self, slim_int in_top, slim_int in_bottom, slim_int in_left,
				   slim_int in_right)
{
	iTWnd *iself;

	iself = TWnd_Locate(self);
	iself->fBorderTop = (slim_short)in_top;
	iself->fBorderBottom = (slim_short)in_bottom;
	iself->fBorderLeft = (slim_short)in_left;
	iself->fBorderRight = (slim_short)in_right;
	TWnd_Unlocate(self);
}

#if 0
void
TWnd_BorderTBLR(TWnd self, slim_int *out_top, slim_int *out_bottom, slim_int *out_left,
				   slim_int *out_right)
{
	iTWnd *iself;

	iself = TWnd_Locate(self);
	if (out_top) *out_top = iself->fBorderTop;
	if (out_bottom) *out_bottom = iself->fBorderBottom;
	if (out_left) *out_left = iself->fBorderLeft;
	if (out_right) *out_right = iself->fBorderRight;
	TWnd_Unlocate(self);
}
#endif

void
TWnd_BorderSetColor(TWnd self, TColor in_color)
{
	iTWnd *iself;

	iself = TWnd_Locate(self);
	iself->fBorderColor = in_color;
	TWnd_Unlocate(self);
}

slim_bool
TWnd_BorderFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y)
{
#if 1	/* disable to resize frame */
	return slim_false;
#else
	iTWnd *iself;
	TRect r;
	slim_int hit;
	TWave *wave;

	hit = WAVE_BORDERHIT_NOWHERE;

	iself = TWnd_Locate(self);
	wave = iself->fScreen->fWave;
	/* hit top ? */
	TRect_SetXYWH(&r, 0, 0, iself->fFrameRect.fWidth, iself->fBorderTop);
	if (TRect_IsPointIn(&r, in_x, in_y))
		hit |= WAVE_BORDERHIT_TOP;

	/* hit bottom ?*/
	TRect_SetXYWH(&r, 0, iself->fFrameRect.fHeight - iself->fBorderBottom,
		iself->fFrameRect.fWidth, iself->fBorderBottom);
	if (TRect_IsPointIn(&r, in_x, in_y))
		hit |= WAVE_BORDERHIT_BOTTOM;

	/* hit left ? */
	TRect_SetXYWH(&r, 0, 0, iself->fBorderLeft, iself->fFrameRect.fHeight);
	if (TRect_IsPointIn(&r, in_x, in_y))
		hit |= WAVE_BORDERHIT_LEFT;

	/* hit right ? */
	TRect_SetXYWH(&r, iself->fFrameRect.fWidth - iself->fBorderRight, 0, 
		iself->fBorderRight, iself->fFrameRect.fHeight);
	if (TRect_IsPointIn(&r, in_x, in_y))
		hit |= WAVE_BORDERHIT_RIGHT;
	TWnd_Unlocate(self);

	/* no hit */
	if (hit == WAVE_BORDERHIT_NOWHERE)
		return slim_false;

	TWnd_SetFrameCapture(self);
	wave->fBorderState.fWnd = self;
	wave->fBorderState.fDragging = slim_true;
	wave->fBorderState.fHit = hit;
	wave->fBorderState.fStartX = in_x;
	wave->fBorderState.fStartY = in_y;
	wave->fBorderState.fX = in_x;
	wave->fBorderState.fY = in_y;
	return slim_true;
#endif
}

slim_bool
TWnd_BorderFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y)
{
#if 1	/* disable to resize frame */
	return slim_false;
#else
	TWave *wave;
	SLIM_ENTER(TWnd_BorderFrameMouseMove);

	wave = TWnd_Wave(self);
	if (wave->fBorderState.fWnd == self && wave->fBorderState.fDragging) {
		TWnd_BorderMoveKnobDrag(self, in_x, in_y);
		return slim_true;
	}
	return slim_false;
#endif
}

slim_bool
TWnd_BorderFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y)
{
#if 1	/* disable to resize frame */
	return slim_false;
#else
	TWave *wave;
	SLIM_ENTER(TWnd_BorderFrameMouseUp);

	wave = TWnd_Wave(self);
	if (wave->fBorderState.fWnd == self && wave->fBorderState.fDragging) {
		TWnd_BorderEndKnobDrag(self);
		return slim_true;
	}
	return slim_false;
#endif
}

void
TWnd_BorderDraw(TWnd self, TGraphics *in_g)
{
	iTWnd *iself;
	TRect r;

	iself = TWnd_Locate(self);
	/* draw top */
	TRect_SetXYWH(&r, 0, 0, iself->fFrameRect.fWidth, iself->fBorderTop);
	Wnd_BorderDraw(in_g, slim_true, &r, iself->fBorderColor, iself->fStyle);
	/* draw bottom */
	TRect_SetXYWH(&r, 0, iself->fFrameRect.fHeight - iself->fBorderBottom,
		iself->fFrameRect.fWidth, iself->fBorderBottom);
	Wnd_BorderDraw(in_g, slim_true, &r, iself->fBorderColor, iself->fStyle);
	/* draw left */
	TRect_SetXYWH(&r, 0, 0, iself->fBorderLeft, iself->fFrameRect.fHeight);
	Wnd_BorderDraw(in_g, slim_false, &r, iself->fBorderColor, iself->fStyle);
	/* draw right */
	TRect_SetXYWH(&r, iself->fFrameRect.fWidth - iself->fBorderRight, 0, 
		iself->fBorderRight, iself->fFrameRect.fHeight);
	Wnd_BorderDraw(in_g, slim_false, &r, iself->fBorderColor, iself->fStyle);
	TWnd_Unlocate(self);
}

TWndClassHandle
TWnd_ClassHandleX(TWnd self)
{
	return (TWndClassHandle)slim_handle_peek_int((self),SLIM_OFFSETOF(iTWnd,fClass));
}

TWnd
TWnd_SubClassWindow(TWnd self, TWndClassHandle in_new_class)
{
	TWnd ret;
	TWndClass *pClass;
	
	SLIM_ASSERT((TWnd_Parent(self) == slim_nil));
	SLIM_ASSERT((TWnd_FirstChild(self) == slim_nil));
	SLIM_ASSERT((TWave_WndClass_BaseClass(TWnd_Wave(self), in_new_class) == TWnd_ClassHandle(self)));

	pClass = TWave_WndClass_ClassPointer(TWnd_Wave(self), in_new_class);
	ret = Wnd_New0(TWnd_Wave(self), pClass->fAuxDataSize);
	if (ret != slim_nil) {
		iTWnd *iold, *inew;
		iold = TWnd_Lock(self);
		inew = TWnd_Lock(ret);
		slim_memcpy(inew, iold, sizeof (iTWnd) + TWave_WndClass_ClassPointer(TWnd_Wave(self), pClass->fBaseClass)->fAuxDataSize);
		inew->fClass = in_new_class;
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_WND);
		inew->fUpdateRegion = Region_New();
		SLIM_FROM_POP();
		iold->fTitle = slim_nil;
		TWnd_Unlock(self);
		TWnd_Unlock(ret);
	}
	return ret;
}

static slim_int
TWnd_FindFocusMove(TDialogTemplate *in_tmpl, slim_int in_key, slim_int in_cur)
{
	slim_int i;
	for (i = 0; i < in_tmpl->fNumItems; i++) {
		if (in_tmpl->fItems[i].fID == in_cur) {
			switch (in_key) {
			case SLIM_VK_LEFT:
				return in_tmpl->fItems[i].fFocusMove[0];
			case SLIM_VK_UP:
				return in_tmpl->fItems[i].fFocusMove[1];
			case SLIM_VK_RIGHT:
				return in_tmpl->fItems[i].fFocusMove[2];
			case SLIM_VK_DOWN:
				return in_tmpl->fItems[i].fFocusMove[3];
			default:
				break;
			}
		}
	}
	return -1;
}

slim_int
TWnd_MoveItemFocus(TWnd self, TDialogTemplate *in_tmpl, slim_int in_key)
{
	slim_int cur, org, ret;

	SLIM_ENTER(TWnd_MoveItemFocus);

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_tmpl != slim_nil);
	SLIM_ASSERT(in_key == SLIM_VK_UP || in_key == SLIM_VK_DOWN
			    || in_key == SLIM_VK_LEFT || in_key == SLIM_VK_RIGHT);
	org = cur = TWnd_ID(TWave_FocusWnd(TWnd_Wave(self)));
	if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
		TWnd wnd;
		/* If self is FocusOwner,  select default focus item */
		switch (in_key) {
		case SLIM_VK_DOWN:
		case SLIM_VK_RIGHT:
			wnd = WndTree_FirstChild(self);
			while (wnd != slim_nil) {
				if (TWnd_Flag(wnd) & WAVE_WNDFLAG_DEFAULT) {
					return TWnd_ID(wnd);
				}
				wnd = WndTree_NextSibling(wnd);
			}
			break;
		case SLIM_VK_UP:
		case SLIM_VK_LEFT:
			wnd = WndTree_LastChild(self);
			while (wnd != slim_nil) {
				if (TWnd_Flag(wnd) & WAVE_WNDFLAG_DEFAULT) {
					return TWnd_ID(wnd);
				}
				wnd = WndTree_PrevSibling(wnd);
			}
			break;
		}
		return -1;
	}

	/* find next focus item from dialog template */
	ret = cur;
	while(ret != -1) {
		TWnd wnd;
		ret = TWnd_FindFocusMove(in_tmpl, in_key, cur);
		if (ret == org)
			return -1;
		wnd = TWnd_FindItem(self, ret, 0);
		if (wnd && TWnd_IsEnabled(wnd)){
			return ret;
		}
		cur = ret;
	}
	/**/
	return -1;
}

slim_bool
TWnd_AddItems(TWnd self, TDialogTemplate *in_tmpl)
{
	slim_int i;
	TWnd wnd;
	TWave *wave = TWnd_Wave(self);
	slim_int mask;
	slim_int flag;

	mask = WAVE_WNDFLAG_GROUP | WAVE_WNDFLAG_DEFAULT
		 | WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL
		 | WAVE_WNDFLAG_HSCROLL | WAVE_WNDFLAG_VSCROLL
		 | WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE | WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE
		 | WAVE_WNDFLAG_DIR_RTL | WAVE_WNDFLAG_DIR_OVERRIDE | WAVE_WNDFLAG_DIR_REORDERED | WAVE_WNDFLAG_RTL_ALIGN_RIGHT;

	for (i = 0; i < in_tmpl->fNumItems; i++) {
		TDialogTemplateItem *pItem = &in_tmpl->fItems[i];
		flag = mask & pItem->fFlag;
		switch (pItem->fType) {
		case WAVE_COMPO_TYPE_FILLRECT:
			wnd = TWave_StaticCompo_NewWithFlag(wave, self, &pItem->fRect, WAVE_STATICCOMPO_TYPE_FILLRECT, pItem->fParam, flag, flag);
			break;
		case WAVE_COMPO_TYPE_FRAMERECT:
			wnd = TWave_StaticCompo_NewWithFlag(wave, self, &pItem->fRect, WAVE_STATICCOMPO_TYPE_FRAMERECT, pItem->fParam, flag, flag);
			break;
		case WAVE_COMPO_TYPE_FRAME3DRECT:
			wnd = TWave_StaticCompo_NewWithFlag(wave, self, &pItem->fRect, WAVE_STATICCOMPO_TYPE_FRAME3DRECT, pItem->fParam, flag, flag);
			break;
		case WAVE_COMPO_TYPE_ETCHEDRECT:
			wnd = TWave_StaticCompo_NewWithFlag(wave, self, &pItem->fRect, WAVE_STATICCOMPO_TYPE_ETCHEDRECT, pItem->fParam, flag, flag);
			break;
		case WAVE_COMPO_TYPE_BITMAP:
			wnd = TWave_StaticCompo_NewWithFlag(wave, self, &pItem->fRect, WAVE_STATICCOMPO_TYPE_BITMAP_HANDLE, pItem->fParam, flag, flag);
			break;
		case WAVE_COMPO_TYPE_LABEL:
			wnd = TWave_LabelCompo_NewWithFlag(wave, self, &pItem->fRect, pItem->fTitle, slim_strlen(pItem->fTitle), flag, flag);
			break;
		case WAVE_COMPO_TYPE_BUTTON:
			wnd = TWave_ButtonCompo_NewPushWithFlag(wave, self, &pItem->fRect, pItem->fTitle, slim_strlen(pItem->fTitle), flag, flag);
			break;
		case WAVE_COMPO_TYPE_CHECKBOX:
			wnd = TWave_ButtonCompo_NewCheckboxWithFlag(wave, self, &pItem->fRect, pItem->fTitle, slim_strlen(pItem->fTitle), flag, flag);
			break;
		case WAVE_COMPO_TYPE_RADIOBUTTON:
			wnd = TWave_ButtonCompo_NewRadioWithFlag(wave, self, &pItem->fRect, pItem->fTitle, slim_strlen(pItem->fTitle), flag, flag);
			break;
		case WAVE_COMPO_TYPE_LIST:
			wnd = TWave_ListCompo_NewWithFlag(wave, self, &pItem->fRect, flag, flag);
			break;
		case WAVE_COMPO_TYPE_CHOICE:
			wnd = TWave_ChoiceCompo_NewWithFlag(wave, self, &pItem->fRect, flag, flag);
			break;
		case WAVE_COMPO_TYPE_TEXTFIELD:
			wnd = TWave_TextBoxCompo_NewFieldWithFlag(wave, self, &pItem->fRect, flag, flag);
			if (wnd && pItem->fParam)
				TTextBoxCompo_PasswordStyle(wnd, slim_true);
			break;
		case WAVE_COMPO_TYPE_TEXTAREA:
			wnd = TWave_TextBoxCompo_NewAreaWithFlag(wave, self, &pItem->fRect, flag, flag);
			break;
		case WAVE_COMPO_TYPE_PROGRESS:
			wnd = TWave_ProgressCompo_NewWithFlag(wave, self, &pItem->fRect, pItem->fTitle, ((pItem->fTitle==slim_nil)? 0:slim_strlen(pItem->fTitle)), flag, flag);
			break;
		case WAVE_COMPO_TYPE_TAB:
			wnd = TWave_TabCompo_NewWithFlag(wave, self, &pItem->fRect, flag, flag);
			break;
		case WAVE_COMPO_TYPE_TABLE:
			wnd = TWave_TableCompo_NewWithFlag(wave, self, &pItem->fRect, 0, slim_nil, flag, flag);
			break;
		case WAVE_COMPO_TYPE_TOOLBAR:
			wnd = TWave_ToolBarCompo_NewWithFlag(wave, self, &pItem->fRect, slim_nil, flag, flag);
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "TWnd_AddItems(): Unexpected compo type specified.");
			wnd = slim_nil;
			break;
		}
		if (wnd) {
			TWnd_SetID(wnd, pItem->fID);
			if (pItem->fFont)
				TWnd_SetFont(wnd, pItem->fFont);
			TWnd_SetSkinID(wnd, pItem->fSkinID);
			if (pItem->fRectType) {
				TRect cr, fr, br;
				TWnd_ContentRectX(wnd, &cr, self);
				TWnd_FrameRectX(wnd, &fr, self);
				br.fX = fr.fX - (cr.fX - fr.fX); /* left margin */
				br.fY = fr.fY - (cr.fY - fr.fY); /* top margin */
				br.fWidth = fr.fWidth + (fr.fWidth - cr.fWidth); /* left + right margin */
				br.fHeight = fr.fHeight + (fr.fHeight - cr.fHeight); /* top + bottom margin */
				TWnd_Reshape(wnd, &br);
			}
		}else{
			return slim_false;
		}
	}
	return slim_true;
}

TWnd
TWnd_FindItem(TWnd self, slim_int in_id, slim_int in_recurse_count)
{
	TWnd child;

	SLIM_ENTER(TWnd_FindItem);

	child = WndTree_FirstChild(self);
	while (child != slim_nil) {
		if (TWnd_ID(child) == in_id)
			return child;
		if (in_recurse_count) {
			TWnd ret = TWnd_FindItem(child, in_id, in_recurse_count - 1);
			if (ret)
				return ret;
		}
		child = WndTree_NextSibling(child);
	}
	return slim_nil;
}

#ifdef SLIM_CONFIG_DEBUG
slim_bool
TWave_Wnd_DumpDebugInfo(TWaveContext _in_wave, slim_int in_context, slim_bool (*dump)(slim_int in_context, slim_opaque in_self, slim_opaque in_parent, slim_int in_size, slim_byte *in_data))
{
	TWnd cur, next, parent;
	slim_bool ret;
	TWave *in_wave = (TWave *)_in_wave;

	parent = slim_nil;
	cur = WndTree_Root(in_wave);
	while (cur) {
		iTWnd *iwnd;
		TWndClass *pClass;

		iwnd = TWnd_Lock(cur);
		pClass = TWave_WndClass_ClassPointer(in_wave, iwnd->fClass);
		ret = dump(in_context, cur, WndTree_Parent(cur), sizeof(iTWnd) - sizeof(slim_int) + pClass->fAuxDataSize, (slim_byte *)iwnd);
		TWnd_Unlock(cur);

		/* have children? */
		next = WndTree_FirstChild(cur);
		if (next) {
			parent = cur;
			cur = next;
			continue;
		}
		/* back to parent */
		next = WndTree_NextSibling(cur);
		while (next == slim_nil) {
			cur = parent = WndTree_Parent(cur);
			if (parent == slim_nil)
				break;
			next = WndTree_NextSibling(parent);
		}
		cur = next;
	}
	/* terminate */
	dump(in_context, slim_nil, slim_nil, 0, slim_nil);
	return slim_true;
}
#endif

slim_handle
TWnd_Accelerators(TWnd self)
{
	slim_handle accel;
	accel = TWnd_Locate(self)->fAccelerators;
	TWnd_Unlocate(self);
	return accel;
}

slim_bool
TWnd_SetAccelerators(TWnd self, TAccelerator *in_accel)
{
	slim_handle accel, remove;
	slim_int i;
	iTWnd *iwnd;

	if (in_accel){
		/* set accelerator */
		for (i = 0; /* nop */; i++) {
			if (in_accel[i].fKeyCode < 0)
				break;
		}
		if (i > 0){
			i = (i + 1) * sizeof(TAccelerator);
			accel = slim_handle_alloc(i);
			if (accel){
				slim_memcpy(slim_handle_locate(accel), in_accel, i);
				slim_handle_unlocate(accel);

				iwnd = TWnd_Locate(self);
				remove = iwnd->fAccelerators;
				iwnd->fAccelerators = accel;
				TWnd_Unlocate(self);
				if (remove)
					slim_handle_free(remove);
				return slim_true;
			}
		}
	}else{
		/* remove accelerator */
		iwnd = TWnd_Locate(self);
		remove = iwnd->fAccelerators;
		iwnd->fAccelerators = slim_nil;
		TWnd_Unlocate(self);
		if (remove)
			slim_handle_free(remove);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TWnd_HandleAccelerators(TWnd self, TEvent *inout_event, TAccelerator *in_accel)
{
	slim_int i;
	if (inout_event->fID != SLIM_EVENT_KEYPRESS)
		return slim_false;
	for (i = 0; /* nop */; i++) {
		if (in_accel[i].fKeyCode < 0)
			break;
		if (in_accel[i].fKeyCode == inout_event->fKeyCode) {
			if ((inout_event->fModifiers & SLIM_MODIFIER_MASK) == in_accel[i].fModifiers) {
				inout_event->fID = SLIM_EVENT_ACTION;
				inout_event->fArg = (slim_opaque)inout_event->fKeyCode;
				inout_event->fKeyCode = in_accel[i].fActionID;
				inout_event->fKeyChar = -1; /* -1 is type accelerator */
				inout_event->fTarget = self;
				return slim_true;
			}
		}
	}

	return slim_false;
}

slim_bool
TWnd_Scroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWave *wave;
#endif
	TRegion rgn, orgn;
	TEvent e;
	TRect cr, bound[2];
	iTWnd *ichild, *iself;
	TWnd child;
	TScreen *screen;

	SLIM_ENTER(TWnd_Scroll);

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	wave = TWnd_Wave(self);
#else
	TWnd_Wave(self);
#endif

	if (in_dx == 0 && in_dy == 0)
		return slim_true;

	rgn = TWnd_CalcVisibleRegionIgnoreChildren(self, slim_true);
	if (!rgn)
		return slim_false;

	iself = TWnd_Locate(self);
	TRegion_Offset(iself->fUpdateRegion, in_dx, in_dy);
	TWnd_Unlocate(self);

	screen = TWnd_Screen(self);
	for (child = WndTree_FirstChild(self); child != slim_nil; child = WndTree_NextSibling(child)) {
		TRect r[2];
		slim_bool peephole = slim_false;

		ichild = TWnd_Locate(child);
		TRect_SetRect(&bound[0], &ichild->fBoundRect);
		TRect_Offset(&ichild->fBoundRect, in_dx, in_dy);
		TRect_Offset(&ichild->fContentRect, in_dx, in_dy);
		TRect_SetRect(&bound[1], &ichild->fBoundRect);
		TRegion_Offset(ichild->fUpdateRegion, in_dx, in_dy);
		if (ichild->fFlag & WAVE_WNDFLAG_PEEPHOLE) {
			TRect_SetRect(&r[0], &ichild->fFrameRect);
			TRect_Offset(&ichild->fFrameRect, in_dx, in_dy);
			TRect_SetRect(&r[1], &ichild->fFrameRect);
			peephole = slim_true;
		} else {
			TRect_Offset(&ichild->fFrameRect, in_dx, in_dy);
		}
		TWnd_Unlocate(child);
		if (peephole) {
			TScreen_UnmaskRect(screen, &r[0]);
			TScreen_MaskRect(screen, &r[1]);
		}
		TWnd_MoveChildren(child, in_dx, in_dy);
		/* send reshape event. */
		e.fID = SLIM_EVENT_RESHAPE;
		e.fTarget = child;
		e.fArg = (slim_opaque)&bound[0]; /* coordinate of bound[0] and bound[1] are based on content of parent. */
		TWnd_SendEvent(self, &e);
	}

	orgn = in_g->fVisibleRegion;
	in_g->fVisibleRegion = rgn;
	TWnd_ContentRect(self, &cr);
	if (in_dx){
		TGraphics_CopyArea(in_g, &cr, in_dx, 0);
	}
	if (in_dy){
		TGraphics_CopyArea(in_g, &cr, 0, in_dy);
	}
	in_g->fVisibleRegion = orgn;
	TRegion_Delete(rgn);

	{ /* Invalidate area where were/are clipped by siblings. */
		TWnd wnd, sibling, desktop;
		TRect r, sr, msr, update[4];
		slim_int n;

		TWnd_ContentRectX(self, &r, self);
		desktop = TWnd_DesktopWnd(self);
		wnd = self;
		while (wnd != slim_nil && wnd != desktop) {
			TWnd_ContentRectX(wnd, &sr, self);
			if (!TRect_IntersectRect(&sr, &r, &r))
				break;
			sibling = WndTree_NextSibling(wnd);
			while (sibling != slim_nil) {
				if (TWnd_IsShowing(sibling)) {
					TWnd_FrameRectX(sibling, &sr, sibling);
					TWnd_TransRect(sibling, &sr, self);
					if (TRect_IntersectRect(&sr, &r, &msr)) {
						TRect_SetRect(&sr, &msr);
						TRect_Offset(&sr, in_dx, in_dy);
						TRect_UnionRect(&sr, &msr, &msr);
						TWnd_InvalRectX(self, &msr);
					}
				}
				sibling = WndTree_NextSibling(sibling);
			}
			wnd = TWnd_Parent(wnd);
		}
		/* invalidate */
		TRect_SetRect(&sr, &r);
		TRect_Offset(&sr, in_dx, in_dy);
		n = TRect_SubRect(&r, &sr, update);
		while (n){
			n--;
			TWnd_InvalRectX(self, &update[n]);
		}
	}
	return slim_true;
}

void
TWnd_InvalContentRect(TWnd self)
{
	TRect r;
	SLIM_ENTER(TWnd_InvalContentRect);

	TWnd_ContentRect(self, &r);
	TWnd_InvalRect(self, &r);
}

void
TWnd_InvalFrameRect(TWnd self)
{
	TRect r;
	SLIM_ENTER(TWnd_InvalFrameRect);

	TWnd_FrameRectX(self, &r, self);
	TWnd_InvalRect(self, &r);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
void
TWave_Wnd_UpdateGuidance(TWave *in_wave)
{
	TWnd focus = TWave_FocusWnd(in_wave);
	if (focus) {
		TEvent e;
		/* SLIM_DP(("*** POST SLIM_EVENT_UPDATEGUIDANCE : %08x", in_active)); */
		e.fID = SLIM_EVENT_UPDATEGUIDANCE;
		e.fTarget = focus;
		e.fKeyCode = SLIM_GUIDANCE_NONE;
		e.fKeyChar = SLIM_GUIDANCE_NONE;
		TWnd_SendEvent(focus, &e);
	}
}
#endif

slim_int
Wnd_ScrollRatioX(slim_int in_to, slim_int in_target, slim_int in_from, slim_bool in_roundup)
{
	/*  in_target / in_from == (return value) / in_to */

	slim_int ret = 0;
	slim_int intmax_per_in_to;
	slim_word tmp_word;
#ifdef WAVE_CONFIG_USE_SCROLLCALC_DOUBLE
	slim_double tmp_double;
#endif

	SLIM_ENTER(Wnd_ScrollRatioX);

	SLIM_ASSERT(in_from >= 0);
	SLIM_ASSERT(in_target >= 0);
	SLIM_ASSERT(in_to >= 0);

	if (in_from <= 0 || in_to <= 0) {
		return 0;
	} 
	
	intmax_per_in_to = SLIM_INT_MAX / in_to;
	
	if (in_roundup) {
		if (in_target <= intmax_per_in_to) {
			/* if in_target * in_to <= SLIM_INT_MAX */
			tmp_word = (slim_word)(in_target * in_to) + (slim_word)(in_from / 2);
			ret = (slim_int)(tmp_word / (slim_word)in_from);
		} else {
			/*  Ugh!: if in_to * in_target > SLIM_INT_MAX, calculation overflow!! */ 
#ifdef WAVE_CONFIG_USE_SCROLLCALC_DOUBLE
			tmp_double = (slim_double)in_target * (slim_double)in_to;
			ret = (slim_int)(tmp_double / (slim_double)in_from + 0.5); 
#else
			if (in_to >= SLIM_HALF_MAX && in_target >= SLIM_HALF_MAX) {	
				SLIM_DP(("[WAVE Warning] In this condition, calc of scroll pos may ganerate a large calculation error"));
			}
			/* while (in_target * in_to + in_from / 2) > SLIM_INT_MAX, reduce the fraction to lower*/
			while (in_target > intmax_per_in_to - in_from / 2) {
				in_target /= 2;
				in_from /= 2;
			}
			ret = (in_target * in_to + in_from / 2) / in_from;
#endif
		}
	} else {
		if (in_target <= intmax_per_in_to) {
			ret = in_target * in_to / in_from;
		} else {
			/*  Ugh!: if in_to * in_target > SLIM_INT_MAX, calculation overflow!! */ 
#ifdef WAVE_CONFIG_USE_SCROLLCALC_DOUBLE
			tmp_double = (slim_double)in_target * (slim_double)in_to;
			ret = (slim_int)(tmp_double / (slim_double)in_from); 
#else
			if (in_to >= SLIM_HALF_MAX && in_target >= SLIM_HALF_MAX) {	
				SLIM_DP(("[WAVE Warning] In this condition, calc of scroll pos may ganerate a large calculation error"));
			}
			/* while in_target * in_to > SLIM_INT_MAX, reduce the fraction to lower */
			while (in_target > intmax_per_in_to) {
				in_target /= 2;
				in_from /= 2;
			}
			ret = (in_target * in_to) / in_from;
#endif
		}
	}

	return ret;
}
