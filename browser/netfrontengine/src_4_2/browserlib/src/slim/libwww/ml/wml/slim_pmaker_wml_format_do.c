/*
	slim_pmaker_wml_format_do.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

static void
TWMLDoInfo_Build(TWMLDoElementInfo *self, TWMLPageMaker *in_maker, slim_pix in_pix, slim_char *in_contstr)
{
	slim_offlen type;
	slim_offlen optional;

	self->fPix = in_pix;
	self->fType = SLIM_WMLDOELEM_TYPE_UNKNOWN;
	self->fOptional = slim_false;

	if(TWMLPageMaker_FindAttribute2(in_maker, in_pix, SLIM_TKID_WMLAT_type, &type.off, &type.len)){
		if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_accept, SLIM_TKLEN_WMLVL_accept) ){
			self->fType = SLIM_WMLDOELEM_TYPE_ACCEPT;
		}
		else if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_prev, SLIM_TKLEN_WMLVL_prev) ){
			self->fType = SLIM_WMLDOELEM_TYPE_PREV;
		}		
		else if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_help, SLIM_TKLEN_WMLVL_help) ){
			self->fType = SLIM_WMLDOELEM_TYPE_HELP;
		}		
		else if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_reset, SLIM_TKLEN_WMLVL_reset) ){
			self->fType = SLIM_WMLDOELEM_TYPE_RESET;
		}		
		else if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_options, SLIM_TKLEN_WMLVL_options) ){
			self->fType = SLIM_WMLDOELEM_TYPE_OPTIONS;
		}		
		else if( slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_delete, SLIM_TKLEN_WMLVL_delete) ){
			self->fType = SLIM_WMLDOELEM_TYPE_DELETE;
		}		
		else if( slim_ss_iprefix_ss( in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_vnd_, SLIM_TKLEN_WMLVL_vnd_) ){
			self->fType = SLIM_WMLDOELEM_TYPE_VENDOR;
		}		
		else if( slim_ss_iprefix_ss( in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_x_, SLIM_TKLEN_WMLVL_x_) ){
			self->fType = SLIM_WMLDOELEM_TYPE_EXPERIM;
		}
	}
	else{
		type.len = 0;
	}		

	if( !TWMLPageMaker_FindAttribute2(
		in_maker, in_pix, SLIM_TKID_WMLAT_name,
		&self->fName.off, &self->fName.len )
	    || self->fName.len == 0 ){
		self->fName = type;
	}

	if( !TWMLPageMaker_FindAttribute2(
		in_maker, in_pix, SLIM_TKID_WMLAT_label,
		&self->fLabel.off, &self->fLabel.len )
	    || self->fLabel.len == 0 ){
		self->fLabel = type;
	}

	if( TWMLPageMaker_FindAttribute2(
		in_maker, in_pix, SLIM_TKID_WMLAT_optional,
		&optional.off, &optional.len ) ){
		self->fOptional = slim_ss_streq_ss(in_contstr + optional.off, optional.len,
			SLIM_TKNAM_WMLVL_true, SLIM_TKLEN_WMLVL_true);
	}
}

static slim_bool
TWMLDoInfo_ConflictWith(TWMLDoElementInfo *self, TSpecArray *in_doinfo, slim_char *in_contstr )
{
	TArrayVisit visit;
	slim_int i;
	slim_bool ret = slim_false;

	TSpecArray_BeginVisit( in_doinfo, 0, &visit );
	for( i=0; i < TSpecArray_Length( in_doinfo ); i++ ){
		TWMLDoElementInfo *item;
		item = TSpecArray_VisitAt(in_doinfo, i, &visit );

		if( slim_ss_streq_ss(in_contstr + self->fName.off, self->fName.len,
				     in_contstr + item->fName.off, item->fName.len )
			){
			ret = slim_true;
			break;
		}
	}
	TSpecArray_EndVisit( in_doinfo, &visit );

	return ret;
}

static void
WMLDoInfo_Merge( TSpecArray *in_template, TSpecArray *in_card, slim_char *in_contstr )
{
	TArrayVisit visit;
	slim_int i;

	TSpecArray_BeginVisit( in_template, 0, &visit );
	for( i=0; i < TSpecArray_Length( in_template ); i++ ){
		TWMLDoElementInfo *doinfo;
		doinfo = TSpecArray_VisitAt(in_template, i, &visit );

		if( TWMLDoInfo_ConflictWith( doinfo, in_card, in_contstr ) )
			continue;

		TSpecArray_Append(in_card, &doinfo->fPix );
	}
	TSpecArray_EndVisit(in_template, &visit );

}

static void
WMLDoInfo_RemoveNoop(TSpecArray *in_doinfo, TWMLPageMaker *in_maker)
{
	TArrayVisit visit;
	slim_int i;

	TSpecArray_BeginVisit( in_doinfo, 0, &visit );
	for( i=0; i < TSpecArray_Length( in_doinfo ); i++ ){
		TWMLDoElementInfo *item;
		item = TSpecArray_VisitAt(in_doinfo, i, &visit );

		if(TWMLPageMaker_FindTransitAction(in_maker, item->fPix, slim_nil)
		   == SLIM_WMLTRANSIT_ACTION_NOOP ){
			item->fPix = slim_pix_nil;
		}
	}
	TSpecArray_EndVisit( in_doinfo, &visit );
}

struct BuildDoInfo_Arg {
	TWMLPageMaker *fMaker;
	TSpecArray *fArray;
	slim_char *fContStr;
};

static slim_int 
Tree_Foreach_BuildDoInfo(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct BuildDoInfo_Arg *arg = (struct BuildDoInfo_Arg *)in_arg;
	TWMLDoElementInfo doinfo;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch(TOutlineItem_GetWMLElementInfo(item)->fBase.fID){
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_template:
	case SLIM_TKID_WMLEL_p:
	case SLIM_TKID_WMLEL_pre:
	case SLIM_TKID_WMLEL_fieldset:
		return SLIM_TREE_FOREACH_CONTINUE;
	case SLIM_TKID_WMLEL_do:
		TWMLDoInfo_Build(&doinfo, arg->fMaker, in_pix, arg->fContStr);
		
		if (!TWMLDoInfo_ConflictWith(&doinfo, arg->fArray, arg->fContStr))
			TSpecArray_Append(arg->fArray, &doinfo);
		return SLIM_TREE_FOREACH_SKIP;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}
}

static slim_bool
TWMLPageMaker_PrepareDoElemInfo(TWMLPageMaker *self, TSpecArray *in_doinfo)
{
	TSpecArray template;
	slim_pix templpix;
	struct BuildDoInfo_Arg arg;	

	if (!TSpecArray_Initialize(&template, sizeof(TWMLDoElementInfo)))
		return slim_false;
	
	arg.fMaker = self;
	arg.fContStr = TPageOutline_LockContentString(self->fBase.fPageOutline,0);
	
	arg.fArray = &template;
	templpix = TWMLPageMaker_TemplatePix(self);
	if(templpix){
		TPageOutline_Foreach1(
			TWMLPageMaker_Outline(self), templpix,
			Tree_Foreach_BuildDoInfo, (slim_opaque)&arg, slim_nil);
	}

	arg.fArray = in_doinfo;
	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), self->fSelectedCard,
		Tree_Foreach_BuildDoInfo, (slim_opaque)&arg, slim_nil);

	WMLDoInfo_Merge(&template, in_doinfo, arg.fContStr);
	WMLDoInfo_RemoveNoop(in_doinfo, self);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	TSpecArray_Finalize(&template);

	return slim_true;
}


static slim_bool
TWMLPageMaker_AppendDoButtonListener(TWMLPageMaker *self, TWMLDoElementInfo *info)
{
	slim_pix evt_pix;
	slim_pix listener_pix;
	TWMLPageEventListener_Transit *listener;

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor,
		TWMLPageMaker_GetEditorPix(self, info->fPix), info->fPix );

	listener_pix = TPageDepot_NewCallBackListener(
		&self->fBase.fPane->fPageDepot,
		SLIM_PAGEEVENT_TYPEID_WML_ACTION,
		SLIM_FLAG_NONE,
		TWMLPageEventListener_Transit_HandleProc,
		TWMLPageEventListener_Transit_TidyProc,
		sizeof( TWMLPageEventListener_Transit )
		);

	if( listener_pix == slim_pix_nil )
		return slim_false;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if(!evt_pix){
		return slim_false;
	}
#endif	

	listener = TPageDepot_LockItem(&self->fBase.fPane->fPageDepot,
				       listener_pix );

	TWMLTransitInfo_Build( &listener->fInfo, self, info->fPix,
			      SLIM_WMLTRANSIT_TRIGGER_DO );
	TPageDepot_UnlockItem( &self->fBase.fPane->fPageDepot, listener_pix );

	TPageDepot_AppendEventListener( &self->fBase.fPane->fPageDepot,
					evt_pix, listener_pix );

	return slim_true;
}

static slim_bool
TWMLPageMaker_AddDoButton(
	TWMLPageMaker *self, slim_char *in_label, slim_int in_label_len,
	slim_int in_type, slim_bool in_optional, slim_pix in_editor_pix )
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, WMLDoButtonAddProc, 0, ("type=%d optional=%d", in_type, in_optional));
	ans = self->fBase.fPageEditor->fAWSInterface->fWMLDoButtonAddProc(
		self->fBase.fPageEditor->fAWSPane, in_label, in_label_len,
		TPageOutline_ContentStringCharSet(self->fBase.fPageOutline),
		in_type, in_optional, in_editor_pix);
	SLIM_LOG_FUNCEXIT(("ret=%d", ans));
	return ans;
}

slim_bool
TWMLPageMaker_FormatDoButton(TWMLPageMaker *self)
{
	TSpecArray doeleminfo;
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_true;
	slim_char *contstr;

	TWMLPageMaker_RemoveAllDoButtons(self);
	
	if(!TSpecArray_Initialize(&doeleminfo, sizeof(TWMLDoElementInfo)))
		return slim_false;
	if(!TWMLPageMaker_PrepareDoElemInfo(self, &doeleminfo)){
		TSpecArray_Finalize(&doeleminfo);
		return slim_false;
	}

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	TSpecArray_BeginVisit(&doeleminfo, 0, &visit);
	for( i=0; i< TSpecArray_Length(&doeleminfo); i++){
		TWMLDoElementInfo *item;

		item = TSpecArray_VisitAt(&doeleminfo, i, &visit);
		if(!item->fPix)
			continue;

		if( !TWMLPageMaker_AppendDoButtonListener(self, item) ){
			result = slim_false;
			break;
		}

		if(!TWMLPageMaker_AddDoButton(
			self, contstr + item->fLabel.off, item->fLabel.len,
			item->fType, item->fOptional,
			TWMLPageMaker_GetEditorPix(self, item->fPix) )
			) break;

	}
	TSpecArray_EndVisit(&doeleminfo, &visit);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	TSpecArray_Finalize(&doeleminfo);

	return result;
}

#endif /* SLIM_CONFIG_USE_WML */
