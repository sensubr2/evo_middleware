/*
	slim_browser_history.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* function */

enum {
	SLIM_BRHISTORY_FOREACH_REQINFO = 0,
	SLIM_BRHISTORY_FOREACH_REQUEST,
	SLIM_BRHISTORY_FOREACH_REMOVE,
	SLIM_BRHISTORY_FOREACH_INDEX,
	SLIM_BRHISTORY_FOREACH_SERIALIZE,
	SLIM_BRHISTORY_FOREACH_DESERIALIZE,
	SLIM_BRHISTORY_FOREACHs
};

#define SLIM_HISTORY_REQFLAG_FRAME				0x00000001
#define SLIM_HISTORY_REQFLAG_OVERWRITE_REQFLAG	0x00000002

struct TBRHistoryReqInfoArg {
	slim_int fRequests;
	slim_int fRequestFlag;
	THistoryRequestInfo *fReqInfoList;
};

struct TBRHistoryDoRequestArg {
	slim_int fRequests;
	union {
		THistoryRequestInfo *ReqInfoList;
		slim_int RequestFlag;
	} u;
	slim_int fNumRequested;
	slim_int fHistoryReqFlag;
	TInvokerInfo *fInvokerInfo;
	slim_bool fResult;
};

struct TBRHistoryPixIndex {
	slim_pix fPix;
	slim_int fIndex;
};

typedef struct TBRHistorySrlzCtx_ TBRHistorySrlzCtx;
struct TBRHistorySerializeArg {
	TSerializeOutput *fOutput;
	TBRHistorySrlzCtx *fCtx;
	slim_int fError;
};

typedef struct TBRHistoryDsrlzCtx_ TBRHistoryDsrlzCtx;
struct TBRHistoryDeserializeArg {
	TDeserializeInput *fInput;
	TBRHistoryDsrlzCtx *fCtx;
	slim_int fError;
};

static slim_pix TBrowserHistory_ForeachPaneNode(TBrowserHistory *self, slim_pix in_start_pix, slim_int in_type, slim_opaque in_arg);
#define TBrowserHistory_RemovePaneNode(self, pix) TBrowserHistory_ForeachPaneNode((self), (pix), SLIM_BRHISTORY_FOREACH_REMOVE, slim_nil)

static slim_bool TBrowserHistory_SerializePaneNode(TBrowserHistory *self, struct TBRHistoryPixIndex *in_parent_stack, slim_int in_depth, slim_pix in_pix, THistoryNodePane *in_pane_node, struct TBRHistorySerializeArg *in_arg);

static slim_bool TBrowserHistory_DeserializePaneNode(TBrowserHistory *self, struct TBRHistoryPixIndex *in_parent_stack, slim_int in_depth, struct TBRHistoryPixIndex *in_cur_piix, THistoryNodePane *in_pane_node, struct TBRHistoryDeserializeArg *in_arg);

#define TBrowserHistory_NewItem(self, sz) TVarBag_NewItem(&(self)->fVarBag, (sz))
#define TBrowserHistory_RemoveItem(self, pix) TVarBag_Remove(&(self)->fVarBag, (pix))

#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
static TBrowserPane *
BrowserHistory_FindPushStatePane(TBrowserPane *in_pane)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	slim_int dir;

	TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
	TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
	while (pane) {
		if (TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (TBrowserPane_IsSessionHistory(pane))
			return pane;
	}
	return slim_nil;
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */

static TBrowserPane *
BrowserHistory_FindFirstChildPane(TBrowserPane *in_pane)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	slim_int dir;

	TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
	TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
	while (pane) {
		if (TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (dir == SLIM_DOWN && !(pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST))
			return pane;
	}
	return slim_nil;
}

static TBrowserPane *
BrowserHistory_FindNextSiblingPane(TBrowserPane *in_pane)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane, *parent;
	slim_int dir;

	parent = in_pane->fParent;
	while (parent && (parent->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
		parent = parent->fParent;
	}
	if (parent == slim_nil)
		return slim_nil;

	TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_UP);
	TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
	while (pane) {
		if (TBrowserPaneTraverse_Visited(&trav, parent, SLIM_UP))
			break;
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (dir == SLIM_DOWN && !(pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST))
			return pane;
	}
	return slim_nil;
}

/*
 * MultiContent cache
 */

typedef struct TMultiContentHolder_ TMultiContentHolder;
struct TMultiContentHolder_ {
	slim_pix fNext;
	TMultiContentReviver fReviver;
	TMultiContent fContent;
};

#define TMultiContentHolder_Init(self) (slim_memset((self),0,sizeof(*(self))))

static void
TMultiContentHolder_Tidy(TMultiContentHolder *self)
{
	if(self->fReviver)
		TMultiContentReviver_Delete(self->fReviver);
	if(self->fContent)
		TMultiContent_Close(self->fContent);
}

enum {
	SLIM_BRHISTORY_FOREACHMLTCHLD_FIND,
	SLIM_BRHISTORY_FOREACHMLTCHLD_TAIL,
	SLIM_BRHISTORY_FOREACHMLTCHLD_TIDY
};

#define TBrowserHistory_FindMultiContentHolder(self, id) TBrowserHistory_ForeachMultiContentHolder((self),SLIM_BRHISTORY_FOREACHMLTCHLD_FIND,(slim_opaque)(id))
#define TBrowserHistory_TailMultiContentHolder(self) TBrowserHistory_ForeachMultiContentHolder((self),SLIM_BRHISTORY_FOREACHMLTCHLD_TAIL,slim_nil)
#define TBrowserHistory_ClearAllMultiContentHolder(self) TBrowserHistory_ForeachMultiContentHolder((self),SLIM_BRHISTORY_FOREACHMLTCHLD_TIDY,slim_nil)

static slim_pix
TBrowserHistory_ForeachMultiContentHolder(TBrowserHistory *self, slim_int in_type, slim_opaque in_arg)
{
	slim_pix found, cur, next, tail;
	TMultiContentHolder *holder;
	found = slim_pix_nil;
	tail = cur = self->fHeadMultiContentHolder;
	for(next = cur; next && !found; cur = next){
		holder = TBrowserHistory_LockItem(self, cur);
		next = holder->fNext;
		switch(in_type){
		case SLIM_BRHISTORY_FOREACHMLTCHLD_FIND:
			if(TMultiContentReviver_IsEqual(holder->fReviver, (TMultiContentReviver)in_arg))
				found = cur;
			break;
		case SLIM_BRHISTORY_FOREACHMLTCHLD_TIDY:
			TMultiContentHolder_Tidy(holder);
			break;
		case SLIM_BRHISTORY_FOREACHMLTCHLD_TAIL:
			tail = cur;
			break;
		}
		TBrowserHistory_UnlockItem(self, cur);
		if(in_type == SLIM_BRHISTORY_FOREACHMLTCHLD_TIDY){
			self->fHeadMultiContentHolder = next;
			TBrowserHistory_RemoveItem(self, cur);
			self->fNumOfMultiContents--;
		}
	}
	if(in_type == SLIM_BRHISTORY_FOREACHMLTCHLD_TAIL){
		return tail;
	}
	return found;
}

static slim_bool
TBrowserHistory_KeepMultiContent(TBrowserHistory *self, TMultiContent in_content, TMultiContentReviver* inout_reviver)
{
	TMultiContentHolder *holder;
	slim_pix pix;
	TMultiContentReviver old_reviver = slim_nil;
	TMultiContent old_content = slim_nil;
	slim_bool overwrite = slim_false;


	if(self->fClass->fMaxMultiContents == 0){
		if(self->fNumOfMultiContents > 0)
			TBrowserHistory_ClearAllMultiContentHolder(self);
		return slim_true;
	}

	SLIM_ASSERT(*inout_reviver);
	pix = TBrowserHistory_FindMultiContentHolder(self, *inout_reviver);
	if(pix){
		holder = TBrowserHistory_LocateItem(self, pix);
		old_reviver = holder->fReviver;
		old_content = holder->fContent;
		TBrowserHistory_UnlocateItem(self, pix);
		overwrite = slim_true;
	}else if(self->fNumOfMultiContents >= self->fClass->fMaxMultiContents){
		SLIM_ASSERT(self->fClass->fMaxMultiContents > 0);
		pix = slim_pix_nil;
		do {
			if(pix)
				TBrowserHistory_RemoveItem(self, pix);
			pix = self->fHeadMultiContentHolder;
			holder = TBrowserHistory_LockItem(self, pix);
			self->fHeadMultiContentHolder = holder->fNext;
			TMultiContentHolder_Tidy(holder);
			TBrowserHistory_UnlockItem(self, pix);
			self->fNumOfMultiContents--;
		}while(self->fNumOfMultiContents >= self->fClass->fMaxMultiContents);
		SLIM_ASSERT(pix);
		/* recycle this holder */
	}else{
		pix = TBrowserHistory_NewItem(self, sizeof(*holder));
		if(!pix)
			return slim_false;
	}
	
	holder = TBrowserHistory_LockItem(self, pix);
	TMultiContentHolder_Init(holder);
	holder->fContent = TMultiContent_Copy(in_content);
	holder->fReviver = TMultiContentReviver_Copy(*inout_reviver);
	TBrowserHistory_UnlockItem(self, pix);

	if(old_reviver != slim_nil){
		TMultiContentReviver_Delete(old_reviver);
	}
	if(old_content != slim_nil){
		TMultiContent_Close(old_content);
	}

	if(!overwrite) {
		if(self->fHeadMultiContentHolder){
			slim_pix tail;
			tail = TBrowserHistory_TailMultiContentHolder(self);
			holder = TBrowserHistory_LocateItem(self, tail);
			holder->fNext = pix;
			TBrowserHistory_UnlocateItem(self, tail);
		}else{
			self->fHeadMultiContentHolder = pix;
		}
		self->fNumOfMultiContents++;
		SLIM_ASSERT(self->fNumOfMultiContents > 0);
	}
	return slim_true;
}

void
TBrowserHistory_ClearPageSaveContent(TBrowserHistory *self)
{
	TBrowserHistory_ClearAllMultiContentHolder(self);
}

/*
 * HistoryInput
 */

static void
THistoryInputValue_Tidy(TBrowserHistory *self, THistoryInputValue *inout_value, slim_bool in_new, slim_int in_new_type, slim_bool in_remove_flag)
{
	TVarBag *bag = &self->fVarBag;
	SLIM_ENTER(THistoryInputValue_Tidy);

	if (!in_new) {
		switch (inout_value->fInputType) {
		case SLIM_PAGEINPUT_TEXT:
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_FILE:
		case SLIM_PAGEINPUT_TEXTAREA:
		case SLIM_PAGEINPUT_NUMBER:
		case SLIM_PAGEINPUT_DATETIME:
		case SLIM_PAGEINPUT_DATE:
		case SLIM_PAGEINPUT_MONTH:
		case SLIM_PAGEINPUT_WEEK:
		case SLIM_PAGEINPUT_TIME:
		case SLIM_PAGEINPUT_DATETIME_LOCAL:
			/* free string */
			if (inout_value->u.fText.fText)
				TString_Delete(inout_value->u.fText.fText);
			inout_value->u.fText.fText = slim_nil;
			break;
		case SLIM_PAGEINPUT_CHECKBOX:
		case SLIM_PAGEINPUT_RADIO:
		case SLIM_PAGEINPUT_SUBMIT:
		case SLIM_PAGEINPUT_RESET:
		case SLIM_PAGEINPUT_HIDDEN:
		case SLIM_PAGEINPUT_IMAGE:
		case SLIM_PAGEINPUT_BUTTON:
		case SLIM_PAGEINPUT_OPTION:
		case SLIM_PAGEINPUT_OPTGROUP:
		case SLIM_PAGEINPUT_DATALIST:
			/* do nothing */
			break;
		case SLIM_PAGEINPUT_SELECT:
			/* if new type is SELECT, reuse options */
			if (in_new_type != SLIM_PAGEINPUT_SELECT || in_remove_flag) {
				slim_pix option_pix, next_pix;
				THistoryOptionValue *option_value;
				option_pix = inout_value->u.fOption;
				while (option_pix) {
					option_value = TVarBag_LocateItem(bag, option_pix);
					next_pix = option_value->fNext;
					TVarBag_UnlocateItem(bag, option_pix);
					TVarBag_Remove(bag, option_pix);
					option_pix = next_pix;
				}
				inout_value->u.fOption = slim_pix_nil;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		switch (in_new_type) {
		case SLIM_PAGEINPUT_TEXT:
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_FILE:
		case SLIM_PAGEINPUT_TEXTAREA:
		case SLIM_PAGEINPUT_NUMBER:
		case SLIM_PAGEINPUT_DATETIME:
		case SLIM_PAGEINPUT_DATE:
		case SLIM_PAGEINPUT_MONTH:
		case SLIM_PAGEINPUT_WEEK:
		case SLIM_PAGEINPUT_TIME:
		case SLIM_PAGEINPUT_DATETIME_LOCAL:
			inout_value->u.fText.fText = slim_nil;
			inout_value->u.fText.fCharset = SLIM_CHARSET_US_ASCII;
			break;
		case SLIM_PAGEINPUT_SELECT:
			if (inout_value->fInputType != SLIM_PAGEINPUT_SELECT)
				inout_value->u.fOption = slim_pix_nil;
			break;
		}
	}
	if (in_new)
		slim_memset(inout_value, 0, sizeof(THistoryInputValue));
	SLIM_ASSERT(0 <= in_new_type && in_new_type < SLIM_FORMCONTROL_TYPES);
	inout_value->fInputType = in_new_type;
}

static void
TBrowserHistory_RemoveInputValues(TBrowserHistory *self, slim_pix in_form_pix)
{
	slim_pix form_pix, input_pix, next_pix;
	THistoryFormValue *form_value;
	THistoryInputValue *input_value;
	/* remove form value */
	form_pix = in_form_pix;
	while (form_pix) {
		form_value = TBrowserHistory_LocateItem(self, form_pix);
		input_pix = form_value->fInput;
		while (input_pix) {
			input_value = TBrowserHistory_LocateItem(self, input_pix);
			next_pix = input_value->fNext;
			THistoryInputValue_Tidy(self, input_value, slim_false, input_value->fInputType, slim_true);
			TBrowserHistory_UnlocateItem(self, input_pix);
			TBrowserHistory_RemoveItem(self, input_pix);
			input_pix = next_pix;
		}
		next_pix = form_value->fNext;
		TBrowserHistory_UnlocateItem(self, form_pix);
		TBrowserHistory_RemoveItem(self, form_pix);
		form_pix = next_pix;
	}
}

/*
 * HistoryNode
 */
static void
THistoryNodePane_Init(THistoryNodePane *self)
{
	self->fBase.fFlag = SLIM_FLAG_NONE;
	THistoryNodeBase_SetPane(self->fBase);
	THistoryNodeBase_SetCurrent(self->fBase);
	self->fPane = slim_nil;
	self->fFirstChild = self->fContent = self->fNextSibling = slim_pix_nil;
	self->fNameStr = slim_nil;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	self->fSessionHistoryInfo = slim_nil;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_LOOM
	self->fNameStrUTF16 = slim_nil;
#endif
	self->fPaneLocalParams = slim_pix_nil;

#ifdef SLIM_CONFIG_USE_TINYHTML
	self->fBrowsingMode = SLIM_BROWSER_FULL_BROWSING_MODE;
#endif
}

static void
THistoryNodeContent_Tidy(THistoryNodeContent *self, slim_bool in_new)
{
	SLIM_ENTER(THistoryNodeContent_Tidy);
	
	if (!in_new) {
		SLIM_ASSERT(THistoryNodeBase_IsContent(self->fBase));
		if (self->fURL)
			TURLString_Delete(self->fURL);
		if (self->fFragment)
			TFixedString_Delete(self->fFragment);
		if (self->fReferer)
			TURLString_Delete(self->fReferer);
		if (self->fPostData)
			TPostData_Delete(self->fPostData);
		if(self->fMultiContentReviver)
			TMultiContentReviver_Delete(self->fMultiContentReviver);
	}
	THistoryNodeBase_SetContent(self->fBase);
	self->fURL = self->fReferer = slim_nil;
	self->fFragment = slim_nil;
	self->fURLCharSet = self->fFragmentCharSet = SLIM_CHARSET_UNKNOWN;
	self->fMethod = SLIM_CONTENT_METHOD_GET;
	self->fDisplayTop = self->fDisplayLeft = 0;
	self->fFocusedTargetIndex = -1;
	self->fPostData = slim_nil;
	self->fFormData = slim_pix_nil;
	self->fMultiContentReviver = slim_nil;
}

struct TDepotTreeFrechOptSaveSelArg {
	TPageDepot *fDepot;
	slim_pix fCurOptPix;
	slim_pix fPrevOptPix;
	slim_pix fFirstOptPix;
	slim_pix fSelectPix;
	slim_int fCurOptIndex;
	TVarBag *fBag;
};

static slim_int
DepotTree_ForeachOpt_SaveSelection(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TPageInput_Option *option = (TPageInput_Option *)in_item;
	struct TDepotTreeFrechOptSaveSelArg *arg = (struct TDepotTreeFrechOptSaveSelArg *)in_arg;
	TPageInputValue value;
	THistoryOptionValue *optval;
	TPageInput_Select *select;

	if(option->fControlType != SLIM_PAGEINPUT_OPTION)
		return SLIM_FOREACH_E_CONTINUE;

	if(!arg->fCurOptPix){
		arg->fCurOptPix = TVarBag_NewItem(arg->fBag, sizeof(THistoryOptionValue));
		if (!arg->fCurOptPix)
			return SLIM_FOREACH_E_BREAK;
		if (arg->fPrevOptPix) {
			optval = TVarBag_LocateItem(arg->fBag, arg->fPrevOptPix);
			optval->fNext = arg->fCurOptPix;
			TVarBag_UnlocateItem(arg->fBag, arg->fPrevOptPix);
		}else{
			SLIM_ASSERT(arg->fFirstOptPix == slim_pix_nil);
			arg->fFirstOptPix = arg->fCurOptPix;
		}
		
		optval = TVarBag_LocateItem(arg->fBag, arg->fCurOptPix);
		optval->fNext = slim_pix_nil;
		TVarBag_UnlocateItem(arg->fBag, arg->fCurOptPix);

	}
	
	select = TPageDepot_LockItem(arg->fDepot, arg->fSelectPix);
	select->fOptIndexCookie = arg->fCurOptIndex;
	if (TPageDepot_GetInputValue(arg->fDepot, in_pix, &value)) {
		SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_SELECTED);
	}else{
		value.u.fOption.fSelected = slim_false;;
	}
	select->fOptIndexCookie = -1;
	TPageDepot_UnlockItem(arg->fDepot, arg->fSelectPix);

	arg->fCurOptIndex ++;
	arg->fPrevOptPix = arg->fCurOptPix;

	optval = TVarBag_LocateItem(arg->fBag, arg->fPrevOptPix);
	optval->fSelected = value.u.fOption.fSelected;
	arg->fCurOptPix = optval->fNext;
	TVarBag_UnlocateItem(arg->fBag, arg->fPrevOptPix);

	return SLIM_FOREACH_E_CONTINUE;
}


static void
THistoryNodeContent_SaveInputValue(TBrowserHistory *self, TBrowserPane *in_pane, THistoryNodeContent *in_content)
{
	TVarBag *bag = &self->fVarBag;
	TPageDepot *depot;
	slim_pix depot_form_pix, depot_input_pix,
		prev_form_pix, prev_input_pix, form_pix, input_pix, next;
	THistoryFormValue *form_value;
	THistoryInputValue *input_value;
	TPageInput *page_input;
	TPageInputValue value;
	TString str;
	slim_int str_len, total, charset;
	slim_bool error_notified;
	
	depot = &in_pane->fPageDepot;
	/* depot should be started */
	if (!(depot->fFlag & SLIM_DEPOT_STARTED))
		return;
	depot_form_pix = TPageDepot_FirstChild(depot, depot->fPageFormList);
	form_pix = in_content->fFormData;
	prev_form_pix = slim_pix_nil;
	total = 0;
	error_notified = slim_false;
	/* create node if does not exist, reuse node if already exists */
	/* save form */
	while (depot_form_pix) {
		if (!form_pix) {
			form_pix = TVarBag_NewItem(bag, sizeof(THistoryFormValue));
			if (!form_pix)
				break; /* treat as value is not saved */
			if (prev_form_pix) {
				form_value = TVarBag_LocateItem(bag, prev_form_pix);
				form_value->fNext = form_pix;
				TVarBag_UnlocateItem(bag, prev_form_pix);
			} else {
				SLIM_ASSERT(!in_content->fFormData);
				in_content->fFormData = form_pix;
			}
			form_value = TVarBag_LockItem(bag, form_pix);
			form_value->fInput = slim_pix_nil;
			form_value->fNext = slim_pix_nil;
		} else {
			form_value = TVarBag_LockItem(bag, form_pix);
		}
		prev_form_pix = form_pix;

		/* save input */
		depot_input_pix = TPageDepot_FirstChild(depot, depot_form_pix);
		input_pix = form_value->fInput;
		prev_input_pix = slim_pix_nil;
		while (depot_input_pix) {
			if (!input_pix) {
				input_pix = TVarBag_NewItem(bag, sizeof(THistoryInputValue));
				if (!input_pix)
					break; /* treat as value is not saved */
				if (prev_input_pix) {
					input_value = TVarBag_LocateItem(bag, prev_input_pix);
					input_value->fNext = input_pix;
					TVarBag_UnlocateItem(bag, prev_input_pix);
				} else {
					SLIM_ASSERT(!form_value->fInput);
					form_value->fInput = input_pix;
				}
				input_value = TVarBag_LockItem(bag, input_pix);
				page_input = TPageDepot_LocateItem(depot, depot_input_pix);
				THistoryInputValue_Tidy(self, input_value, slim_true, page_input->uCommon.fControlType, slim_false);
				TPageDepot_UnlocateItem(depot, depot_input_pix);
			} else {
				input_value = TVarBag_LockItem(bag, input_pix);
				page_input = TPageDepot_LocateItem(depot, depot_input_pix);
				/* input type may change, because of content is changed.
				   so value should be tidyed before type is set */
				THistoryInputValue_Tidy(self, input_value, slim_false, page_input->uCommon.fControlType, slim_false);
				TPageDepot_UnlocateItem(depot, depot_input_pix);
			}
			prev_input_pix = input_pix;
			
			switch (input_value->fInputType)	{
				case SLIM_PAGEINPUT_TEXT:
				case SLIM_PAGEINPUT_PASSWORD:
				case SLIM_PAGEINPUT_FILE:
				case SLIM_PAGEINPUT_TEXTAREA:
				case SLIM_PAGEINPUT_NUMBER:
				case SLIM_PAGEINPUT_DATETIME:
				case SLIM_PAGEINPUT_DATE:
				case SLIM_PAGEINPUT_MONTH:
				case SLIM_PAGEINPUT_WEEK:
				case SLIM_PAGEINPUT_TIME:
				case SLIM_PAGEINPUT_DATETIME_LOCAL:
					if (TPageDepot_GetInputValue(depot, depot_input_pix, &value)) {
						if (input_value->fInputType == SLIM_PAGEINPUT_FILE) {
							SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_FILE_FULLPATH);
							str = value.u.fFullPath;
							page_input = TPageDepot_LocateItem(depot, depot_input_pix);
							charset = page_input->uFile.fCharset;
							TPageDepot_UnlocateItem(depot, depot_input_pix);
						} else {
							SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_TEXT);
							str = value.u.fText.fText;
							charset = value.u.fText.fCharset;
						}
						str_len = TString_Length(str);
						/* there is no need to free input_value->u.fText before assignment,
						   because input_value is already tidyed */
						if ((self->fClass->fMaxInputHistoryPerPage > 0) &&
							(self->fClass->fMaxInputHistoryPerPage < total + str_len)) {
							/* size limit over !!! */
							TString_Delete(str);
							if (!error_notified) {
								TBrowser_PostError(self->fBrowser, SLIM_BROWSER_ERROR_TYPE_WINDOW,
												   self->fBrowserWindow, SLIM_BROWSER_ERROR_INPUTHISTORY_SIZEOVER,
												   slim_nil, 0);
								error_notified = slim_true;
							}
							break;
						} else {
							total += str_len;
						}
						input_value->u.fText.fText = str;
						input_value->u.fText.fCharset = charset;
					}
					break;
				case SLIM_PAGEINPUT_SELECT:
				{
					struct TDepotTreeFrechOptSaveSelArg arg;
					arg.fDepot = depot;
					arg.fCurOptPix = arg.fFirstOptPix = input_value->u.fOption;
					arg.fPrevOptPix = slim_pix_nil;
					arg.fBag = bag;
					arg.fCurOptIndex = 0;
					arg.fSelectPix = depot_input_pix;
					TDepotTree_Foreach1(&depot->fTree, depot_input_pix, DepotTree_ForeachOpt_SaveSelection,
							    (slim_opaque)&arg, slim_nil);

					if(input_value->u.fOption != arg.fFirstOptPix){
						SLIM_ASSERT(!input_value->u.fOption);
						input_value->u.fOption = arg.fFirstOptPix;
					}
				}
					break;
				case SLIM_PAGEINPUT_SUBMIT:
				case SLIM_PAGEINPUT_RESET:
				case SLIM_PAGEINPUT_HIDDEN:
				case SLIM_PAGEINPUT_IMAGE:
				case SLIM_PAGEINPUT_BUTTON:
				case SLIM_PAGEINPUT_OPTION:
				case SLIM_PAGEINPUT_OPTGROUP:
				case SLIM_PAGEINPUT_DATALIST:
				case SLIM_PAGEOUTPUT:
					/* do nothing */
					break;
				case SLIM_PAGEINPUT_CHECKBOX:
				case SLIM_PAGEINPUT_RADIO:
					if (TPageDepot_GetInputValue(depot, depot_input_pix, &value)) {
						SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_CHECKED);
						input_value->u.fChecked = value.u.fChecked;
					}
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			next = input_value->fNext;
			TVarBag_UnlockItem(bag, input_pix);
			depot_input_pix = TPageDepot_NextItem(depot, depot_input_pix);
			input_pix = next;
		}

		next = form_value->fNext;
		TVarBag_UnlockItem(bag, form_pix);
		depot_form_pix = TPageDepot_NextItem(depot, depot_form_pix);
		form_pix = next;
	}
	THistoryNodeBase_ValidatePW(in_content->fBase);
}

#define THistoryNodePane_IsNotKept(node) ((node)->fBase.fFlag & SLIM_BROWSER_HISTORY_NODE_DONOTKEEP)

static slim_bool
THistoryNodePane_Clone(TBrowserHistory *self, slim_pix *inout_pix, TBrowserPane *in_pane,
					   slim_bool in_forget_input_value)
{
	slim_bool result = slim_true;
	TVarBag *bag = &self->fVarBag;
	THistoryNodePane *node_pane;
	TBrowserPane *pane;

	SLIM_PTR_UNINITIALIZE(node_pane);

	SLIM_ENTER(THistoryNodePane_Clone);
	
	if (!in_pane) {
		if (*inout_pix != slim_pix_nil) {
			/* history node no longer exists */
			TBrowserHistory_RemovePaneNode(self, *inout_pix);
			*inout_pix = slim_pix_nil;
		}
		return slim_true;
	}

	if (*inout_pix != slim_pix_nil) {
		node_pane = TVarBag_LockItem(bag, *inout_pix);
		if (THistoryNodeBase_IsContent(node_pane->fBase)){
			/* inconsistent history node, tidy and delete content, alloc new node pane */
			THistoryNodeContent_Tidy((THistoryNodeContent*)node_pane, slim_false);
			TVarBag_UnlockItem(bag, *inout_pix);
			TVarBag_Remove(bag, *inout_pix);
			*inout_pix = slim_pix_nil;
		}else{
			/* keep being locked */
		}
	}
	if (*inout_pix == slim_pix_nil) {
		/* pane is not allocated yet */
		*inout_pix = TVarBag_NewItem(bag, sizeof(THistoryNodePane));
		if (*inout_pix == slim_pix_nil)
			return slim_false;
		node_pane = TVarBag_LockItem(bag, *inout_pix);
		THistoryNodePane_Init(node_pane);
	}

	/* *inout_pix must have been locked */

	/* pane may cleared even if pane is already allocated (in history entry) */
	node_pane->fPane = in_pane;
	THistoryNodeBase_SetPane(node_pane->fBase);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	/* Copy infomation of session history */
	if ((node_pane->fSessionHistoryInfo == slim_nil) && (in_pane->fSessionHistoryInfo != slim_nil)) {
		/*  pushState()  */
		node_pane->fSessionHistoryInfo = TPaneSessionHistory_Clone(in_pane->fSessionHistoryInfo);
	} else if ((node_pane->fSessionHistoryInfo != slim_nil) && (in_pane->fSessionHistoryInfo != slim_nil)) {
		/*  replaceState()  */
		TPaneSessionHistory_Delete(node_pane->fSessionHistoryInfo, self->fBrowser);
		node_pane->fSessionHistoryInfo = TPaneSessionHistory_Clone(in_pane->fSessionHistoryInfo);
	}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	/* COPY name str of frame */
	if (in_pane->fNameStr) {
		if (node_pane->fNameStr) {
			TFixedString_Delete(node_pane->fNameStr);
		}
		node_pane->fNameStr = FixedString_NewFS(in_pane->fNameStr);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!node_pane->fNameStr) {
			TVarBag_UnlockItem(bag, *inout_pix);
			return slim_false;
		}
#endif
	}
	
#ifdef SLIM_CONFIG_LOOM
	if (node_pane->fNameStrUTF16) {
		TSharedStringUTF16_Delete(node_pane->fNameStrUTF16);
		node_pane->fNameStrUTF16 = slim_nil;
	}
	if (in_pane->fNameStrUTF16) {
		node_pane->fNameStrUTF16 = TSharedStringUTF16_Use(in_pane->fNameStrUTF16);
	}
#endif

	/* clone content, child, sibling */
	if (TBrowserPane_IsFrameSet(in_pane) || TBrowserPane_IsIFrameParent(in_pane)) {
		/* this is parent of frame, clone info and child */
		THistoryNodeBase_SetFrameParent(node_pane->fBase);
	} else {
		THistoryNodeBase_ClrFrameParent(node_pane->fBase);
	}
	
	if (in_pane->fContent || in_pane->fNextContent) {
		THistoryNodeContent *node_content;
		TContent content;

		if (in_pane->fContent)
			content = in_pane->fContent;
		else 
			content = in_pane->fNextContent;
		
		/* save margin_width, margin_height, scrolling of pane of content */
		TBrowserPane_GetMarginAndScrolling(in_pane, &node_pane->fMarginWidth,
										   &node_pane->fMarginHeight, &node_pane->fScrolling);

		if (!node_pane->fContent) {
			/* content is not allocated yet */
			node_pane->fContent = TVarBag_NewItem(bag, sizeof(THistoryNodeContent));
			if (!node_pane->fContent) {
				TVarBag_UnlockItem(bag, *inout_pix);
				return slim_false;
			}
			node_content = TVarBag_LockItem(bag, node_pane->fContent);
			THistoryNodeContent_Tidy(node_content, slim_true);
			THistoryNodeBase_SetCurrent(node_content->fBase);
		} else {
			/* content is already allocated */
			node_content = TVarBag_LockItem(bag, node_pane->fContent);
		}

		node_content->fMethod = TContent_Method(content);
		if (!node_content->fURL) {
			node_content->fURLCharSet = TContent_URLCharSet(content);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
			SLIM_ASSERT(TContent_URL(content) != slim_nil);
#endif
			node_content->fURL = URLString_NewUS(TContent_URL(content));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!node_content->fURL)
				goto error_exit;
#endif
		}
		if (!node_content->fFragment && TContent_Fragment(content)) {
			node_content->fFragmentCharSet = TContent_FragmentCharSet(content);
			node_content->fFragment = FixedString_NewTS(TContent_Fragment(content));
			if (!node_content->fFragment)
				goto error_exit;
		}
		if (!node_content->fReferer && TContent_RefererX(content)) {
			node_content->fReferer = URLString_NewUS(TContent_RefererX(content));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!node_content->fReferer)
				goto error_exit;
#endif
		}

		node_content->fByFlag = TContent_By(content);
		if(TContent_MultiContent(content) &&
		   !THistoryNodePane_IsNotKept(node_pane)){
			TMultiContent mcont;
			slim_int err;
			mcont = TContent_MultiContent(content);
			if(node_content->fMultiContentReviver)
				TMultiContentReviver_Delete(node_content->fMultiContentReviver);
			err = TMultiContent_NewReviver(mcont, &node_content->fMultiContentReviver);
			if(err == SLIM_E_OK){
				if (node_content->fMultiContentReviver != slim_nil &&
					!TBrowserHistory_KeepMultiContent(self, mcont, &node_content->fMultiContentReviver)){
					TMultiContentReviver_Delete(node_content->fMultiContentReviver);
					node_content->fMultiContentReviver = slim_nil;
					goto error_exit;
				}
			}else{
				node_pane->fBase.fFlag |= SLIM_BROWSER_HISTORY_NODE_DONOTKEEP;
				node_content->fMultiContentReviver = slim_nil;
				if(err == SLIM_E_NOMEM)
					goto error_exit;
			}
		}

		/* save focused index, top, left */
		TPageLayout_GetPendingParams(&in_pane->fPageLayout,
			&node_content->fDisplayLeft, &node_content->fDisplayTop, &node_content->fFocusedTargetIndex);

		/* save post string of content */
		if (node_content->fMethod == SLIM_CONTENT_METHOD_POST) {
			if (!node_content->fPostData) {
				if (TContentSpec_PostData(TContent_ContentSpec(content)))
					node_content->fPostData = TPostData_Duplicate(TContentSpec_PostData(TContent_ContentSpec(content)));
				if (!node_content->fPostData)
					goto error_exit;
			}
		}

		/* save or forget input value of form */
		if (!(self->fBrowser->fPageDepotClass.fFlag & SLIM_DEPOT_DISABLE_REMEMBER_FORM)) {
			if (in_forget_input_value) {
				TBrowserHistory_RemoveInputValues(self, node_content->fFormData);
				node_content->fFormData = slim_pix_nil;
			} else {
				THistoryNodeContent_SaveInputValue(self, in_pane, node_content);
			}
		}
		
		TVarBag_UnlockItem(bag, node_pane->fContent);
	} else {
		/* if no content, as it is */
	}

	pane = BrowserHistory_FindFirstChildPane(in_pane);
	if (pane) {
		/* clone child */
		result = result && THistoryNodePane_Clone(self,
			&node_pane->fFirstChild, pane, in_forget_input_value);
	}

	pane = BrowserHistory_FindNextSiblingPane(in_pane);
	if (pane) {
		/* clone sibling */
		result = result && THistoryNodePane_Clone(self,
			&node_pane->fNextSibling, pane, in_forget_input_value);
	}

#ifdef SLIM_CONFIG_USE_TINYHTML
	node_pane->fBrowsingMode = in_pane->fBrowsingMode;
#endif

	TVarBag_UnlockItem(bag, *inout_pix);
	return result;
	
 error_exit:
	TVarBag_UnlockItem(bag, node_pane->fContent);
	TVarBag_UnlockItem(bag, *inout_pix);
	return slim_false;
}

/*
 * HistoryEntry
 */

static void
THistoryEntry_Tidy(THistoryEntry *self, slim_bool in_new)
{
	SLIM_ENTER(THistoryEntry_Tidy);
	
	if (!in_new) {
		if (self->fURL)
			TURLString_Delete(self->fURL);
		if (self->fFragment)
			TFixedString_Delete(self->fFragment);
		if (self->fTitle)
			TString_Delete(self->fTitle);
	}
	self->fNext = self->fPrev = slim_pix_nil;
	self->fURL = slim_nil;
	self->fFragment = slim_nil;
	self->fTitle = slim_nil;
	self->fURLCharSet = self->fFragmentCharSet = self->fCharSet = SLIM_CHARSET_UNKNOWN;
	self->fCurrent = slim_true;
	self->fDiffPaneNode = self->fPaneNode = slim_pix_nil;
	self->fFlag = SLIM_FLAG_NONE;
}


static slim_pix
TBrowserHistory_NewHistoryEntry(TBrowserHistory *self, slim_pix in_prev_pix, slim_pix in_next_pix)
{
	TVarBag *bag = &self->fVarBag;
	slim_pix new_entry_pix, new_node_pix;
	THistoryEntry *entry;
	THistoryNodePane *node_pane;

	SLIM_ENTER(TBrowserHistory_NewHistoryEntry);
	
	new_entry_pix = TVarBag_NewItem(bag, sizeof(THistoryEntry));
	if (!new_entry_pix)
		return slim_pix_nil;
	new_node_pix = TVarBag_NewItem(bag, sizeof(THistoryNodePane));
	if (!new_node_pix) {
		TVarBag_Remove(bag, new_entry_pix);
		return slim_pix_nil;
	}
	entry = TVarBag_LocateItem(bag, new_entry_pix);
	THistoryEntry_Tidy(entry, slim_true);
	entry->fPrev = in_prev_pix;
	entry->fNext = in_next_pix;
	entry->fPaneNode = new_node_pix;
	TVarBag_UnlocateItem(bag, new_entry_pix);

	node_pane = TVarBag_LocateItem(bag, new_node_pix);
	THistoryNodePane_Init(node_pane);
	TVarBag_UnlocateItem(bag, new_node_pix);

	return new_entry_pix;
}


/*
 * History
 */

/* HistoryNode related */
slim_pix
TBrowserHistory_FindByPane(TBrowserHistory *self, slim_pix in_pix, TBrowserPane *in_pane)
{
	TVarBag *bag = &self->fVarBag;
	THistoryNodePane *pane;
	slim_pix result = slim_pix_nil;

	SLIM_ENTER(TBrowserHistory_Find);
	
	if (!in_pix)
		return slim_pix_nil;
	
	pane = TVarBag_LocateItem(bag, in_pix);
	if (THistoryNodeBase_IsPane(pane->fBase)) {
		if (pane->fPane) {
			if (pane->fPane == in_pane)
				result = in_pix;
			if (!result)
				result = TBrowserHistory_FindByPane(self, pane->fFirstChild, in_pane);
			if (!result)
				result = TBrowserHistory_FindByPane(self, pane->fNextSibling, in_pane);
		}
	}
	TVarBag_UnlocateItem(bag, in_pix);
	return result;
}

static slim_pix
TBrowserHistory_FindByTreeStructure(TBrowserHistory *self, slim_pix in_pix, TBrowserPane *in_pane, TBrowserPane *in_target_pane)
{
	TVarBag *bag = &self->fVarBag;
	THistoryNodePane *node_pane;
	TBrowserPane *pane;
	slim_pix result = slim_pix_nil;

	SLIM_ENTER(TBrowserHistory_FindByTreeStructure);
	
	if (!in_pix || !in_pane)
		return slim_pix_nil;

	/* exact match */
	if (in_pane == in_target_pane)
		return in_pix;
	
	node_pane = TVarBag_LocateItem(bag, in_pix);
	pane = BrowserHistory_FindFirstChildPane(in_pane);
	result = TBrowserHistory_FindByTreeStructure(self, node_pane->fFirstChild, pane, in_target_pane);
	if (!result) {
		pane = BrowserHistory_FindNextSiblingPane(in_pane);
		result = TBrowserHistory_FindByTreeStructure(self, node_pane->fNextSibling, pane, in_target_pane);
	}
	TVarBag_UnlocateItem(bag, in_pix);
	return result;
}

static void
TBrowserHistory_SetPaneNodeFlag(TBrowserHistory *self, slim_pix in_pix, slim_int in_flag, slim_bool in_set)
{
	THistoryNodePane *pane_node;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	if (in_pix == slim_pix_nil)
		return;

	pane_node = TBrowserHistory_LocateItem(self, in_pix);
	SLIM_ASSERT(THistoryNodeBase_IsPane(pane_node->fBase));
	if (in_set) {
		pane_node->fBase.fFlag |= (in_flag & SLIM_BROWSER_HISTORY_NODE_PANEMASK);
	} else {
		pane_node->fBase.fFlag &= ~(in_flag & SLIM_BROWSER_HISTORY_NODE_PANEMASK);
	}
	TBrowserHistory_UnlocateItem(self, in_pix);

}

static void
TBrowserHistory_InvalidatePasswords(TBrowserHistory *self, THistoryNodeContent *in_content)
{
	slim_pix form_pix, input_pix, next_pix;
	THistoryFormValue *form_value;
	THistoryInputValue *input_value;
	slim_int len;

	SLIM_ENTER(TBrowserHistory_InvalidatePasswords);

	THistoryNodeBase_InvalidatePW(in_content->fBase);

	form_pix = in_content->fFormData;
	while (form_pix != slim_pix_nil) {
		form_value = TBrowserHistory_LockItem(self, form_pix);
		input_pix = form_value->fInput;
		while (input_pix != slim_pix_nil) {
			input_value = TBrowserHistory_LockItem(self, input_pix);
			if (input_value->fInputType == SLIM_PAGEINPUT_PASSWORD
				&& input_value->u.fText.fText != slim_nil) {
				/* Password should not be memorised */
				len = TString_Length(input_value->u.fText.fText);
				if (len > 0)
					TString_SpliceX(input_value->u.fText.fText, 0, len, &len);
			}
			next_pix = input_value->fNext;
			TBrowserHistory_UnlockItem(self, input_pix);
			input_pix = next_pix;
		}
		next_pix = form_value->fNext;
		TBrowserHistory_UnlockItem(self, form_pix);
		form_pix = next_pix;
	}
}

static void
TBrowserHistory_MarkNode(TBrowserHistory *self, slim_pix in_pix,
						 slim_bool in_history, slim_bool in_inval_pw)
{
	TVarBag *bag = &self->fVarBag;
	THistoryNodeBase *base;
	THistoryNodePane *node_pane;
	
	SLIM_ENTER(TBrowserHistory_MarkNode);
	
	if (!in_pix)
		return;

	base = TVarBag_LockItem(bag, in_pix);
	node_pane = (THistoryNodePane *)base;

	if (in_history) {
		THistoryNodeBase_SetHistory(*base);
		if (THistoryNodeBase_IsPane(*base)) {
			node_pane->fPane = slim_nil;
		} else if (in_inval_pw) {
			/* not recall passwords at historical content */
			TBrowserHistory_InvalidatePasswords(self, (THistoryNodeContent *)base);
		}
	} else {
		THistoryNodeBase_SetCurrent(*base);
	}
	if (THistoryNodeBase_IsPane(*base)) {
		TBrowserHistory_MarkNode(self, node_pane->fContent, in_history, in_inval_pw);
		TBrowserHistory_MarkNode(self, node_pane->fFirstChild, in_history, in_inval_pw);
		TBrowserHistory_MarkNode(self, node_pane->fNextSibling, in_history, in_inval_pw);
	}
	
	TVarBag_UnlockItem(bag, in_pix);
}

static slim_bool
TBrowserHistory_RequestContent(TBrowserHistory *self, slim_pix in_cont_pix, TBrowserPane *in_pane,
							   slim_int in_req_flag, slim_int in_flag, TInvokerInfo *in_invoker_info)
{
	THistoryNodeContent *cont_node;
	TContent cont;
	TContentRequest req;
	TMultiContent mulcont = slim_nil;
	TMultiContentHolder *holder;
	slim_int err;
	slim_pix pix;
	slim_bool result;

	if(!in_pane || !in_cont_pix)
		return slim_false;

	cont_node = TBrowserHistory_LockItem(self, in_cont_pix);

	if (TURLString_IsAboutBlank(cont_node->fURL)) {
		/* for <frame src=""> */
		result = TBrowserPane_OpenBlankPage(in_pane, cont_node->fURL, (in_req_flag & SLIM_CONTENT_BYMASK));
		if(result) {
			TInvokerInfo_Duplicate(&in_pane->fNextContentInvokerInfo, in_invoker_info);
			TBrowserPane_SetNextHistoryEntry(in_pane, self->fCurrentEntry);
		}
		goto exit;
	}else if(cont_node->fMultiContentReviver){
		pix = TBrowserHistory_FindMultiContentHolder(self, cont_node->fMultiContentReviver);
		if(pix){
			holder = TBrowserHistory_LocateItem(self, pix);
			mulcont = TMultiContent_Copy(holder->fContent);
			TBrowserHistory_UnlocateItem(self, pix);
			err = SLIM_E_OK;
		}else{
			err = TMultiContentReviver_Revive(cont_node->fMultiContentReviver, &mulcont);
		}
		if(err != SLIM_E_OK){
			result = slim_false;
			goto exit;
		}
	}

	err = TContentRequest_I18NInitializeUS(&req, &self->fBrowser->fContentClass, in_req_flag, cont_node->fMethod, cont_node->fReferer, cont_node->fURL, cont_node->fURLCharSet, slim_nil /* Ugh!: */);
	if(err != SLIM_E_OK){
		result = slim_false;
		goto exit;
	}
	if (cont_node->fFragment) {
		result = TContentRequest_SetFragment(&req, TFixedString_Lock(cont_node->fFragment),
			TFixedString_Length(cont_node->fFragment), cont_node->fFragmentCharSet);
		TFixedString_Unlock(cont_node->fFragment);
		if(!result){
			TContentRequest_Finalize(&req);
			goto exit;
		}
	}

	/* Ugh!: to confirm re-posting that should be done in QueryBackForw */
	if (cont_node->fMethod == SLIM_CONTENT_METHOD_POST && cont_node->fPostData){
		result = TContentRequest_SetPostData(&req, cont_node->fPostData);
		if(!result){
			TContentRequest_Finalize(&req);
			goto exit;
		}
	}

	TBrowserPane_InitContentRequest(in_pane, &req);
	TBrowserPane_AbortOne(in_pane, SLIM_PANE_ABORT_CONTENT, slim_false);

	if ((in_flag & SLIM_HISTORY_REQFLAG_OVERWRITE_REQFLAG) != 0) {
		if ((in_req_flag & SLIM_CONTENT_DISABLE_COOKIE) != 0)
			req.fFlag |= SLIM_CONTENT_DISABLE_COOKIE;
		else
			req.fFlag &= ~SLIM_CONTENT_DISABLE_COOKIE;
		if ((in_req_flag & SLIM_CONTENT_DISABLE_REFERER) != 0)
			req.fFlag |= SLIM_CONTENT_DISABLE_REFERER;
		else
			req.fFlag &= ~SLIM_CONTENT_DISABLE_REFERER;
	}

	result = slim_true;
	if (mulcont) {
		TBrowserPane_SetNextHistoryEntry(in_pane, self->fCurrentEntry);
		err = TMultiContent_OpenContent(mulcont, &req, &cont);
		if(err == SLIM_E_OK){
			TBrowserPane_OpenNextContent(in_pane, cont);
			TInvokerInfo_Duplicate(&in_pane->fNextContentInvokerInfo, in_invoker_info);
		}else{
			TBrowserPane_SetNextHistoryEntry(in_pane, slim_pix_nil);
			result = slim_false;
		}
	} else if ((in_flag & SLIM_HISTORY_REQFLAG_FRAME) == 0 || 
		TBrowserWindow_IsViewerMode(in_pane->fBrowserWindow)) {
		if (TBrowserPane_RequestIsFragmentJump(in_pane, &req)) {
			req.fRequestTypeFlag |= SLIM_CONTENT_REQUEST_FRAGMENT_JUMP;
		} else {
			req.fRequestTypeFlag &= ~SLIM_CONTENT_REQUEST_FRAGMENT_JUMP;
		}
		err = TBrowserPane_RequestContent(in_pane, &req, in_invoker_info, self->fCurrentEntry, slim_nil);
		if (err == SLIM_E_NOMEM)
			result = slim_false;
	} else {
		result = TBrowser_PostSetLocation(in_pane->fBrowserWindow->fApp, in_pane, in_pane->fParent,
			&req, slim_pix_nil, self->fCurrentEntry, in_invoker_info);
		/* TBrowserPane_SetNextHistoryEntry() will be called in reply of SetLocation command */
	}

	TContentRequest_Finalize(&req);
exit:
	if(mulcont)
		TMultiContent_Close(mulcont);
	TBrowserHistory_UnlockItem(self, in_cont_pix);
	return result;
}

static void
TBrowserHistory_RemovePaneLocalParams(TBrowserHistory *self, THistoryNodePane *in_pane_node)
{
	TBrowser_ClearLocalParamsX(self->fBrowser, in_pane_node->fPaneLocalParams);
	TBrowser_DeleteLocalParamRoot(self->fBrowser, in_pane_node->fPaneLocalParams);
	in_pane_node->fPaneLocalParams = slim_pix_nil;
}

static void
TBrowserHistory_TidyPaneNode(TBrowserHistory *self, THistoryNodePane *in_pane_node)
{
	THistoryNodeContent *cont_node;

	SLIM_ASSERT(THistoryNodeBase_IsPane(in_pane_node->fBase));
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	if (in_pane_node->fSessionHistoryInfo) {
		TPaneSessionHistory_Delete(in_pane_node->fSessionHistoryInfo, self->fBrowser);
	}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	if(in_pane_node->fPaneLocalParams){
		TBrowserHistory_RemovePaneLocalParams(self, in_pane_node);
	}

	if(in_pane_node->fContent){
		cont_node = TBrowserHistory_LockItem(self, in_pane_node->fContent);
		TBrowserHistory_RemoveInputValues(self, cont_node->fFormData);
		THistoryNodeContent_Tidy(cont_node, slim_false);
		TBrowserHistory_UnlockItem(self, in_pane_node->fContent);
		TBrowserHistory_RemoveItem(self, in_pane_node->fContent);
	}

	if (in_pane_node->fNameStr){
		TFixedString_Delete(in_pane_node->fNameStr);
	}

#ifdef SLIM_CONFIG_LOOM
	if (in_pane_node->fNameStrUTF16) {
		TSharedStringUTF16_Delete(in_pane_node->fNameStrUTF16);
		in_pane_node->fNameStrUTF16 = slim_nil;
	}
#endif
}

static slim_pix
TBrowserHistory_ForeachPaneNode(TBrowserHistory *self, slim_pix in_start_pix, slim_int in_type, slim_opaque in_arg)
{
	THTTPCacheKey key;
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	slim_pix cur, next, child, remove;
	slim_int depth, max_depth, dir, index, i, req_flag;
	slim_bool found;
	struct TBRHistoryPixIndex *parent_stack;

	SLIM_INT_UNINITIALIZE(req_flag);

	max_depth = self->fBrowserWindow->fMaxPanesPerWindow;
	parent_stack = slim_memory_alloc(sizeof(*parent_stack) * max_depth);
	if(!parent_stack)
		return slim_pix_nil;

	depth = -1;
	index = 0;
	cur = in_start_pix;
	dir = SLIM_DOWN;
	found = slim_false;
	while(cur){
		remove = slim_pix_nil;
		pane_node = TBrowserHistory_LockItem(self, cur);
		if(!THistoryNodeBase_IsPane(pane_node->fBase)){
			SLIM_ASSERT(THistoryNodeBase_IsPane(pane_node->fBase));
			TBrowserHistory_UnlockItem(self, cur);
			break;
		}
		next = pane_node->fNextSibling;
		child = pane_node->fFirstChild;

		switch(in_type){
		case SLIM_BRHISTORY_FOREACH_REQINFO:
			if (dir != SLIM_DOWN)
				break;
			if (THistoryNodeBase_IsFrameParent(pane_node->fBase) &&
				THistoryNodeBase_IsHistory(pane_node->fBase)) {
				/* request content of frame parent and skip descendants.
				 * descendants are requested by TPageEditor_DoFrame */
				child = slim_pix_nil;
			}
			if (depth < 0) {
				next = slim_pix_nil;
			}
			if (THistoryNodeBase_IsCurrent(pane_node->fBase))
				break;
			if (pane_node->fContent && pane_node->fPane
				&& !(pane_node->fPane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				struct TBRHistoryReqInfoArg *arg = (struct TBRHistoryReqInfoArg *)in_arg;
				if (arg->fReqInfoList != slim_nil) {
					arg->fReqInfoList[arg->fRequests].fPane = pane_node->fPane;
					content_node = TBrowserHistory_LockItem(self, pane_node->fContent);
					key.fURL = content_node->fURL;
					key.fMethod = content_node->fMethod;
					key.fPostData = content_node->fPostData;
					arg->fReqInfoList[arg->fRequests].fCachePix = 
						THTTPContentCache_KeepCacheEntry(TBrowser_Cache(self->fBrowser), &key);
					arg->fReqInfoList[arg->fRequests].fRequestFlag = arg->fRequestFlag;
					TBrowserHistory_UnlockItem(self, pane_node->fContent);
				}
				arg->fRequests++;
			}
			break;
		case SLIM_BRHISTORY_FOREACH_REQUEST:
			if(dir != SLIM_DOWN)
				break;
			if(THistoryNodeBase_IsFrameParent(pane_node->fBase) &&
			   THistoryNodeBase_IsHistory(pane_node->fBase)){
				/* request frameset content and skip descendants.
				 * descendants are requested by TPageEditor_DoFrame */
				child = slim_pix_nil;
			}
			if(depth < 0){
				next = slim_pix_nil;
			}
			if(THistoryNodeBase_IsCurrent(pane_node->fBase))
				break;
			if (pane_node->fContent && pane_node->fPane
				&& !(pane_node->fPane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				struct TBRHistoryDoRequestArg *arg = (struct TBRHistoryDoRequestArg *)in_arg;
				req_flag = arg->u.RequestFlag;
				for (i = 0; i < arg->fRequests; ++i) {
					if (pane_node->fPane == arg->u.ReqInfoList[i].fPane) {
						req_flag = arg->u.ReqInfoList[i].fRequestFlag;
						break;
					}
				}
				SLIM_ASSERT(arg->fRequests != 0);
				if(!TBrowserHistory_RequestContent(self, pane_node->fContent,
					pane_node->fPane, req_flag, arg->fHistoryReqFlag, arg->fInvokerInfo)){
					arg->fResult = slim_false;
				}else{
					arg->fNumRequested++;
				}
			}
			break;
		case SLIM_BRHISTORY_FOREACH_REMOVE:
			if(dir == SLIM_UP || !child){
				TBrowserHistory_TidyPaneNode(self, pane_node);
				remove = cur;
			}
			break;
		case SLIM_BRHISTORY_FOREACH_INDEX:
			if(dir == SLIM_DOWN){
				struct TBRHistoryPixIndex *arg = (struct TBRHistoryPixIndex *)in_arg;
				if(arg->fPix){
					found = (arg->fPix == cur);
				}else{
					SLIM_ASSERT(arg->fIndex >= 0);
					found = (arg->fIndex == index);
				}
				if(found){
					arg->fPix = cur;
					arg->fIndex = index;
				}
			}
			break;
		case SLIM_BRHISTORY_FOREACH_SERIALIZE:
			if(dir == SLIM_DOWN){
				struct TBRHistorySerializeArg *arg = (struct TBRHistorySerializeArg *)in_arg;
				if(!TBrowserHistory_SerializePaneNode(self, parent_stack, depth, cur, pane_node, arg)){
					found = slim_true; /* break */
				}
			}
			break;
		case SLIM_BRHISTORY_FOREACH_DESERIALIZE:
			if(dir == SLIM_DOWN){
				struct TBRHistoryDeserializeArg *arg = (struct TBRHistoryDeserializeArg *)in_arg;
				struct TBRHistoryPixIndex cur_piix;
				cur_piix.fPix = cur;
				cur_piix.fIndex = index;
				if(!TBrowserHistory_DeserializePaneNode(self, parent_stack, depth, &cur_piix, pane_node, arg)){
					found = slim_true; /* break */
				}
				
				next = pane_node->fNextSibling;
				child = pane_node->fFirstChild;
			}
			break;
		default:
			break;
		}
		TBrowserHistory_UnlockItem(self, cur);
		if(found)
			break;
		if(child && dir == SLIM_DOWN){
			next = child;
			depth++;
			SLIM_ASSERT(depth < max_depth);
			parent_stack[depth].fPix = cur;
			parent_stack[depth].fIndex = index;
		}else if(remove){
			TBrowserHistory_RemoveItem(self, remove);
		}
			
		dir = SLIM_DOWN;
		if(!next && depth >= 0){
			dir = SLIM_UP;
			next = parent_stack[depth].fPix;
			depth--;
		}
		cur = next;
		if(dir == SLIM_DOWN)
			index++;
	}
	slim_memory_free(parent_stack);
	return cur;
}

/* HistoryEntry related */
slim_pix
TBrowserHistory_Default_RemoveEntry(TBrowserHistory *self, slim_pix in_pix)
{
	slim_pix next;
	THistoryEntry *entry;
	TVarBag *bag = &self->fVarBag;
	
	TBrowser_ZapHistoryEntryRelatedCommands(self->fBrowserWindow->fApp,
		self->fBrowserWindow, slim_nil /* all panes */, in_pix);

	entry = TVarBag_LockItem(bag, in_pix);
	next = entry->fNext;
	TBrowserHistory_RemovePaneNode(self, entry->fPaneNode);
	THistoryEntry_Tidy(entry, slim_false);
	TVarBag_UnlockItem(bag, in_pix);
	TVarBag_Remove(bag, in_pix);
	return next;
}

static slim_pix
TBrowserHistory_RemoveEntry(TBrowserHistory *self, slim_pix in_pix)
{
	SLIM_ENTER(TBrowserHistory_RemoveEntry);

	if (self->fClass->fRemoveEntry)
		return (*self->fClass->fRemoveEntry)(self, in_pix);
	return TBrowserHistory_Default_RemoveEntry(self, in_pix);
}

static slim_bool
TBrowesrHistory_RemoveFirstEntry(TBrowserHistory *self)
{
	TVarBag *bag = &self->fVarBag;

	SLIM_ENTER(TBrowserHistory_RemoveFirstEntry);
	
	if (!self->fHeadEntry)
		return slim_false;

	SLIM_ASSERT(self->fLength>0);
	SLIM_ASSERT(self->fCurrentEntry);

	self->fHeadEntry = TBrowserHistory_RemoveEntry(self, self->fHeadEntry);
	if (self->fHeadEntry) {
		THistoryEntry *entry;
		entry = TVarBag_LocateItem(bag, self->fHeadEntry);
		entry->fPrev = slim_pix_nil;
		TVarBag_UnlocateItem(bag, self->fHeadEntry);
	} else {
		self->fCurrentEntry = slim_pix_nil;
	}
	self->fLength--;
	
	return slim_true;
}


static void
TBrowserHistory_RemoveForwardEntries(TBrowserHistory *self)
{
	slim_pix pix;
	THistoryEntry *entry;

	SLIM_ENTER(TBrowserHistory_RemoveForwardEntries);
	if(!self->fCurrentEntry)
		return;

	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pix = entry->fNext;
	entry->fNext = slim_pix_nil;
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);

	while(pix){
		pix = TBrowserHistory_RemoveEntry(self, pix);
		self->fLength--;
	}
}

static slim_pix
TBrowserHistory_InsertNewEntry(TBrowserHistory *self)
{
	slim_pix next, new_entry_pix, prev_pix;
	THistoryEntry *entry;

	SLIM_ENTER(TBrowserHistory_InsertNewEntry);

	if (!self->fCurrentEntry) {
		SLIM_ASSERT(self->fLength == 0 && self->fHeadEntry == slim_pix_nil);
		new_entry_pix = TBrowserHistory_NewHistoryEntry(self, slim_pix_nil, slim_nil);
		if (!new_entry_pix)
			return slim_pix_nil;
		self->fCurrentEntry = self->fHeadEntry = new_entry_pix;
		self->fLength = 1;
		return new_entry_pix;
	}

	entry = TBrowserHistory_LockItem(self, self->fCurrentEntry);
	next = entry->fNext;
	new_entry_pix = TBrowserHistory_NewHistoryEntry(self, self->fCurrentEntry, next);
	if (new_entry_pix == slim_pix_nil) {
		TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
		return slim_pix_nil;
	}		
	entry->fNext = new_entry_pix;
	TBrowserHistory_UnlockItem(self, self->fCurrentEntry);

	if (next != slim_pix_nil) {
		entry = TBrowserHistory_LocateItem(self, next);
		entry->fPrev = new_entry_pix;
		TBrowserHistory_UnlocateItem(self, next);
	}

	prev_pix = self->fCurrentEntry;
	self->fCurrentEntry = new_entry_pix;
	self->fLength++;
	return prev_pix;
}

slim_pix
TBrowserHistory_NextPrevEntry(TBrowserHistory *self, slim_pix in_pix, slim_bool in_next)
{
	TVarBag *bag = &self->fVarBag;
	THistoryEntry *entry;
	slim_pix pix;
	entry = TVarBag_LocateItem(bag, in_pix);
	if(in_next){
		pix = entry->fNext;
	}else{
		pix = entry->fPrev;
	}
	TVarBag_UnlocateItem(bag, in_pix);
	return pix;
}

slim_int
TBrowserHistory_CompareEntry(TBrowserHistory *self, slim_pix in_former, slim_pix in_latter)
{
	slim_int former_i, latter_i, i;
	slim_pix pix;
	if(in_former == in_latter)
		return 0;

	former_i = latter_i = -1;
	i = 0;
	pix = self->fHeadEntry;
	while(pix && (former_i < 0 || latter_i < 0)){
		if(pix == in_former){
			former_i = i;
		}else if(pix == in_latter){
			latter_i = i;
		}
		pix = TBrowserHistory_NextEntry(self, pix);
		i++;
	}
	if(former_i < 0 || latter_i < 0)
		return 0;
	return latter_i - former_i;
}

void
TBrowserHistory_UnchainEntry(TBrowserHistory *self, slim_pix in_pix)
{
	THistoryEntry *entry;
	slim_pix prev, next;
	TVarBag *bag = &self->fVarBag;

	entry = TVarBag_LocateItem(bag, in_pix);
	prev = entry->fPrev;
	entry->fPrev = slim_pix_nil;
	next = entry->fNext;
	entry->fNext = slim_pix_nil;
	TVarBag_UnlocateItem(bag, in_pix);

	if(self->fHeadEntry == in_pix)
		self->fHeadEntry = next;
	if(prev){
		entry = TVarBag_LocateItem(bag, prev);
		entry->fNext = next;
		TVarBag_UnlocateItem(bag, prev);
	}
	if(next){
		entry = TVarBag_LocateItem(bag, next);
		entry->fPrev = prev;
		TVarBag_UnlocateItem(bag, next);
	}
}

static slim_pix
TBrowserHistory_ReplaceSubNode(TBrowserHistory *self,
							   THistoryEntry *in_current_entry, THistoryEntry *in_replace_entry,
							   slim_bool in_inval_pw)
{
	THistoryNodePane tmp_node_pane, *current_node_pane, *replace_node_pane;
	TVarBag *bag = &self->fVarBag;
	slim_pix current_node_pix, replace_node_pix, tmp_pix;

	SLIM_ENTER(TBrowserHistory_ReplaceSubNode);
	
	/* replace sub tree in current entry with replace entry at in_node pix */
	/* set current entry as new difference of tree, replace entry as new tree */
	current_node_pix = in_replace_entry->fDiffPaneNode;
	replace_node_pix = in_replace_entry->fPaneNode;
	if(!current_node_pix || !replace_node_pix)
		return slim_pix_nil;

	current_node_pane = TVarBag_LocateItem(bag, current_node_pix);
	replace_node_pane = TVarBag_LocateItem(bag, replace_node_pix);
	
	SLIM_ASSERT(THistoryNodeBase_IsPane(current_node_pane->fBase));
	SLIM_ASSERT(THistoryNodeBase_IsPane(replace_node_pane->fBase));
	SLIM_ASSERT(in_current_entry->fCurrent);

	/* replace information (except for fNextSibling) in current_node_pane and replace_node_pane */
	replace_node_pane->fPane = current_node_pane->fPane;
	tmp_node_pane = *current_node_pane;
	*current_node_pane = *replace_node_pane;
	*replace_node_pane = tmp_node_pane;

	tmp_pix = current_node_pane->fNextSibling;
	current_node_pane->fNextSibling = replace_node_pane->fNextSibling;
	replace_node_pane->fNextSibling = tmp_pix;

	TVarBag_UnlocateItem(bag, current_node_pix);
	TVarBag_UnlocateItem(bag, replace_node_pix);
	
	/* replace information (fDiffPaneNode, and fPaneNode) in current_entry and replace_entry */
	tmp_pix = in_current_entry->fDiffPaneNode;
	in_current_entry->fDiffPaneNode = in_replace_entry->fDiffPaneNode;
	in_replace_entry->fDiffPaneNode = tmp_pix;
	
	tmp_pix = in_current_entry->fPaneNode;
	in_current_entry->fPaneNode = in_replace_entry->fPaneNode;
	in_replace_entry->fPaneNode = tmp_pix;

	in_current_entry->fCurrent = slim_false;
	in_replace_entry->fCurrent = slim_true;
	
	/* set current entry as new difference of tree, mark diff node as HISTORY */
	TBrowserHistory_MarkNode(self, replace_node_pix, slim_true /* as history */, in_inval_pw);

	return current_node_pix;
}

slim_pix
TBrowserHistory_MoveCurrentPosition(TBrowserHistory *self, slim_int in_n, slim_bool in_complete)
{
	slim_int nth;
	slim_pix cur, next;
	THistoryEntry *current_entry, *next_entry;
	TVarBag *bag = &self->fVarBag;
SLIM_RP(("TBrowserHistory_MoveCurrentPosition ENTER"));
	cur = self->fCurrentEntry;
	nth = in_n;
	while ((nth != 0) && cur) {
		current_entry = TVarBag_LockItem(bag, cur);
		/* go on next history entry */
		if (nth > 0) {
			next = current_entry->fNext;
			nth--;
		} else {
			next = current_entry->fPrev;
			nth++;
		}
		if (next) {
			next_entry = TVarBag_LockItem(bag, next);
			TBrowserHistory_ReplaceSubNode(self, current_entry, next_entry, in_complete);
			TVarBag_UnlockItem(bag, next);
		}
		TVarBag_UnlockItem(bag, cur);
		cur = next;
	}

	return cur;
}

/* misc */
static slim_bool
TBrowserHistory_Clone(TBrowserHistory *self, slim_pix in_current_entry_pix,
					  slim_bool in_only_title_url, slim_bool in_forget_input_value)
{
	slim_bool result = slim_false;
	TVarBag *bag = &self->fVarBag;
	TBrowserPane *root_pane = self->fBrowserWindow->fRootPane;
	THistoryEntry *current_entry;
	
	SLIM_ENTER(TBrowserHistory_Clone);
	if (in_current_entry_pix == slim_pix_nil)
		return slim_false;
	if (root_pane == slim_nil)
		return slim_false;

	current_entry = TVarBag_LockItem(bag, in_current_entry_pix);
	SLIM_ASSERT(current_entry->fCurrent);

	/* clone URL */
	if (root_pane->fContent) {
		if (!current_entry->fURL) {
			current_entry->fURLCharSet = TContent_URLCharSet(root_pane->fContent);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
			SLIM_ASSERT(TContent_URL(root_pane->fContent) != slim_nil);
#endif
			current_entry->fURL = URLString_NewUS(TContent_URL(root_pane->fContent));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!current_entry->fURL)
				goto error_exit;
#endif
		}
		if (!current_entry->fFragment && TContent_Fragment(root_pane->fContent)) {
			current_entry->fFragmentCharSet = TContent_FragmentCharSet(root_pane->fContent);
			current_entry->fFragment = FixedString_NewTS(TContent_Fragment(root_pane->fContent));
			if (!current_entry->fFragment)
				goto error_exit;
		}
	}/* else fURL = slim_nil */
	
	/* clone title */
	if (!current_entry->fTitle) {
		if (root_pane->fTitle) {
			current_entry->fTitle = String_NewTS(root_pane->fTitle);
			if (!current_entry->fTitle)
				goto error_exit;
		}
		/* else fTitle = slim_nil; */
		
		if (root_pane->fContent) {
			current_entry->fCharSet = SLIM_CHARSET_UNKNOWN;
			if (root_pane) {
				TPageOutline *outline;
				outline = TBrowserPane_PageOutline(root_pane);
				if (outline)
					current_entry->fCharSet = TPageOutline_ContentStringCharSet(outline);
			}
		}
	}

	if (in_only_title_url) {
		TVarBag_UnlockItem(bag, in_current_entry_pix);
		return slim_true;
	}
	
	/* clone each pane tree node, current entry diff node is root */
	result = THistoryNodePane_Clone(self, &current_entry->fPaneNode, root_pane, in_forget_input_value);
	
 error_exit:
	TVarBag_UnlockItem(bag, in_current_entry_pix);
	return result;
}

static slim_bool
TBrowserHistory_DoRequest(TBrowserHistory *self, slim_pix in_pix, slim_int in_req_flag, slim_bool in_frame,
						  TInvokerInfo *in_invoker_info, slim_int *out_num_req)
{
	struct TBRHistoryDoRequestArg arg;

	arg.fRequests = -1;
	arg.u.RequestFlag = in_req_flag;
	arg.fNumRequested = 0;
	arg.fHistoryReqFlag = (in_frame ? SLIM_HISTORY_REQFLAG_FRAME : SLIM_FLAG_NONE);
	arg.fInvokerInfo = in_invoker_info;
	arg.fResult = slim_true;

	TBrowserHistory_ForeachPaneNode(self, in_pix, SLIM_BRHISTORY_FOREACH_REQUEST, (slim_opaque)&arg);

	if(out_num_req)
		*out_num_req = arg.fNumRequested;
	return arg.fResult;
}

static slim_bool
TBrowserHistory_DoRequestByInfoList(TBrowserHistory *self, slim_pix in_pix, 
									slim_int in_requests, THistoryRequestInfo *in_info_list,
									TInvokerInfo *in_invoker_info, slim_int *out_num_req)
{
	struct TBRHistoryDoRequestArg arg;

	SLIM_ASSERT(in_requests >= 0);

	arg.fRequests = in_requests;
	arg.u.ReqInfoList = in_info_list;
	arg.fNumRequested = 0;
	arg.fHistoryReqFlag = SLIM_HISTORY_REQFLAG_OVERWRITE_REQFLAG;
	arg.fInvokerInfo = in_invoker_info;
	arg.fResult = slim_true;

	if (arg.fRequests != 0) {
		TBrowserHistory_ForeachPaneNode(self, in_pix, SLIM_BRHISTORY_FOREACH_REQUEST, (slim_opaque)&arg);
	}
	if(out_num_req)
		*out_num_req = arg.fNumRequested;
	return arg.fResult;
}

static void
TBrowserHistory_RemoveUnkeptEntry(TBrowserHistory *self, slim_pix in_prev_pix)
{
	slim_bool donot_keep, has_child, to_be_removed;
	slim_pix pane_pix, cur_pix, tmp_pix, entry_pix, diff_pix;
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	struct TBRHistoryPixIndex arg;

	SLIM_ASSERT(in_prev_pix != slim_pix_nil);
	if (in_prev_pix == slim_pix_nil)
		return;
	if (in_prev_pix == self->fCurrentEntry)
		return;

	if (self->fFlag & SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY) {
		donot_keep = slim_true;
	} else {
		entry = TBrowserHistory_LocateItem(self, in_prev_pix);
		pane_node = TBrowserHistory_LocateItem(self, entry->fPaneNode);
		donot_keep = THistoryNodePane_IsNotKept(pane_node);
		TBrowserHistory_UnlocateItem(self, entry->fPaneNode);
		TBrowserHistory_UnlocateItem(self, in_prev_pix);
	}
	
	if (!donot_keep)
		return;

	entry = TBrowserHistory_LocateItem(self, in_prev_pix);
	entry->fFlag |= SLIM_BRHISTORY_ENTRY_TOBEREMOVED;
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, in_prev_pix);

	pane_node = TBrowserHistory_LocateItem(self, pane_pix);
	has_child = (pane_node->fFirstChild != slim_pix_nil);
	TBrowserHistory_UnlocateItem(self, pane_pix);
	
	/*
	 * To remove entries related to an entry pointed by in_prev_pix, we perform the following steps.
	 *
	 *   1. set SLIM_BRHISTORY_ENTRY_TOBEREMOVED to THistoryEntry::fFlag
	 *      if THistoryEntry::fDiffPaneNode will be removed.
	 *   2. remove marked entries.
	 *
	 * @note  Pane nodes belonging to a removed entry may be refered from other entries. Therefore, we
	 *        have to remove the entry after removing all of related entries.
	 */

	if (has_child) {
		/* back */
		entry = TBrowserHistory_LocateItem(self, in_prev_pix);
		cur_pix = entry->fPrev;
		TBrowserHistory_UnlocateItem(self, in_prev_pix);
		while (cur_pix != slim_pix_nil) {
			entry = TBrowserHistory_LocateItem(self, cur_pix);
			diff_pix = entry->fDiffPaneNode;
			TBrowserHistory_UnlocateItem(self, cur_pix);
			if (diff_pix != slim_pix_nil) {
				entry = TBrowserHistory_LocateItem(self, cur_pix);
				entry_pix = entry->fNext;
				TBrowserHistory_UnlocateItem(self, cur_pix);
				for (;;) {
					entry = TBrowserHistory_LocateItem(self, entry_pix);
					to_be_removed = (entry->fFlag & SLIM_BRHISTORY_ENTRY_TOBEREMOVED);
					pane_pix = entry->fPaneNode;
					TBrowserHistory_UnlocateItem(self, entry_pix);
					if (to_be_removed) {
						arg.fPix = diff_pix;
						arg.fIndex = -1;
						tmp_pix = TBrowserHistory_ForeachPaneNode(self, pane_pix,
							SLIM_BRHISTORY_FOREACH_INDEX, (slim_opaque)&arg);
						if (tmp_pix != slim_pix_nil) {
							entry = TBrowserHistory_LocateItem(self, cur_pix);
							entry->fFlag |= SLIM_BRHISTORY_ENTRY_TOBEREMOVED;
							TBrowserHistory_UnlocateItem(self, cur_pix);
							break;
						}
					}
					if (entry_pix == in_prev_pix) {
						break;
					}
					entry = TBrowserHistory_LocateItem(self, entry_pix);
					tmp_pix = entry->fNext;
					TBrowserHistory_UnlocateItem(self, entry_pix);
					entry_pix = tmp_pix;
				}
			}
			entry = TBrowserHistory_LocateItem(self, cur_pix);
			tmp_pix = entry->fPrev;
			TBrowserHistory_UnlocateItem(self, cur_pix);
			cur_pix = tmp_pix;
		}

		/* forward */
		entry = TBrowserHistory_LocateItem(self, in_prev_pix);
		cur_pix = entry->fNext;
		TBrowserHistory_UnlocateItem(self, in_prev_pix);
		while (cur_pix != slim_pix_nil) {
			entry = TBrowserHistory_LocateItem(self, cur_pix);
			diff_pix = entry->fDiffPaneNode;
			TBrowserHistory_UnlocateItem(self, cur_pix);
			if (diff_pix != slim_pix_nil) {
				entry = TBrowserHistory_LocateItem(self, cur_pix);
				entry_pix = entry->fPrev;
				TBrowserHistory_UnlocateItem(self, cur_pix);
				for (;;) {
					entry = TBrowserHistory_LocateItem(self, entry_pix);
					to_be_removed = (entry->fFlag & SLIM_BRHISTORY_ENTRY_TOBEREMOVED);
					TBrowserHistory_UnlocateItem(self, entry_pix);
					if (to_be_removed) {
						arg.fPix = diff_pix;
						arg.fIndex = -1;
						tmp_pix = TBrowserHistory_ForeachPaneNode(self, pane_pix,
							SLIM_BRHISTORY_FOREACH_INDEX, (slim_opaque)&arg);
						if (tmp_pix != slim_pix_nil) {
							entry = TBrowserHistory_LocateItem(self, cur_pix);
							entry->fFlag |= SLIM_BRHISTORY_ENTRY_TOBEREMOVED;
							TBrowserHistory_UnlocateItem(self, cur_pix);
							break;
						}
					}
					if (entry_pix == in_prev_pix) {
						break;
					}
					entry = TBrowserHistory_LocateItem(self, entry_pix);
					tmp_pix = entry->fPrev;
					TBrowserHistory_UnlocateItem(self, entry_pix);
					entry_pix = tmp_pix;
				}
			}
			entry = TBrowserHistory_LocateItem(self, cur_pix);
			tmp_pix = entry->fNext;
			TBrowserHistory_UnlocateItem(self, cur_pix);
			cur_pix = tmp_pix;
		}
	}

	/* remove marked entries */
	cur_pix = self->fHeadEntry;
	while (cur_pix != slim_pix_nil) {
		entry = TBrowserHistory_LocateItem(self, cur_pix);
		to_be_removed = (entry->fFlag & SLIM_BRHISTORY_ENTRY_TOBEREMOVED);
		tmp_pix = entry->fNext;
		TBrowserHistory_UnlocateItem(self, cur_pix);
		if (to_be_removed) {
			TBrowserHistory_UnchainEntry(self, cur_pix);
			TBrowserHistory_RemoveEntry(self, cur_pix);
			self->fLength--;
		}
		cur_pix = tmp_pix;
	}
	self->fFlag &= ~SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY;
}

void
TBrowserHistory_AddEntry(TBrowserHistory *self, TBrowserPane *in_pane, slim_bool in_insert)
{
	slim_pix prev_pix, pane_pix;
SLIM_RP(("TBrowserHistory_AddEntry ENTER"));
	
	if (!in_insert) {
		TBrowserHistory_RemoveForwardEntries(self);
	}
	prev_pix = TBrowserHistory_InsertNewEntry(self);
	if (!prev_pix)
		return;

	if (prev_pix != self->fCurrentEntry){
		THistoryEntry *entry, *new_entry;
		/* find target pane from root */
		entry = TBrowserHistory_LocateItem(self, prev_pix);
		pane_pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
		TBrowserHistory_UnlocateItem(self, prev_pix);
		SLIM_ASSERT(pane_pix != slim_pix_nil);

		entry = TBrowserHistory_LockItem(self, prev_pix);
		new_entry = TBrowserHistory_LockItem(self, self->fCurrentEntry);

		new_entry->fDiffPaneNode = pane_pix;
		if (!TBrowserHistory_ReplaceSubNode(self, entry, new_entry, slim_true)) {
			/* pane_pix is found by TBrowserHistory_Find() */
			SLIM_ASSERT(slim_false);
		}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if (TBrowserPane_IsSessionHistory(in_pane)) {
			TBrowserHistory_SetSessionHistory(new_entry);
		}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
		TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
		TBrowserHistory_UnlockItem(self, prev_pix);

		TBrowserHistory_RemoveUnkeptEntry(self, prev_pix);
	}

	TBrowserHistory_Clone(self, self->fCurrentEntry, slim_false, slim_false);
}

void
TBrowserHistory_DefaultAdd(TBrowserHistory *self, TBrowserPane *in_pane)
{
	slim_int flag;
	slim_bool insert;
	slim_pix pix;
	THistoryNodePane *pane_node;
	THistoryEntry *entry;

	SLIM_ASSERT(in_pane->fContent != slim_nil);
	if(!in_pane->fContent)
		return;

	flag = TContent_RequestFlag(in_pane->fContent);

	SLIM_ASSERT((flag & SLIM_CONTENT_BY_INCLUSION) == SLIM_FLAG_NONE);

	insert = (TContent_CheckMultiContentClassID(in_pane->fContent, SLIM_MULTICONT_CLSID_PAGESAVE) ||
		  (flag & (SLIM_CONTENT_BY_RELOAD|SLIM_CONTENT_BY_REFRESH)));

	if(!insert && self->fCurrentEntry){
		entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
		pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
		if(pix){
			pane_node = TBrowserHistory_LocateItem(self, pix);
			insert = (pane_node->fBase.fFlag & SLIM_BROWSER_HISTORY_NODE_KEEP_FORWARDENTRIES);
			pane_node->fBase.fFlag &= ~SLIM_BROWSER_HISTORY_NODE_KEEP_FORWARDENTRIES;
			TBrowserHistory_UnlocateItem(self, pix);
		}
		TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);
	}

	TBrowserHistory_AddEntry(self, in_pane, insert);
}

void
TBrowserHistory_Add(TBrowserHistory *self, TBrowserPane *in_pane)
{

#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
    if(TBrowserPane_Browser(in_pane)->fDisableHistoryBlackList){

        TBrowserPane_Browser(in_pane)->fDisableHistoryBlackList=slim_false;
        TBrowserPane_BrowserWindow(in_pane)->fHistory.fCurrentEntry = TBrowserHistory_MoveCurrentPosition(&TBrowserPane_BrowserWindow(in_pane)->fHistory, -1, slim_true );
        //return;
    }
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/

#ifdef SLIM_CONFIG_USE_WIDGET
	TBrowserWindow *window=TBrowserPane_BrowserWindow(in_pane);
	if (TBrowserWindow_WindowType(window) == SLIM_BRWIN_TYPE_WIDGET){
		return;
	}
#endif /* SLIM_CONFIG_USE_WIDGET */

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	if(TContent_ErrorCode(TBrowser_PaneContent(TBrowserPane_Browser(in_pane), in_pane))==SLIM_DVB_E_READ){
		SLIM_RP(("TBrowserHistory_Add SLIM_DVB_E_READ detected, do not add to history "));
		return;

	}
#endif /* SLIM_CONFIG_USE_DVB_SCHEME*/
  
 

SLIM_RP(("TBrowserHistory_Add ENTER"));

	if(TBrowserWindow_IsViewerMode(in_pane->fBrowserWindow))
		return;

	if(self->fRequestingEntry &&
	   self->fRequestingEntry == self->fCurrentEntry){
		SLIM_ASSERT(slim_false);
		/* must be called within DoBackForw */
		return;
	}

	if (self->fClass->fMaxEntries == 0){
		if(self->fLength > 0){
			TBrowserHistory_MakeEmpty(self);
		}
		return;
	}

	if(self->fClass->fAdd)
		(*self->fClass->fAdd)(self, in_pane);
	else
		TBrowserHistory_DefaultAdd(self, in_pane);

	if(self->fLength > self->fClass->fMaxEntries){
		THistoryEntry *entry;
		slim_pix prev_pix;
		slim_bool is_inserted;
		/* limit to max entries */
		entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
		is_inserted = (entry->fNext != slim_pix_nil);
		prev_pix = entry->fPrev;
		TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);

		while(self->fLength > self->fClass->fMaxEntries){
			if(is_inserted){
				SLIM_ASSERT(prev_pix);
				if(self->fHeadEntry == prev_pix)
					break;
			}else if(self->fHeadEntry == self->fCurrentEntry){
				break;
			}
			TBrowesrHistory_RemoveFirstEntry(self);
		}
	}

	/* call back to browser window */
	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_ADD);
}

void
TBrowserHistory_UpdateEntry(TBrowserHistory *self, TBrowserPane *in_pane)
{
	THistoryEntry *entry;
	slim_pix pane_pix;
	THistoryNodePane *pane_node;

	SLIM_ASSERT(self->fCurrentEntry != slim_pix_nil);
	if (self->fCurrentEntry == slim_pix_nil)
		return;

	entry = TBrowserHistory_LockItem(self, self->fCurrentEntry);
	pane_pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	if (TBrowserPane_IsSessionHistory(in_pane)) {
		TBrowserHistory_SetSessionHistory(entry);
	}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	if (!self->fRequestingEntry ||
	   !TBrowserPane_NextHistoryEntry(in_pane) ||
	   (self->fRequestingEntry == TBrowserPane_NextHistoryEntry(in_pane)) ) {
		TBrowserHistory_Clone(self, self->fCurrentEntry, slim_false, slim_false);
	} else if (pane_pix) {
		slim_pix tmp_pix;
		tmp_pix = pane_pix;
		THistoryNodePane_Clone(self, &tmp_pix, in_pane, slim_false);
		SLIM_ASSERT(tmp_pix == pane_pix);
	}

	if (!pane_pix)
		return;

	/* save pane local params */
	pane_node = TBrowserHistory_LockItem(self, pane_pix);
	if (pane_node->fPaneLocalParams) {
		TBrowserHistory_RemovePaneLocalParams(self, pane_node);
	}
	pane_node->fPaneLocalParams = TBrowserPane_SaveLocalParams(in_pane);
	TBrowserHistory_UnlockItem(self, pane_pix);
}

void
TBrowserHistory_DefaultUpdate(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	slim_bool donot_keep;

	if ((TContent_RequestFlag(in_pane->fContent) & SLIM_CONTENT_CUR_HISTORY_INHIBIT) != 0)
		return;

	TBrowserHistory_UpdateEntry(self, in_pane);

	if(!in_pane->fContent)
		return;

	if(in_pane->fNextContent || in_req){
		TURLString next_url;
		TString fragment, next_fragment;
		slim_int next_flag, next_method;
		slim_bool next_is_savedpage, next_is_history, need_replace;
		
		fragment = TContent_Fragment(in_pane->fContent);

		if(in_req){
			next_url = TContentRequest_URL(in_req);
			next_fragment = TContentRequest_Fragment(in_req);
			next_flag = TContentRequest_Flag(in_req);
			next_method = TContentRequest_Method(in_req);
			SLIM_ASSERT(next_method != SLIM_CONTENT_METHOD_POST);
			next_is_savedpage = slim_false;
			next_is_history = (TContentRequest_By(in_req) & SLIM_CONTENT_BY_HISTORY);
		}else{
			next_url = TContent_URL(in_pane->fNextContent);
			next_fragment = TContent_Fragment(in_pane->fNextContent);
			next_flag = TContent_RequestFlag(in_pane->fNextContent);
			next_is_savedpage = TContent_CheckMultiContentClassID(in_pane->fNextContent, SLIM_MULTICONT_CLSID_PAGESAVE);
			next_method = TContent_Method(in_pane->fNextContent);
			next_is_history = (TBrowserPane_NextHistoryEntry(in_pane) != slim_pix_nil);
		}

		need_replace = slim_false;
		if(next_flag & SLIM_CONTENT_BY_RELOAD){
			need_replace = slim_false;
		}else if(next_flag & SLIM_CONTENT_CUR_HISTORY_INHIBIT){
			need_replace = slim_true;
		}else if (!URLSchemeInfo_CompareURL(TBrowser_URLSchemeInfoClass(self->fBrowserWindow->fApp),
					next_url, TContent_URL(in_pane->fContent), SLIM_URLSS_CMP_ALL) ||
			  (!(next_fragment && fragment && TString_EqualTS(next_fragment, fragment)) &&
			   !(next_fragment == slim_nil && fragment == slim_nil))
			){
			/* is not same URL */
			need_replace = slim_false;
		}else if(next_is_savedpage || next_is_history || 
			 (next_flag & SLIM_CONTENT_BY_DOCWRITE)){
			/* no need to replace */
			need_replace = slim_false;
		}else if(next_method == SLIM_CONTENT_METHOD_POST){
			/* may not be same content */
			need_replace = slim_false;
		}else{
			/* same content */
			need_replace = slim_true;
		}
		if(need_replace){
			TBrowserHistory_PaneNeedsToBeReplaced(self, in_pane);
		}
	}

	/* check DoNotKeep condition */
	donot_keep = slim_false;
	if ((TContent_By(in_pane->fContent) & SLIM_CONTENT_BY_DOCWRITE) != 0) {
		donot_keep = slim_true;
	}
	
	if (TBrowserWindow_RootPane(self->fBrowserWindow) == in_pane &&
		TContent_CheckMultiContentClassID(in_pane->fContent, SLIM_MULTICONT_CLSID_PAGESAVE)) {
		donot_keep = slim_true;
	}

	if(donot_keep)
		TBrowserHistory_DoNotKeepPane(self, in_pane);
}

void
TBrowserHistory_Update(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	SLIM_RP(("TBrowserHistory_Update ENTER"));
	if(!TBrowserPane_IsStarted(in_pane))
		return;

	if(TBrowserWindow_IsViewerMode(in_pane->fBrowserWindow))
		return;

	if(!self->fCurrentEntry)
		return;

	if(self->fRequestingEntryDiff != 0){
		/* must be called within DoBackForw */
		/* revert current position */
		SLIM_ASSERT(in_req != slim_nil);
		self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, -self->fRequestingEntryDiff, slim_false /* temporarily */);
	}

	if(self->fClass->fUpdate){
		(*self->fClass->fUpdate)(self, in_pane, in_req);
	}else{
		TBrowserHistory_DefaultUpdate(self, in_pane, in_req);
	}

	if(self->fRequestingEntryDiff != 0){
		/* move to requesting entry */
		self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, self->fRequestingEntryDiff, slim_false /* temporarily */);
	}
}

void
TBrowserHistory_Restore(TBrowserHistory *self, TBrowserPane *in_pane)
{
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	THistoryNodeContent *cont_node;
	slim_int diff;
	slim_pix pix, previous_pix;

	if(TBrowserPane_NextHistoryEntry(in_pane) &&
	   TBrowserPane_NextHistoryEntry(in_pane) == self->fRequestingEntry){
		/* move to next entry */
		if(self->fRequestingEntryDiff != 0){
			/* must be called within DoBackForw */
			diff = self->fRequestingEntryDiff;
			/* revert current position */
			self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, -diff, slim_false /* temporarily */);
		}else{
			diff = TBrowserHistory_CompareEntry(self, self->fCurrentEntry, self->fRequestingEntry);
		}
		SLIM_ASSERT(diff != 0);

		self->fRequestingEntry = slim_pix_nil;
		self->fRequestingEntryDiff = 0;

		previous_pix = self->fCurrentEntry;
		self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, diff, slim_true /* complete */);

		TBrowserHistory_RemoveUnkeptEntry(self, previous_pix);
	}

	if(!self->fCurrentEntry){
		return;
	}

	entry = TBrowserHistory_LockItem(self, self->fCurrentEntry);
	pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	SLIM_ASSERT(pix != slim_pix_nil);
	if(!pix){
		TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
		return;
	}

	pane_node = TBrowserHistory_LockItem(self, pix);
	THistoryNodeBase_SetCurrent(pane_node->fBase);
	SLIM_ASSERT(pane_node->fPane == in_pane);
	if (in_pane->fNameStr){
		TFixedString_Delete(in_pane->fNameStr);
		in_pane->fNameStr = slim_nil;
	}
	if(pane_node->fNameStr)
		in_pane->fNameStr = FixedString_NewFS(pane_node->fNameStr);
	if(TBrowserWindow_RootPane(self->fBrowserWindow) == in_pane){
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if(!TBrowserHistory_IsSessionHistory(entry))
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
			TBrowserPane_SetTitle(in_pane, entry->fTitle, entry->fCharSet);
	}

#ifdef SLIM_CONFIG_LOOM
	if (in_pane->fNameStrUTF16) {
		TSharedStringUTF16_Delete(in_pane->fNameStrUTF16);
		in_pane->fNameStrUTF16 = slim_nil;
	}
	if (pane_node->fNameStrUTF16) {
		in_pane->fNameStrUTF16 = TSharedStringUTF16_Use(pane_node->fNameStrUTF16);
	}
#endif /* SLIM_CONFIG_LOOM */

	if(pane_node->fPaneLocalParams){
		TBrowserPane_LoadLocalParams(in_pane, pane_node->fPaneLocalParams);
	}

#ifdef SLIM_CONFIG_USE_TINYHTML
	in_pane->fBrowsingMode = pane_node->fBrowsingMode;
#endif
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	in_pane->fNextBrowsingMode = pane_node->fBrowsingMode;
#endif
	if (pane_node->fContent) {
		cont_node = TBrowserHistory_LockItem(self, pane_node->fContent);
		THistoryNodeBase_SetCurrent(cont_node->fBase);
		TBrowserPane_PendingScrollAndFocus(in_pane,
			cont_node->fDisplayLeft, cont_node->fDisplayTop, cont_node->fFocusedTargetIndex);
		TBrowserPane_TrackingTarget(in_pane, -1, -1, -1);
		TBrowserPane_SetMarginAndScrolling(in_pane,
			pane_node->fMarginWidth, pane_node->fMarginHeight, pane_node->fScrolling);
		TBrowserHistory_UnlockItem(self, pane_node->fContent);
	}

	TBrowserHistory_UnlockItem(self, pix);
	TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
}

void
TBrowserHistory_RemoveDispensableFormValue(TBrowserHistory *self, TBrowserPane *in_pane)
{
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	THistoryNodeContent *cont_node;
	TURLString url;
	slim_pix pix;
	slim_bool remove;

	if (self->fCurrentEntry == slim_pix_nil || in_pane->fContent == slim_nil)
		return;

	entry = TBrowserHistory_LockItem(self, self->fCurrentEntry);
	pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	if (pix != slim_pix_nil) {
		pane_node = TBrowserHistory_LockItem(self, pix);
		if (pane_node->fContent) {
			cont_node = TBrowserHistory_LockItem(self, pane_node->fContent);
			/* if reload or generated by script, not recall input value */
			if (TContent_By(in_pane->fContent) & (SLIM_CONTENT_BY_RELOAD|SLIM_CONTENT_BY_REFRESH|SLIM_CONTENT_BY_DOCWRITE)) {
				remove = slim_true;
			} else if (!TContent_IsReadFromCache(in_pane->fContent)) {
				url = TContent_URL(in_pane->fContent);
				/* Ugh!: fReadFromCache flag is available in case of http/https. */
				remove = (TURLString_IsHTTP(url) || TURLString_IsHTTPS(url));
			} else {
				remove = slim_false;
			}
			if (remove) {
				TBrowserHistory_RemoveInputValues(self, cont_node->fFormData);
				cont_node->fFormData = slim_pix_nil;
			}
			TBrowserHistory_UnlockItem(self, pane_node->fContent);
		}
		TBrowserHistory_UnlockItem(self, pix);
	}
	TBrowserHistory_UnlockItem(self, self->fCurrentEntry);
}

void
TBrowserHistory_SetFramePanes(TBrowserHistory *self, TBrowserPane *in_pane)
{
	THistoryEntry *entry;
	slim_pix pix, next = slim_pix_nil;
	THistoryNodePane *pane_node;
	TBrowserPane *pane;

	SLIM_ASSERT(self->fCurrentEntry != slim_pix_nil);
	if (self->fCurrentEntry == slim_pix_nil)
		return;
	if (in_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST)
		return;
	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	if (pix) {
		pane_node = TBrowserHistory_LocateItem(self, pix);
		if (THistoryNodeBase_IsPane(pane_node->fBase)) {
			next = pane_node->fFirstChild;
		}
		TBrowserHistory_UnlocateItem(self, pix);
		pix = next;
	}
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);
	if (!pix)
		return;
	pane = BrowserHistory_FindFirstChildPane(in_pane);
	while (pix && pane) {
		pane_node = TBrowserHistory_LocateItem(self, pix);
		if (THistoryNodeBase_IsPane(pane_node->fBase)) {
			next = pane_node->fNextSibling;
			pane_node->fPane = pane;
		}
		TBrowserHistory_UnlocateItem(self, pix);
		pix = next;
		pane = BrowserHistory_FindNextSiblingPane(pane);
	}
}

slim_int
TBrowserHistory_RequestFrameContent(TBrowserHistory *self, TBrowserPane *in_pane, slim_int in_req_flag,
									TInvokerInfo *in_invoker_info)
{
	THistoryEntry *entry;
	slim_pix pix;
	slim_int num, err;
	slim_bool ok;

	SLIM_ASSERT(self->fCurrentEntry != slim_pix_nil);
	if (self->fCurrentEntry == slim_pix_nil)
		return SLIM_E_GENERIC;

	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);

	if (pix) {
		/* in this case, fRequestingEntry shold not be modified. */
		ok = TBrowserHistory_DoRequest(self, pix, in_req_flag, slim_true, in_invoker_info, &num);
		if (ok) {
			if (num == 0)
				err = SLIM_E_NOTFOUND;
			else
				err = SLIM_E_OK;
		} else {
			err = SLIM_E_GENERIC;
		}
	} else {
		err = SLIM_E_NOTFOUND;
	}
	return err;
}

void
TBrowserHistory_SetPaneNodeFlagByPane(TBrowserHistory *self, TBrowserPane *in_pane, slim_int in_flag, slim_bool in_set)
{
	slim_pix pix;
	THistoryEntry *entry;

	if (self->fCurrentEntry == slim_pix_nil)
		return;
	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pix = TBrowserHistory_FindByPane(self, entry->fPaneNode, in_pane);
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);
	if (pix == slim_pix_nil)
		return;
	TBrowserHistory_SetPaneNodeFlag(self, pix, in_flag, in_set);
}

/* API */
void
BrowserHistory_Initialize(TBrowserHistoryClass *in_class, void (*in_notify_proc)(TBrowserHistory *in_history, slim_int in_type))
{
	SLIM_ENTER(BrowserHistory_Initialize);

	in_class->fMaxEntries = SLIM_CONFIG_HISTORY_MAX_ENTRIES;
	in_class->fMaxInputHistoryPerPage = SLIM_CONFIG_HISTORY_MAX_INPUT_PER_PAGE;
	in_class->fCacheMode = SLIM_CONFIG_HISTORY_CACHE_MODE;
	in_class->fNotifyProc = in_notify_proc;
	in_class->fRemoveEntry = slim_nil;
	in_class->fDoBackForw = slim_nil;
	in_class->fAdd = slim_nil;
	in_class->fUpdate = slim_nil;
	in_class->fMaxMultiContents = 2;
}

void
BrowserHistory_Finalize(TBrowserHistoryClass *in_class)
{
	SLIM_ENTER(BrowserHistory_Finalize);
}

slim_bool
TBrowserHistory_Initialize(TBrowserHistory *self, TBrowserHistoryClass *in_class,
						   TBrowser *in_browser, TBrowserWindow *in_window)
{
	slim_bool result;
	
	SLIM_ENTER(TBrowserHistory_Initialize);
	
	self->fClass = in_class;
	self->fBrowser = in_browser;
	self->fBrowserWindow = in_window;
	self->fHeadEntry = self->fCurrentEntry = slim_pix_nil;
	self->fLength = 0;
	self->fFlag = SLIM_FLAG_NONE;
	self->fRequestingEntry = slim_pix_nil;
	self->fRequestingEntryDiff = 0;
	self->fNumOfMultiContents = 0;
	self->fHeadMultiContentHolder = slim_pix_nil;
	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_HISTORY);
	result = TVarBag_Initialize(&self->fVarBag);
	SLIM_FROM_POP();
	return result;
}

void
TBrowserHistory_Finalize(TBrowserHistory *self)
{
	SLIM_ENTER(TBrowserHistory_Finalize);
	
	TBrowserHistory_ClearPageSaveContent(self);
	TBrowserHistory_MakeEmpty(self);
	TVarBag_Finalize(&self->fVarBag);
}

void
TBrowserHistory_MakeEmpty(TBrowserHistory *self)
{
	SLIM_ENTER(TBrowserHistory_MakeEmpty);
	
	while (TBrowesrHistory_RemoveFirstEntry(self)) {};
	SLIM_ASSERT(self->fVarBag.fItems == 0);
}



slim_pix
TBrowserHistory_BackForwPix(TBrowserHistory *self, slim_int in_n)
{
	slim_pix pix, next;
	THistoryEntry *entry;
	TVarBag *bag = &self->fVarBag;
	pix = self->fCurrentEntry;

	SLIM_ENTER(TBrowserHistory_BackForwPix);

	if (!TBrowserHistory_CanBackForwByFlag(self))
		return slim_pix_nil;
	while ((in_n != 0) && pix) {
		entry = TVarBag_LocateItem(bag, pix);
		/* go on next history entry */
		if (in_n > 0) {
			next = entry->fNext;
			in_n--;
		} else {
			next = entry->fPrev;
			in_n++;
		}
		TVarBag_UnlocateItem(bag, pix);
		pix = next;
	}
	return pix;
}

slim_bool
TBrowserHistory_QueryBackForwX(TBrowserHistory *self, slim_int in_n, slim_int in_by, TInvokerInfo *in_invoker_info)
{
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	slim_pix pane_node_pix;
	THistoryEntry *target_entry = slim_nil;
	TBrowserPane *target_pane, *root_pane;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	slim_pix target_pix;

	SLIM_ENTER(TBrowserHistory_QueryBackForw);

	if (!TBrowserHistory_CanBackForwByFlag(self))
		return slim_false;

	SLIM_ASSERT(self->fCurrentEntry != slim_pix_nil);
	if (self->fCurrentEntry == slim_pix_nil) {
		return slim_false;
	}
	target_pix = TBrowserHistory_BackForwPix(self, in_n);
	if(target_pix == slim_pix_nil){
		/* requested entry is not exists */
		return slim_false;
	}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	pane_node_pix = slim_pix_nil;
	root_pane = self->fBrowserWindow->fRootPane;
	target_pane = BrowserHistory_FindPushStatePane(root_pane);
	if (target_pane) {
		target_entry = TBrowserHistory_LocateItem(self, target_pix);
		if (TBrowserHistory_IsSessionHistory(target_entry)) {
			if (TURLString_CompareUS(target_entry->fURL, TContent_URL(target_pane->fContent), SLIM_URLSS_CMP_ALL)) {
				self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, in_n, slim_false /* temporarily */);
				pane_node_pix = target_entry->fPaneNode;
			}
		}
		TBrowserHistory_UnlocateItem(self, target_pix);

		if (pane_node_pix != slim_pix_nil) {
			slim_pix pix, event_target_pix;
			THistoryNodePane *pane_node;
			TPageOutline *outline;
			slim_int chset;

			pix = event_target_pix = slim_pix_nil;
			TBrowserHistory_Restore(self, target_pane);
			if (!TPageDepot_FireHistoryEvent(TBrowserPane_PageDepot(target_pane), SLIM_PAGEEVENT_TYPEID_POPSTATE)) {
				self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, -in_n, slim_false /* temporarily */);
				goto skip;
			}
			if (self->fClass->fNotifyProc)
				(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_BACKFORW);

			event_target_pix = TPageDepot_FindEventTargetByIndex(TBrowserPane_PageDepot(target_pane), target_pane->fPageLayout.fPendingFocusIndex);
			if (event_target_pix != slim_pix_nil) {
				TBrowserWindow_SetFocus(TBrowserPane_BrowserWindow(target_pane), target_pane, event_target_pix);
			}

			pix = TBrowserHistory_FindByPane(self, pane_node_pix, target_pane);
			if (pix != slim_pix_nil) {
				pane_node = TBrowserHistory_LockItem(self, pix);
				if ((pane_node != slim_nil) && (pane_node->fSessionHistoryInfo != slim_nil)) {
					TBrowserVisitInfo visit_info;

					TBrowserVisitInfo_Initialize(&visit_info);
					slim_time_currenttime(&visit_info.fVisitTime);
					visit_info.fFlag &= ~SLIM_BRVISIT_FLAG_REDIRECT;
					visit_info.fRequestFlag = TContent_RequestFlag(target_pane->fContent);
					visit_info.fReferer = TContent_RefererX(target_pane->fContent);
					visit_info.fContentSpec = TContent_ContentSpec(target_pane->fContent);
					outline = TBrowserPane_PageOutline(target_pane);
					if (outline != slim_nil) {
						chset = TPageOutline_ContentStringCharSet(outline);
					} else {
						chset = SLIM_CHARSET_UNKNOWN;
					}
					if (pane_node->fSessionHistoryInfo->fPushURL != slim_nil) {
						visit_info.fURL = pane_node->fSessionHistoryInfo->fPushURL;
					} else {
						visit_info.fURL = TContent_URL(target_pane->fContent);
					}
					if (pane_node->fSessionHistoryInfo->fPushTitle != slim_nil) {
						visit_info.fTitle = pane_node->fSessionHistoryInfo->fPushTitle;
					} else {
						visit_info.fTitle = slim_nil;
						SLIM_ASSERT(slim_false);
					}
					visit_info.fTitleCharSet = chset;
					TBrowserVisit_Add(&TBrowserPane_BrowserWindow(target_pane)->fClass->fBrowserVisit, &visit_info);
				}
				TBrowserHistory_UnlockItem(self, pix);
			}
			TBrowser_PostPaneState(TBrowserPane_Browser(target_pane), target_pane, SLIM_BROWSER_PANESTATE_DOCCHANGE);
			TBrowser_PostFrameSetState(TBrowserPane_Browser(target_pane), target_pane, SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED);
			return slim_true;
		}
	}
skip:
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	if (TBrowserHistory_IsQuerying(self) || TBrowserHistory_IsRequesting(self)){
		SLIM_DP(("History transition is already running"));
		return slim_false;
	}

	TBrowserHistory_Clone(self, self->fCurrentEntry, slim_false, slim_false);

	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_BACKFORW);

	if (!TBrowser_PostHistoryBackForw(self->fBrowserWindow->fApp, self->fBrowserWindow, in_n, in_by, in_invoker_info))
		return slim_false;

	TBrowserHistory_SetQuerying(self);
	return slim_true;
}

slim_int
TBrowserHistory_GetRequestInfo(TBrowserHistory *self, slim_int in_n, slim_int in_by, THistoryRequestInfo *out_info_list)
{
	slim_int req_flag;
	slim_pix entry_pix, pane_pix;
	THistoryEntry *entry;
	struct TBRHistoryReqInfoArg arg;

	SLIM_ASSERT(in_n != 0);
	SLIM_ASSERT(TBrowserHistory_CanBackForw(self, in_n));

	req_flag = BrowserHistory_CacheMode(self->fClass);
	req_flag |= (in_n < 0 ? SLIM_CONTENT_BY_HISTORYBACK : SLIM_CONTENT_BY_HISTORYFORW);
	if ((in_by & SLIM_BRWCMD_HISTORY_BACKFORW_BY_USER) != 0)
		req_flag |= SLIM_CONTENT_BY_USER;
	if ((in_by & SLIM_BRWCMD_HISTORY_BACKFORW_BY_SCRIPT) != 0)
		req_flag |= SLIM_CONTENT_BY_SCRIPT;

	entry_pix = TBrowserHistory_MoveCurrentPosition(self, in_n, slim_false /* temporarily */);
	self->fCurrentEntry = entry_pix;

	entry = TBrowserHistory_LocateItem(self, entry_pix);
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, entry_pix);

	arg.fRequests = 0;
	arg.fRequestFlag = req_flag;
	arg.fReqInfoList = out_info_list;

	TBrowserHistory_ForeachPaneNode(self, pane_pix, SLIM_BRHISTORY_FOREACH_REQINFO, (slim_opaque)&arg);

	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, -in_n, slim_false /* temporarily */);

	return arg.fRequests;
}

slim_bool
TBrowserHistory_Default_DoBackForw(TBrowserHistory *self, slim_int in_n, slim_int in_requests,
								   THistoryRequestInfo *in_info_list, TInvokerInfo *in_invoker_info)
{
	slim_pix pane_pix;
	THistoryEntry *entry;
	slim_int requested;
	slim_bool result;

	if (!TBrowserHistory_BackForwPix(self, in_n)) {
		SLIM_ASSERT(slim_false);
		/* requested entry is not exists */
		return slim_false;
	}

	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, in_n, slim_false /* temporarily */);

	/* request history node using new current entry */
	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);

	self->fRequestingEntry = self->fCurrentEntry;
	self->fRequestingEntryDiff = in_n;

	result = TBrowserHistory_DoRequestByInfoList(self, pane_pix, in_requests, in_info_list, in_invoker_info, &requested);
	if (!result || requested == 0) {
		self->fRequestingEntry = slim_pix_nil;
	}

	if (self->fRequestingEntryDiff != 0 && (!result || requested > 0)) {
		/* revert current position */
		self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, -in_n, slim_false /* temporarily */);
	}
	self->fRequestingEntryDiff = 0;

	/* call back to browser window */
	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_BACKFORW);

	return result;
}

slim_bool
TBrowserHistory_ReplyToBackForw(TBrowserHistory *self, slim_int in_n, 
								slim_int in_requests, THistoryRequestInfo *in_info_list, 
								TInvokerInfo *in_invoker_info, slim_bool in_back_forw)
{
	SLIM_ENTER(TBrowserHistory_ReplyToBackForw);

	TBrowserHistory_ClearQuerying(self);

	if (!self->fCurrentEntry){
		SLIM_ASSERT(self->fCurrentEntry != slim_pix_nil);
		return slim_false;
	}

	if (!in_back_forw)
		return slim_true;
	
	if(self->fClass->fDoBackForw)
		return (*self->fClass->fDoBackForw)(self, in_n, in_requests, in_info_list, in_invoker_info);
	return TBrowserHistory_Default_DoBackForw(self, in_n, in_requests, in_info_list, in_invoker_info);
}


void
TBrowserHistory_Clear(TBrowserHistory *self, slim_bool in_back, slim_bool in_forw)
{
	if (in_back) {
		while (self->fHeadEntry != self->fCurrentEntry)
			TBrowesrHistory_RemoveFirstEntry(self);
	}
	if (in_forw) {
		TBrowserHistory_RemoveForwardEntries(self);
	}
	/* call back to browser window */
	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_ADD);
}

void
TBrowserHistory_ClearByMultiContentReviver(TBrowserHistory *self, TMultiContentReviver in_reviver)
{
	slim_pix cur, cur_entry, last_entry;
	THistoryEntry *entry;
	THistoryNodePane *pane;
	THistoryNodeContent *cont;
	slim_bool found, remove;
	slim_int diff;

	last_entry = cur_entry = self->fCurrentEntry;
	diff = TBrowserHistory_CompareEntry(self, cur_entry, self->fHeadEntry);
	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, diff, slim_false /* temporarily */);
	cur = slim_pix_nil;
	while(self->fCurrentEntry){
		found = slim_false;
		entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
		pane = TBrowserHistory_LocateItem(self, entry->fPaneNode);
		if(pane->fContent){
			cont = TBrowserHistory_LocateItem(self, pane->fContent);
			if(cont->fMultiContentReviver &&
			   TMultiContentReviver_IsEqual(cont->fMultiContentReviver, in_reviver)){
				found = slim_true;
			}
			TBrowserHistory_UnlocateItem(self, pane->fContent);
		}
		TBrowserHistory_UnlocateItem(self, entry->fPaneNode);
		TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);

		remove = slim_false;
		if(found){
			if(self->fCurrentEntry == cur_entry){
				self->fFlag |= SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY;
			}else{
				remove = slim_true;
			}
		}
		cur = self->fCurrentEntry;
		self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, 1, slim_false /* temporarily */);
		if(remove){
			TBrowserHistory_UnchainEntry(self, cur);
			TBrowserHistory_RemoveEntry(self, cur);
			self->fLength--;
		}else{
			last_entry = cur;
		}
	}

	self->fCurrentEntry = last_entry;
	diff = TBrowserHistory_CompareEntry(self, self->fCurrentEntry, cur_entry);
	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, diff, slim_false /* temporarily */);
	SLIM_ASSERT(self->fCurrentEntry == cur_entry);
}

void
TBrowserHistory_ClearBySavedPageDataID(TBrowserHistory *self, TSavedPageDataID in_id)
{
#ifdef SLIM_CONFIG_USE_PAGESAVE
	slim_int err;
	TMultiContentReviver dummy;
	TPageSaveContentDataSrc src;

	src.uSPDF.fID = in_id;
	src.uSPDF.fFeeder = self->fBrowser->fSavedPageDataFeeder;

	err = PageSaveContent_NewReviverWithDataSrc(&self->fBrowser->fPageSaveContentClass, SLIM_PGSVCONT_SRCTYPE_DATAFEEDER, &src, &dummy);
	if(err != SLIM_E_OK){
		/* Ugh!: */
		return;
	}

	TBrowserHistory_ClearByMultiContentReviver(self, dummy);
	TMultiContentReviver_Delete(dummy);
#endif
}

slim_bool
TBrowserHistory_MakeURLTitle(TBrowserHistory *self, slim_int in_n,
							 TURLString *out_url, slim_int *out_url_charset,
							 TFixedString *out_fragment, slim_int *out_fragment_charset,
							 TString *out_title, slim_int *out_title_charset)
{
	TVarBag *bag = &self->fVarBag;
	slim_pix pix;
	THistoryEntry *entry;

	SLIM_ENTER(TBrowserHistory_MakeCurrentTitle);
	
	pix = TBrowserHistory_BackForwPix(self, in_n);
	if (pix) {
		TBrowserHistory_Clone(self, self->fCurrentEntry, slim_true /* only URL and title */, slim_false);
		entry = TVarBag_LockItem(bag, pix);
		if (out_url) {
			if (entry->fURL) {
				*out_url = URLString_NewUS(entry->fURL);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if (!*out_url) {
					/* no memory */
					TVarBag_UnlockItem(bag, pix);
					return slim_false;
				}
#endif
			} else
				*out_url = slim_nil;
		}
		if (out_url_charset)
			*out_url_charset = entry->fURLCharSet;

		if (out_fragment) {
			if (entry->fFragment) {
				*out_fragment = FixedString_NewFS(entry->fFragment);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if (!*out_fragment) {
					/* no memory */
					if (out_url && *out_url)
						TURLString_Delete(*out_url);
					TVarBag_UnlockItem(bag, pix);
					return slim_false;
				}
#endif
			} else
				*out_fragment = slim_nil;
		}
		if (out_fragment_charset)
			*out_fragment_charset = entry->fFragmentCharSet;

		if (out_title) {
			if (entry->fTitle) {
				*out_title = String_NewTS(entry->fTitle);
				if (!*out_title) {
					/* no memory */
					if (out_fragment && *out_fragment)
						TFixedString_Delete(*out_fragment);
					if (out_url && *out_url)
						TURLString_Delete(*out_url);
					TVarBag_UnlockItem(bag, pix);
					return slim_false;
				}
			} else
				*out_title = slim_nil;
		}
		if (out_title_charset)
			*out_title_charset = entry->fCharSet;
		TVarBag_UnlockItem(bag, pix);
		return slim_true;
	}
	return slim_false;
}

void
TBrowserHistory_RememberFormValue(TBrowserHistory *self)
{
	/* clone pane tree and save form value */
	TBrowserHistory_Clone(self, self->fCurrentEntry, slim_false, slim_false);
}

void
TBrowserHistory_ForgetFormValue(TBrowserHistory *self)
{
	/* clone pane tree and forget form value */
	TBrowserHistory_Clone(self, self->fCurrentEntry, slim_false, slim_true);
}

slim_bool
TBrowserHistory_RecallFormValue(TBrowserHistory *self, TBrowserPane *in_pane, TPageInput *inout_input,
								slim_int in_form, slim_int in_input, slim_int in_option)
{
	TVarBag *bag = &self->fVarBag;
	THistoryEntry *entry;
	slim_pix pane_pix, form_pix, input_pix, option_pix, next_pix;
	THistoryNodePane *pane;
	THistoryNodeContent *content;
	THistoryFormValue *form_value;
	THistoryInputValue *input_value;
	THistoryOptionValue *option_value;
	slim_bool finish;
	TString str;

	if (self->fCurrentEntry == slim_pix_nil)
		return slim_false;

	finish = slim_false;
	entry = TVarBag_LocateItem(bag, self->fCurrentEntry);
	/* find target pane by tree structure, not pointer to pane
	   because pane created by history is not set to history pane entry */
	pane_pix = TBrowserHistory_FindByTreeStructure(self, entry->fPaneNode, in_pane->fBrowserWindow->fRootPane, in_pane);
	TVarBag_UnlocateItem(bag, self->fCurrentEntry);

	if (pane_pix) {
		pane = TVarBag_LockItem(bag, pane_pix);
		if (pane->fContent) {
			finish = slim_false;
			content = TVarBag_LockItem(bag, pane->fContent);
			form_pix = content->fFormData;
			while (!finish && form_pix && in_form>=0) {
				form_value = TVarBag_LockItem(bag, form_pix);

				input_pix = form_value->fInput;
				while ((in_form == 0) && !finish && input_pix && in_input>=0) {
					input_value = TVarBag_LockItem(bag, input_pix);

					if ((in_input == 0) && (
						(input_value->fInputType == inout_input->uCommon.fControlType) ||
						(inout_input->uCommon.fControlType == SLIM_PAGEINPUT_OPTION))) {
						switch (input_value->fInputType) {
						case SLIM_PAGEINPUT_PASSWORD:
							if (!THistoryNodeBase_IsPWValid(content->fBase)) {
								finish = slim_false;
								break;
							}
							/* fall through */
						case SLIM_PAGEINPUT_TEXT:
						case SLIM_PAGEINPUT_FILE:
						case SLIM_PAGEINPUT_TEXTAREA:
						case SLIM_PAGEINPUT_NUMBER:
						case SLIM_PAGEINPUT_DATETIME:
						case SLIM_PAGEINPUT_DATE:
						case SLIM_PAGEINPUT_MONTH:
						case SLIM_PAGEINPUT_WEEK:
						case SLIM_PAGEINPUT_TIME:
						case SLIM_PAGEINPUT_DATETIME_LOCAL:
							if (input_value->u.fText.fText)
								str = String_NewTS(input_value->u.fText.fText);
							else
								str = String_NewSS(slim_nil, 0);
							if (str) {
								if (inout_input->uInputCommon.fValue)
									TString_Delete(inout_input->uInputCommon.fValue);
								inout_input->uInputCommon.fValue = str;
							}
							inout_input->uInputCommon.fCharset = input_value->u.fText.fCharset;
							finish = slim_true;
							break;
						case SLIM_PAGEINPUT_SELECT:
							option_pix = input_value->u.fOption;
							while (!finish && option_pix && in_option >=0) {
								option_value = TVarBag_LockItem(bag, option_pix);

								if (in_option == 0) {
									if (option_value->fSelected)
										inout_input->uCommon.fControlFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
									else
										inout_input->uCommon.fControlFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
									finish = slim_true;
								}
								
								next_pix = option_value->fNext;
								TVarBag_UnlockItem(bag, option_pix);
								option_pix = next_pix;
								in_option--;
							}
							break;
						case SLIM_PAGEINPUT_SUBMIT:
						case SLIM_PAGEINPUT_RESET:
						case SLIM_PAGEINPUT_HIDDEN:
						case SLIM_PAGEINPUT_IMAGE:
						case SLIM_PAGEINPUT_BUTTON:
						case SLIM_PAGEINPUT_DATALIST:
						case SLIM_PAGEOUTPUT:
							/* do nothing */
							break;
						case SLIM_PAGEINPUT_CHECKBOX:
						case SLIM_PAGEINPUT_RADIO:
							if (input_value->u.fChecked)
								inout_input->uCommon.fControlFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
							else
								inout_input->uCommon.fControlFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
							finish = slim_true;
							break;
						default:
							SLIM_ASSERT(slim_false);
							break;
						}
					}
					
					next_pix = input_value->fNext;
					TVarBag_UnlockItem(bag, input_pix);
					input_pix = next_pix;
					in_input--;
				}
				
				next_pix = form_value->fNext;
				TVarBag_UnlockItem(bag, form_pix);
				form_pix = next_pix;
				in_form--;
			}
			TVarBag_UnlockItem(bag, pane->fContent);
		}
		TVarBag_UnlockItem(bag, pane_pix);
	}
	return finish;
}

static slim_bool
TBrowserHistory_NotifyDeletePaneX(TBrowserHistory *self, slim_pix in_pane_node_pix, TBrowserPane *in_pane)
{
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	TBrowserPane *child_pane;
	slim_bool found;

	if (in_pane_node_pix == slim_pix_nil) {
		return slim_false;
	}
	pane_node = TBrowserHistory_LocateItem(self, in_pane_node_pix);
	SLIM_ASSERT(THistoryNodeBase_IsPane(pane_node->fBase));
	if (pane_node->fPane == in_pane) {
		THistoryNodeBase_SetHistory(pane_node->fBase);
		pane_node->fPane = slim_nil;
		if (pane_node->fContent) {
			content_node = TBrowserHistory_LocateItem(self, pane_node->fContent);
			SLIM_ASSERT(THistoryNodeBase_IsContent(content_node->fBase));
			THistoryNodeBase_SetHistory(content_node->fBase);
			TBrowserHistory_UnlocateItem(self, pane_node->fContent);
		}
		child_pane = BrowserHistory_FindFirstChildPane(in_pane);
		while (child_pane != slim_nil) {
			TBrowserHistory_NotifyDeletePaneX(self, pane_node->fFirstChild, child_pane);
			child_pane = BrowserHistory_FindNextSiblingPane(child_pane);
		}
		TBrowserHistory_UnlocateItem(self, in_pane_node_pix);
		return slim_true;
	} else {
		found = TBrowserHistory_NotifyDeletePaneX(self, pane_node->fFirstChild, in_pane);
		found = found || TBrowserHistory_NotifyDeletePaneX(self, pane_node->fNextSibling, in_pane);
		TBrowserHistory_UnlocateItem(self, in_pane_node_pix);
		return found;
	}
}

void
TBrowserHistory_NotifyDeletePane(TBrowserHistory *self, TBrowserPane *in_pane)
{
	THistoryEntry *entry;
	slim_pix pane_node_pix;

	if (self->fCurrentEntry == slim_pix_nil)
		return;

	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pane_node_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);
	TBrowserHistory_NotifyDeletePaneX(self, pane_node_pix, in_pane);
	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self, SLIM_HISTORY_NOTIFY_ADD);
}

#ifdef SLIM_CONFIG_HISTORY_DEBUG
void
BrowserHistory_SetDebugProc(TBrowserHistoryClass *in_class, void (*in_notify_proc)(TBrowserHistory *in_history, slim_int in_type))
{
	in_class->fNotifyProc = in_notify_proc;
}
#endif


/*
 * Serializable
 */
enum {
	SLIM_BRHISTORY_SRLZCTX_ST_ENTRY,
	SLIM_BRHISTORY_SRLZCTX_ST_PANE,
	SLIM_BRHISTORY_SRLZCTX_ST_CONT,
	SLIM_BRHISTORY_SRLZCTX_ST_FORM,
	SLIM_BRHISTORY_SRLZCTX_ST_INPUT,
	SLIM_BRHISTORY_SRLZCTX_STATEs
};

struct TBRHistorySrlzCtx_ {
	slim_int fState;
	slim_pix fCurEntry;
	slim_pix fCurPaneNode;
	slim_pix fCurFormPix;
	slim_pix fCurInputPix;
	slim_pix fCurOptionPix;
	slim_pix fSavedEntry;
};

static TBRHistorySrlzCtx *
BRHistorySrlzCtx_New(void)
{
	TBRHistorySrlzCtx *self;
	self = slim_memory_zeroalloc(sizeof(*self));
	if(!self)
		return slim_nil;
	self->fState = SLIM_BRHISTORY_SRLZCTX_ST_ENTRY;
	return self;
}

#define TBRHistorySrlzCtx_Delete(self) (slim_memory_free((self)))

#define SLIM_BRHISTORY_SRLZVER_MODULE	SLIM_T("BrowserHistory")
#define SLIM_BRHISTORY_SRLZVER_MAJOR	3
#define SLIM_BRHISTORY_SRLZVER_MINOR	0
#define SLIM_BRHISTORY_SRLZVER_PATCH	0

static void
BrowserHistory_VersionInfo(TSerializable *in_self, TSerializeVersionInfo *out_info)
{
	out_info->fBase.fModule = SLIM_BRHISTORY_SRLZVER_MODULE;
	out_info->fBase.fMajor = SLIM_BRHISTORY_SRLZVER_MAJOR;
	out_info->fBase.fMinor = SLIM_BRHISTORY_SRLZVER_MINOR;
	out_info->fBase.fPatch = SLIM_BRHISTORY_SRLZVER_PATCH;
}

static void
BrowserHistory_CancelSerializableUnit(TSerializable *in_self, slim_opaque in_unit)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistorySrlzCtx *ctx = (TBRHistorySrlzCtx *)in_unit;
	slim_int diff;

	SLIM_ASSERT(self->fFlag & SLIM_BRHISTORY_SERIALIZING);
	if(!(self->fFlag & SLIM_BRHISTORY_SERIALIZING)){
		SLIM_ASSERT(ctx == slim_nil);
		return;
	}
	SLIM_ASSERT(ctx != slim_nil);

	diff = TBrowserHistory_CompareEntry(self, self->fCurrentEntry, ctx->fSavedEntry);
	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, diff, slim_false /* temporarily */);

	self->fFlag &= ~SLIM_BRHISTORY_SERIALIZING;
	TBRHistorySrlzCtx_Delete(ctx);
}

static slim_int
BrowserHistory_NextSerializableUnit(TSerializable *in_self, slim_opaque *inout_unit)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistorySrlzCtx *ctx = (TBRHistorySrlzCtx *)*inout_unit;
	slim_int diff;

	if(ctx != slim_nil){
		THistoryEntry *entry;
		slim_pix next;
		entry = TBrowserHistory_LocateItem(self, ctx->fCurEntry);
		next = entry->fNext;
		TBrowserHistory_UnlocateItem(self, ctx->fCurEntry);
		if(!next){
			/* no more entries */
			BrowserHistory_CancelSerializableUnit(in_self, *inout_unit);
			*inout_unit = slim_nil;
			return SLIM_E_EOF;
		}
		ctx->fCurEntry = next;
		return SLIM_E_OK;
	}

	/* first entry */

	if(self->fFlag & SLIM_BRHISTORY_SERIALIZATION_MASK){
		/* unable to serialize */
		return SLIM_E_GENERIC;
	}
	if(self->fLength == 0){
		/* empty */
		return SLIM_E_EOF;
	}

	ctx = BRHistorySrlzCtx_New();
	if(!ctx)
		return SLIM_E_NOMEM;

	self->fFlag |= SLIM_BRHISTORY_SERIALIZING;
	ctx->fSavedEntry = self->fCurrentEntry;
	
	/* move cur pos to head */
	diff = TBrowserHistory_CompareEntry(self, self->fCurrentEntry, self->fHeadEntry);
	self->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(self, diff, slim_false /* temporarily */);

	ctx->fCurEntry = self->fCurrentEntry;
	
	*inout_unit = (slim_opaque)ctx;
	return SLIM_E_OK;
}

static slim_bool
TBrowserHistory_IndexOfDiffPaneNode(TBrowserHistory *self, THistoryEntry *in_entry, slim_int *inout_entry_index, slim_int *out_pane_index)
{
	slim_int entry_i;
	slim_pix cur, prev, found;
	THistoryEntry *entry;
	struct TBRHistoryPixIndex arg;

	arg.fPix = in_entry->fDiffPaneNode;
	arg.fIndex = -1;
	
	entry_i = *inout_entry_index - 1;
	found = slim_pix_nil;
	cur = in_entry->fPrev;
	while(cur){
		entry = TBrowserHistory_LockItem(self, cur);
		prev = entry->fPrev;
		found = TBrowserHistory_ForeachPaneNode(self, entry->fPaneNode, SLIM_BRHISTORY_FOREACH_INDEX, (slim_opaque)&arg);
		TBrowserHistory_UnlockItem(self, cur);
		if(found)
			break;
		cur = prev;
		entry_i--;
	}
	
	if(!found)
		return slim_false;
	SLIM_ASSERT(found == in_entry->fDiffPaneNode);
	*inout_entry_index = entry_i;
	*out_pane_index = arg.fIndex;
	return slim_true;
}

static slim_int
TBrowserHistory_SerializeInputValue(TBrowserHistory *self, slim_pix in_pix, struct TBRHistorySerializeArg *in_arg)
{
	slim_int len, err;
	slim_pix next;
	THistoryInputValue *input;
	THistoryOptionValue *opt;

	if(in_arg->fCtx->fCurInputPix == slim_pix_nil){
		in_arg->fCtx->fCurInputPix = in_pix;
		len = 0;
		while(in_arg->fCtx->fCurInputPix){
			input = TBrowserHistory_LocateItem(self, in_arg->fCtx->fCurInputPix);
			next = input->fNext;
			TBrowserHistory_UnlocateItem(self, in_arg->fCtx->fCurInputPix);
			len++;
			in_arg->fCtx->fCurInputPix = next;
		}
		TSerializeOutput_StartWrite(in_arg->fOutput);
		err = TSerializeOutput_WriteInt(in_arg->fOutput, len);
		if(err != SLIM_E_OK){
			TSerializeOutput_CancelWrite(in_arg->fOutput);
			return err;
		}
		TSerializeOutput_EndWrite(in_arg->fOutput);
		in_arg->fCtx->fCurInputPix = in_pix;
	}

	while(in_arg->fCtx->fCurInputPix){
		if(in_arg->fCtx->fCurOptionPix == slim_pix_nil){
			TSerializeOutput_StartWrite(in_arg->fOutput);
			input = TBrowserHistory_LockItem(self, in_arg->fCtx->fCurInputPix);
			err = TSerializeOutput_WriteInt(in_arg->fOutput, input->fInputType); /* Ugh!: value of enum */
			if(err == SLIM_E_OK){
				switch(input->fInputType){
				case SLIM_PAGEINPUT_TEXT:
				case SLIM_PAGEINPUT_FILE:
				case SLIM_PAGEINPUT_TEXTAREA:
				case SLIM_PAGEINPUT_NUMBER:
				case SLIM_PAGEINPUT_DATETIME:
				case SLIM_PAGEINPUT_DATE:
				case SLIM_PAGEINPUT_MONTH:
				case SLIM_PAGEINPUT_WEEK:
				case SLIM_PAGEINPUT_TIME:
				case SLIM_PAGEINPUT_DATETIME_LOCAL:
					if (input->u.fText.fText != slim_nil) {
						err = TSerializeOutput_WriteSS(in_arg->fOutput, TString_Lock(input->u.fText.fText), TString_Length(input->u.fText.fText), input->u.fText.fCharset);
						TString_Unlock(input->u.fText.fText);
					} else {
						err = TSerializeOutput_WriteSS(in_arg->fOutput, SLIM_T(""), 0, input->u.fText.fCharset);
					}
					break;
				case SLIM_PAGEINPUT_PASSWORD:
					err = TSerializeOutput_WriteSS(in_arg->fOutput, SLIM_T(""), 0, input->u.fText.fCharset);
					break;
				case SLIM_PAGEINPUT_SUBMIT:
				case SLIM_PAGEINPUT_RESET:
				case SLIM_PAGEINPUT_HIDDEN:
				case SLIM_PAGEINPUT_IMAGE:
				case SLIM_PAGEINPUT_BUTTON:
				case SLIM_PAGEINPUT_DATALIST:
					break;
				case SLIM_PAGEINPUT_CHECKBOX:
				case SLIM_PAGEINPUT_RADIO:
					err = TSerializeOutput_WriteBool(in_arg->fOutput, input->u.fChecked);
					break;
				case SLIM_PAGEINPUT_SELECT:
					len = 0;
					in_arg->fCtx->fCurOptionPix = input->u.fOption;
					while(in_arg->fCtx->fCurOptionPix){
						opt = TBrowserHistory_LocateItem(self, in_arg->fCtx->fCurOptionPix);
						next = opt->fNext;
						TBrowserHistory_UnlocateItem(self, in_arg->fCtx->fCurOptionPix);
						len++;
						in_arg->fCtx->fCurOptionPix = next;
					}
					err = TSerializeOutput_WriteInt(in_arg->fOutput, len);
					if(err != SLIM_E_OK)
						break;
					in_arg->fCtx->fCurOptionPix = input->u.fOption;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			}
			TBrowserHistory_UnlockItem(self, in_arg->fCtx->fCurInputPix);
			if(err != SLIM_E_OK){
				TSerializeOutput_CancelWrite(in_arg->fOutput);
				return err;
			}
			TSerializeOutput_EndWrite(in_arg->fOutput);
		}
		while(in_arg->fCtx->fCurOptionPix){
			TSerializeOutput_StartWrite(in_arg->fOutput);
			opt = TBrowserHistory_LockItem(self, in_arg->fCtx->fCurOptionPix);
			err = TSerializeOutput_WriteBool(in_arg->fOutput, opt->fSelected);
			next = opt->fNext;
			TBrowserHistory_UnlockItem(self, in_arg->fCtx->fCurOptionPix);
			if(err != SLIM_E_OK){
				TSerializeOutput_CancelWrite(in_arg->fOutput);
				return err;
			}
			TSerializeOutput_EndWrite(in_arg->fOutput);
			in_arg->fCtx->fCurOptionPix = next;
		}
		input = TBrowserHistory_LocateItem(self, in_arg->fCtx->fCurInputPix);
		next = input->fNext;
		TBrowserHistory_UnlocateItem(self, in_arg->fCtx->fCurInputPix);
		in_arg->fCtx->fCurInputPix = next;
	}
	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_SerializeFormData(TBrowserHistory *self, slim_pix in_pix, struct TBRHistorySerializeArg *in_arg)
{
	slim_int len, err;
	slim_pix cur, next;
	THistoryFormValue *form;

	if(in_arg->fCtx->fCurFormPix == slim_pix_nil){
		len = 0;
		cur = in_pix;
		while(cur){
			form = TBrowserHistory_LocateItem(self, cur);
			next = form->fNext;
			TBrowserHistory_UnlocateItem(self, cur);
			cur = next;
			len++;
		}
		TSerializeOutput_StartWrite(in_arg->fOutput);
		err = TSerializeOutput_WriteInt(in_arg->fOutput, len);
		if(err != SLIM_E_OK){
			TSerializeOutput_CancelWrite(in_arg->fOutput);
			return err;
		}
		TSerializeOutput_EndWrite(in_arg->fOutput);
		if(len == 0){
			return SLIM_E_OK;
		}
		in_arg->fCtx->fState = SLIM_BRHISTORY_SRLZCTX_ST_INPUT;
		in_arg->fCtx->fCurFormPix = in_pix;
	}
		
	while(in_arg->fCtx->fCurFormPix){
		form = TBrowserHistory_LockItem(self, in_arg->fCtx->fCurFormPix);
		err = TBrowserHistory_SerializeInputValue(self, form->fInput, in_arg);
		next = form->fNext;
		TBrowserHistory_UnlockItem(self, in_arg->fCtx->fCurFormPix);
		if(err != SLIM_E_OK)
			return err;
		in_arg->fCtx->fCurFormPix = next;
	}
	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_SerializeContentNode(TBrowserHistory *self, THistoryNodeContent *in_cont_node, struct TBRHistorySerializeArg *in_arg)
{
	slim_int err;
	iTPostData *ipost;

	if(in_arg->fCtx->fState == SLIM_BRHISTORY_SRLZCTX_ST_CONT){
		TSerializeOutput_StartWrite(in_arg->fOutput);

		err = TSerializeOutput_WriteInt(in_arg->fOutput, in_cont_node->fMethod); /* Ugh!: value of enum */
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_cont_node->fByFlag); /* Ugh!: value of flag */
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_cont_node->fFocusedTargetIndex);
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_cont_node->fDisplayTop);
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_cont_node->fDisplayLeft);
		if(err == SLIM_E_OK){
			if(in_cont_node->fURL){
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, TURLString_Lock(in_cont_node->fURL), TURLString_Length(in_cont_node->fURL));
				TURLString_Unlock(in_cont_node->fURL);
			}else{
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK){
			if(in_cont_node->fFragment){
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, TFixedString_Lock(in_cont_node->fFragment), TFixedString_Length(in_cont_node->fFragment));
				TFixedString_Unlock(in_cont_node->fFragment);
			}else{
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK){
			if(in_cont_node->fReferer){
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, TURLString_Lock(in_cont_node->fReferer), TURLString_Length(in_cont_node->fReferer));
				TURLString_Unlock(in_cont_node->fReferer);
			}else{
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK){
			if(in_cont_node->fPostData && !TPostData_HasFile(in_cont_node->fPostData)){
				ipost = TPostData_Lock(in_cont_node->fPostData);
				err = TSerializeOutput_WriteInt(in_arg->fOutput, ipost->fFlag);
				if(err == SLIM_E_OK)
					err = TSerializeOutput_WriteInt(in_arg->fOutput, ipost->fEncoding);
				if(err == SLIM_E_OK)
					err = TSerializeOutput_WriteInt(in_arg->fOutput, ipost->fDataSize);
				if(err == SLIM_E_OK){
					err = TSerializeOutput_WriteBytes(in_arg->fOutput, slim_vhandle_lock(ipost->fData), ipost->fDataSize);
					slim_vhandle_unlock(ipost->fData);
				}
				TPostData_Unlock(in_cont_node->fPostData);
				
			}else{
				err = TSerializeOutput_WriteInt(in_arg->fOutput, 0);
				if(err == SLIM_E_OK)
					err = TSerializeOutput_WriteInt(in_arg->fOutput, 0);
				if(err == SLIM_E_OK)
					err = TSerializeOutput_WriteInt(in_arg->fOutput, 0);
				if(err == SLIM_E_OK)
					err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
			}
		}

		if(err != SLIM_E_OK){
			TSerializeOutput_CancelWrite(in_arg->fOutput);
			return err;
		}

		TSerializeOutput_EndWrite(in_arg->fOutput);
		in_arg->fCtx->fState = SLIM_BRHISTORY_SRLZCTX_ST_FORM;
	}

	return TBrowserHistory_SerializeFormData(self, in_cont_node->fFormData, in_arg);
}

static slim_bool
TBrowserHistory_SerializePaneNode(TBrowserHistory *self, struct TBRHistoryPixIndex *in_parent_stack, slim_int in_depth, slim_pix in_pix, THistoryNodePane *in_pane_node, struct TBRHistorySerializeArg *in_arg)
{
	slim_int err;
	THistoryNodeContent *cont_node;

	if(in_arg->fCtx->fCurPaneNode != slim_pix_nil &&
	   in_arg->fCtx->fCurPaneNode != in_pix){
		return slim_true;
	}

	if(in_arg->fCtx->fState == SLIM_BRHISTORY_SRLZCTX_ST_PANE){
		in_arg->fCtx->fCurPaneNode = in_pix;

		/* serialize pane node members */
		TSerializeOutput_StartWrite(in_arg->fOutput);
		if(in_depth >= 0){
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_parent_stack[in_depth].fIndex);
		}else{
			err = TSerializeOutput_WriteInt(in_arg->fOutput, -1);
		}
		if(err == SLIM_E_OK){
			if(in_pane_node->fNameStr){
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, TFixedString_Lock(in_pane_node->fNameStr), TFixedString_Length(in_pane_node->fNameStr));
				TFixedString_Unlock(in_pane_node->fNameStr);
			}else{
				err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_pane_node->fMarginWidth);
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_pane_node->fMarginHeight);
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_pane_node->fScrolling);
		if(err == SLIM_E_OK){
#ifdef SLIM_CONFIG_USE_TINYHTML
			err = TSerializeOutput_WriteInt(in_arg->fOutput, in_pane_node->fBrowsingMode); /* Ugh!: value of enum */
#else
			err = TSerializeOutput_WriteInt(in_arg->fOutput, 0); /* dummy */
#endif
		}
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteBool(in_arg->fOutput, (in_pane_node->fContent != slim_pix_nil));
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if(err == SLIM_E_OK){
			/* TODO: serialize object type of any data */
			if (in_pane_node->fSessionHistoryInfo) {
				err = TSerializeOutput_WriteBool(in_arg->fOutput, slim_true);
				if(err == SLIM_E_OK) {
					if(in_pane_node->fSessionHistoryInfo->fAnyDataSS){
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, TString_Lock(in_pane_node->fSessionHistoryInfo->fAnyDataSS), TString_Length(in_pane_node->fSessionHistoryInfo->fAnyDataSS));
						TString_Unlock(in_pane_node->fSessionHistoryInfo->fAnyDataSS);
					}else{
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
					}
				}
				if(err == SLIM_E_OK) {
					err = TSerializeOutput_WriteInt(in_arg->fOutput, in_pane_node->fSessionHistoryInfo->fAnyDataType);
				} else {
					err = TSerializeOutput_WriteInt(in_arg->fOutput, -1);
				}
				if(err == SLIM_E_OK){
					if(in_pane_node->fSessionHistoryInfo->fPushTitle){
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, TString_Lock(in_pane_node->fSessionHistoryInfo->fPushTitle), TString_Length(in_pane_node->fSessionHistoryInfo->fPushTitle));
						TString_Unlock(in_pane_node->fSessionHistoryInfo->fPushTitle);
					}else{
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
					}
				}
				if(err == SLIM_E_OK){
					if(in_pane_node->fSessionHistoryInfo->fPushURL){
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, TURLString_Lock(in_pane_node->fSessionHistoryInfo->fPushURL), TURLString_Length(in_pane_node->fSessionHistoryInfo->fPushURL));
						TURLString_Unlock(in_pane_node->fSessionHistoryInfo->fPushURL);
					}else{
						err = TSerializeOutput_WriteBytes(in_arg->fOutput, SLIM_T(""), 0);
					}
				}
			}else{
				err = TSerializeOutput_WriteBool(in_arg->fOutput, slim_false);
			}
		}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
		if(err != SLIM_E_OK){
			TSerializeOutput_CancelWrite(in_arg->fOutput);
			in_arg->fError = err;
			return slim_false;
		}
		TSerializeOutput_EndWrite(in_arg->fOutput);
		in_arg->fCtx->fState = SLIM_BRHISTORY_SRLZCTX_ST_CONT;
	}
	if(in_pane_node->fContent){
		cont_node = TBrowserHistory_LockItem(self, in_pane_node->fContent);
		err = TBrowserHistory_SerializeContentNode(self, cont_node, in_arg);
		TBrowserHistory_UnlockItem(self, in_pane_node->fContent);
		in_arg->fError = err;
		if(err != SLIM_E_OK)
			return slim_false;
	}
	in_arg->fCtx->fState = SLIM_BRHISTORY_SRLZCTX_ST_PANE;
	in_arg->fCtx->fCurPaneNode = slim_pix_nil;
	return slim_true;
}

static slim_int
BrowserHistory_Serialize(TSerializable *in_self, slim_opaque in_unit, TSerializeOutput *in_output)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistorySrlzCtx *ctx = (TBRHistorySrlzCtx *)in_unit;
	slim_int err;
	slim_pix pix;
	THistoryEntry *entry;
	slim_int entry_i, pane_i;
	struct TBRHistorySerializeArg arg;

	SLIM_ASSERT(ctx->fCurEntry != slim_pix_nil);

	err = SLIM_E_OK;
	if(ctx->fState == SLIM_BRHISTORY_SRLZCTX_ST_ENTRY){
		/* serialize entry member */
		entry = TBrowserHistory_LockItem(self, ctx->fCurEntry);
		TSerializeOutput_StartWrite(in_output);
		if(entry->fDiffPaneNode){
			slim_bool found;
			SLIM_ASSERT(entry->fPrev != slim_pix_nil);
			entry_i = TBrowserHistory_CompareEntry(self, self->fHeadEntry, ctx->fCurEntry);
			found = TBrowserHistory_IndexOfDiffPaneNode(self, entry, &entry_i, &pane_i);
			SLIM_ASSERT(found);
		}else{
			entry_i = pane_i = -1;
		}
		err = TSerializeOutput_WriteInt(in_output, entry_i);
		if(err == SLIM_E_OK)
			err = TSerializeOutput_WriteInt(in_output, pane_i);
		if(err == SLIM_E_OK){
			if(entry->fURL){
				err = TSerializeOutput_WriteBytes(in_output, TURLString_Lock(entry->fURL), TURLString_Length(entry->fURL));
				TURLString_Unlock(entry->fURL);
			}else{
				err = TSerializeOutput_WriteBytes(in_output, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK){
			if(entry->fFragment){
				err = TSerializeOutput_WriteBytes(in_output, TFixedString_Lock(entry->fFragment), TFixedString_Length(entry->fFragment));
				TFixedString_Unlock(entry->fFragment);
			}else{
				err = TSerializeOutput_WriteBytes(in_output, SLIM_T(""), 0);
			}
		}
		if(err == SLIM_E_OK){
			if(entry->fTitle){
				err = TSerializeOutput_WriteSS(in_output, TString_Lock(entry->fTitle), TString_Length(entry->fTitle), entry->fCharSet);
				TString_Unlock(entry->fTitle);
			}else{
				err = TSerializeOutput_WriteSS(in_output, SLIM_T(""), 0, SLIM_CHARSET_US_ASCII);
			}
		}
		TBrowserHistory_UnlockItem(self, ctx->fCurEntry);
		switch(err){
		case SLIM_E_OK:
			ctx->fState = SLIM_BRHISTORY_SRLZCTX_ST_PANE;
			TSerializeOutput_EndWrite(in_output);
			break;
		default:
			if(err != SLIM_E_NOMEM)
				err = SLIM_E_GENERIC;
			/* fall through */
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
			TSerializeOutput_CancelWrite(in_output);
			break;
		}
		if(err != SLIM_E_OK)
			return err;
	}

	/* pane nodes */
	SLIM_ASSERT(ctx->fState != SLIM_BRHISTORY_SRLZCTX_ST_ENTRY);
	entry = TBrowserHistory_LocateItem(self, ctx->fCurEntry);
	pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, ctx->fCurEntry);

	arg.fOutput = in_output;
	arg.fCtx = ctx;
	arg.fError = SLIM_E_OK;
	if(TBrowserHistory_ForeachPaneNode(self, pix, SLIM_BRHISTORY_FOREACH_SERIALIZE, (slim_opaque)&arg)){
		err = arg.fError;
	}else{
		ctx->fState = SLIM_BRHISTORY_SRLZCTX_ST_ENTRY;
		SLIM_ASSERT(ctx->fCurPaneNode == slim_pix_nil);
		SLIM_ASSERT(ctx->fCurFormPix == slim_pix_nil);
		SLIM_ASSERT(ctx->fCurInputPix == slim_pix_nil);
	}
	return err;
}

void
TBrowserHistory_GetSerializable(TBrowserHistory *self, TSerializable *out_serializable)
{
	out_serializable->fImplement = (slim_opaque)self;
	out_serializable->fVersionInfo = BrowserHistory_VersionInfo;
	out_serializable->fNextUnit = BrowserHistory_NextSerializableUnit;
	out_serializable->fCancelUnit = BrowserHistory_CancelSerializableUnit;
	out_serializable->fSerialize = BrowserHistory_Serialize;
}

/*
 * Deserializable
 */
enum {
	SLIM_BRHISTORY_DSRLZCTX_ST_VERSION,
	SLIM_BRHISTORY_DSRLZCTX_ST_ENTRY,
	SLIM_BRHISTORY_DSRLZCTX_ST_PANE,
	SLIM_BRHISTORY_DSRLZCTX_ST_CONT,
	SLIM_BRHISTORY_DSRLZCTX_ST_FORM,
	SLIM_BRHISTORY_DSRLZCTX_ST_INPUT,
	SLIM_BRHISTORY_DSRLZCTX_ST_OPTION,
	SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE,
	SLIM_BRHISTORY_DSRLZCTX_STATEs
};

struct TBRHistoryDsrlzCtx_ {
	slim_int fState;
	slim_pix fCurEntry;
	slim_pix fCurPaneNode;
	slim_pix fCurFormPix;
	slim_int fNumOfForms;
	slim_pix fPendingInputPix;
	slim_int fNumOfInputs;
	slim_pix fPendingOptionPix;
	slim_int fNumOfOptions;
	TSerializeVersionInfo fVersion;
};

static TBRHistoryDsrlzCtx *
BRHistoryDsrlzCtx_New(void)
{
	TBRHistoryDsrlzCtx *self;
	self = slim_memory_zeroalloc(sizeof(*self));
	if(!self)
		return slim_nil;
	self->fState = SLIM_BRHISTORY_DSRLZCTX_ST_VERSION;
	return self;
}

#define TBRHistoryDsrlzCtx_Delete(self) (slim_memory_free((self)))

static slim_int
BrowserHistory_NewDeserializableUnit(TDeserializable *in_self, slim_opaque *inout_unit)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistoryDsrlzCtx *ctx = (TBRHistoryDsrlzCtx *)*inout_unit;
	THistoryEntry *prev_entry;
	slim_pix pix, prev;

	if(!ctx){
		/* first */
		if(self->fFlag & SLIM_BRHISTORY_SERIALIZATION_MASK){
			/* unable to deserialize */
			return SLIM_E_GENERIC;
		}
		ctx = BRHistoryDsrlzCtx_New();
		if(!ctx)
			return SLIM_E_NOMEM;
		*inout_unit = (slim_opaque)ctx;
		self->fFlag |= SLIM_BRHISTORY_DESERIALIZING;
	}

	prev = ctx->fCurEntry;
	pix = TBrowserHistory_NewHistoryEntry(self, prev, slim_pix_nil);
	ctx->fCurEntry = pix;
	if(!pix)
		return SLIM_E_NOMEM;

	if(prev){
		prev_entry = TBrowserHistory_LocateItem(self, prev);
		prev_entry->fNext = pix;
		TBrowserHistory_UnlocateItem(self, prev);
	}
	self->fLength++;

	if(self->fCurrentEntry == slim_pix_nil){
		SLIM_ASSERT(prev == slim_pix_nil);
		self->fCurrentEntry = pix;
		self->fHeadEntry = pix;
	}
	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_PrepareNextPaneNode(TBrowserHistory *self, TDeserializeInput *in_input, slim_pix *out_pix, slim_int *out_parent_index)
{
	slim_int err;
	THistoryNodePane *pane_node;

	TDeserializeInput_StartRead(in_input);
	err = TDeserializeInput_ReadInt(in_input, out_parent_index);
	if(err != SLIM_E_OK){
		TDeserializeInput_CancelRead(in_input);
		return err;
	}
	TDeserializeInput_EndRead(in_input);

	*out_pix = TBrowserHistory_NewItem(self, sizeof(THistoryNodePane));
	if(!*out_pix)
		return SLIM_E_NOMEM;

	pane_node = TBrowserHistory_LockItem(self, *out_pix);
	THistoryNodePane_Init(pane_node);
	THistoryNodeBase_SetHistory(pane_node->fBase);
	TBrowserHistory_UnlockItem(self, *out_pix);
	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_DeserializeEntry(TBrowserHistory *self, TDeserializeInput *in_input, THistoryEntry *inout_entry)
{
	slim_int err;
	slim_int entry_i, pane_i, charset;
	slim_split_ss url_ss, fragment_ss, title_ss;

	SLIM_INT_UNINITIALIZE(pane_i);
	SLIM_INT_UNINITIALIZE(charset);
	SLIM_SPLIT_SS_UNINITIALIZE(url_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(fragment_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(title_ss);

	TDeserializeInput_StartRead(in_input);
	err = TDeserializeInput_ReadInt(in_input, &entry_i);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_input, &pane_i);
	if(err == SLIM_E_OK){
		if(entry_i >= 0 && pane_i >= 0){
			struct TBRHistoryPixIndex arg;
			slim_int i;
			slim_pix prev, pix, pane_pix = slim_pix_nil;
			THistoryEntry *tmp;

			/* resolve diff pane node */
			pix = inout_entry->fPrev;
			i = self->fLength - 2;
			SLIM_ASSERT(entry_i <= i);
			for(; i >= entry_i && pix; i--){
				tmp = TBrowserHistory_LocateItem(self, pix);
				pane_pix = tmp->fPaneNode;
				prev = tmp->fPrev;
				TBrowserHistory_UnlocateItem(self, pix);
				pix = prev;
			}
		
			arg.fPix = slim_pix_nil;
			arg.fIndex = pane_i;
			if(!TBrowserHistory_ForeachPaneNode(self, pane_pix, SLIM_BRHISTORY_FOREACH_INDEX, (slim_opaque)&arg)){
				err = SLIM_E_GENERIC;
			}else{
				inout_entry->fDiffPaneNode = arg.fPix;
			}
		}else{
			inout_entry->fDiffPaneNode = slim_pix_nil;
		}
	}
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_input, &url_ss.s, &url_ss.len);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_input, &fragment_ss.s, &fragment_ss.len);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadSS(in_input, &title_ss.s, &title_ss.len, &charset);

	if(err != SLIM_E_OK){
		TDeserializeInput_CancelRead(in_input);
		return err;
	}
	TDeserializeInput_EndRead(in_input);

	if(url_ss.len > 0){
		inout_entry->fURL = URLString_NewSS(url_ss.s, url_ss.len);
		if(!inout_entry->fURL){
			return SLIM_E_NOMEM;
		}
		inout_entry->fURLCharSet = SLIM_CHARSET_US_ASCII;	/* Ugh!: */
	}else{
		inout_entry->fURL = slim_nil;
		inout_entry->fURLCharSet = SLIM_CHARSET_UNKNOWN;
	}

	if(fragment_ss.len > 0){
		inout_entry->fFragment = FixedString_NewSS(fragment_ss.s, fragment_ss.len);
		if(!inout_entry->fFragment){
			return SLIM_E_NOMEM;
		}
		inout_entry->fFragmentCharSet = SLIM_CHARSET_US_ASCII;	/* Ugh!: */
	}else{
		inout_entry->fFragment = slim_nil;
		inout_entry->fFragmentCharSet = SLIM_CHARSET_UNKNOWN;
	}

	if(title_ss.len > 0){
		inout_entry->fTitle = String_NewArchCharsetSS(title_ss.s, title_ss.len, charset, &inout_entry->fCharSet);
		if(!inout_entry->fTitle){
			return SLIM_E_NOMEM;
		}
	}else{
		inout_entry->fTitle = slim_nil;
	}

	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_DeserializeContentNode(TBrowserHistory *self, THistoryNodeContent *inout_cont_node, struct TBRHistoryDeserializeArg *in_arg)
{
	slim_int err, post_flag, post_enc, post_size;
	slim_split_ss url_ss, fragment_ss, ref_ss, post_data_ss;
	iTPostData *ipost;
	slim_byte *tmp_p = slim_nil;

	SLIM_INT_UNINITIALIZE(post_flag);
	SLIM_INT_UNINITIALIZE(post_enc);
	SLIM_INT_UNINITIALIZE(post_size);
	SLIM_SPLIT_SS_UNINITIALIZE(url_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(fragment_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(ref_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(post_data_ss);

	TDeserializeInput_StartRead(in_arg->fInput);
	err = TDeserializeInput_ReadInt(in_arg->fInput, &inout_cont_node->fMethod);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &inout_cont_node->fByFlag);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &inout_cont_node->fFocusedTargetIndex);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &inout_cont_node->fDisplayTop);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &inout_cont_node->fDisplayLeft);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_arg->fInput, &url_ss.s, &url_ss.len);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_arg->fInput, &fragment_ss.s, &fragment_ss.len);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_arg->fInput, &ref_ss.s, &ref_ss.len);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &post_flag);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &post_enc);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadInt(in_arg->fInput, &post_size);
	if(err == SLIM_E_OK)
		err = TDeserializeInput_ReadBytes(in_arg->fInput, &post_data_ss.s, &post_data_ss.len);

	if(err != SLIM_E_OK){
		TDeserializeInput_CancelRead(in_arg->fInput);
		return err;
	}
	TDeserializeInput_EndRead(in_arg->fInput);

	if(url_ss.len > 0){
		inout_cont_node->fURL = URLString_NewSS(url_ss.s, url_ss.len);
		if(!inout_cont_node->fURL){
			return SLIM_E_NOMEM;
		}
		inout_cont_node->fURLCharSet = SLIM_CHARSET_US_ASCII;	/* Ugh!: */
	}else{
		inout_cont_node->fURL = slim_nil;
		inout_cont_node->fURLCharSet = SLIM_CHARSET_UNKNOWN;	/* Ugh!: */
	}

	if(fragment_ss.len > 0){
		inout_cont_node->fFragment = FixedString_NewSS(fragment_ss.s, fragment_ss.len);
		if(!inout_cont_node->fFragment){
			return SLIM_E_NOMEM;
		}
		inout_cont_node->fFragmentCharSet = SLIM_CHARSET_US_ASCII;	/* Ugh!: */
	}else{
		inout_cont_node->fFragment = slim_nil;
		inout_cont_node->fFragmentCharSet = SLIM_CHARSET_UNKNOWN;	/* Ugh!: */
	}

	if(ref_ss.len > 0){
		inout_cont_node->fReferer = URLString_NewSS(ref_ss.s, ref_ss.len);
		if(!inout_cont_node->fReferer){
			return SLIM_E_NOMEM;
		}
	}else{
		inout_cont_node->fReferer = slim_nil;
	}

	if(post_flag > 0){
		inout_cont_node->fPostData = (TPostData)slim_handle_alloc(sizeof(iTPostData));
		if (inout_cont_node->fPostData) {
			ipost = TPostData_Lock(inout_cont_node->fPostData);
			ipost->fFlag = post_flag;
			ipost->fEncoding = post_enc;
			ipost->fDataSize = post_size;
			ipost->fRefCount = 1;
			ipost->fFetchSpecialFileProc = slim_nil;
			ipost->fDeleteSpecialFileProc = slim_nil;

			ipost->fData = slim_vhandle_alloc(post_size);
			tmp_p = (slim_byte *)ipost->fData;
			if (ipost->fData) {
				SLIM_ASSERT(post_size == post_data_ss.len);
				slim_memcpy(slim_vhandle_locate(ipost->fData), post_data_ss.s, post_data_ss.len);
				slim_vhandle_unlocate(ipost->fData);
			}
			TPostData_Unlock(inout_cont_node->fPostData);
		}
		if(!inout_cont_node->fPostData || !tmp_p){
			return SLIM_E_NOMEM;
		}
	}else{
		inout_cont_node->fPostData = slim_nil;
	}
	return SLIM_E_OK;
}

static slim_int
TBrowserHistory_DeserializeFormData(TBrowserHistory *self, THistoryNodeContent *inout_cont_node , struct TBRHistoryDeserializeArg *in_arg)
{
	slim_int err, input_len, charset;
	slim_pix prev_f, cur_i, prev_i, cur_o, prev_o;
	THistoryFormValue *form;
	THistoryInputValue *input;
	THistoryOptionValue *opt;
	slim_split_ss ss;

	if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_FORM &&
	   in_arg->fCtx->fNumOfForms < 0){
		slim_int form_len;
		TDeserializeInput_StartRead(in_arg->fInput);
		err = TDeserializeInput_ReadInt(in_arg->fInput, &form_len);
		if(err != SLIM_E_OK){
			TDeserializeInput_CancelRead(in_arg->fInput);
			return err;
		}
		TDeserializeInput_EndRead(in_arg->fInput);
		in_arg->fCtx->fNumOfForms = form_len;

		if(form_len == 0){
			inout_cont_node->fFormData = slim_pix_nil;
			return SLIM_E_OK;
		}
		in_arg->fCtx->fCurFormPix = slim_pix_nil;
	}

	err = SLIM_E_OK;
	while(in_arg->fCtx->fNumOfForms > 0){
		if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_FORM){
			prev_f = in_arg->fCtx->fCurFormPix;
			in_arg->fCtx->fCurFormPix = TBrowserHistory_NewItem(self, sizeof(*form));
			if(!in_arg->fCtx->fCurFormPix)
				return SLIM_E_NOMEM;
			form = TBrowserHistory_LocateItem(self, in_arg->fCtx->fCurFormPix);
			form->fInput = slim_pix_nil;
			form->fNext = slim_pix_nil;
			TBrowserHistory_UnlocateItem(self, in_arg->fCtx->fCurFormPix);
			if(prev_f){
				form = TBrowserHistory_LocateItem(self, prev_f);
				form->fNext = in_arg->fCtx->fCurFormPix;
				TBrowserHistory_UnlocateItem(self, prev_f);
			}else{
				inout_cont_node->fFormData = in_arg->fCtx->fCurFormPix;
			}
			in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_INPUT;
			in_arg->fCtx->fNumOfInputs = -1;
		}

		if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_INPUT &&
		   in_arg->fCtx->fNumOfInputs < 0){
			TDeserializeInput_StartRead(in_arg->fInput);
			err = TDeserializeInput_ReadInt(in_arg->fInput, &input_len);
			if(err != SLIM_E_OK){
				TDeserializeInput_CancelRead(in_arg->fInput);
				return err;
			}
			TDeserializeInput_EndRead(in_arg->fInput);
			in_arg->fCtx->fNumOfInputs = input_len;
			in_arg->fCtx->fPendingInputPix = slim_pix_nil;
		}
		cur_i = slim_pix_nil;
		while(in_arg->fCtx->fNumOfInputs > 0){
			if(in_arg->fCtx->fPendingInputPix){
				cur_i = in_arg->fCtx->fPendingInputPix;
				in_arg->fCtx->fPendingInputPix = slim_pix_nil;
			}else{
				prev_i = cur_i;
				cur_i = TBrowserHistory_NewItem(self, sizeof(*input));
				if(!cur_i)
					return SLIM_E_NOMEM;
				input = TBrowserHistory_LocateItem(self, cur_i);
				THistoryInputValue_Tidy(self, input, slim_true, SLIM_PAGEINPUT_HIDDEN /* Ugh!: */, slim_false);
				TBrowserHistory_UnlocateItem(self, cur_i);
				if(prev_i){
					input = TBrowserHistory_LocateItem(self, prev_i);
					input->fNext = cur_i;
					TBrowserHistory_UnlocateItem(self, prev_i);
				}else{
					form = TBrowserHistory_LocateItem(self, in_arg->fCtx->fCurFormPix);
					form->fInput = cur_i;
					TBrowserHistory_UnlocateItem(self, in_arg->fCtx->fCurFormPix);
				}
			}
			if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_INPUT){
				slim_int input_type;
				TDeserializeInput_StartRead(in_arg->fInput);
				input = TBrowserHistory_LockItem(self, cur_i);
				err = TDeserializeInput_ReadInt(in_arg->fInput, &input_type);
				if(err == SLIM_E_OK){
					input->fInputType = input_type;
					switch(input->fInputType){
					case SLIM_PAGEINPUT_TEXT:
					case SLIM_PAGEINPUT_PASSWORD:
					case SLIM_PAGEINPUT_FILE:
					case SLIM_PAGEINPUT_TEXTAREA:
					case SLIM_PAGEINPUT_NUMBER:
					case SLIM_PAGEINPUT_DATETIME:
					case SLIM_PAGEINPUT_DATE:
					case SLIM_PAGEINPUT_MONTH:
					case SLIM_PAGEINPUT_WEEK:
					case SLIM_PAGEINPUT_TIME:
					case SLIM_PAGEINPUT_DATETIME_LOCAL:
						err = TDeserializeInput_ReadSS(in_arg->fInput, &ss.s, &ss.len, &charset);
						if(err != SLIM_E_OK)
							break;
						if (input->fInputType == SLIM_PAGEINPUT_PASSWORD)
							input->u.fText.fText = String_NewSS(slim_nil, 0);
						else
							input->u.fText.fText = String_NewArchCharsetSS(ss.s, ss.len, charset, &input->u.fText.fCharset);
						if(!input->u.fText.fText){
							err = SLIM_E_NOMEM;
						}
						/* DO NOT CancelRead after here. It may cause memory leaks. */
						break;
					case SLIM_PAGEINPUT_SUBMIT:
					case SLIM_PAGEINPUT_RESET:
					case SLIM_PAGEINPUT_HIDDEN:
					case SLIM_PAGEINPUT_IMAGE:
					case SLIM_PAGEINPUT_BUTTON:
					case SLIM_PAGEINPUT_DATALIST:
						/* do nothing */
						break;
					case SLIM_PAGEINPUT_CHECKBOX:
					case SLIM_PAGEINPUT_RADIO:
						err = TDeserializeInput_ReadBool(in_arg->fInput, &input->u.fChecked);
						break;
					case SLIM_PAGEINPUT_SELECT:
						in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_OPTION;
						input->u.fOption = slim_pix_nil;
						in_arg->fCtx->fNumOfOptions = -1;
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
					}
				}
				TBrowserHistory_UnlockItem(self, cur_i);
				if(err != SLIM_E_OK){
					TDeserializeInput_CancelRead(in_arg->fInput);
					in_arg->fCtx->fPendingInputPix = cur_i;
					return err;
				}
				TDeserializeInput_EndRead(in_arg->fInput);
			}

			if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_OPTION){
				if(in_arg->fCtx->fNumOfOptions < 0){
					slim_int opt_len;
					TDeserializeInput_StartRead(in_arg->fInput);
					err = TDeserializeInput_ReadInt(in_arg->fInput, &opt_len);
					if(err != SLIM_E_OK){
						TDeserializeInput_CancelRead(in_arg->fInput);
						return err;
					}
					TDeserializeInput_EndRead(in_arg->fInput);
					in_arg->fCtx->fNumOfOptions = opt_len;
					in_arg->fCtx->fPendingOptionPix = slim_pix_nil;
				}
				cur_o = slim_pix_nil;
				while(in_arg->fCtx->fNumOfOptions > 0){
					if(in_arg->fCtx->fPendingOptionPix){
						cur_o = in_arg->fCtx->fPendingOptionPix;
						in_arg->fCtx->fPendingOptionPix = slim_pix_nil;
					}else{
						prev_o = cur_o;
						cur_o = TBrowserHistory_NewItem(self, sizeof(*opt));
						if(!cur_o){
							err = SLIM_E_NOMEM;
							break;
						}
						opt = TBrowserHistory_LocateItem(self, cur_o);
						opt->fNext = slim_pix_nil;
						TBrowserHistory_UnlocateItem(self, cur_o);
						if(prev_o){
							opt = TBrowserHistory_LocateItem(self, prev_o);
							opt->fNext = cur_o;
							TBrowserHistory_UnlocateItem(self, prev_o);
						}else{
							input = TBrowserHistory_LocateItem(self, cur_i);
							input->u.fOption = cur_o;
							TBrowserHistory_UnlocateItem(self, cur_i);
						}
					}

					TDeserializeInput_StartRead(in_arg->fInput);
					opt = TBrowserHistory_LockItem(self, cur_o);
					err = TDeserializeInput_ReadBool(in_arg->fInput, &opt->fSelected);
					TBrowserHistory_UnlockItem(self, cur_o);
					if(err != SLIM_E_OK){
						TDeserializeInput_CancelRead(in_arg->fInput);
						in_arg->fCtx->fPendingOptionPix = cur_o;
						return err;
					}
					TDeserializeInput_EndRead(in_arg->fInput);
					in_arg->fCtx->fNumOfOptions--;
				}
				in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_INPUT;
			}
			in_arg->fCtx->fNumOfInputs--;
		}
		in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_FORM;
		in_arg->fCtx->fNumOfForms--;
	}
	return err;
}

static slim_bool
TBrowserHistory_DeserializePaneNode(TBrowserHistory *self, struct TBRHistoryPixIndex *in_parent_stack, slim_int in_depth, struct TBRHistoryPixIndex *in_cur_piix, THistoryNodePane *in_pane_node, struct TBRHistoryDeserializeArg *in_arg)
{
	slim_int pane_i;
	slim_pix next_pane;
	slim_bool has_content, session_history_info;
	THistoryNodeContent *cont_node;
	slim_split_ss ss, title_ss, data_ss, url_ss;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	slim_int type = -1;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */

	session_history_info = has_content = slim_false;
	SLIM_SPLIT_SS_UNINITIALIZE(title_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(data_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(url_ss);

	if(in_arg->fCtx->fCurPaneNode &&
	   in_arg->fCtx->fCurPaneNode != in_cur_piix->fPix){
		/* skip */
		return slim_true;
	}

	if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_PANE){
		in_arg->fCtx->fCurPaneNode = in_cur_piix->fPix;

		TDeserializeInput_StartRead(in_arg->fInput);
		in_arg->fError = TDeserializeInput_ReadBytes(in_arg->fInput, &ss.s, &ss.len);
		if(in_arg->fError == SLIM_E_OK)
			in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &in_pane_node->fMarginWidth);
		if(in_arg->fError == SLIM_E_OK)
			in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &in_pane_node->fMarginHeight);
		if(in_arg->fError == SLIM_E_OK)
			in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &in_pane_node->fScrolling);
		if(in_arg->fError == SLIM_E_OK){
#ifdef SLIM_CONFIG_USE_TINYHTML
			in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &in_pane_node->fBrowsingMode);
#else
			slim_int dummy;
			in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &dummy);
#endif
		}
		if(in_arg->fError == SLIM_E_OK)
			in_arg->fError = TDeserializeInput_ReadBool(in_arg->fInput, &has_content);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		/* TODO: deserialize object type of any data */
		if(in_arg->fError == SLIM_E_OK)
			in_arg->fError = TDeserializeInput_ReadBool(in_arg->fInput, &session_history_info);
		if((in_arg->fError == SLIM_E_OK) && (session_history_info)) {
			in_arg->fError = TDeserializeInput_ReadBytes(in_arg->fInput, &data_ss.s, &data_ss.len);
			if(in_arg->fError == SLIM_E_OK)
				in_arg->fError = TDeserializeInput_ReadInt(in_arg->fInput, &type);
			if(in_arg->fError == SLIM_E_OK)
				in_arg->fError = TDeserializeInput_ReadBytes(in_arg->fInput, &title_ss.s, &title_ss.len);
			if(in_arg->fError == SLIM_E_OK)
				in_arg->fError = TDeserializeInput_ReadBytes(in_arg->fInput, &url_ss.s, &url_ss.len);
		}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
		if(in_arg->fError != SLIM_E_OK){
			TDeserializeInput_CancelRead(in_arg->fInput);
			return slim_false;
		}
		TDeserializeInput_EndRead(in_arg->fInput);
		if(ss.len > 0){
			in_pane_node->fNameStr = FixedString_NewSS(ss.s, ss.len);
			if(!in_pane_node->fNameStr){
				in_arg->fError = SLIM_E_NOMEM;
				return slim_false;
			}
		}else{
			in_pane_node->fNameStr = slim_nil;
		}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if (session_history_info) {
			TPaneSessionHistory *session_history;
			TString anydata, title;
			TURLString push_url;

			push_url = slim_nil;
			anydata = title = slim_nil;
			session_history = TPaneSessionHistory_New();
			if (session_history != slim_nil) {
				if((in_arg->fError == SLIM_E_OK) && (data_ss.len > 0)) {
					anydata = String_NewSSX(data_ss.s, data_ss.len, slim_false);
					if(anydata == slim_nil) {
						in_arg->fError = SLIM_E_NOMEM;
					}
				}
				if((in_arg->fError == SLIM_E_OK) && (title_ss.len > 0)) {
					title = String_NewSSX(title_ss.s, title_ss.len, slim_false);
					if(title == slim_nil) {
						in_arg->fError = SLIM_E_NOMEM;
					}
				}
				if((in_arg->fError == SLIM_E_OK) && (url_ss.len > 0)) {
					push_url = URLString_NewSS(url_ss.s, url_ss.len);
					if(push_url == slim_nil) {
						in_arg->fError = SLIM_E_NOMEM;
					}
				}
				if (in_arg->fError != SLIM_E_OK) {
					if (title != slim_nil) {
						TString_Delete(title);
					}
					if (push_url != slim_nil) {
						TURLString_Delete(push_url);
					}
					if (anydata != slim_nil) {
						TString_Delete(anydata);
					}
					in_pane_node->fSessionHistoryInfo = slim_nil;
					return slim_false;
				}

				session_history->fAnyDataSS = anydata;
				session_history->fAnyDataType = type;
				session_history->fPushTitle = title;
				session_history->fPushURL = push_url;

				in_pane_node->fSessionHistoryInfo = session_history;
			} else {
				in_arg->fError = SLIM_E_NOMEM;
				return slim_false;
			}
		}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_LOOM
		if (in_pane_node->fNameStrUTF16) {
			/* UTF-16 string cannot deserialize */
			TSharedStringUTF16_Delete(in_pane_node->fNameStrUTF16);
			in_pane_node->fNameStrUTF16 = slim_nil;
		}
#endif

		if(has_content)
			in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_CONT;
		else
			in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE;
	}

	if(in_arg->fCtx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_CONT){
		if(!in_pane_node->fContent){
			in_pane_node->fContent = TBrowserHistory_NewItem(self, sizeof(THistoryNodeContent));
			if(!in_pane_node->fContent){
				in_arg->fError = SLIM_E_NOMEM;
				return slim_false;
			}
			cont_node = TBrowserHistory_LockItem(self, in_pane_node->fContent);
			THistoryNodeContent_Tidy(cont_node, slim_true);
			THistoryNodeBase_InvalidatePW(cont_node->fBase);
			TBrowserHistory_UnlockItem(self, in_pane_node->fContent);
		}
		cont_node = TBrowserHistory_LockItem(self, in_pane_node->fContent);
		in_arg->fError = TBrowserHistory_DeserializeContentNode(self, cont_node, in_arg);
		TBrowserHistory_UnlockItem(self, in_pane_node->fContent);
		if(in_arg->fError != SLIM_E_OK)
			return slim_false;
		in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_FORM;
		in_arg->fCtx->fNumOfForms = -1;
	}

	if(in_arg->fCtx->fState != SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE){
		cont_node = TBrowserHistory_LockItem(self, in_pane_node->fContent);
		in_arg->fError = TBrowserHistory_DeserializeFormData(self, cont_node, in_arg);
		TBrowserHistory_UnlockItem(self, in_pane_node->fContent);
		if(in_arg->fError != SLIM_E_OK)
			return slim_false;
		in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE;
	}

	/* prepare next pane node if exists */
	in_arg->fError = TBrowserHistory_PrepareNextPaneNode(self, in_arg->fInput, &next_pane, &pane_i);
	if(in_arg->fError != SLIM_E_OK){
		if(in_arg->fError == SLIM_E_EOF){
			/* no more pane nodes */
			in_arg->fCtx->fCurPaneNode = slim_pix_nil;
			in_arg->fError = SLIM_E_OK;
			return slim_true;
		}
		return slim_false;
	}

	in_arg->fCtx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_PANE;
	in_arg->fCtx->fCurPaneNode = slim_pix_nil;

	SLIM_ASSERT(pane_i >= 0);
		
	if(pane_i == in_cur_piix->fIndex){
		/* next pane is a first child of current pane */
		in_pane_node->fFirstChild = next_pane;
	}else{
		slim_int i;
		THistoryNodePane *tmp;
		slim_pix cur, next;

		cur = slim_pix_nil;
		SLIM_ASSERT(pane_i < in_cur_piix->fIndex && in_depth >= 0);
		for(i = in_depth; i >= 0; i--){
			if(in_parent_stack[i].fIndex == pane_i){
				cur = in_parent_stack[i].fPix;
				break;
			}
		}
		if(!cur){
			in_arg->fError = SLIM_E_GENERIC;
			TBrowserHistory_RemovePaneNode(self, next_pane);
			return slim_false;
		}
		tmp = TBrowserHistory_LocateItem(self, cur);
		next = tmp->fFirstChild;
		SLIM_ASSERT(next != slim_pix_nil);
		TBrowserHistory_UnlocateItem(self, cur);
		cur = next;
		while(cur){
			tmp = TBrowserHistory_LocateItem(self, cur);
			next = tmp->fNextSibling;
			if(tmp->fNextSibling == slim_pix_nil){
				/* chain child last */
				tmp->fNextSibling = next_pane;
			}
			TBrowserHistory_UnlocateItem(self, cur);
			cur = next;
		}
	}
	return slim_true;
}

static slim_int
BrowserHistory_Deserialize(TDeserializable *in_self, slim_opaque in_unit, TDeserializeInput *in_input)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistoryDsrlzCtx *ctx = (TBRHistoryDsrlzCtx *)in_unit;
	slim_int err;
	slim_pix pane_pix;
	THistoryEntry *entry;
	struct TBRHistoryDeserializeArg arg;

	if(ctx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_VERSION){
		TDeserializeInput_VersionInfo(in_input, &ctx->fVersion);
		if(slim_strcmp(SLIM_BRHISTORY_SRLZVER_MODULE, ctx->fVersion.fBase.fModule) != 0
			 || ctx->fVersion.fBase.fMajor != SLIM_BRHISTORY_SRLZVER_MAJOR)
			return SLIM_E_GENERIC;
		ctx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_ENTRY;
	}

	if(ctx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_ENTRY){
		entry = TBrowserHistory_LockItem(self, ctx->fCurEntry);
		err = TBrowserHistory_DeserializeEntry(self, in_input, entry);
		TBrowserHistory_UnlockItem(self, ctx->fCurEntry);
		if(err != SLIM_E_OK)
			return err;
		ctx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE;
	}

	if(ctx->fState == SLIM_BRHISTORY_DSRLZCTX_ST_NEXTPANE &&
	   ctx->fCurPaneNode == slim_pix_nil){
		slim_int pane_i;
		entry = TBrowserHistory_LockItem(self, ctx->fCurEntry);
		err = TBrowserHistory_PrepareNextPaneNode(self, in_input, &entry->fPaneNode, &pane_i);
		TBrowserHistory_UnlockItem(self, ctx->fCurEntry);

		if(err != SLIM_E_OK)
			return err;
		SLIM_ASSERT(pane_i < 0); /* must be root pane */
		ctx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_PANE;
	}

	entry = TBrowserHistory_LocateItem(self, ctx->fCurEntry);
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(self, ctx->fCurEntry);
	
	arg.fInput = in_input;
	arg.fCtx = ctx;
	arg.fError = SLIM_E_OK;
	TBrowserHistory_ForeachPaneNode(self, pane_pix, SLIM_BRHISTORY_FOREACH_DESERIALIZE, (slim_opaque)&arg);
	err = arg.fError;
	if(err == SLIM_E_OK){
		ctx->fState = SLIM_BRHISTORY_DSRLZCTX_ST_ENTRY;
	}
	return err;
}

static void 
BrowserHistory_EndCancel(TDeserializable *in_self, slim_opaque in_unit, slim_int in_which)
{
	TBrowserHistory *self = (TBrowserHistory *)in_self->fImplement;
	TBRHistoryDsrlzCtx *ctx = (TBRHistoryDsrlzCtx *)in_unit;
	slim_pix pane_pix, prev;
	THistoryEntry *entry;
	THistoryNodePane *pane_node;

	if(in_which == SLIM_DSRLZINPUT_MODE_END){
		ctx->fCurEntry = slim_pix_nil;
	}
	if(ctx->fCurEntry){
		entry = TBrowserHistory_LocateItem(self, ctx->fCurEntry);
		prev = entry->fPrev;
		TBrowserHistory_UnlocateItem(self, ctx->fCurEntry);
		if(prev){
			entry = TBrowserHistory_LocateItem(self, prev);
			entry->fNext = slim_pix_nil;
			TBrowserHistory_UnlocateItem(self, prev);
		}else{
			SLIM_ASSERT(self->fCurrentEntry == ctx->fCurEntry);
			self->fHeadEntry = self->fCurrentEntry = slim_pix_nil;
		}
		TBrowserHistory_RemoveEntry(self, ctx->fCurEntry);
		self->fLength--;
	}
	TBRHistoryDsrlzCtx_Delete(ctx);

	self->fFlag &= ~SLIM_BRHISTORY_DESERIALIZING;

	if(!self->fCurrentEntry)
		return;
	entry = TBrowserHistory_LocateItem(self, self->fCurrentEntry);
	pane_pix = entry->fPaneNode;
	pane_node = TBrowserHistory_LocateItem(self, entry->fPaneNode);
	pane_node->fPane = self->fBrowserWindow->fRootPane;
	TBrowserHistory_UnlocateItem(self, entry->fPaneNode);
	TBrowserHistory_UnlocateItem(self, self->fCurrentEntry);
	TBrowserHistory_DoRequest(self, pane_pix, SLIM_FLAG_NONE, slim_false, slim_nil, slim_nil);
}

void
TBrowserHistory_GetDeserializable(TBrowserHistory *self, TDeserializable *out_deserializable)
{
	out_deserializable->fImplement = (slim_opaque)self;
	out_deserializable->fNewUnit = BrowserHistory_NewDeserializableUnit;
	out_deserializable->fDeserialize = BrowserHistory_Deserialize;
	out_deserializable->fEndCancel = BrowserHistory_EndCancel;
}
