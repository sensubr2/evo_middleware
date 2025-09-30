/*
	slim_pmaker_wml_event.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML


/*
 * transit event listener
 */

slim_bool
TWMLPageMaker_AddTransitListenerX(TWMLPageMaker *self, slim_pix in_pix, slim_int in_type, slim_int in_event)
{
	slim_pix listener_pix;
	slim_pix evt_pix;
	TWMLPageEventListener_Transit *listener;

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor,
		TWMLPageMaker_GetEditorPix(self, in_pix), in_pix );
	
	listener_pix = TPageDepot_NewCallBackListener(
		TPageMaker_PageDepot(self), in_event, SLIM_FLAG_NONE,
		TWMLPageEventListener_Transit_HandleProc,
		TWMLPageEventListener_Transit_TidyProc,
		sizeof( TWMLPageEventListener_Transit )
		);

	if(!listener_pix){
		return slim_false;
	}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if(!evt_pix){
		return slim_false;
	}
#endif		
	listener = TPageDepot_LockItem(
		&self->fBase.fPane->fPageDepot, listener_pix );
		
	TWMLTransitInfo_Build(&listener->fInfo, self, in_pix, in_type);

	TPageDepot_UnlockItem(
		&self->fBase.fPane->fPageDepot, listener_pix );
		
	TPageDepot_AppendEventListener(
		&self->fBase.fPane->fPageDepot, evt_pix, listener_pix );
	
	return slim_true;
}

void
TWMLPageEventListener_Transit_TidyProc(TPageEventListener_CallBack *in_listener)
{
	TWMLPageEventListener_Transit *listener = (TWMLPageEventListener_Transit *)in_listener;

	TWMLTransitInfo_Tidy( &listener->fInfo );
}

void
TWMLPageEventListener_Transit_HandleProc(TPageDepot *depot, slim_pix in_listener_pix,
			 TPageEventListener_CallBack *in_listener,
			 TPageEvent *in_event)
{
	TWMLPageEventListener_Transit *listener = (TWMLPageEventListener_Transit *)in_listener;
	TWMLPageMaker *maker = (TWMLPageMaker *)&depot->fPane->fPageMakerStore;

	in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_STOPPED;

	TWMLPageMaker_Transit( maker, &listener->fInfo );
}



/*
 * OnEvent
 */

static void
TWMLPageMaker_OnEvent_Attribute(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Element *in_box, TWMLCardInfo *inout_info)
{

	if( TWMLPageMaker_FindAttribute(
		self, in_box, SLIM_TKID_WMLAT_onenterforward,slim_nil, slim_nil ) ){
		inout_info->fOnEnterForward = in_pix;
	}
	 
	if( TWMLPageMaker_FindAttribute(
		self, in_box, SLIM_TKID_WMLAT_onenterbackward, slim_nil, slim_nil ) ){
		inout_info->fOnEnterBackward = in_pix;
	}

	if( TWMLPageMaker_FindAttribute(
		self, in_box, SLIM_TKID_WMLAT_ontimer,slim_nil, slim_nil ) ){
		inout_info->fOnTimer = in_pix;
	}
	
}

static void
TWMLPageMaker_OnEvent_Element(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Element *in_box, TWMLCardInfo *inout_info)
{
	slim_int off, len;
	slim_char *val;

	if(!TWMLPageMaker_FindAttribute(
		self, in_box, SLIM_TKID_WMLAT_type, &off, &len ) ){
		return;
	}

	val = TPageOutline_LocateContentString( self->fBase.fPageOutline, off );
	if( slim_ss_streq_ss(val, len, SLIM_TKNAM_WMLVL_onenterforward, SLIM_TKLEN_WMLVL_onenterforward) ){
		if(!inout_info->fOnEnterForward)
			inout_info->fOnEnterForward = in_pix;
	}
	else if( slim_ss_streq_ss(val, len, SLIM_TKNAM_WMLVL_onenterbackward, SLIM_TKLEN_WMLVL_onenterbackward) ){
		if(!inout_info->fOnEnterBackward)
			inout_info->fOnEnterBackward = in_pix;
	}
	else if( slim_ss_streq_ss(val, len, SLIM_TKNAM_WMLVL_ontimer, SLIM_TKLEN_WMLVL_ontimer) ){
		if(!inout_info->fOnTimer)
			inout_info->fOnTimer = in_pix;
	}

	TPageOutline_UnlocateContentString( self->fBase.fPageOutline );
}

struct CollectOnEvent_Arg {
	TWMLCardInfo *fInfo;
	TWMLPageMaker *fMaker;
};


static slim_int
Tree_Foreach_CollectOnEvent(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct CollectOnEvent_Arg *arg = (struct CollectOnEvent_Arg *)in_arg;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch(TOutlineItem_GetWMLElementInfo(item)->fBase.fID){
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_template:
		TWMLPageMaker_OnEvent_Attribute(
			arg->fMaker, in_pix, in_item, arg->fInfo);
		return SLIM_TREE_FOREACH_CONTINUE;
	case SLIM_TKID_WMLEL_onevent:
		TWMLPageMaker_OnEvent_Element(
			arg->fMaker, in_pix, in_item, arg->fInfo);
		return SLIM_TREE_FOREACH_SKIP;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}

}

static void
TWMLPageMaker_OnEventInfo(TWMLPageMaker *self)
{
	struct CollectOnEvent_Arg arg;
	TWMLCardInfo templinfo;
	slim_pix templpix;

	TWMLCardInfo_Init(&templinfo);

	arg.fInfo = &templinfo;
	arg.fMaker = self;
	
	templpix = TWMLPageMaker_TemplatePix(self);
	if(templpix){
		TPageOutline_Foreach1(
			self->fBase.fPageOutline,templpix,
			Tree_Foreach_CollectOnEvent, (slim_opaque)&arg, slim_nil);
	}

	arg.fInfo = &self->fSelectedCardInfo;

	TPageOutline_Foreach1(
		self->fBase.fPageOutline, self->fSelectedCard,
		Tree_Foreach_CollectOnEvent, (slim_opaque)&arg, slim_nil);


	/* merge them */
	if(!self->fSelectedCardInfo.fOnEnterForward)
		self->fSelectedCardInfo.fOnEnterForward = templinfo.fOnEnterForward;

	if(!self->fSelectedCardInfo.fOnEnterBackward)
		self->fSelectedCardInfo.fOnEnterBackward = templinfo.fOnEnterBackward;

	if(!self->fSelectedCardInfo.fOnTimer)
		self->fSelectedCardInfo.fOnTimer = templinfo.fOnTimer;

	TWMLCardInfo_Tidy(&templinfo);
}


slim_bool
TWMLPageMaker_OnEnterEvent(TWMLPageMaker *self)
{
	TWMLTransitInfo info;
	slim_pix elempix;
	slim_int trigger = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;

	TWMLPageMaker_OnEventInfo(self);

	switch( TWMLPageMaker_LastAction(self) ){
		case SLIM_WMLTRANSIT_ACTION_GO:
		case SLIM_WMLTRANSIT_ACTION_UNKNOWN:
		case SLIM_WMLTRANSIT_ACTION_FORW:
			elempix = self->fSelectedCardInfo.fOnEnterForward;
			trigger = SLIM_WMLTRANSIT_TRIGGER_FORWARD;
			break;
		case SLIM_WMLTRANSIT_ACTION_PREV:
			elempix = self->fSelectedCardInfo.fOnEnterBackward;
			trigger = SLIM_WMLTRANSIT_TRIGGER_BACKWARD;
			break;
		case SLIM_WMLTRANSIT_ACTION_RENOVATE:
		case SLIM_WMLTRANSIT_ACTION_REFRESH:
		case SLIM_WMLTRANSIT_ACTION_BACKBYERROR:
		default:
			return slim_false;
	}

	if(!elempix)
		return slim_false;

	TWMLTransitInfo_Build( &info, self, elempix, trigger );

	if(!TWMLPageMaker_Transit( self, &info ))
		return slim_false;

	TWMLTransitInfo_Tidy( &info );

	return slim_true;
}




/*
 * Timer
 */

/* TWMLTimer */

slim_bool
TWMLTimer_Expire(TWMLTimer *self)
{
	TAWSEvent event;

	if( !self->fEditor || !self->fTarget )
		return slim_false;

	event.fType = SLIM_EVENT_WML_ACTION;
	event.fPageInputPix = self->fTarget;

	TPageLayout_NotifyUIEvent(self->fEditor->fPageLayout, &event);
	return slim_true;
}


		
static slim_bool
TWMLPageMaker_AddTimerListener(TWMLPageMaker *self, slim_pix in_pix )
{
	slim_pix evt_pix, listener_pix;

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor, TWMLPageMaker_GetEditorPix(self, in_pix), in_pix );

	listener_pix = TPageDepot_NewCallBackListener(
		&self->fBase.fPane->fPageDepot,
		SLIM_PAGEEVENT_TYPEID_WML_ACTION,
		SLIM_FLAG_NONE,
		TWMLPageEventListener_Transit_HandleProc,
		TWMLPageEventListener_Transit_TidyProc,
		sizeof( TWMLPageEventListener_Transit )
		);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if(!listener_pix){
		return slim_false;
	}
	if(!evt_pix){
		return slim_false;
	}
#endif	

	{
		TWMLPageEventListener_Transit *listener;

		listener = TPageDepot_LockItem( &self->fBase.fPane->fPageDepot, listener_pix );

		TWMLTransitInfo_Build( &listener->fInfo, self, in_pix, SLIM_WMLTRANSIT_TRIGGER_TIMER );

		TPageDepot_UnlockItem(&self->fBase.fPane->fPageDepot, listener_pix);
	}

	TPageDepot_AppendEventListener(
		&self->fBase.fPane->fPageDepot, evt_pix, listener_pix );

	return slim_true;
}

static slim_pix
TWMLPageMaker_TimerPix(TWMLPageMaker *self)
{
	slim_pix pix, timer_pix = slim_pix_nil;
	TPageOutline *outline = TPageMaker_PageOutline(self);
	TOutlineItem *item;
	
	if(!self->fSelectedCard)
		return slim_pix_nil;
	pix = TPageOutline_FirstChild(outline, self->fSelectedCard);
	while(pix){
		item = TPageOutline_LocateItem(outline, pix);
		if(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
		  && TOutlineItem_GetWMLElementInfo(item) == SLIM_TOKEN_WMLEL_timer)
			timer_pix = pix;
		TPageOutline_UnlocateItem(outline, pix);
		if(timer_pix)
			return timer_pix;
		pix = TPageOutline_NextItem(outline, pix);
	}
	return slim_pix_nil;
}


/* NOTE: unit of interval is deci second (1/10 sec.) */
static slim_int
TWMLPageMaker_InitialTimerInterval(TWMLPageMaker *self)
{
	slim_int interval = -1;
	slim_pix timer_pix;
	slim_char *contstr;
	TString val_s = slim_nil;
	slim_split_ss ss;
	slim_offlen name, val;

	timer_pix = TWMLPageMaker_TimerPix(self);
	if(!timer_pix)
		return -1;

	if( !TWMLPageMaker_FindAttribute2(
		self, timer_pix, SLIM_TKID_WMLAT_value, &val.off, &val.len) )
		return -1;


	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	if( TWMLPageMaker_FindAttribute2(
		self, timer_pix, SLIM_TKID_WMLAT_name, &name.off, &name.len) ){
		val_s = TWMLPageMaker_GetVar(self, contstr + name.off, name.len);
	}

	if(val_s && !TString_IsWhite(val_s)){
		SLIM_SPLIT_SS_SET(ss, TString_Locate(val_s), TString_Length(val_s));
		slim_ss_zapwhite(&ss.s, &ss.len);
		interval = slim_ss_atoi(ss.s, ss.len, slim_nil, &ss.len);
		TString_Unlocate(val_s);
		if(ss.len > 0)
			interval = -1;
	}
	if(interval < 0){
		interval = slim_ss_atoi(contstr + val.off, val.len, slim_nil, slim_nil);
	}

	if(val_s)
		TString_Delete(val_s);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	return interval;
}

void
TWMLPageMaker_SetVariableByTimerElement(TWMLPageMaker *self)
{
	slim_offlen name, val;
	slim_char *contstr;
	slim_pix timer_pix;

	timer_pix = TWMLPageMaker_TimerPix(self);
	if( timer_pix == slim_pix_nil )
		return;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	if ((TWMLPageMaker_FindAttribute2(
		self, timer_pix, SLIM_TKID_WMLAT_name, &name.off, &name.len) 
		&& TWMLPageMaker_FindAttribute2(
		self, timer_pix, SLIM_TKID_WMLAT_value, &val.off, &val.len))
		) {
		TWMLPageMaker_SetCurVarSS(self, contstr + name.off, name.len, contstr + val.off, val.len);
	}
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
}

/* NOTE: unit of interval is deci second (1/10 sec.) */
void
TWMLPageMaker_SaveTimerInterval(TWMLPageMaker *self)
{
	slim_offlen name;
	TString name_s, val_s;
	TStringFormatCookie format;
	slim_char *contstr;
	slim_pix timer_pix;
	
	if(!self->fSelectedCardInfo.fTimer)
		return;

	timer_pix = TWMLPageMaker_TimerPix(self);
	if( timer_pix == slim_pix_nil )
		return;

	if(!TWMLPageMaker_FindAttribute2(
		self, timer_pix, SLIM_TKID_WMLAT_name, &name.off, &name.len) )
		return;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	name_s = String_NewSS(contstr + name.off, name.len);

	val_s = String_NewSS(slim_nil, 0);
	TString_ContinueFormat(val_s, &format, 0);
	TString_FormatInt(val_s, &format, TWMLPageMaker_TimerRemain(self) / 100);
	TString_EndFormat(val_s, &format);

	TWMLPageMaker_SetCurVarTS(self, name_s, val_s);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	TString_Delete(name_s);
	TString_Delete(val_s);
}


void
TWMLPageMaker_StartTimer(TWMLPageMaker *self)
{
	slim_int interval;
	slim_pix timer_pix;
	TWMLTimer *timer;
	TPageDepot *depot = &self->fBase.fPane->fPageDepot;

	interval = TWMLPageMaker_InitialTimerInterval(self);
	if( interval < 0 )
		return;

	if( interval == 0 )
		goto exit;

	timer_pix = TPageDepot_NewTimer(
		depot, sizeof(TWMLTimer), SLIM_PAGETIMER_TYPE_WMLTIMER);
	if(!timer_pix)
		goto exit;

	timer = TPageDepot_LocateItem(depot, timer_pix);
	timer->fEditor = self->fBase.fPageEditor;
	timer->fTarget = TWMLPageMaker_GetEditorPix(
		self, self->fSelectedCardInfo.fOnTimer);
	TPageDepot_UnlocateItem(depot, timer_pix);

	if(self->fSelectedCardInfo.fOnTimer){
		TWMLPageMaker_AddTimerListener(
			self, self->fSelectedCardInfo.fOnTimer);
	}

	self->fSelectedCardInfo.fTimer = timer_pix;

	self->fSelectedCardInfo.fTimerExpire = TPageDepot_ScheduleTimer(
		depot, timer_pix, interval * 100);

exit:
	TWMLPageMaker_SaveTimerInterval(self);
}

void
TWMLPageMaker_RemoveTimer(TWMLPageMaker *self)
{
	TPageDepot *depot = &self->fBase.fPane->fPageDepot;

	if(!self->fSelectedCardInfo.fTimer)
		return;

	TPageDepot_UnscheduleTimer(depot, self->fSelectedCardInfo.fTimer);

	TWMLPageMaker_SaveTimerInterval(self);
}




/*
 * onpick event
 */


slim_bool
TWMLOnPickInfo_Build(TWMLOnPickInfo *self, TWMLPageMaker *in_maker,  TPtrArray *in_option, slim_bool in_is_multi)
{
	TArrayVisit visit;
	slim_int i;
	TPageInputValue inputval;
	
	if(!in_option)
		return slim_false;

	self->fIsMulti = in_is_multi;

	TPageInputValue_Tidy( &inputval, slim_true );

	TPtrArray_BeginVisit(in_option, 0, &visit);
	for(i=0; i<TPtrArray_Length(in_option); i++){
		slim_pix *pix;
		pix = (slim_pix *)TPtrArray_VisitAt(in_option, i, &visit);

		TPageDepot_GetInputValue(
			&in_maker->fBase.fPane->fPageDepot,
			TWMLPageMaker_GetDepotPix(in_maker, *pix), &inputval);

		self->fItem[self->fItems].fPix = *pix;
		self->fItem[self->fItems].fSelected = inputval.u.fOption.fSelected;
		self->fItems++;
	}
	TPtrArray_EndVisit(in_option, &visit);

	return slim_true;
}

void
TWMLOnPickInfo_Tidy(TWMLOnPickInfo *self)
{
}


void
PageEventListener_WMLOnPick_TidyProc(TPageEventListener_CallBack *in_listener)
{
	TPageEventListener_WMLOnPick *listener =
		(TPageEventListener_WMLOnPick *)in_listener;

	TWMLOnPickInfo_Tidy(&listener->fInfo);
}

/* NOTE:
 * This method assumes that the AWS control of "select" can only change one
 * item at a time.
 */
void
PageEventListener_WMLOnPick_HandleProc(
	TPageDepot *depot, slim_pix in_listener_pix,
	TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TPageEventListener_WMLOnPick *listener =
		(TPageEventListener_WMLOnPick *)in_listener;
	TWMLPageMaker *maker = (TWMLPageMaker *)&depot->fPane->fPageMakerStore;
	slim_int i;
	TPageInputValue inputval;
	slim_pix changed_pix = slim_pix_nil;

	in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_STOPPED;

	TPageInputValue_Tidy( &inputval, slim_true );

	for(i=0; i<listener->fInfo.fItems; i++){
		slim_bool changed;
		
		TPageDepot_GetInputValue(
			depot, TWMLPageMaker_GetDepotPix(maker, listener->fInfo.fItem[i].fPix),
			&inputval );

		if(listener->fInfo.fIsMulti){
			changed = listener->fInfo.fItem[i].fSelected != inputval.u.fOption.fSelected;
		}
		else{
			changed = inputval.u.fOption.fSelected;
		}

		listener->fInfo.fItem[i].fSelected = inputval.u.fOption.fSelected;
		if(changed){
			changed_pix = listener->fInfo.fItem[i].fPix;
			break;
		}
	}

	if(!changed_pix)
		return;

	{
		TAWSEvent event;

		event.fX = event.fY = 0;
		event.fType = SLIM_EVENT_WML_ACTION;
		event.fPageInputPix = TWMLPageMaker_GetEditorPix(maker,changed_pix);
		
		TPageLayout_NotifyUIEvent(maker->fBase.fPageEditor->fPageLayout, &event);
	}
}


#endif /* SLIM_CONFIG_USE_WML */
