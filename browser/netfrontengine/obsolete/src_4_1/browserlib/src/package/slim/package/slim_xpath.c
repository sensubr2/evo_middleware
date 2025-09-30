/*
	slim_xpath.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/package/slim_xpath.c 25    06/04/28 16:02 Endoh $ */

#include <slim/libwww.h>
#include <slim/package/xpath.h>


static slim_pix
TPageOutline_SkipIgnoredParentNode(TPageOutline* self, slim_pix in_pix)
{
	TOutlineItem *item;
	slim_pix cur;
	THTMLElementInfo *info;
	if(TPageOutline_ItemTypeID(self, in_pix) != SLIM_OUTLINE_TYPEID_ELEMENT)
		return in_pix;
	cur = in_pix;
	while(cur){
		item = TPageOutline_LocateItem(self, cur);
		info = TOutlineItem_GetHTMLElementInfo(item);
		TPageOutline_UnlocateItem(self, cur);
		if(info != SLIM_TOKEN_HTEL_dummy_ignored)
			break;
		cur = TPageOutline_ParentItem(self, cur);
	}
	return cur;
}

TXPathExpr *
TXPathPattern_GetExpr(TXPathPattern *self, slim_int in_index)
{
	if(in_index < 0 || self->fSteps <= in_index)
		return slim_nil;
	return self->fExpr + in_index;
}
#define TXPathProcessor_GetExpr(self, idx) TXPathPattern_GetExpr((self)->fPattern, (idx))

static slim_bool TXPathProcessor_ProcessExpr(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node);

static slim_bool
TXPathProcessor_CheckCSSStyle(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node)
{
	TOutlineItem *item;
	slim_pix style_pix = slim_pix_nil;
	TCSSLookUpCookie css_cookie;
	TStyleTuple *tuple, *in_tuple;
	slim_bool found = slim_false;

	item = TPageOutline_LockItem(self->fPageOutline, in_self_node);
	if(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT){
		style_pix = ((THTMLBox_Element *)item)->fStyle;
		if(!style_pix){
			TPageDepot_CSSLookUp(self->fPageDepot, self->fPageOutline, in_self_node, item->uElement.fAttrPix, &style_pix);
			if (!TPageDepot_IsInvalidCSSStyle(self->fPageDepot, ((THTMLBox_Element *)item)->fStyle)) {
				TCSSDict_ReduceLookupEntry(&self->fPageDepot->fCSSParser.fDict, ((THTMLBox_Element *)item)->fStyle);
			}
			((THTMLBox_Element *)item)->fStyle = style_pix;
		}
	}
	TPageOutline_UnlockItem(self->fPageOutline, in_self_node);
	if (TPageDepot_IsInvalidCSSStyle(self->fPageDepot, style_pix))
		return slim_false;	/* no style */

	if(!TPageDepot_BeginCSSLookUpCookie(self->fPageDepot, style_pix, SLIM_CSS_PSEUDO_NONE, &css_cookie))
		return slim_false;

	in_tuple = (TStyleTuple *)in_expr->fData;
	while (slim_true){
		tuple = (TStyleTuple *)TCSSLookUpCookie_LockNext(&css_cookie);
		if (tuple == slim_nil)
			break;
		if (tuple->uObject.fName == in_tuple->uObject.fName
		    && tuple->uObject.fType == in_tuple->uObject.fType){
			switch(tuple->uObject.fType){
			case SLIM_STYLE_TUPLE_BITFLAG:
				found = (tuple->uScalar.u.BitFlag & in_tuple->uScalar.u.BitFlag);
				break;
			case SLIM_STYLE_TUPLE_ENUM:
				found = (tuple->uEnum.fEnum == in_tuple->uEnum.fEnum);
				break;
			}
		}
		TCSSLookUpCookie_Unlock(&css_cookie);
		if(found)
			break;
	}
	TPageDepot_EndCSSLookUpCookie(self->fPageDepot, &css_cookie);
	return found;
}	

static slim_bool
TXPathProcessor_CheckNode(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node)
{
	slim_int id;
	TOutlineItem *item;
	slim_bool match = slim_false;	
	TXPathExpr *next_expr;

	id = TPageOutline_ItemTypeID(self->fPageOutline, in_self_node);
	switch(in_expr->fSubType){
	case SLIM_XPATHEXPR_SUBTYPE_TRUE:
		match = slim_true;
		break;
	case SLIM_XPATHEXPR_SUBTYPE_FALSE:
		match = slim_false;
		break;
	case SLIM_XPATHEXPR_SUBTYPE_TEXT:
		if(id == SLIM_OUTLINE_TYPEID_TEXT)
			match = slim_true;
		break;
	case SLIM_XPATHEXPR_SUBTYPE_CSS:
		match = TXPathProcessor_CheckCSSStyle(self, in_expr, in_self_node);
		break;
	default:
		if(id == SLIM_OUTLINE_TYPEID_ELEMENT){
			item = TPageOutline_LocateItem(self->fPageOutline, in_self_node);
			if(item->uObject.fType->fVariantFlag == SLIM_FLAG_NONE){
				match = ((THTMLElementInfo *)in_expr->fData == TOutlineItem_GetHTMLElementInfo(item));
			}
			TPageOutline_UnlocateItem(self->fPageOutline, in_self_node);
		}
		break;
	}

	if(in_expr->fNOT)
		match = !match;
	if(!match)
		return slim_false;
	next_expr = TXPathProcessor_GetExpr(self, in_expr->fAND);
	if(!next_expr)
		return slim_true;
	/* Ugh! recursive */
	return TXPathProcessor_ProcessExpr(self, next_expr, in_self_node);
}

struct ForeachCheckNode_Arg {
	slim_pix fStartPix;
	TXPathProcessor *fProcessor;
	TXPathExpr *fExpr;
};

static slim_int
Tree_Foreach_CheckNode(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	struct ForeachCheckNode_Arg *arg = (struct ForeachCheckNode_Arg *)in_arg;

	if(in_pix == arg->fStartPix)
		return SLIM_TREE_FOREACH_CONTINUE;

	if(!TXPathProcessor_CheckNode(arg->fProcessor, arg->fExpr, in_pix))
		return SLIM_TREE_FOREACH_CONTINUE;
	return SLIM_TREE_FOREACH_BREAK;
}

static slim_bool
TXPathProcessor_FindDescendant(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node)
{
	struct ForeachCheckNode_Arg arg;
	arg.fStartPix = in_self_node;
	arg.fProcessor = self;
	arg.fExpr = in_expr;

	return TPageOutline_Foreach1(
		self->fPageOutline, in_self_node, Tree_Foreach_CheckNode,
		(slim_opaque)&arg, slim_nil );
}

static slim_bool
TXPathProcessor_FindAncestor(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node)
{
	struct ForeachCheckNode_Arg arg;
	arg.fStartPix = in_self_node;
	arg.fProcessor = self;
	arg.fExpr = in_expr;
	return TPageOutline_ForeachA(
		self->fPageOutline, in_self_node, Tree_Foreach_CheckNode,
		(slim_opaque)&arg, slim_nil );
}

static slim_bool
TXPathProcessor_ProcessExpr(TXPathProcessor *self, TXPathExpr *in_expr, slim_pix in_self_node)
{
	slim_pix tmp_pix;
	slim_bool match = slim_false;
	TXPathExpr *expr;

	expr = in_expr;
	while(expr){
		switch(expr->fType){
		case SLIM_XPATHEXPR_TYPE_CURRENT:
			match = TXPathProcessor_CheckNode(self, expr, self->fCurrentNode);
			break;
		case SLIM_XPATHEXPR_TYPE_SELF:
			match = TXPathProcessor_CheckNode(self, expr, in_self_node);
			break;
		case SLIM_XPATHEXPR_TYPE_CHILD:
			tmp_pix = TPageOutline_FirstChild(self->fPageOutline, in_self_node);
			while(tmp_pix){
				match = TXPathProcessor_CheckNode(self, expr, tmp_pix);
				if(match)
					break;
				tmp_pix = TPageOutline_NextItem(self->fPageOutline, tmp_pix);
			}
			break;
		case SLIM_XPATHEXPR_TYPE_PARENT:
			tmp_pix = TPageOutline_ParentItem(self->fPageOutline, in_self_node);
			tmp_pix = TPageOutline_SkipIgnoredParentNode(self->fPageOutline, tmp_pix);
			match = TXPathProcessor_CheckNode(self, expr, tmp_pix);
			break;
		case SLIM_XPATHEXPR_TYPE_ANCESTOR:
			match = TXPathProcessor_FindAncestor(self, expr, in_self_node);
			break;
		case SLIM_XPATHEXPR_TYPE_NOT_ANCESTOR:
			match = !TXPathProcessor_FindAncestor(self, expr, in_self_node);
			break;
		case SLIM_XPATHEXPR_TYPE_DESCENDANT:
			match = TXPathProcessor_FindDescendant(self, expr, in_self_node);
			break;
		default:
			break;
		}
		if(match)
			return slim_true;
		expr = TXPathProcessor_GetExpr(self, expr->fOR);
		if(!expr)
			return slim_false;
	}
	return slim_false;
}

slim_bool
TXPathProcessor_IsMatchNode(TXPathProcessor *self, slim_pix in_current_node)
{
	TXPathExpr *expr;

	self->fCurrentNode = in_current_node;
	expr = TXPathProcessor_GetExpr(self, 0);
	return TXPathProcessor_ProcessExpr(self, expr, in_current_node);
}


void
TXPathProcessor_Initialize(TXPathProcessor *self, TXPathPattern *in_pattern, TPageOutline* in_outline, TPageDepot *in_depot)
{
	self->fPattern = in_pattern;
	self->fPageDepot = in_depot;
	self->fPageOutline = in_outline;
	self->fCurrentNode = slim_pix_nil;
}

void
TXPathProcessor_Finalize(TXPathProcessor *self)
{
}
