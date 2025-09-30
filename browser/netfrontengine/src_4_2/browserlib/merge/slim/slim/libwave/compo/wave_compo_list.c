/*
	wave_compo_list.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

#ifdef WAVE_CONFIG_USE_MARQUEE
static slim_int TListCompo_CalcMarqueeInfo(TWnd self);
#endif

/* macro */

#define WAVE_LISTCOMPO_MARGIN		2
#define	WAVE_LISTCOMPO_TEXTMARGIN	2

/* type */

struct TListCompoItemList_ {
	TTree	fBase;
	slim_int	fRows;
	slim_int	fItems;
};
typedef struct TListCompoItemList_	TListCompoItemList;

typedef TTreeVisit TListCompoItemListVisit;

struct TListCompoItem_ {
	TString 	fText;
	slim_int	fFlag;
	TWWWPixelMap	*fImage;
	slim_int	fLines;
	slim_opaque fData;
};
typedef struct TListCompoItem_ TListCompoItem;

struct TListCompoLine_ {
	slim_offlen	fTextOffLen;
};
typedef struct TListCompoLine_	TListCompoLine;

struct TListCompoAuxData_ {
	slim_int fStateFlag;
	TListCompoItemList fItemList;
	slim_int fTopRows;
	slim_int fCaretIndex;
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_int fMarqueeMaxOffset;		/* max offset to shift */
	slim_int fMarqueeOffset;			/* offset in bytes */
	slim_int fMarqueeCount;
#endif
	TRect fImageSize;
	TListCompoStyle *fStyle;
	TListCompoMode *fMode;
};
typedef struct TListCompoAuxData_ TListCompoAuxData;

struct TListCompoContext_ {
	TWndClassHandle fListCompoClassHandle;
	TWndClass fListCompoClass;
	TListCompoStyle fListCompoClassStyle;
	TListCompoMode fListCompoClassMode;
};
typedef struct TListCompoContext_ TListCompoContext;

struct TListCompoMarqueeArg_ {
	slim_int fInitial;
	slim_int fDelay;
	slim_int fSpacer;
};
typedef struct TListCompoMarqueeArg_ TListCompoMarqueeArg;

/* variable */


/* function */

#define TListCompo_LockAuxData(self, ctx)		((TListCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fListCompoClass)))
#define TListCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TListCompo_LocateAuxData(self, ctx)		((TListCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fListCompoClass)))
#define TListCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))


/* utility */
static slim_bool
wave_split_by_width(TGraphics *in_g, TFont in_font, slim_int in_charset, slim_split_ss *inout_ss, slim_int in_max_width, slim_bool in_wordwrap, slim_int *out_width)
{
	TI18NCharLenInfo leninfo;
	slim_bool need_split;
	slim_int line_width;


	TI18NCharLenInfo_Init(&leninfo, in_charset);

	line_width = TGraphics_CharsWidth(in_g, in_font, inout_ss[0].s, 0, inout_ss[0].len);
	if (line_width > in_max_width) {
		slim_char *next_s = inout_ss[0].s;
		slim_int next_len = inout_ss[0].len;
		slim_char *last_word_s = inout_ss[0].s;
		slim_int last_word_len = 0;
		slim_int last_word_width = 0;
		slim_int wrapped_line_width = 0, wrapped_line_width_prev = 0;
		slim_int first_char_len;

		do{
			slim_int is_white;

			first_char_len = slim_i18n_fastcharlen(next_s, next_len, &leninfo);
			if (first_char_len == 0){
				break;
			}
			if (first_char_len < 0){
				first_char_len = -first_char_len;
			}
			is_white = first_char_len <= 1 && slim_iswhite(next_s[0]);
			SLIM_SS_FORWARD(next_s, next_len, first_char_len);
			if (is_white) {
				last_word_s = next_s;
				last_word_len = next_len;
				last_word_width = wrapped_line_width;
			}
			wrapped_line_width_prev = wrapped_line_width;
			wrapped_line_width = TGraphics_CharsWidth(in_g, in_font, inout_ss[0].s, 0, next_s - inout_ss[0].s);
		}while (wrapped_line_width <= in_max_width);	/* In a usual state It must be larger than in_max_width. */

		if (next_s - inout_ss[0].s > first_char_len) {
			if (in_wordwrap && first_char_len <= 1 && last_word_width > 0) {
				next_s = last_word_s;
				next_len = last_word_len;
				wrapped_line_width = last_word_width;
			} else {
				SLIM_SS_FORWARD(next_s, next_len, -first_char_len);
				wrapped_line_width = wrapped_line_width_prev;
			}
		}
		inout_ss[1].s = inout_ss[0].s;
		inout_ss[1].len = next_s - inout_ss[0].s;
		SLIM_SPLIT_SS_SET(inout_ss[0], next_s, next_len);
		line_width = wrapped_line_width;
		if (first_char_len == 0){
			need_split = slim_false;
		}else{
			need_split = (next_len > 0) ? slim_true : slim_false;
		}
	} else {
		SLIM_SPLIT_SS_SET(inout_ss[1], inout_ss[0].s, inout_ss[0].len);
		SLIM_SPLIT_SS_SET(inout_ss[0], inout_ss[0].s, 0);
		need_split = slim_false;
	}

	if (out_width)
		*out_width = line_width;

	return need_split;
}


/* TListCompoItemList */
static slim_bool
TListCompoItemList_Initialize(TListCompoItemList *self)
{
	slim_pix pix;
	TTree *tree;

	self->fItems = 0;
	self->fRows = 0;
	tree = &self->fBase;
	if (TTree_Initialize(tree)){
		pix = TTree_ZeroNewItem(tree, sizeof(slim_int));
		if (pix != slim_pix_nil){
			TTree_SetRoot(tree, pix);
			return slim_true;
		}
		TTree_Finalize(tree);
	}
	return slim_false;
}

#define TListCompoItemList_Finalize(self)	{TTree_Finalize(&(self)->fBase);}
#define	TListCompoItemList_Length(self)		((self)->fItems)
#define TListCompoItemList_Rows(self)		((self)->fRows)
#define TListCompoItemList_IsEmpty(self)	(TListCompoItemList_Length((self)) == 0)
#define TListCompoItemList_CountupItems(self, n)	((self)->fItems += (n))
#define TListCompoItemList_CountupRows(self, n)		((self)->fRows += (n))
#define TListCompoItemList_LockItem(self, pix)		((TListCompoItem *)(TTree_LockItem(&(self)->fBase, (pix))))
#define TListCompoItemList_UnlockItem(self, pix)	(TTree_UnlockItem(&(self)->fBase, (pix)))
#define TListCompoItemList_LocateItem(self, pix)	((TListCompoItem *)(TTree_LocateItem(&(self)->fBase, (pix))))
#define TListCompoItemList_UnlocateItem(self, pix)	(TTree_UnlocateItem(&(self)->fBase, (pix)))
#define TListCompoItemList_First(self)	(TTree_FirstChild(&(self)->fBase, TTree_Root(&(self)->fBase)))
#define TListCompoItemList_Next(self, pix)	(TTree_Next(&(self)->fBase, (pix)))

static slim_pix
TListCompoItemList_NthChild(TListCompoItemList *self, slim_pix in_parent, slim_int in_n, slim_int in_items)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	if (in_n >= 0){
		if (in_n >= in_items)
			return slim_pix_nil;

		if (in_n <= in_items / 2){
			pix = TTree_FirstChild(tree, in_parent);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
			while (in_n-- > 0)
				pix = TTree_Next(tree, pix);
#else
			while (in_n-- > 0) {
				pix = TTree_Next(tree, pix);
				if (!pix)
					break;
			}
#endif
		}else{
			in_n = in_items - in_n - 1;
			pix = TTree_LastChild(tree, in_parent);
			while (in_n-- > 0)
				pix = TTree_Prev(tree, pix);
		}
	} else {
		in_n = -in_n;
		if (in_n > in_items)
			return slim_pix_nil;

		if (in_n <= in_items / 2){
			pix = TTree_FirstChild(tree, in_parent);
			while (in_n-- > 0)
				pix = TTree_Prev(tree, pix);
		}else{
			in_n = in_items - in_n - 1;
			pix = TTree_LastChild(tree, in_parent);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
			while (in_n-- > 0)
				pix = TTree_Next(tree, pix);
#else
			while (in_n-- > 0) {
				pix = TTree_Next(tree, pix);
				if (!pix)
					break;
			}
#endif
		}
	}
	return pix;
}

#define TListCompoItemList_Nth(self, n)	TListCompoItemList_NthChild((self), TTree_Root(&(self)->fBase), (n), TListCompoItemList_Length((self)))

static slim_pix
TListCompoItemList_Prepend(TListCompoItemList *self, TListCompoItem *in_item)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_NewItem(tree, sizeof(TListCompoItem));
	if (pix != slim_pix_nil){
		TTree_SetItem(tree, pix, in_item, sizeof(TListCompoItem));
		TTree_ChainChildFirst(tree, TTree_Root(tree), pix);
		TListCompoItemList_CountupItems(self, 1);
	}
	return pix;
}

static slim_pix
TListCompoItemList_InsertBefore(TListCompoItemList *self, slim_pix in_pix, TListCompoItem *in_item)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_NewItem(tree, sizeof(TListCompoItem));
	if (pix != slim_pix_nil){
		TTree_SetItem(tree, pix, in_item, sizeof(TListCompoItem));
		TTree_ChainChildBefore(tree, TTree_Root(tree), in_pix, pix);
		TListCompoItemList_CountupItems(self, 1);
	}
	return pix;
}

static slim_pix
TListCompoItemList_Append(TListCompoItemList *self, TListCompoItem *in_item)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_NewItem(tree, sizeof(TListCompoItem));
	if (pix != slim_pix_nil){
		TTree_SetItem(tree, pix, in_item, sizeof(TListCompoItem));
		TTree_ChainChildLast(tree, TTree_Root(tree), pix);
		TListCompoItemList_CountupItems(self, 1);
	}
	return pix;
}

static void
TListCompoItemList_Remove(TListCompoItemList *self, slim_pix in_pix)
{
	TListCompoItem *item;
	slim_int lines;

	item = TListCompoItemList_LocateItem(self, in_pix);
	lines = item->fLines;
	TListCompoItemList_UnlocateItem(self, in_pix);

	TTree_Remove(&self->fBase, in_pix);
	TListCompoItemList_CountupItems(self, -1);
	TListCompoItemList_CountupRows(self, -lines);
}

static slim_bool
TListCompoItemList_BeginVisit(TListCompoItemList *self, slim_pix in_pix, TListCompoItemListVisit *inout_visit)
{
	TTree *tree;

	tree = &self->fBase;
	if (in_pix == slim_pix_nil){
		in_pix = TTree_FirstChild(tree, TTree_Root(tree));
		if (in_pix == slim_pix_nil)
			return slim_false;
	}
	return TTree_BeginVisit(tree, in_pix, inout_visit);
}

static TListCompoItem*
TListCompoItemList_VisitFirst(TListCompoItemList *self, TListCompoItemListVisit *inout_visit)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_FirstChild(tree, TTree_Root(tree));
	if (pix == slim_pix_nil)
		return slim_nil;
	return (TListCompoItem *)(TTree_VisitAt(tree, pix, inout_visit));
}

static TListCompoItem*
TListCompoItemList_VisitLast(TListCompoItemList *self, TListCompoItemListVisit *inout_visit)
{
	slim_pix pix;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_LastChild(tree, TTree_Root(tree));
	if (pix == slim_pix_nil)
		return slim_nil;
	return (TListCompoItem *)(TTree_VisitAt(tree, pix, inout_visit));
}

#define TListCompoItemList_EndVisit(self, visit)		(TTree_EndVisit(&(self)->fBase, (visit)))
#define TListCompoItemList_VisitAt(self, pix, visit)	((TListCompoItem *)(TTree_VisitAt(&(self)->fBase, (pix), (visit))))
#define TListCompoItemList_VisitNext(self, visit)		((TListCompoItem *)(TTree_VisitNext(&(self)->fBase, (visit))))
#define TListCompoItemList_VisitPrev(self, visit)		((TListCompoItem *)(TTree_VisitPrev(&(self)->fBase, (visit))))
#define TListCompoItemList_FirstLine(self, item_pix)	TTree_FirstChild(&(self)->fBase, (item_pix))
#define TListCompoItemList_LastLine(self, item_pix)		TTree_LastChild(&(self->fBase, (item_pix))

static slim_pix
TListCompoItemList_LineAppend(TListCompoItemList *self, slim_pix in_item_pix, TListCompoLine *in_line)
{
	slim_pix pix;
	TListCompoItem *item;
	TTree *tree;

	tree = &self->fBase;
	pix = TTree_NewItem(tree, sizeof(TListCompoLine));
	if (pix != slim_pix_nil){
		TTree_SetItem(tree, pix, in_line, sizeof(TListCompoLine));
		TTree_ChainChildLast(tree, in_item_pix, pix);
		item = TTree_LocateItem(tree, in_item_pix);
		item->fLines++;
		TTree_UnlocateItem(tree, in_item_pix);
		TListCompoItemList_CountupRows(self, 1);
	}
	return pix;
}

static void
TListCompoItemList_LineRemove(TListCompoItemList *self, slim_pix in_line_pix)
{
	slim_pix pix;
	TListCompoItem *item;

	pix = TTree_Parent(&self->fBase, in_line_pix);
	item = TListCompoItemList_LocateItem(self, pix);
	item->fLines--;
	TListCompoItemList_UnlocateItem(self, pix);
	TTree_Remove(&self->fBase, in_line_pix);
	TListCompoItemList_CountupRows(self, -1);
}

#define TListCompoItemList_LineSetLine(self, pix, line)	(TTree_SetItem(&(self)->fBase, (pix), (line), sizeof(TListCompoLine)))
#define TListCompoItemList_LineNext(self, pix)	(TTree_Next(&(self)->fBase, (pix)))
#define TListCompoItemList_LineVisitFirstLine(self, visit)	((TListCompoLine*)TTree_VisitFirstChild(&(self)->fBase, (visit)))
#define TListCompoItemList_LineVisitOwnerItem(self, visit)	((TListCompoItem*)TTree_VisitParent(&(self)->fBase, (visit)))
#define TListCompoItemList_LineVisitNext(self, visit)	((TListCompoLine*)TTree_VisitNext(&(self)->fBase, (visit)))
#define TListCompoItemList_LineVisitPrev(self, visit)	((TListCompoLine*)TTree_VisitPrev(&(self)->fBase, (visit)))
#define TListCompoItemList_LineLocate(self, pix)	((TListCompoLine*)TTree_LocateItem(&(self)->fBase, (pix)))
#define TListCompoItemList_LineUnlocate(self, pix)	(TTree_UnlocateItem(&(self)->fBase, (pix)))

static void
TListCompoItemList_MakeBlankLine(TListCompoItemList *self, slim_pix in_item_pix)
{
	TListCompoItem *item;
	TListCompoLine *line;
	slim_pix next, pix;

	pix = TListCompoItemList_FirstLine(self, in_item_pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	line = TListCompoItemList_LineLocate(self, pix);
	line->fTextOffLen.off = 0;
	line->fTextOffLen.len = 0;
	TListCompoItemList_LineUnlocate(self, pix);

	pix = TListCompoItemList_LineNext(self, pix);
	while (pix != slim_pix_nil){
		next = TListCompoItemList_LineNext(self, pix);
		TTree_Remove(&self->fBase, pix);
		TListCompoItemList_CountupRows(self, -1);
		pix = next;
	}
	item = TListCompoItemList_LocateItem(self, in_item_pix);
	item->fLines = 1;
	TListCompoItemList_UnlocateItem(self, in_item_pix);
}

static slim_bool
TListCompoItemList_Reformat(TListCompoItemList *self, slim_pix in_item_pix,
						   TGraphics *in_g, TFont in_font, slim_int in_charset,
						   slim_char *in_s, slim_int in_len,
						   slim_int in_width, slim_bool in_folding, slim_int in_min_lines, slim_int in_max_lines, slim_int in_flag)
{
	slim_split_ss ss[3];
	TListCompoLine line;
	slim_bool ret, split;
	slim_pix pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int index, lines;
#else
	slim_int lines;
#endif

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	index = 0;
#endif
	lines = 0;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	pix = TListCompoItemList_FirstLine(self, in_item_pix);
	if (in_folding){
		do {
			ret = slim_splboth_char(ss, SLIM_C('\n'));
			do {
				split = wave_split_by_width(in_g, in_font, in_charset, &ss[1], in_width, slim_false, slim_nil);
				line.fTextOffLen.off = ss[2].s - in_s;
				line.fTextOffLen.len = ss[2].len;
				if (pix != slim_pix_nil){
					TListCompoItemList_LineSetLine(self, pix, &line);
					pix = TListCompoItemList_LineNext(self, pix);
				}else{
					SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
					if (TListCompoItemList_LineAppend(self, in_item_pix, &line) == slim_pix_nil){
						SLIM_FROM_POP();
						return slim_false;
					}
					SLIM_FROM_POP();
				}
				lines++;
			}while(split && (in_max_lines <= 0 || lines < in_max_lines));
		} while(ret && (in_max_lines <= 0 || lines < in_max_lines));
	}else{
		do {
			ret = slim_splboth_char(ss, SLIM_C('\n'));
			line.fTextOffLen.off = ss[1].s - in_s;
			if (in_flag & WAVE_LISTCOMPO_MODE_TRUNCATE_TEXT){
				split = wave_split_by_width(in_g, in_font, in_charset, &ss[1], in_width, slim_false, slim_nil);
				line.fTextOffLen.len = ss[2].len;
			}else{
				line.fTextOffLen.len = ss[1].len;
			}
			if (pix != slim_pix_nil){
				TListCompoItemList_LineSetLine(self, pix, &line);
				pix = TListCompoItemList_LineNext(self, pix);
			}else{
				SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
				if (TListCompoItemList_LineAppend(self, in_item_pix, &line) == slim_pix_nil){
					SLIM_FROM_POP();
					return slim_false;
				}
				SLIM_FROM_POP();
			}
			lines++;
		} while(ret && (in_max_lines <= 0 || lines < in_max_lines));
	}

	/* padding line */
	line.fTextOffLen.off = 0;
	line.fTextOffLen.len = 0;
	for (; lines < in_min_lines; lines++){
		if (pix != slim_pix_nil){
			TListCompoItemList_LineSetLine(self, pix, &line);
			pix = TListCompoItemList_LineNext(self, pix);				
		}else{
			SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
			if (TListCompoItemList_LineAppend(self, in_item_pix, &line) == slim_pix_nil){
				SLIM_FROM_POP();
				return slim_false;
			}
			SLIM_FROM_POP();
		}
	}

	while (pix != slim_pix_nil){
		slim_pix next;
		next = TListCompoItemList_LineNext(self, pix);
		TListCompoItemList_LineRemove(self, pix);
		pix = next;
	}

	return slim_true;
}

static slim_int
TListCompoItemList_RowsToIndex(TListCompoItemList *self, slim_int in_rows)
{
	TListCompoItemListVisit visit;
	TListCompoItem *item;
	slim_int index, rows;

	SLIM_ENTER(TListCompoItemList_RowsToIndex);

	index = 0;
	rows = 0;

	SLIM_ASSERT(in_rows >= 0 && in_rows < TListCompoItemList_Rows(self));

	if (TListCompoItemList_BeginVisit(self, slim_pix_nil, &visit)){
		item = TListCompoItemList_VisitFirst(self, &visit);
		while (item && rows + item->fLines <= in_rows){
			rows += item->fLines;
			index++;
			item = TListCompoItemList_VisitNext(self, &visit);
		}
		TListCompoItemList_EndVisit(self, &visit);
	}
	return index;
}

static slim_int
TListCompoItemList_IndexToRows(TListCompoItemList *self, slim_int in_index, slim_pix *out_item_pix)
{
	TListCompoItemListVisit visit;
	TListCompoItem *item;
	slim_int index, rows;
	slim_pix pix;

	SLIM_ENTER(TListCompoItemList_IndexToRows);

	index = 0;
	rows = 0;
	pix = slim_pix_nil;
	if (TListCompoItemList_BeginVisit(self, slim_pix_nil, &visit)){
		item = TListCompoItemList_VisitFirst(self, &visit);
		while (index != in_index){
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
			if (!item)
				break;
#endif
			rows += item->fLines;
			index++;
			item = TListCompoItemList_VisitNext(self, &visit);
		}
		pix = visit.fIndex;
		TListCompoItemList_EndVisit(self, &visit);
	}
	if (out_item_pix)
		*out_item_pix = pix;
	return rows;
}


/* TListCompo */
static slim_int
TListCompo_PageScrollRows(TWnd self)
{
	/* only when self is showing, this can be called. */
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	slim_int policy, maxrows;

	SLIM_ENTER(TListCompo_PageScrollRows);

	maxrows = TListCompo_MaxRows(self);
	policy = TListCompo_LocateAuxData(self, ctx)->fMode->fPageScrollPolicy;
	TListCompo_UnlocateAuxData(self, ctx);
	if (policy & WAVE_LISTCOMPO_PAGESCROLL_FULL0)
		maxrows--;
	else if (policy & WAVE_LISTCOMPO_PAGESCROLL_FULL1)
		/* just maxrows */;
	else if (policy & WAVE_LISTCOMPO_PAGESCROLL_HALF)
		maxrows /= 2;

	if (maxrows == 0)
		maxrows = 1;
	return maxrows;
}

static void
TListCompo_AdjustTopIndex(TWnd self)
{
	/* only when self is showing, this can be called. */
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	TListCompoAuxData *auxdata;
	slim_int maxrows, rows;

	SLIM_ENTER(TListCompo_AdjustTopIndex);

	maxrows = TListCompo_MaxRows(self);
	auxdata = TListCompo_LockAuxData(self, ctx);
	rows = TListCompoItemList_Rows(&auxdata->fItemList);
	if (auxdata->fTopRows + maxrows > rows) {
		auxdata->fTopRows = rows - maxrows;
		if (auxdata->fTopRows < 0) {
			auxdata->fTopRows = 0;
		}
	}
	TListCompo_UnlockAuxData(self, ctx);
}


static void
TListCompo_SendActionEvent(TWnd self, slim_int in_action)
{
	TEvent e;

	SLIM_ENTER(TListCompo_SendActionEvent);

	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = self;
	e.fKeyCode = (slim_int)in_action;
	e.fKeyChar = WAVE_COMPO_TYPE_LIST;
	e.fArg = (slim_opaque)in_action;
	TWnd_SendEvent(self, &e);
}

static void
TListCompo_InvalItemRect(TWnd self, slim_int in_index)
{
	TRect r0, r1;

	SLIM_ENTER(TListCompo_InvalItemRect);

	/* area of the item indexed by in_index */
	 if (TWnd_IsShowing(self)) {
		TWnd_ContentRect(self, &r0);
		if (TListCompo_ItemRect(self, in_index, &r1)){
			if (TRect_IntersectRect(&r0, &r1, &r1)) {
				TWnd_InvalRect(self, &r1);
			}
		}
	}
}

static void
TListCompo_InvalInsideMargin(TWnd self)
{
	TRect r;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_InvalInsideMargin);

	/* area of all content and scrollbar */
	auxdata = TListCompo_LockAuxData(self, ctx);
	if (TWnd_IsShowing(self)) {
		TWnd_FrameRectX(self, &r, self);
		TRect_InsetEdgesA(&r, auxdata->fStyle->fMargin);
		TWnd_InvalRect(self, &r);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

static void
TListCompo_ScrollIntoViewOfCaret(TWnd self)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_int maxrows, h, rows;
	slim_bool needinval;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ScrollIntoViewOfCaret);

	maxrows = TListCompo_MaxRows(self);
	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (TListCompoItemList_Length(list)){
		rows = TListCompoItemList_IndexToRows(list, auxdata->fCaretIndex, &pix);
		item = TListCompoItemList_LocateItem(list, pix);
		h = item->fLines;
		TListCompoItemList_UnlocateItem(list, pix);
	}else{
		rows = 0;
		item = slim_nil;
		h = 0;
	}
	if (rows < auxdata->fTopRows) {
		auxdata->fTopRows = rows;
		needinval = slim_true;
	} else if (rows + h > auxdata->fTopRows + maxrows) {
		if (h > maxrows)
			h = maxrows;
		auxdata->fTopRows = rows - (maxrows - h);
		needinval = slim_true;
	} else {
		needinval = slim_false;
	}
	TListCompo_UnlocateAuxData(self, ctx);

	if (TWnd_IsShowing(self) && needinval) {
		TWnd_ScrollCancelMode(self);
		TListCompo_InvalInsideMargin(self);
	}
}

void
TListCompo_AdjustScrollPos(TWnd self)
{
	/* only when self is showing, this can be called. */

	TListCompoAuxData *auxdata;
	slim_int rows, maxrows, min, max;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_AdjustScrollPos);

	auxdata = TListCompo_LockAuxData(self, ctx);
	min = 0;
	max = TWnd_ScrollVRes(self);
	rows = TListCompoItemList_Rows(&auxdata->fItemList);
	if (rows > 0) {
		min = Wnd_ScrollRatio(max, auxdata->fTopRows, rows);
		maxrows = TListCompo_MaxRows(self);
		if (auxdata->fTopRows + maxrows < rows) {
			max = Wnd_ScrollRatio(max, auxdata->fTopRows + maxrows, rows);
		}
	}
	TListCompo_UnlockAuxData(self, ctx);
	TWnd_ScrollSetPos(self, slim_false, min, max);
}

static void
TListCompo_SetFocused(TWnd self, slim_bool in_focused)
{
	TListCompoAuxData *auxdata;
	slim_bool focused;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetFocused);

	auxdata = TListCompo_LockAuxData(self, ctx);
	focused = ((auxdata->fStateFlag & WAVE_LISTCOMPO_FOCUSED) != 0) ? slim_true : slim_false;
	if (focused != in_focused) {
		auxdata->fStateFlag ^= WAVE_LISTCOMPO_FOCUSED;
		TWnd_InvalFrameRect(self);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

static void
TListCompo_DrawItems(TWnd self, TGraphics *in_g)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoStyle *style;
	slim_int height, index, indent, cindex;
	slim_char *s;
	TColor color;
	TRect r0, r1, img_r;
	slim_int flag, caret, items, lines, line;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool selecting, enabled, item_enabled;
#else
	slim_bool enabled, item_enabled;
#endif
	TWWWPixelMap *image;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_int marquee_max_offset, marquee_offset;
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

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	style = auxdata->fStyle;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	selecting = ((auxdata->fStateFlag & WAVE_LISTCOMPO_SELECTING) != 0) ? slim_true : slim_false;
#endif
	caret = auxdata->fCaretIndex;
	items = TListCompoItemList_Length(list);
	TRect_SetRect(&img_r, &auxdata->fImageSize);
#ifdef WAVE_CONFIG_USE_MARQUEE
	marquee_max_offset = auxdata->fMarqueeMaxOffset;
	marquee_offset = auxdata->fMarqueeOffset;
	s_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), SLIM_T(" "), 0, 1) * marquee_offset;
#endif
	TListCompo_UnlocateAuxData(self, ctx);

	TWnd_ContentRect(self, &r0);
	height = TListCompo_ItemHeight(self);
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
				if (marquee_max_offset && caret == index) {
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

/* class's event handler function */
static slim_bool
TListCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_bool ret;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleInitialize);

	auxdata = TListCompo_LockAuxData(self, ctx);
	auxdata->fStateFlag = 0;
	auxdata->fTopRows = 0;
	auxdata->fCaretIndex = 0;
#ifdef WAVE_CONFIG_USE_MARQUEE
	auxdata->fMarqueeMaxOffset = 0;
	auxdata->fMarqueeOffset = 0;
#endif
	TRect_SetXYWH(&auxdata->fImageSize, 0, 0, 0, 0);
	auxdata->fStyle = TWave_ListCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_ListCompo_ClassMode(TWnd_Wave(self));
	if (auxdata->fMode->fDisableScrollBar)
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	list = &auxdata->fItemList;
	SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
	if (!TListCompoItemList_Initialize(list)) {
		SLIM_FROM_POP();
		TListCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}
	SLIM_FROM_POP();
	ret = WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event);
	if (!ret) {
		TListCompoItemList_Finalize(list);
	}
	TListCompo_UnlockAuxData(self, ctx);
	return ret;
}

static slim_bool
TListCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItemListVisit visit;
	TListCompoItem *item;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleFinalize);

#ifdef WAVE_CONFIG_USE_MARQUEE
	TListCompo_EndMarquee(self);
#endif
	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (TListCompoItemList_BeginVisit(list, slim_pix_nil, &visit)) {
		item = TListCompoItemList_VisitFirst(list, &visit);
		while (item != slim_nil) {
			if (item->fText != slim_nil) {
				TString_Delete(item->fText);
			}
			item = TListCompoItemList_VisitNext(list, &visit);
		}
		TListCompoItemList_EndVisit(list, &visit);
	} else {
		/* no item, so do nothing. */
	}
	TListCompoItemList_Finalize(list);
	TListCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event);
}

static slim_bool
TListCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	SLIM_ENTER(TListCompo_HandleCalcContentRect);

	auxdata = TListCompo_LockAuxData(self, ctx);
	TRect_SetRect(out_content, in_frame);
	TRect_InsetEdgesA(out_content, auxdata->fStyle->fMargin);
	TListCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

static slim_bool
TListCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TColor bgcolor;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandlePaint);

	/* content background (even items background) */
	TWnd_ContentRect(self, &r);
	bgcolor = TListCompo_LocateAuxData(self, ctx)->fStyle->fItemBackgroundColor[0];
	TListCompo_UnlocateAuxData(self, ctx);
	TGraphics_SetColor(in_g, bgcolor);
	TGraphics_FillRect(in_g, &r);
	/* items */
	TListCompo_DrawItems(self, in_g);
	return slim_true;
}

static slim_bool
TListCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	slim_int stateflag;
	TRect r;
	TColor color;
	TGUIStyle *wndstyle;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	slim_int margin[SLIM_EDGES];

	SLIM_ENTER(TListCompo_HandleFramePaint);

	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	TRect_Offset0(&r);
	wndstyle = TWnd_Style(self);
	auxdata = TListCompo_LocateAuxData(self, ctx);
	stateflag = auxdata->fStateFlag;
	margin[SLIM_EDGE_TOP] = auxdata->fStyle->fMargin[SLIM_EDGE_TOP];
	margin[SLIM_EDGE_BOTTOM] = auxdata->fStyle->fMargin[SLIM_EDGE_BOTTOM];
	margin[SLIM_EDGE_LEFT] = auxdata->fStyle->fMargin[SLIM_EDGE_LEFT];
	margin[SLIM_EDGE_RIGHT] = auxdata->fStyle->fMargin[SLIM_EDGE_RIGHT];
	TListCompo_UnlocateAuxData(self, ctx);
	/* margin (focused condition) */
	if ((stateflag & WAVE_LISTCOMPO_FOCUSED) != 0) {
		color = wndstyle->fCompoFocusColor;
	} else {
		margin[SLIM_EDGE_TOP]--;
		margin[SLIM_EDGE_BOTTOM]--;
		margin[SLIM_EDGE_LEFT]--;
		margin[SLIM_EDGE_RIGHT]--;

		TRect_InsetEdgesA(&r, margin);
		TGraphics_SetColor(in_g, wndstyle->fCompoNonFocusColor);
		TGraphics_FrameRect(in_g, &r, 1);

		TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
		TRect_Offset0(&r);
		color = TWnd_BackgroundColor(self);
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRectEdges(in_g, &r, margin);
	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	TRect_Offset0(&r);
	TRect_InsetEdgesA(&r, auxdata->fStyle->fMargin);
	/* scrool bar (only sets up a position. actual drawing is entrusted to window system.) */
	if (!TWnd_ScrollIsKnobDragging(self)) {
		TListCompo_AdjustScrollPos(self);
	}
	return WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event); /* draw scroll bar. */
}

static slim_bool
TListCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_bool selecting;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	selecting = TListCompo_LocateAuxData(self, ctx)->fStateFlag & WAVE_LISTCOMPO_SELECTING;
	TListCompo_UnlocateAuxData(self, ctx);

	return selecting;
}

static slim_bool
TListCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	TListCompoMode *mode;
	slim_bool selecting, multiple, onceexit, cyclic_scroll, selected, setcaret, select_ok, ret;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int caretindex, caretrow, old_caretrow, lastindex, scrollrows, length, i, old_caretindex, save_offset, disable_keyrepeat, toprow, shortcut_modifiers, height;
#else
	slim_int caretindex, caretrow, old_caretrow, lastindex, scrollrows, length, i, save_offset, toprow, shortcut_modifiers;
#endif
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	TListCompoItem *item;
	TListCompoItemList *list;
	TListCompoItemListVisit visit;

	SLIM_ENTER(TListCompo_HandleKeyPress);

	SLIM_ASSERT(TWnd_IsEnabled(self));


	auxdata = TListCompo_LockAuxData(self, ctx);
	length = TListCompoItemList_Rows(&auxdata->fItemList);
	lastindex = TListCompoItemList_Length(&auxdata->fItemList) - 1;
	selecting = ((auxdata->fStateFlag & WAVE_LISTCOMPO_SELECTING) != 0) ? slim_true : slim_false;
	multiple = ((auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) != 0) ? slim_true : slim_false;
	onceexit = auxdata->fMode->fOnceExitInMultiple;
	mode = auxdata->fMode;
	cyclic_scroll = auxdata->fMode->fCyclicScroll;
	shortcut_modifiers = auxdata->fMode->fShortCutModifiers;
	caretindex = auxdata->fCaretIndex;
	save_offset = auxdata->fMode->fPageScrollPolicy & WAVE_LISTCOMPO_PAGESCROLL_SAVE_CARET_OFFSET;
	caretrow = (caretindex >= 0) ? TListCompoItemList_IndexToRows(&auxdata->fItemList, caretindex, slim_nil) : -1;
	old_caretrow = caretrow;
	toprow = auxdata->fTopRows;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	disable_keyrepeat = slim_false;
	old_caretindex = caretindex;
	height = TListCompo_ItemHeight(self);
#else
	TListCompo_ItemHeight(self);
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	i = 0;
#endif

	scrollrows = TListCompo_PageScrollRows(self);
	if (length > 0){
		select_ok = !(TListCompo_ItemFlag(self, caretindex) & (WAVE_LISTCOMPO_ITEM_SEPARATOR | WAVE_LISTCOMPO_ITEM_DISABLED));
		selected = TListCompo_IsSelectedItem(self, caretindex);
	}else{
		select_ok = slim_false;
		selected = slim_false;
	}
	setcaret = slim_false;
	ret = slim_false;
	TListCompo_UnlockAuxData(self, ctx);

	switch (in_keycode) {
	case SLIM_VK_ESCAPE:
	case SLIM_VK_TAB:
		if (selecting) {
			TListCompo_SetSelecting(self, slim_false);
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_EXIT_CANCEL);
			ret = slim_true;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
			disable_keyrepeat = slim_true;
#endif
		}
		break;
	case SLIM_VK_ENTER:
		if (!select_ok) {
			ret = slim_true;
			break;
		}
		if (selecting) {
			if (multiple) {
				TListCompo_SetItemSelected(self, !selected, caretindex);
				if (onceexit) {
					TListCompo_SetSelecting(self, slim_false);
					TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_EXIT_OK);
				}
			} else {
				TListCompo_SetSelecting(self, slim_false);
				TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_EXIT_OK);
			}
		} else {
			TListCompo_SetSelecting(self, slim_true);
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_ENTER);
		}
		ret = slim_true;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		disable_keyrepeat = slim_true;
#endif
		break;
	case SLIM_VK_PAGE_UP:
		if (selecting) {
			ret = slim_true;
			auxdata = TListCompo_LocateAuxData(self, ctx);
			list = &auxdata->fItemList;
			if (caretrow > 0) {
				caretrow -= scrollrows;
				if (caretrow < 0) {
					caretrow = 0;
				}
				caretindex = TListCompoItemList_RowsToIndex(list, caretrow);
				setcaret = slim_true;
			} else if (cyclic_scroll) {
				caretindex = lastindex;
				caretrow = length - 1;
				setcaret = slim_true;
			} else {
				if (!multiple && !selected) {
					setcaret = slim_true;
				}
			}

			if (TListCompoItemList_BeginVisit(list, slim_pix_nil, &visit)){
				item = TListCompoItemList_VisitAt(list, TListCompoItemList_Nth(list, caretindex), &visit);
				for (i = 0; i < lastindex && setcaret; i++) {
					if (!(item->fFlag & WAVE_LISTCOMPO_ITEM_SEPARATOR))
						break;
					caretrow -= item->fLines;
					caretindex--;
					item = TListCompoItemList_VisitPrev(list, &visit);
					if (item == slim_nil) {
						if (cyclic_scroll){
							caretrow = length;
							caretindex = lastindex;
							item = TListCompoItemList_VisitLast(list, &visit);
						}else{
							setcaret = slim_false;
						}
					}
				}
				TListCompoItemList_EndVisit(list, &visit);
			}
			TListCompo_UnlocateAuxData(self, ctx);
			if (i == lastindex)	/* All items are separator. */
				setcaret = slim_false;

			if (setcaret){
				if (save_offset && length > TListCompo_MaxRows(self)) {
					toprow += caretrow - old_caretrow;
					if (toprow < 0)
						toprow = 0;
					else if (toprow + TListCompo_MaxRows(self) > length + 1)
						toprow = length - TListCompo_MaxRows(self);
					TListCompo_SetTopRow(self, toprow);
				}
			}
		}
		break;
	case SLIM_VK_PAGE_DOWN:
		if (selecting) {
			ret = slim_true;
			auxdata = TListCompo_LocateAuxData(self, ctx);
			list = &auxdata->fItemList;
			if (caretindex < lastindex) {
				caretrow += scrollrows;
				if (caretrow >= length) {
					caretrow = length - 1;
				}
				caretindex = TListCompoItemList_RowsToIndex(list, caretrow);
				setcaret = slim_true;
			} else if (cyclic_scroll) {
				caretindex = 0;
				caretrow = 0;
				setcaret = slim_true;
			} else {
				if (!multiple && !selected) {
					setcaret = slim_true;
				}
			}

			if (TListCompoItemList_BeginVisit(list, slim_pix_nil, &visit)){
				item = TListCompoItemList_VisitAt(list, TListCompoItemList_Nth(list, caretindex), &visit);
				for (i = 0; i < lastindex && setcaret; i++) {
					if (!(item->fFlag & WAVE_LISTCOMPO_ITEM_SEPARATOR))
						break;
					caretrow += item->fLines;
					caretindex++;
					item = TListCompoItemList_VisitNext(list, &visit);
					if (item == slim_nil) {
						if (cyclic_scroll){
							caretrow = 0;
							caretindex = 0;
							item = TListCompoItemList_VisitFirst(list, &visit);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
							if (!item)
								break;
#endif
						}else{
							setcaret = slim_false;
						}
					}
				}
				TListCompoItemList_EndVisit(list, &visit);
			}
			TListCompo_UnlocateAuxData(self, ctx);
			if (i == lastindex)	/* All items are separator. */
				setcaret = slim_false;

			if (setcaret){
				if (save_offset && length > TListCompo_MaxRows(self)) {
					toprow += caretrow - old_caretrow;
					if (toprow < 0)
						toprow = 0;
					else if (toprow + TListCompo_MaxRows(self) > length + 1)
						toprow = length + 1 - TListCompo_MaxRows(self);
					TListCompo_SetTopRow(self, toprow);
				}
			}
		}
		break;
	case SLIM_VK_LEFT:
		if (mode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_LRKEY) {
			break;
		}
		/* fall through */
	case SLIM_VK_UP:
		if (selecting) {
			if (multiple || selected) {
				if (caretindex > 0 || cyclic_scroll) {
					caretindex--;
					if (caretindex < 0)
						caretindex += lastindex + 1;
					setcaret = slim_true;
				}
			} else {
				setcaret = slim_true;
			}
			for (i = 0; i < lastindex; i++) {
				if (!(TListCompo_ItemFlag(self, caretindex) & WAVE_LISTCOMPO_ITEM_SEPARATOR))
					break;
				caretindex--;
				if (caretindex < 0) {
					if (cyclic_scroll)
						caretindex = lastindex;
					else
						setcaret = slim_false;
				}
			}
			if (i == lastindex)
				setcaret = slim_false;
			ret = slim_true;
		}
		break;

	case SLIM_VK_RIGHT:
		if (mode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_LRKEY) {
			break;
		}
		/* fall through */
	case SLIM_VK_DOWN:
		if (selecting) {
			if (multiple || selected) {
				if (caretindex < lastindex || cyclic_scroll) {
					caretindex++;
					if (caretindex > lastindex)
						caretindex -= lastindex + 1;
					setcaret = slim_true;
				}
			} else {
				setcaret = slim_true;
			}
			for (i = 0; i < lastindex; i++) {
				if (!(TListCompo_ItemFlag(self, caretindex) & WAVE_LISTCOMPO_ITEM_SEPARATOR))
					break;
				caretindex++;
				if (caretindex > lastindex) {
					if (cyclic_scroll)
						caretindex = lastindex;
					else
						setcaret = slim_false;
				}
			}
			if (i == lastindex)
				setcaret = slim_false;
			ret = slim_true;
		}
		break;
	case SLIM_VK_HOME:
		if (selecting) {
			if (caretindex > 0) {
				caretindex = 0;
				setcaret = slim_true;
			} else {
				if (!multiple && !selected) {
					setcaret = slim_true;
				}
			}
			for (i = 0; i < lastindex; i++) {
				if (!(TListCompo_ItemFlag(self, caretindex) & WAVE_LISTCOMPO_ITEM_SEPARATOR))
					break;
				caretindex++;
				if (caretindex > lastindex) {
					if (cyclic_scroll)
						caretindex = lastindex;
					else
						setcaret = slim_false;
				}
			}
			if (i == lastindex)
				setcaret = slim_false;
			ret = slim_true;
		}
		break;
	case SLIM_VK_END:
		if (selecting) {
			if (caretindex < lastindex) {
				caretindex = lastindex;
				setcaret = slim_true;
			} else {
				if (!multiple && !selected) {
					setcaret = slim_true;
				}
			}
			for (i = 0; i < lastindex; i++) {
				if (!(TListCompo_ItemFlag(self, caretindex) & WAVE_LISTCOMPO_ITEM_SEPARATOR))
					break;
				caretindex--;
				if (caretindex > lastindex) {
					if (cyclic_scroll)
						caretindex = lastindex;
					else
						setcaret = slim_false;
				}
			}
			if (i == lastindex)
				setcaret = slim_false;
			ret = slim_true;
		}
		break;
	case SLIM_VK_0:
	case SLIM_VK_1:
	case SLIM_VK_2:
	case SLIM_VK_3:
	case SLIM_VK_4:
	case SLIM_VK_5:
	case SLIM_VK_6:
	case SLIM_VK_7:
	case SLIM_VK_8:
	case SLIM_VK_9:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		disable_keyrepeat = slim_true;
#endif
		if (in_modifiers == shortcut_modifiers) {
			if (in_keycode == SLIM_VK_0)
				caretindex = 9;
			else
				caretindex = in_keycode - SLIM_VK_1;
			if (TListCompo_Items(self) > caretindex)
				setcaret = slim_true;
		}
		break;

	default:
		break;
	}

	if (setcaret && length) {
		if (multiple) {
			TListCompo_SetCaretIndex(self, caretindex);
		} else {
			TListCompo_SetCurrentSelectedItem(self, caretindex);
		}
	}

	return ret;
}

static slim_bool
TListCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool selecting, multiple;
#else
	slim_bool selecting;
#endif
	slim_int stateflag;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleMouseDown);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_IsEnabled(self)) {
		stateflag = TListCompo_LocateAuxData(self, ctx)->fStateFlag;
		TListCompo_UnlocateAuxData(self, ctx);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		multiple = ((stateflag & WAVE_LISTCOMPO_MULTIPLE) != 0) ? slim_true : slim_false;
#endif
		selecting = ((stateflag & WAVE_LISTCOMPO_SELECTING) != 0) ? slim_true : slim_false;
		if (!selecting) {
			TListCompo_SetSelecting(self, slim_true);
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_ENTER);
		}
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_bool selecting, multiple, selected;
	slim_int stateflag, index;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_IsEnabled(self)) {
		stateflag = TListCompo_LocateAuxData(self, ctx)->fStateFlag;
		TListCompo_UnlocateAuxData(self, ctx);
		multiple = ((stateflag & WAVE_LISTCOMPO_MULTIPLE) != 0) ? slim_true : slim_false;
		selecting = ((stateflag & WAVE_LISTCOMPO_SELECTING) != 0) ? slim_true : slim_false;
		if (!selecting) {
			TListCompo_SetSelecting(self, slim_true);
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_ENTER);
		}
		index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
		if (index >= 0) {
			selected = TListCompo_IsSelectedItem(self, index);
			if (multiple) {
				TListCompo_SetItemSelected(self, !selected, index);
				TListCompo_SetCaretIndex(self, index);
			} else {
				if (!selected) {
					TListCompo_SetCurrentSelectedItem(self, index);
				}
			}
		}
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
#ifdef WAVE_CONFIG_USE_MARQUEE
	TListCompoMode *mode;
#endif
	SLIM_ENTER(TListCompo_HandleGotFocus);

#ifdef WAVE_CONFIG_USE_MARQUEE
	mode = TListCompo_Mode(self);
	TListCompo_StartMarquee(self, mode->fMarqueeFirstDelay, mode->fMarqueeDelay);
#endif
	TListCompo_SetFocused(self, slim_true);
	return slim_false; /* do event bubbling. */
}

static slim_bool
TListCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	slim_int stateflag;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleLostFocus);

#ifdef WAVE_CONFIG_USE_MARQUEE
	TListCompo_EndMarquee(self);
#endif
	TListCompo_SetFocused(self, slim_false);
	stateflag = TListCompo_LocateAuxData(self, ctx)->fStateFlag;
	TListCompo_UnlocateAuxData(self, ctx);
	if ((stateflag & WAVE_LISTCOMPO_SELECTING) != 0) {
		TListCompo_SetSelecting(self, slim_false);
		TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_EXIT_FOCUS);
	}
	return WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event); /* do scroll cancel mode and event bubbling. */
}

static slim_bool
TListCompo_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int topindex;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleScrollLineUp);

	SLIM_ASSERT(!in_horizontal);
	topindex = TListCompo_LocateAuxData(self, ctx)->fTopRows;
	TListCompo_UnlocateAuxData(self, ctx);
	if (topindex > 0) { /* if there is no item, it is surely false. */
		TListCompo_SetTopRow(self, topindex - 1);
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	slim_int topindex, maxrows, rows;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleScrollLineDown);

	SLIM_ASSERT(!in_horizontal);
	maxrows = TListCompo_MaxRows(self);
	auxdata = TListCompo_LockAuxData(self, ctx);
	topindex = auxdata->fTopRows;
	rows = TListCompoItemList_Rows(&auxdata->fItemList);
	TListCompo_UnlockAuxData(self, ctx);
	if (topindex + maxrows < rows) { /* if there is no item, it is surely false. */
		TListCompo_SetTopRow(self, topindex + 1);
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int topindex;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleScrollPageUp);

	SLIM_ASSERT(!in_horizontal);
	topindex = TListCompo_LocateAuxData(self, ctx)->fTopRows;
	TListCompo_UnlocateAuxData(self, ctx);
	if (topindex > 0) { /* if there is no item, it is surely false. */
		topindex -= TListCompo_PageScrollRows(self);
		if (topindex < 0) {
			topindex = 0;
		}
		TListCompo_SetTopRow(self, topindex);
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	slim_int topindex, maxrows, rows;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleScrollPageDown);

	SLIM_ASSERT(!in_horizontal);
	maxrows = TListCompo_MaxRows(self);
	auxdata = TListCompo_LockAuxData(self, ctx);
	topindex = auxdata->fTopRows;
	rows = TListCompoItemList_Rows(&auxdata->fItemList);
	TListCompo_UnlockAuxData(self, ctx);
	if (topindex + maxrows < rows) { /* if there is no item, it is surely false. */
		topindex += TListCompo_PageScrollRows(self);
		if (topindex + maxrows > rows) {
			topindex = rows - maxrows;
		}
		TListCompo_SetTopRow(self, topindex);
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event)
{
	TListCompoAuxData *auxdata;
	slim_int toprows, row, rows, res;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleScrollAbsolute);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TListCompo_LockAuxData(self, ctx);
	toprows = auxdata->fTopRows;
	rows = TListCompoItemList_Rows(&auxdata->fItemList);
	TListCompo_UnlockAuxData(self, ctx);
	res = TWnd_ScrollVRes(self);
	row = Wnd_ScrollRatio(rows, in_pos, res);
	if (row != toprows) {
		TListCompo_SetTopRow(self, row);
	} else {
		TListCompo_AdjustScrollPos(self);
	}
	return slim_true;
}

static slim_bool
TListCompo_HandleShow(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TListCompo_HandleShow);

	TListCompo_AdjustTopIndex(self);
	return slim_true;
}

static slim_bool
TListCompo_HandleEnable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TListCompo_HandleEnable);

	TListCompo_InvalInsideMargin(self);
	return slim_true;
}

static slim_bool
TListCompo_HandleDisable(TWnd self, TEvent *in_event)
{
	slim_int stateflag;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_HandleEnable);

	stateflag = TListCompo_LocateAuxData(self, ctx)->fStateFlag;
	TListCompo_UnlocateAuxData(self, ctx);
	if ((stateflag & WAVE_LISTCOMPO_SELECTING) != 0) {
		TListCompo_SetSelecting(self, slim_false);
		TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_EXIT_DISABLE);
	}
	TListCompo_InvalInsideMargin(self);
	return slim_true;
}

static slim_bool
TListCompo_HandleReshape(TWnd self, TRect *in_oldbound, TRect *in_newbound, TEvent *in_event)
{
	TListCompoItemList *list;
	TListCompoAuxData *auxdata;
	TListCompoItem *item;
	TListCompoMode *mode;
	TGraphics g;
	slim_int indent, charset;
	slim_pix pix;
	TString text;
	TFont font;
	TRect r;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	mode = TListCompo_Mode(self);
	if (mode->fEnableTextFolding && in_oldbound->fWidth != in_newbound->fWidth){
		font = TWnd_Font(self);
		charset = TWnd_Charset(self);
		TWnd_CreateTemporaryGraphics(self, &g);
		TWnd_ContentRect(self, &r);
		auxdata = TListCompo_LockAuxData(self, ctx);
		r.fWidth -= WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin);
		list = &auxdata->fItemList;

		/* reformat all */
		pix = TListCompoItemList_First(list);
		while (pix != slim_pix_nil){
			item = TListCompoItemList_LocateItem(list, pix);
			indent = WAVE_LISTCOMPO_ITEM_INDENT(item->fFlag);
			text = item->fText;
			TListCompoItemList_UnlocateItem(list, pix);
			if (text){
				TListCompoItemList_Reformat(list, pix, &g, font, charset, TString_Lock(text), TString_Length(text), r.fWidth - indent, mode->fEnableTextFolding, mode->fMinLines, mode->fMaxLines, mode->fFlag);
				TString_Unlock(text);
				/* Ugh! Memroy Crisis check */
			}
			pix = TListCompoItemList_Next(list, pix);
		}
		TListCompo_UnlockAuxData(self, ctx);
	}
	TListCompo_ScrollIntoViewOfCaret(self);
	TListCompo_InvalInsideMargin(self);

	return WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TListCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	slim_int flag, mask;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	TListCompoAuxData *auxdata = TListCompo_LockAuxData(self, ctx);

	SLIM_ENTER(TListCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TListCompo_HandleUpdateGuidance : %08x", self)); */

	/* If someone already set guidance information, preserve this */
	mask = inout_event->fKeyChar;
	flag = inout_event->fKeyCode;
	if ((auxdata->fStateFlag & WAVE_LISTCOMPO_SELECTING) != 0) {
		if (!auxdata->fMode->fCyclicScroll) {
			slim_int lastindex, caretindex;

			lastindex = TListCompoItemList_Length(&auxdata->fItemList) - 1;
			caretindex = auxdata->fCaretIndex;

			flag &= ~SLIM_GUIDANCE_DIRECTION;
			if (caretindex >= 0 && caretindex != lastindex) {
				if (auxdata->fMode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_LRKEY) {
					flag |= SLIM_GUIDANCE_DOWN;
				}else{
					flag |= (SLIM_GUIDANCE_RIGHT | SLIM_GUIDANCE_DOWN);
				}
			}
			if (caretindex != 0 && caretindex <= lastindex) {
				if (auxdata->fMode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_LRKEY) {
					flag |= SLIM_GUIDANCE_UP;
				}else{
					flag |= (SLIM_GUIDANCE_LEFT | SLIM_GUIDANCE_UP);
				}
			}
		} else {
			/* if cyclic scroll mode, any direction key is welcome. */
			flag |= SLIM_GUIDANCE_DIRECTION;
		}
		flag |= (SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
		mask |= (SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
	} else {
		flag |= SLIM_GUIDANCE_ENTER;
		mask |= SLIM_GUIDANCE_ENTER;
	}
	TListCompo_UnlockAuxData(self, ctx);

	inout_event->fKeyCode = flag;
	inout_event->fKeyChar = mask;
	inout_event->fModifiers = WAVE_COMPO_TYPE_LIST;
	inout_event->fArg = self;

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TListCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TListCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TListCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TListCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TListCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TListCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TListCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TListCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TListCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TListCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TListCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TListCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TListCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEUP, in_event, TListCompo_HandleScrollLineUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEDOWN, in_event, TListCompo_HandleScrollLineDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEUP, in_event, TListCompo_HandleScrollPageUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEDOWN, in_event, TListCompo_HandleScrollPageDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLABSOLUTE, in_event, TListCompo_HandleScrollAbsolute);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SHOW, in_event, TListCompo_HandleShow);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ENABLE, in_event, TListCompo_HandleEnable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DISABLE, in_event, TListCompo_HandleDisable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TListCompo_HandleReshape);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TListCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
			return WAVE_BASE_WBP(self, &ctx->fListCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_ListCompo_RegisterClass(TWave *in_wave)
{
	TListCompoStyle *compostyle;
	TListCompoMode *mode;
	TListCompoContext *ctx;

	SLIM_ENTER(TWave_ListCompo_RegisterClass);

	ctx = (TListCompoContext *)slim_memory_alloc(sizeof(TListCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_LIST, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fListCompoClassStyle;
	compostyle->fItemBackgroundColor[0] = SLIM_COLOR_WHITE;
	compostyle->fItemBackgroundColor[1] = SLIM_COLOR_BLACK;
	compostyle->fItemBackgroundColor[2] = SLIM_COLOR_WHITE;
	compostyle->fItemBackgroundColor[3] = SLIM_COLOR_BLACK;
	compostyle->fItemBackgroundColor[4] = SLIM_COLOR_WHITE;
	compostyle->fItemBackgroundColor[5] = SLIM_COLOR_BLACK;
	compostyle->fItemBackgroundColor[6] = SLIM_COLOR_WHITE;
	compostyle->fItemBackgroundColor[7] = SLIM_COLOR_BLACK;

	compostyle->fItemTextColor[0] = SLIM_COLOR_BLACK;
	compostyle->fItemTextColor[1] = SLIM_COLOR_WHITE;
	compostyle->fItemTextColor[2] = SLIM_COLOR_GRAY;
	compostyle->fItemTextColor[3] = SLIM_COLOR_GRAY;
	compostyle->fItemTextColor[4] = SLIM_COLOR_BLACK;
	compostyle->fItemTextColor[5] = SLIM_COLOR_WHITE;
	compostyle->fItemTextColor[6] = SLIM_COLOR_GRAY;
	compostyle->fItemTextColor[7] = SLIM_COLOR_GRAY;

	compostyle->fMargin[SLIM_EDGE_LEFT] = WAVE_LISTCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_TOP] = WAVE_LISTCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_LISTCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_LISTCOMPO_MARGIN;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_LISTCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_LISTCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_LISTCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_LISTCOMPO_TEXTMARGIN;

	mode = &ctx->fListCompoClassMode;
	mode->fPageScrollPolicy = WAVE_LISTCOMPO_PAGESCROLL_FULL0;
	mode->fOnceExitInMultiple = slim_false;
	mode->fCyclicScroll = slim_false;
	mode->fDisableScrollBar = slim_false;
	mode->fEnableTextFolding = slim_false;
#ifdef WAVE_CONFIG_USE_MARQUEE
	mode->fEnableMarquee = slim_false;
	mode->fMaxMarqueeCount = 0;
	mode->fMarqueeFirstDelay = 1000;
	mode->fMarqueeDelay = 500;
#endif
	mode->fShortCutModifiers = -1;
	mode->fFlag = WAVE_LISTCOMPO_MODE_NONE;
	mode->fMinLines = 0;
	mode->fMaxLines = 0;

	ctx->fListCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fListCompoClass, -1,
									sizeof(TListCompoAuxData), TListCompo_WndBehaviorProc);
	ctx->fListCompoClass.fClassStyle = (slim_opaque)compostyle;
	ctx->fListCompoClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, ctx->fListCompoClassHandle, SLIM_T("List"));
	return &ctx->fListCompoClass;
}

void
TWave_ListCompo_UnregisterClass(TWave *in_wave)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_LIST, slim_nil);
}

TListCompoStyle *
TWave_ListCompo_ClassStyle(TWave *in_wave)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	SLIM_ENTER(TWave_ListCompo_ClassStyle);

	return (TListCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fListCompoClassHandle);
}

TListCompoStyle *
TWave_ListCompo_ClassDefaultStyle(TWave *in_wave)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	SLIM_ENTER(TWave_ListCompo_ClassDefaultStyle);

	return (TListCompoStyle *)&ctx->fListCompoClassStyle;
}

TListCompoMode *
TWave_ListCompo_ClassMode(TWave *in_wave)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	SLIM_ENTER(TWave_ListCompo_ClassMode);

	return (TListCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fListCompoClassHandle);
}

void
TWave_ListCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TListCompoStyle *in_compostyle, TListCompoMode *in_compomode,
		slim_int *out_width, slim_int *out_height, slim_int *out_rowheight)
{
	/*
		The followings are the formula that window size is calculated from the result of this.
			window width = *out_width + [width of item's text]
			window height = *out_height + (*out_rowheight + [height of item's text]) * rows
	*/

	SLIM_ENTER(TWave_ListCompo_MinSize);

	if (in_wndstyle == slim_nil)
		in_wndstyle = TWave_GUIStyle_SystemStyle(in_wave);
	if (in_compostyle == slim_nil)
		in_compostyle = TWave_ListCompo_ClassStyle(in_wave);
	if (in_compomode == slim_nil)
		in_compomode = TWave_ListCompo_ClassMode(in_wave);
	if (out_width != slim_nil) {
		*out_width = WAVE_EDGE_WIDTH(in_compostyle->fMargin) + WAVE_EDGE_WIDTH(in_compostyle->fTextMargin);
		if (!in_compomode->fDisableScrollBar)
			*out_width += in_wndstyle->fScroll.fScrollSize;
	}
	if (out_height != slim_nil) {
		*out_height = WAVE_EDGE_HEIGHT(in_compostyle->fMargin);
	}
	if (out_rowheight != slim_nil) {
		*out_rowheight = WAVE_EDGE_HEIGHT(in_compostyle->fTextMargin);
	}
}

TWnd
TWave_ListCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	SLIM_ENTER(TWave_ListCompo_New);
	return TWave_ListCompo_NewWithFlag(in_wave, in_parent, in_bounds, 0, 0);
}

TWnd
TWave_ListCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	TWnd ret;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_VSCROLL;
	slim_int flag;

	SLIM_ENTER(TWave_ListCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fListCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_LIST);
	return ret;
}

TWndClassHandle
TWave_ListCompo_ClassHandle(TWave *in_wave)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LIST);
	return ctx->fListCompoClassHandle;
}

TListCompoStyle *
TListCompo_Style(TWnd self)
{
	TListCompoAuxData *auxdata;
	TListCompoStyle *compostyle;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_Style);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TListCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TListCompoStyle *
TListCompo_SetStyle(TWnd self, TListCompoStyle *in_style)
{
	TListCompoAuxData *auxdata;
	TListCompoStyle *compostyle;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetStyle);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TListCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TListCompoMode *
TListCompo_Mode(TWnd self)
{
	TListCompoAuxData *auxdata;
	TListCompoMode *compomode;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_Mode);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	TListCompo_UnlocateAuxData(self, ctx);
	return compomode;
}

TListCompoMode *
TListCompo_SetMode(TWnd self, TListCompoMode *in_mode)
{
	TListCompoAuxData *auxdata;
	TListCompoMode *compomode;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetMode);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TListCompo_UnlocateAuxData(self, ctx);

	if (in_mode->fDisableScrollBar){
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	}else{
		TWnd_AndFlag(self, ~(WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL));
	}
	TWnd_CalcContentRect(self);
	
	return compomode;
}

slim_int
TListCompo_Items(TWnd self)
{
	TListCompoAuxData *auxdata;
	slim_int items;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_Items);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	items = TListCompoItemList_Length(&auxdata->fItemList);
	TListCompo_UnlocateAuxData(self, ctx);
	return items;
}

slim_int
TListCompo_Rows(TWnd self)
{
	TListCompoAuxData *auxdata;
	slim_int items;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_Rows);

	auxdata = TListCompo_LockAuxData(self, ctx);
	items = TListCompoItemList_Rows(&auxdata->fItemList);
	TListCompo_UnlockAuxData(self, ctx);
	return items;
}

slim_bool
TListCompo_AddItem(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index)
{
	return TListCompo_AddItemWithFlag(self, in_s, in_len, in_index, 0);
}

slim_bool
TListCompo_AddItemWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index, slim_int in_flag)
{
	/*	Insert the created item before the item indexed by in_index.
			When in_index is 0, prepend the created item.
			When in_index is -1, append the created item.				*/

	TListCompoItemList *list;
	TListCompoAuxData *auxdata;
	TListCompoItem item;
	TListCompoLine line;
	TGraphics g;
	slim_pix pix;
	TRect r;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_AddItem);

	if (in_s != slim_nil) {
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
		item.fText = String_NewSS(in_s, in_len);
		SLIM_FROM_POP();
		if (item.fText == slim_nil) {
			return slim_false;
		}
	} else {
		item.fText = slim_nil;
	}
	item.fFlag = in_flag;
	item.fImage = slim_nil;
	item.fLines = 0;
	item.fData = 0;

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (in_index < 0) {
		SLIM_ASSERT(in_index == -1);
		SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
		pix = TListCompoItemList_Append(list, &item);
		SLIM_FROM_POP();
	} else {
		if (in_index == 0) {
			SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
			pix = TListCompoItemList_Prepend(list, &item);
			SLIM_FROM_POP();
		} else {
			SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
			pix = TListCompoItemList_Nth(list, in_index);
			SLIM_FROM_PUSH(SLIM_WAVE_FROM_COMPO_LIST);
			pix = TListCompoItemList_InsertBefore(list, pix, &item);
			SLIM_FROM_POP();
		}
	}
	
	if (pix == slim_pix_nil)
		goto error_exit;

	if (item.fText != slim_nil){
		TWnd_CreateTemporaryGraphics(self, &g);
		TWnd_ContentRect(self, &r);
		r.fWidth -= WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin);
		if (!TListCompoItemList_Reformat(list, pix, &g, TWnd_Font(self), TWnd_Charset(self), in_s, in_len, r.fWidth, auxdata->fMode->fEnableTextFolding, auxdata->fMode->fMinLines, auxdata->fMode->fMaxLines, auxdata->fMode->fFlag)){
			goto error_exit;
		}
	}else{
		line.fTextOffLen.off = 0;
		line.fTextOffLen.len = 0;
		if (TListCompoItemList_LineAppend(list, pix, &line) == slim_pix_nil)
			goto error_exit;
	}

	/* adjust caret index */
	if (in_index >= 0 && in_index <= auxdata->fCaretIndex && TListCompoItemList_Length(list) > 1) {
		auxdata->fCaretIndex++;
	}
	TWnd_ScrollCancelMode(self);
	TListCompo_InvalInsideMargin(self); /* do it more efficiently? */
	TListCompo_UnlockAuxData(self, ctx);
	return slim_true;
	
error_exit:
	TString_Delete(item.fText);
	if (pix != slim_pix_nil)
		TListCompoItemList_Remove(list, pix);
	TListCompo_UnlockAuxData(self, ctx);
	return slim_false;
}

void
TListCompo_DeleteItem(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_DeleteItem);

#ifdef WAVE_CONFIG_USE_MARQUEE
	auxdata = TListCompo_LockAuxData(self, ctx);
#else
	auxdata = TListCompo_LocateAuxData(self, ctx);
#endif
	list = &auxdata->fItemList;

	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil){
		item = TListCompoItemList_LocateItem(list, pix);
		if (item->fText != slim_nil) {
			TString_Delete(item->fText);
		}
		TListCompoItemList_UnlocateItem(list, pix);
		TListCompoItemList_Remove(list, pix);

		/* adjust caret index */
		if (in_index < auxdata->fCaretIndex) {
			auxdata->fCaretIndex--;
		} else if (in_index == auxdata->fCaretIndex) {
#ifdef WAVE_CONFIG_USE_MARQUEE
			auxdata->fMarqueeMaxOffset = 0;
			auxdata->fMarqueeOffset = 0;
			TListCompo_StartMarquee(self, auxdata->fMode->fMarqueeFirstDelay, auxdata->fMode->fMarqueeDelay);
#endif
			if (in_index >= TListCompoItemList_Length(list) && auxdata->fCaretIndex > 0)
				auxdata->fCaretIndex--;
			if (!(auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE)){
				pix = TListCompoItemList_Nth(list, auxdata->fCaretIndex);
				if (pix != slim_pix_nil){
					item = TListCompoItemList_LocateItem(list, pix);
					item->fFlag |= WAVE_LISTCOMPO_ITEM_SELECTED;
					TListCompoItemList_UnlocateItem(list, pix);
				}
			}
		}
	}
#ifdef WAVE_CONFIG_USE_MARQUEE
	TListCompo_UnlockAuxData(self, ctx);
#else
	TListCompo_UnlocateAuxData(self, ctx);
#endif
	TWnd_ScrollCancelMode(self);
	TListCompo_AdjustTopIndex(self);
	TListCompo_InvalInsideMargin(self); /* do it more efficiently? */
}

slim_bool
TListCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	slim_int indent;
	TString text;
	TRect r;
	TGraphics g;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ReplaceItemText);

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;

	pix = TListCompoItemList_Nth(list, in_index);
	if (pix == slim_pix_nil)
		goto error_exit;

	TWnd_CreateTemporaryGraphics(self, &g);
	TWnd_ContentRect(self, &r);
	item = TListCompoItemList_LockItem(list, pix);
	indent = WAVE_LISTCOMPO_ITEM_INDENT(item->fFlag);
	r.fX += indent;
	r.fWidth -= (WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin) + indent);
	/* replace text */
	if (in_s == slim_nil){
		text = slim_nil;
		TListCompoItemList_MakeBlankLine(list, pix);
	}else{
		text = String_NewSS(in_s, in_len);
		if (text == slim_nil)
			goto error_exit_new;
		if (!TListCompoItemList_Reformat(list, pix, &g, TWnd_Font(self), TWnd_Charset(self), in_s, in_len, r.fWidth, auxdata->fMode->fEnableTextFolding, auxdata->fMode->fMinLines, auxdata->fMode->fMaxLines, auxdata->fMode->fFlag))
			goto error_exit_reformat;
	}
	if (item->fText)
		TString_Delete(item->fText);
	item->fText = text;

	TListCompoItemList_UnlockItem(list, pix);
	TListCompo_UnlockAuxData(self, ctx);
	TListCompo_ScrollIntoViewOfCaret(self);
	TListCompo_InvalInsideMargin(self); /* do it more efficiently? */
	return slim_true;

error_exit_reformat:
	TString_Delete(text);
	text = item->fText;
	if (text){
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		slim_bool ret;
		ret = TListCompoItemList_Reformat(list, pix, &g, TWnd_Font(self), TWnd_Charset(self), TString_Lock(text), TString_Length(text), r.fWidth, auxdata->fMode->fEnableTextFolding, auxdata->fMode->fMinLines, auxdata->fMode->fMaxLines, auxdata->fMode->fFlag);
#else
		TListCompoItemList_Reformat(list, pix, &g, TWnd_Font(self), TWnd_Charset(self), TString_Lock(text), TString_Length(text), r.fWidth, auxdata->fMode->fEnableTextFolding, auxdata->fMode->fMinLines, auxdata->fMode->fMaxLines, auxdata->fMode->fFlag);
#endif
		TString_Unlock(text);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		SLIM_ASSERT(ret);	/* always success. */
#endif
	}else{
		TListCompoItemList_MakeBlankLine(list, pix);
	}
error_exit_new:
	TListCompoItemList_UnlockItem(list, pix);
error_exit:
	TListCompo_UnlockAuxData(self, ctx);
	return slim_false;
}


TString
TListCompo_ItemText(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TString text;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemText);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil) {
		text = TListCompoItemList_LocateItem(list, pix)->fText;
		TListCompoItemList_UnlocateItem(list, pix);
	}else{
		text = slim_nil;
	}
	TListCompo_UnlocateAuxData(self, ctx);
	return text; /* must not delete or change this. */
}

void
TListCompo_SetItemFlag(TWnd self, slim_int in_index, slim_int in_flag)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	slim_bool reformat;
	TString text;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetItemFlag);

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	item = TListCompoItemList_LocateItem(list, pix);
	reformat = ((item->fFlag & WAVE_LISTCOMPO_ITEM_INDENT_MASK) != (in_flag & WAVE_LISTCOMPO_ITEM_INDENT_MASK));
	item->fFlag = in_flag;
	text = item->fText;
	TListCompoItemList_UnlocateItem(list, pix);

	if (reformat && text){
		TGraphics g;
		TRect r;

		TWnd_CreateTemporaryGraphics(self, &g);
		TWnd_ContentRect(self, &r);
		r.fWidth -= (WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin) + WAVE_LISTCOMPO_ITEM_INDENT(in_flag));
		TListCompoItemList_Reformat(list, pix, &g, TWnd_Font(self), TWnd_Charset(self), TString_Lock(text), TString_Length(text), r.fWidth, auxdata->fMode->fEnableTextFolding, auxdata->fMode->fMinLines, auxdata->fMode->fMaxLines, auxdata->fMode->fFlag);
		TString_Unlock(text);
		/* Ugh! No error check */
	}	
	TListCompo_UnlockAuxData(self, ctx);
}

slim_int
TListCompo_ItemFlag(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_pix pix;
	slim_int flag;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemFlag);

	flag = 0;
	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix){
		flag = TListCompoItemList_LocateItem(list, pix)->fFlag;
		TListCompoItemList_UnlocateItem(list, pix);
	}
	TListCompo_UnlocateAuxData(self, ctx);
	return flag;
}

void
TListCompo_SetItemImage(TWnd self, slim_int in_index, TWWWPixelMap *in_image)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetItemImage);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil){
		item = TListCompoItemList_LocateItem(list, pix);
		item->fImage = in_image;
		TListCompoItemList_UnlocateItem(list, pix);
	}
	TListCompo_UnlocateAuxData(self, ctx);
}

TWWWPixelMap *
TListCompo_ItemImage(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_pix pix;
	TWWWPixelMap *image;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemImage);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil){
		image = TListCompoItemList_LocateItem(list, pix)->fImage;
		TListCompoItemList_UnlocateItem(list, pix);
	}else{
		image = slim_nil;
	}
	TListCompo_UnlocateAuxData(self, ctx);
	return image;
}

void
TListCompo_SetItemData(TWnd self, slim_int in_index, slim_opaque in_data)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetItemData);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	item = TListCompoItemList_LocateItem(list, pix);
	item->fData = in_data;
	TListCompoItemList_UnlocateItem(list, pix);
	TListCompo_UnlocateAuxData(self, ctx);
}

slim_opaque
TListCompo_ItemData(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_pix pix;
	slim_opaque data;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemData);

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	data = TListCompoItemList_LocateItem(list, pix)->fData;
	TListCompoItemList_UnlocateItem(list, pix);
	TListCompo_UnlockAuxData(self, ctx);
	return data;
}

slim_int
TListCompo_TopIndex(TWnd self)
{
	/* in_index may be adjusted in accordance with the max rows. */

	slim_int ret;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_TopIndex);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	ret = auxdata->fTopRows;
	ret = TListCompoItemList_RowsToIndex(&auxdata->fItemList, ret);
	TListCompo_UnlocateAuxData(self, ctx);

	return ret;
}

void
TListCompo_SetTopIndex(TWnd self, slim_int in_index)
{
	/* in_index may be adjusted in accordance with the max rows. */

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_int rows;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetTopIndex);

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (!TListCompoItemList_IsEmpty(list)) {
		SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
		rows = TListCompoItemList_IndexToRows(list, in_index, slim_nil);
		if (auxdata->fTopRows != rows) {
			auxdata->fTopRows = rows;
			if (TWnd_IsShowing(self)) {
				TListCompo_InvalInsideMargin(self);
				TListCompo_AdjustTopIndex(self);
			}
		}
	} else {
		SLIM_ASSERT(in_index == 0);
	}
	TListCompo_UnlockAuxData(self, ctx);
}


void
TListCompo_SetCaretIndex(TWnd self, slim_int in_index)
{
	/*	must not call this in single-selection list, except that there is no selected item.
		if caret is not visible, be scrolled into view.	*/

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetCaretIndex);

	if (in_index < 0)
		return;

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (!TListCompoItemList_IsEmpty(list)) {
		SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
		SLIM_ASSERT(SLIM_IF_THEN((auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) == 0,
				TListCompo_CurrentSelectedItemIndex(self) < 0));
		if (auxdata->fCaretIndex != in_index) {
			TListCompo_InvalItemRect(self, auxdata->fCaretIndex);
			TListCompo_InvalItemRect(self, in_index);
#ifdef WAVE_CONFIG_USE_MARQUEE
			auxdata->fMarqueeMaxOffset = 0;
			auxdata->fMarqueeOffset = 0;
			TListCompo_StartMarquee(self, auxdata->fMode->fMarqueeFirstDelay, auxdata->fMode->fMarqueeDelay);
#endif
			auxdata->fCaretIndex = in_index;
			TListCompo_ScrollIntoViewOfCaret(self);
		}
	} else {
		SLIM_ASSERT(in_index == 0);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

slim_int
TListCompo_CaretIndex(TWnd self)
{
	TListCompoAuxData *auxdata;
	slim_int index;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_CaretIndex);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	if (TListCompoItemList_Length(&auxdata->fItemList) == 0)
		index = -1;
	else
		index = auxdata->fCaretIndex;
	TListCompo_UnlocateAuxData(self, ctx);

	return index;
}

slim_int
TListCompo_CurrentSelectedItemIndex(TWnd self)
{
	/*	must not call this in multiple-selection list.	*/

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_int index;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_CurrentSelectedItemIndex);

	index = -1;
	auxdata = TListCompo_LocateAuxData(self, ctx);
	SLIM_ASSERT((auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) == 0);
	list = &auxdata->fItemList;
	pix = TListCompoItemList_Nth(list, auxdata->fCaretIndex);
	if (pix != slim_pix_nil){
		item = TListCompoItemList_LocateItem(list, pix);
		if ((item->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED)) {
			index = auxdata->fCaretIndex;
		}
		TListCompoItemList_UnlocateItem(list, pix);
	}
	TListCompo_UnlocateAuxData(self, ctx);
	return index;
}

void
TListCompo_SetCurrentSelectedItem(TWnd self, slim_int in_index)
{
	/*	must not call this in multiple-selection list.
		if in_index is -1, be set to have no selected item.
		if caret is not visible, be scrolled into view.	*/

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItemListVisit visit;
	TListCompoItem *item;
	slim_bool needinval;
	slim_int index;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetCurrentSelectedItem);

	auxdata = TListCompo_LockAuxData(self, ctx);
	SLIM_ASSERT((auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) == 0);
	list = &auxdata->fItemList;
	if (!TListCompoItemList_IsEmpty(list)) {
		SLIM_ASSERT(in_index >= -1 && in_index < TListCompoItemList_Length(list));

		if (auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE){
			if (TListCompoItemList_BeginVisit(list, slim_pix_nil, &visit)){
				index = 0;
				item = TListCompoItemList_VisitFirst(list, &visit);
				while (item){
					if (index == in_index){
						if ((item->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED) == 0){
							item->fFlag |= WAVE_LISTCOMPO_ITEM_SELECTED;
							TListCompo_InvalItemRect(self, index);
						}
					}else{
						if (item->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED){
							item->fFlag &= ~WAVE_LISTCOMPO_ITEM_SELECTED;
							TListCompo_InvalItemRect(self, index);
						}
					}
					item = TListCompoItemList_VisitNext(list, &visit);
					index++;
				}
				TListCompoItemList_EndVisit(list, &visit);
			}
		}else{
			if (auxdata->fCaretIndex != in_index){
			pix = TListCompoItemList_Nth(list, auxdata->fCaretIndex);
				if (pix != slim_pix_nil){
					item = TListCompoItemList_LocateItem(list, pix);
					item->fFlag &= ~WAVE_LISTCOMPO_ITEM_SELECTED;
					TListCompoItemList_UnlocateItem(list, pix);
					TListCompo_InvalItemRect(self, auxdata->fCaretIndex);
				}
			}
			if (in_index > -1){
				pix = TListCompoItemList_Nth(list, in_index);
				if (pix != slim_pix_nil){
					item = TListCompoItemList_LocateItem(list, pix);
					if ((item->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED) == 0){
						item->fFlag |= WAVE_LISTCOMPO_ITEM_SELECTED;
						needinval = slim_true;
					}else{
						needinval = slim_false;
					}
					TListCompoItemList_UnlocateItem(list, pix);
					if (needinval)
						TListCompo_InvalItemRect(self, in_index);
				}
			}
		}
			
		if (auxdata->fCaretIndex != in_index) {
#ifdef WAVE_CONFIG_USE_MARQUEE
			auxdata->fMarqueeMaxOffset = 0;
			auxdata->fMarqueeOffset = 0;
			TListCompo_StartMarquee(self, auxdata->fMode->fMarqueeFirstDelay, auxdata->fMode->fMarqueeDelay);
#endif
			auxdata->fCaretIndex = (in_index >= 0) ? in_index : 0;
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_SELCHANGED);
		}
		TListCompo_ScrollIntoViewOfCaret(self);
	} else {
		SLIM_ASSERT(in_index == 0 || in_index == -1);
	}
	TListCompo_UnlockAuxData(self, ctx);
}


slim_bool
TListCompo_IsSelectedItem(TWnd self, slim_int in_index)
{
	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	slim_pix pix;
	slim_bool selected;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_IsSelectedItem);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil) {
		selected = TListCompoItemList_LocateItem(list, pix)->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED;
		TListCompoItemList_UnlocateItem(list, pix);
	} else {
		SLIM_ASSERT(in_index == 0);
		selected = slim_false;
	}
	TListCompo_UnlocateAuxData(self, ctx);
	return selected;
}

void
TListCompo_SetItemSelected(TWnd self, slim_bool in_selected, slim_int in_index)
{
	/*	must not call this in single-selection list.	*/

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoItem *item;
	slim_pix pix;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetItemSelected);

	in_selected = in_selected ? WAVE_LISTCOMPO_ITEM_SELECTED : 0;
	auxdata = TListCompo_LockAuxData(self, ctx);
	SLIM_ASSERT((auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) != 0);
	list = &auxdata->fItemList;
	SLIM_ASSERT(in_index >= 0 && in_index < TListCompoItemList_Length(list));
	pix = TListCompoItemList_Nth(list, in_index);
	if (pix != slim_pix_nil) {
		item = TListCompoItemList_LockItem(list, pix);
		if ((item->fFlag & WAVE_LISTCOMPO_ITEM_SELECTED) != in_selected) {
			item->fFlag &= ~WAVE_LISTCOMPO_ITEM_SELECTED;
			item->fFlag |= in_selected;
			TListCompo_SendActionEvent(self, WAVE_LISTCOMPO_ACTION_SELCHANGED);
			TListCompo_InvalItemRect(self, in_index);
		}
		TListCompoItemList_UnlockItem(list, pix);
	} else {
		SLIM_ASSERT(in_index == 0);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

void
TListCompo_SetSelecting(TWnd self, slim_bool in_selecting)
{
	TListCompoAuxData *auxdata;
	slim_bool selecting;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetSelecting);

	auxdata = TListCompo_LockAuxData(self, ctx);
	selecting = ((auxdata->fStateFlag & WAVE_LISTCOMPO_SELECTING) != 0) ? slim_true : slim_false;
	if (selecting != in_selecting) {
		auxdata->fStateFlag ^= WAVE_LISTCOMPO_SELECTING;
		TListCompo_InvalItemRect(self, auxdata->fCaretIndex);
		TWnd_InvalFrameRect(self);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
		TWave_Wnd_UpdateGuidance(TWnd_Wave(self));
#endif
	}
	TListCompo_UnlockAuxData(self, ctx);
}

slim_bool
TListCompo_IsSelecting(TWnd self)
{
	slim_bool ret;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_IsSelecting);

	auxdata = TListCompo_LockAuxData(self, ctx);
	ret = (auxdata->fStateFlag & WAVE_LISTCOMPO_SELECTING) ? slim_true : slim_false;
	TListCompo_UnlockAuxData(self, ctx);

	return ret;
}
		
void
TListCompo_SetMultiple(TWnd self, slim_bool in_multiple)
{
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetMultiple);

	auxdata = TListCompo_LockAuxData(self, ctx);
	if (in_multiple) {
		auxdata->fStateFlag |= WAVE_LISTCOMPO_MULTIPLE;
	} else {
		auxdata->fStateFlag &= ~WAVE_LISTCOMPO_MULTIPLE;
		/* guarantee single-selection (be no selected item) */
		TListCompo_SetCurrentSelectedItem(self, -1);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

slim_bool
TListCompo_IsMultiple(TWnd self)
{
	slim_bool ret;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_IsMultiple);

	auxdata = TListCompo_LockAuxData(self, ctx);
	ret = (auxdata->fStateFlag & WAVE_LISTCOMPO_MULTIPLE) ? slim_true : slim_false;
	TListCompo_UnlockAuxData(self, ctx);

	return ret;
}

void
TListCompo_SetImageSize(TWnd self, slim_int in_width, slim_int in_height)
{
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_SetImageSize);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	auxdata->fImageSize.fWidth = in_width;
	auxdata->fImageSize.fHeight = in_height;
	TListCompo_UnlocateAuxData(self, ctx);
}

void
TListCompo_ImageSize(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ImageSize);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	*out_width = auxdata->fImageSize.fWidth;
	*out_height = auxdata->fImageSize.fHeight;
	TListCompo_UnlocateAuxData(self, ctx);
}

slim_int
TListCompo_ItemIndexByPosition(TWnd self, slim_int in_x, slim_int in_y)
{
	/*	only when self is showing, this can be called.
		coordinate of (in_x, in_y) is based on content of self.	*/

	TListCompoItemList *list;
	TListCompoAuxData *auxdata;
	slim_int rows, max_rows, index;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	
	SLIM_ENTER(TListCompo_ItemIndexByPosition);

	if (!TWnd_InsideContent(self, in_x, in_y))
		return -1;

	rows = in_y / TListCompo_ItemHeight(self);
	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	rows += auxdata->fTopRows;
	max_rows = TListCompoItemList_Rows(list);
	if (rows < max_rows) {
		index = TListCompoItemList_RowsToIndex(list, rows);
	}else{
		index = -1;
	}
	TListCompo_UnlocateAuxData(self, ctx);

	return index;
}

slim_bool
TListCompo_ItemRect(TWnd self, slim_int in_index, TRect *out_r)
{
	TListCompoItemList *list;
	TListCompoItem *item;
	TListCompoAuxData *auxdata;
	slim_int height;
	slim_bool ret;
	slim_pix pix;
	TRect r;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemRect);

	height = TListCompo_ItemHeight(self);
	TWnd_ContentRect(self, &r);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (in_index >= 0 && in_index < TListCompoItemList_Length(list)){
		r.fY = (TListCompoItemList_IndexToRows(list, in_index, &pix) - auxdata->fTopRows) * height;
		item = TListCompoItemList_LocateItem(list, pix);
		r.fHeight = item->fLines * height;
		TListCompoItemList_UnlocateItem(list, pix);
		ret = slim_true;
	}else{
		TRect_SetXYWH(&r, 0, 0, 0, 0);
		ret = slim_false;
	}
	TListCompo_UnlocateAuxData(self, ctx);

	if (out_r)
		TRect_SetRect(out_r, &r);
	
	return ret;
}

TString
TListCompo_LineInfo(TWnd self, slim_int in_index, slim_int in_line, slim_offlen *out_offlen)
{
	TListCompoItemList *list;
	TListCompoAuxData *auxdata;
	TListCompoItem *item;
	TListCompoLine *line;
	slim_offlen offlen;
	TString str;
	slim_pix item_pix, pix;
	slim_int lines;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_LineInfo);

	str = slim_nil;
	offlen.off = 0;
	offlen.len = 0;
	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	item_pix = TListCompoItemList_Nth(list, in_index);
	if (item_pix != slim_pix_nil){
		item = TListCompoItemList_LocateItem(list, item_pix);
		lines = item->fLines;
		if (in_line < lines)
			str = item->fText;
		TListCompoItemList_UnlocateItem(list, item_pix);
		if (str){
			pix = TListCompoItemList_NthChild(list, item_pix, in_line, lines);
			SLIM_ASSERT(pix != slim_pix_nil);
			line = TListCompoItemList_LineLocate(list, pix);
			offlen = line->fTextOffLen;
			TListCompoItemList_LineUnlocate(list, pix);
		}
	}
	TListCompo_UnlocateAuxData(self, ctx);

	if (out_offlen)
		*out_offlen = offlen;
	return str;
}

slim_int
TListCompo_ItemHeight(TWnd self)
{
	TFontMetrics met;
	TGraphics g;
	TListCompoAuxData *auxdata;
	slim_int ret;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_ItemHeight);

	TWnd_CreateTemporaryGraphics(self, &g);
	TGraphics_FontMetrics(&g, TWnd_Font(self), &met);
	auxdata = TListCompo_LocateAuxData(self, ctx);
	ret = met.fHeight + WAVE_EDGE_HEIGHT(auxdata->fStyle->fTextMargin);
	TListCompo_UnlocateAuxData(self, ctx);

	return ret;
}

slim_int
TListCompo_ItemHeightByIndex(TWnd self, slim_int in_index)
{
	TListCompoItemList *list;
	TListCompoAuxData *auxdata;
	slim_pix pix;
	slim_int ret, height, items;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	height = TListCompo_ItemHeight(self);

	auxdata = TListCompo_LocateAuxData(self, ctx);
	list = &auxdata->fItemList;
	pix = TListCompoItemList_Nth(list, in_index);
	items = TListCompoItemList_LocateItem(list, pix)->fLines;
	TListCompoItemList_UnlocateItem(list, pix);
	TListCompo_UnlocateAuxData(self, ctx);

	ret = height * items;

	return ret;
}

slim_int
TListCompo_MaxRows(TWnd self)
{
	/* only when self is showing, this can be called. */

	TRect r;
	slim_int maxrows;

	SLIM_ENTER(TListCompo_MaxRows);

	TWnd_ContentRect(self, &r);
	maxrows = r.fHeight / TListCompo_ItemHeight(self);
	if (maxrows == 0) {
		maxrows = 1;
	}
	return maxrows;
}

slim_int
TListCompo_State(TWnd self)
{
	slim_int ret;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	SLIM_ENTER(TListCompo_State);

	ret = TListCompo_LocateAuxData(self, ctx)->fStateFlag;
	TListCompo_UnlocateAuxData(self, ctx);

	return ret;
}


#ifdef WAVE_CONFIG_USE_MARQUEE

static void
TListCompo_MarqueeProc(TWnd self, slim_opaque in_arg)
{
	TListCompoMarqueeArg *arg = (TListCompoMarqueeArg *)in_arg;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	TGraphics g;
	slim_int caret, mb, space;
	slim_char *p;
	TString str;
	TRect r;

	SLIM_ASSERT(self == TWave_FocusWnd(TWnd_Wave(self)));

	auxdata = TListCompo_LockAuxData(self, ctx);
	caret = auxdata->fCaretIndex;

	if (arg->fInitial) {
		TWnd_ContentRect(self, &r);
		r.fWidth -= TListCompo_ItemIndent(self, caret)
					+ WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin)
					+ WAVE_EDGE_WIDTH(auxdata->fStyle->fMargin);

		TWnd_CreateTemporaryGraphics(self, &g);
		space = TGraphics_CharsWidth(&g, TGraphics_Font(&g), SLIM_T(" "), 0, 1);
		
		arg->fSpacer = r.fWidth / space;
		if (r.fWidth % space != 0){
			arg->fSpacer++;
		}
		auxdata->fMarqueeMaxOffset = TListCompo_CalcMarqueeInfo(self);

		TWnd_SetTimer(self, arg->fDelay, TListCompo_MarqueeProc, in_arg);
	}
	arg->fInitial = slim_false;

	if (auxdata->fMarqueeMaxOffset) {
		str = TListCompo_ItemText(self, caret);
		if (str) {
			if (auxdata->fMarqueeOffset < 0){
				auxdata->fMarqueeOffset++;
			}else{
				p = TString_Lock(str);
				p += auxdata->fMarqueeOffset;
				mb = CharSet_CheckMultiByte(p, TString_Length(str) - auxdata->fMarqueeOffset, TWnd_Charset(self));
				TString_Unlock(str);
				auxdata->fMarqueeOffset += mb;

				if (auxdata->fMarqueeOffset > auxdata->fMarqueeMaxOffset || mb == 0) {
					auxdata->fMarqueeCount++;
					auxdata->fMarqueeOffset = -arg->fSpacer;
					if (auxdata->fMarqueeCount == auxdata->fMode->fMaxMarqueeCount) {
						auxdata->fMarqueeMaxOffset = 0;
						TListCompo_EndMarquee(self);
					}
				}
			}
			TListCompo_InvalItemRect(self, caret);
		}
	}
	TListCompo_UnlockAuxData(self, ctx);
}

slim_bool
TListCompo_StartMarquee(TWnd self, slim_int in_init_delay, slim_int in_delay)
{
	TListCompoMarqueeArg *arg;
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	/* Cancel Preceeding Marquee */
	TListCompo_EndMarquee(self);

	if (self != TWave_FocusWnd(TWnd_Wave(self))) {
		return slim_false;
	}

	if (TListCompo_LocateAuxData(self, ctx)->fMode->fEnableMarquee == slim_false) {
		TListCompo_UnlocateAuxData(self, ctx);
		return slim_false;
	}
	TListCompo_UnlocateAuxData(self, ctx);

	arg = slim_memory_alloc(sizeof(TListCompoMarqueeArg));
	if (arg) {
		arg->fInitial = slim_true;
		arg->fDelay = in_delay;

		auxdata = TListCompo_LocateAuxData(self, ctx);
		auxdata->fMarqueeOffset = 0;
		auxdata->fMarqueeCount = 0;
		TListCompo_UnlocateAuxData(self, ctx);
		TWnd_SetTimer(self, in_init_delay, TListCompo_MarqueeProc, (slim_opaque)arg);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TListCompo_EndMarquee(TWnd self)
{
	TListCompoContext *ctx;
	TListCompoAuxData *auxdata;
	slim_opaque arg;

	ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	auxdata = TListCompo_LocateAuxData(self, ctx);
	auxdata->fMarqueeOffset = 0;
	auxdata->fMarqueeCount = 0;
	TListCompo_UnlocateAuxData(self, ctx);

	arg = TWnd_KillTimer(self, TListCompo_MarqueeProc);
	if (arg)
		slim_memory_free(arg);
	return slim_true;
}

slim_int
TListCompo_CalcMarqueeInfo(TWnd self)
{
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	TListCompoAuxData *auxdata;
	TString str;
	slim_int ret;

	if (TListCompo_Items(self) <= 0)
		return 0;
	auxdata = TListCompo_LockAuxData(self, ctx);
	str = TListCompo_ItemText(self, auxdata->fCaretIndex);
#if 1
	ret = TString_Length(str);
#else
	{
		TRect r;
		slim_char *s;
		slim_int indent, charset, font, len;
		TGraphics g;

		ret = 0;
		TWnd_CreateTemporaryGraphics(self, &g);
		indent = TListCompo_ItemFlag(self, auxdata->fCaretIndex);
		indent = WAVE_LISTCOMPO_ITEM_INDENT(indent);
		TWnd_ContentRect(self, &r);
		r.fWidth -= indent + WAVE_EDGE_WIDTH(auxdata->fStyle->fTextMargin);
		charset = TWnd_Charset(self);
		font = TGraphics_Font(&g);
		s = TString_Lock(str);
		len = TString_Length(str);
		w = TGraphics_CharsWidth(&g, font, s, 0, len);
		ret = 0;
		if (r.fWidth < w)
			ret = len;
		TString_Unlock(str);
	}
#endif
	TListCompo_UnlockAuxData(self, ctx);

	return ret;
}

slim_bool
TListCompo_MarqueeInfo(TWnd self, slim_int *out_index, slim_int *out_offset)
{
	slim_bool ret;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	TListCompoAuxData *auxdata;

	auxdata = TListCompo_LocateAuxData(self, ctx);
	if (out_index)
		*out_index = auxdata->fCaretIndex;
	if (out_offset)
		*out_offset = auxdata->fMarqueeOffset;
	ret = auxdata->fMarqueeMaxOffset ? slim_true : slim_false;
	TListCompo_UnlocateAuxData(self, ctx);

	return ret;
}

#endif	/* WAVE_CONFIG_USE_MARQUEE */


void
TListCompo_SetTopRow(TWnd self, slim_int in_row)
{
	/* in_row may be adjusted in accordance with the max rows. */

	TListCompoAuxData *auxdata;
	TListCompoItemList *list;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);

	auxdata = TListCompo_LockAuxData(self, ctx);
	list = &auxdata->fItemList;
	if (!TListCompoItemList_IsEmpty(list)) {
		SLIM_ASSERT(in_row >= 0 && in_row < TListCompoItemList_Rows(list));
		if (auxdata->fTopRows != in_row) {
			auxdata->fTopRows = in_row;
			if (TWnd_IsShowing(self)) {
				TListCompo_InvalInsideMargin(self);
				TListCompo_AdjustTopIndex(self);
			}
		}
	} else {
		SLIM_ASSERT(in_row == 0);
	}
	TListCompo_UnlockAuxData(self, ctx);
}

slim_int
TListCompo_TopRow(TWnd self)
{
	TListCompoAuxData *auxdata;
	TListCompoContext *ctx = (TListCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LIST);
	slim_int rows;

	auxdata = TListCompo_LocateAuxData(self, ctx);
	rows = auxdata->fTopRows;
	TListCompo_UnlocateAuxData(self, ctx);

	return rows;
}
