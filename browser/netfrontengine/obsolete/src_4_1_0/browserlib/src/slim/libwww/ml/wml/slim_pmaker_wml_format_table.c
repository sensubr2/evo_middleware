/*
	slim_pmaker_wml_format_table.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

#if 0
/* Openwave does not show the caption of the table.
 * In order to match the same outcome of Openwave,
 * the following code is comment out. */
static slim_bool
TWMLPageMaker_InsertCaptionElement(TWMLPageMaker *self, slim_pix in_pix, slim_offlen *in_title)
{
	slim_pix caption_pix, text_pix;

	caption_pix = TPageOutline_NewWMLElement(
		self->fBase.fPageOutline, SLIM_TOKEN_WMLEL_caption, slim_pix_nil, -1 );
	if( caption_pix == slim_pix_nil )
		return slim_false;
	TPageOutline_ChainChildFirst(self->fBase.fPageOutline, in_pix, caption_pix );

	text_pix = TPageOutline_NewText(self->fBase.fPageOutline, in_title->off, in_title->len); 
	if(!text_pix)
		return slim_false;
	TPageOutline_ChainChildFirst(self->fBase.fPageOutline, caption_pix, text_pix);
	
	return slim_true;
}
#endif

static slim_bool
TWMLPageMaker_InsertTBodyElement(TWMLPageMaker *self, slim_pix table_pix, slim_pix *out_pix)
{
	slim_pix tbody_pix;

	tbody_pix = TPageOutline_NewWMLElement(
		self->fBase.fPageOutline,SLIM_TOKEN_WMLEL_tbody, slim_pix_nil, -1 );

	if( tbody_pix == slim_pix_nil )
		return slim_false;

	TPageOutline_MoveChildlen(self->fBase.fPageOutline,
			   table_pix, tbody_pix );


	TPageOutline_ChainChildFirst(self->fBase.fPageOutline,
			      table_pix, tbody_pix );

	if( out_pix ) *out_pix = tbody_pix;

	return slim_true;
}

struct CheckColumns_Arg {
	TPageOutline *outline;
	TNetDoc *netdoc;
	slim_int columns;
	slim_offlen align, space;
	slim_int col_count;
	slim_bool result;
};

static void
WMLPageMaker_AddTDAlignAttr(TNetDoc *in_netdoc, TPageOutline *in_outline, slim_pix in_outline_pix,
							TOutlineItem * in_item, slim_offlen *align, slim_int col_count)
{
	TxxMLInfo *info;
	TOutlineNameID nameid; 
	slim_char * contstr;

	if (col_count > align->len)
		return;

	info = TxxMLSchemaStore_FindInfoByID(in_outline->fClass->fSchemaStore, SLIM_xxML_WML);

	TOutlineNameID_TK_Init(&nameid, info, (TToken *)SLIM_TOKEN_WMLAT_align);
	contstr = TPageOutline_LockContentString(in_outline, 0);

	TNetDoc_AppendAttributeNS(in_netdoc, in_outline_pix, in_item->uElement.fAttrPix,
		slim_nil, slim_nil, &nameid, contstr + align->off + col_count - 1, 1, SLIM_FLAG_NONE);

	TOutlineNameID_Tidy(&nameid);
	TPageOutline_UnlockContentString(in_outline);
}

static slim_int
Tree_Foreach_ModifyTD(slim_pix pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct CheckColumns_Arg *arg = (struct CheckColumns_Arg *)in_arg;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo(item)->fBase.fID != SLIM_TKID_WMLEL_td )
		return SLIM_TREE_FOREACH_CONTINUE;
	
	arg->col_count++;
	
	if( arg->col_count > arg->columns ){
		return SLIM_TREE_FOREACH_BREAK;
	}

	WMLPageMaker_AddTDAlignAttr(arg->netdoc, arg->outline, pix, item, &arg->align, arg->col_count);
	
	return SLIM_TREE_FOREACH_CONTINUE;
}

		
static slim_int
Tree_Foreach_CheckTR(slim_pix pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct CheckColumns_Arg *arg = (struct CheckColumns_Arg *) in_arg;
	slim_pix td_pix;
	TPageOutline *outline = arg->outline;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo(item)->fBase.fID != SLIM_TKID_WMLEL_tr )
		return SLIM_TREE_FOREACH_CONTINUE;

	arg->col_count = 0;

	if( TPageOutline_Foreach(
		outline, SLIM_TREE_FOREACH_TYPE_CHILDREN1, pix,
		Tree_Foreach_ModifyTD, in_arg, &td_pix) ){
		/* merge excess TD */
		slim_pix last_td, next, space;
		if(arg->space.off < 0){
			if(!TPageOutline_WriteContentString(arg->outline, SLIM_T(" "), 1, &arg->space.off, &arg->space.len))
				return SLIM_TREE_FOREACH_BREAK;
		}
		last_td = TPageOutline_PrevItem(outline, td_pix);
		while( td_pix ){
			next = TPageOutline_NextItem(outline, td_pix);
			space = TPageOutline_NewText(arg->outline, arg->space.off, arg->space.len, -1);
			if(!space)
				return SLIM_TREE_FOREACH_BREAK;
			TPageOutline_ChainChildLast(outline, last_td, space);
			TPageOutline_MoveChildlen(outline, td_pix, last_td);
			TPageOutline_RemoveItem(outline, td_pix);
			td_pix = next;
		}
	}
	else if( arg->col_count < arg->columns ){
		/* insert lacked TD */
		slim_int i;
		for( i=0; i<(arg->columns - arg->col_count); i++){
			slim_pix td_pix;
			td_pix = TPageOutline_NewWMLElement(
				arg->outline, SLIM_TOKEN_WMLEL_td, slim_pix_nil, -1 );
			if( !td_pix ){
				arg->result = slim_false;
				return SLIM_TREE_FOREACH_BREAK;
			}
			TPageOutline_ChainChildLast(arg->outline, pix, td_pix);
		}
	}		

	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_bool
TWMLPageMaker_CheckColumns(TWMLPageMaker *self, slim_pix tbody_pix, slim_int columns, slim_offlen *align)
{
	struct CheckColumns_Arg arg;

	arg.outline = self->fBase.fPageOutline;
	arg.netdoc = self->fBase.fNetDoc;
	arg.columns = columns;
	arg.align = *align;
	arg.space.off = -1;
	arg.space.len = 0;
	arg.result = slim_true;

	TPageOutline_Foreach1(
		self->fBase.fPageOutline,	tbody_pix,
		Tree_Foreach_CheckTR, (slim_opaque)&arg, slim_nil );

	return arg.result;
}

static slim_bool
TWMLPageMaker_PrepareTable(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_box)
{
	slim_int cols;
	slim_offlen columns, align;
#if 0
	/* Openwave does not show the caption of the table.
	 * In order to match the same outcome of Openwave,
	 * the following code is comment out. */
	slim_offlen title;
#endif
	slim_char *contstr;
	slim_pix tbody_pix;
	
	if(TWMLPageMaker_FindChildByID(
		self, in_pix, SLIM_TKID_WMLEL_tbody, slim_nil)){
		/* tbody already exists */
		return slim_true;
	}
	cols = columns.off = columns.len = 0;

	if( TWMLPageMaker_FindAttribute(
		self, &in_box->uElement, SLIM_TKID_WMLAT_columns,
		&columns.off, &columns.len )){
		contstr = TPageOutline_LocateContentString(self->fBase.fPageOutline, 0);
		cols = slim_ss_atoi(contstr + columns.off, columns.len, slim_nil, slim_nil );
		TPageOutline_UnlocateContentString(self->fBase.fPageOutline);
	}else{
		SLIM_DP(("missing columns attribute"));		
	}

	/* a default number of columns is 1 ('columns' is a mandatory attribute) */
	if (cols < 1){
		cols = 1;
	}
	
	if( !TWMLPageMaker_InsertTBodyElement(self, in_pix, &tbody_pix) ){
		SLIM_DP(("failed to insert TBody dummy element"));
		return slim_false;
	}

#if 0
	/* Openwave does not show the caption of the table.
	 * In order to match the same outcome of Openwave,
	 * the following code is comment out. */
	if(TWMLPageMaker_FindAttribute(
		self, &in_box->uElement, SLIM_TKID_WMLAT_title,
		&title.off, &title.len )){
		if(!TWMLPageMaker_InsertCaptionElement(self, in_pix, &title))
			return slim_false;
	}
#endif

	align.off = align.len = 0;
	TWMLPageMaker_FindAttribute(
		self, &in_box->uElement, SLIM_TKID_WMLAT_align,
		&align.off, &align.len );

	return TWMLPageMaker_CheckColumns(self, tbody_pix, cols, &align);
}

slim_bool
TWMLPageMaker_OpenTable(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style )
{
	TElementStyle style;
	TPageTableAttr tableattr;
	slim_bool ok;

	if(!TWMLPageMaker_PrepareTable(self, pix, item))
		return slim_false;

	TWMLPageMaker_PrepareElementStyle(self, pix, item, &style);

	tableattr.fFrame = SLIM_FLAG_NONE;
	tableattr.fRules = SLIM_FLAG_NONE;

	ok = TPageEditor_AppendTableElement(self->fBase.fPageEditor,TWMLPageMaker_GetParentEditorPix(self, pix),
		&self->fBase.fBeforeThis, &style, &tableattr, &item->uElement.fBase.fEditorElement);

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	return ok;
}

slim_bool
TWMLPageMaker_OpenTCAPTION(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_box, TElementStyle *in_style)
{
	return TPageEditor_AppendTCaptionElement(TPageMaker_PageEditor(self),
		 TWMLPageMaker_GetParentEditorPix(self, in_pix), &self->fBase.fBeforeThis,
		 in_style, slim_nil, &in_box->uElement.fBase.fEditorElement);
}

slim_bool
TWMLPageMaker_OpenTBody(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style )
{
	TElementStyle style;
	TPageTBodyAttr tbodyattr;
	slim_bool ok;

	TWMLPageMaker_PrepareElementStyle(self, pix, item, &style);

 	ok = TPageEditor_AppendTBodyElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,pix),
		&self->fBase.fBeforeThis, &style, &tbodyattr, &item->uElement.fBase.fEditorElement);

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	return ok;
}


slim_bool
TWMLPageMaker_OpenTRow(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style )
{
	TElementStyle style;
	TPageTRowAttr trowattr;
	slim_bool ok;

	TWMLPageMaker_PrepareElementStyle(self, pix, item, &style);

	ok = TPageEditor_AppendTRowElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self, pix),
		&self->fBase.fBeforeThis, &style, &trowattr /* this isn't used inside, so not initialized */, &item->uElement.fBase.fEditorElement);

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	return ok;

}

slim_bool
TWMLPageMaker_OpenTCell(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style )
{
	TElementStyle style;
	TPageTCellAttr tcellattr;
	slim_bool ok;

	TWMLPageMaker_PrepareElementStyle(self, pix, item, &style);

	tcellattr.fRowSpan = 1;
	tcellattr.fColSpan = 1;
	tcellattr.fNoWrap = slim_false;

	ok = TPageEditor_AppendTCellElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self, pix),
		&self->fBase.fBeforeThis, pix, &style, &tcellattr, &item->uElement.fBase.fEditorElement);

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	return ok;
}



#endif /*SLIM_CONFIG_USE_WML*/

