/*
	slim_editor_event.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* variable */

/* order in this array *MUST* match order in enumerations of SLIM_PAGEEVENT_TYPEID_xxx */
/* e.g. SLIM_PAGEEVENT_TYPEID_FOCUSIN with enum value 0 is the first entry */
SLIM_ROM TPageEventType cSlim_PageEventType[SLIM_PAGEEVENT_TYPES] = {
	{ SLIM_PAGEEVENT_TYPEID_FOCUSIN, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_FOCUSOUT, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_ACTIVATE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_CLICK, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_DBLCLICK, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEDOWN, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEUP, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEOVER, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEMOVE, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEOUT,  SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL,  SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_CONTEXTMENU, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_LOAD, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_UNLOAD, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ABORT, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_ERROR, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_SELECT, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
#ifdef SLIM_CONFIG_ONCHANGE_IECOMPATIBLE
	{ SLIM_PAGEEVENT_TYPEID_CHANGE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
#else
	{ SLIM_PAGEEVENT_TYPEID_CHANGE, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
#endif		
	{ SLIM_PAGEEVENT_TYPEID_SUBMIT, SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_RESET, SLIM_PAGEEVENT_FLAG_CANCELABLE  },
	{ SLIM_PAGEEVENT_TYPEID_FOCUS, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_BLUR, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_RESIZE, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_SCROLL, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_WML_ACTION, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_PICK, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_KEYPRESS, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE  },
	{ SLIM_PAGEEVENT_TYPEID_KEYDOWN, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE  },
	{ SLIM_PAGEEVENT_TYPEID_KEYUP, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE  },
	{ SLIM_PAGEEVENT_TYPEID_SCRIPT_SCHEME, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_SMIL_END, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_XUL_MOUSESCROLL, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_DOMCONTENTLOADED, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_USER, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	{ SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR,SLIM_FLAG_NONE},
#endif
	{ SLIM_PAGEEVENT_TYPEID_CANPLAY, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_EMPTIED, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_ENDED, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_LOADEDDATA, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_LOADSTART, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_PAUSE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_PLAY, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_PLAYING, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_PROGRESS, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_RATECHANGE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_SEEKED, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_SEEKING, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_STALLED, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_SUSPEND, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_TIMEUPDATE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_WAITING, SLIM_PAGEEVENT_FLAG_BUBBLESUP | SLIM_PAGEEVENT_FLAG_CANCELABLE },
	{ SLIM_PAGEEVENT_TYPEID_STORAGE, SLIM_FLAG_NONE },
#ifdef SLIM_CONFIG_USE_XDM
	{ SLIM_PAGEEVENT_TYPEID_MESSAGE, SLIM_FLAG_NONE },
#endif /* SLIM_CONFIG_USE_XDM */
	{ SLIM_PAGEEVENT_TYPEID_POPSTATE, SLIM_PAGEEVENT_FLAG_BUBBLESUP },
	{ SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE, SLIM_FLAG_NONE },
	{ SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED, SLIM_FLAG_NONE }
};

/* funciton */

static slim_pix
TPageEditor_CheckUseMap(TPageEditor *self, slim_pix in_element_pix, slim_int in_target_x, slim_int in_target_y)
{
	slim_pix event_target_pix, listener_pix, named_map_pix, area_pix, area_element_pix;
	TEditorItem_Element *element;
	TPageEventListener_UseMap *listener;
	TFixedString name;
	TPageDepot *depot;
	TPageMapArea *area;

	depot = TPageEditor_PageDepot(self);
	element = TPageEditor_LocateItem(self, in_element_pix);
	event_target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (event_target_pix == slim_pix_nil)
		return in_element_pix;
	listener_pix = TPageDepot_FindEventListenerByType(depot, event_target_pix, slim_pix_nil,
		SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP);
	if (listener_pix == slim_pix_nil)
		return in_element_pix;
	listener = TPageDepot_LocateItem(depot, listener_pix);
	name = listener->fName;
	named_map_pix = listener->fMap;
	TPageDepot_UnlocateItem(depot, listener_pix);
	if (name == slim_nil)
		return in_element_pix;
	if (named_map_pix == slim_pix_nil) {
		named_map_pix = TPageDepot_FindNamedMapFS(depot, name);
		if (named_map_pix == slim_pix_nil)
			return in_element_pix;
		listener = TPageDepot_LocateItem(depot, listener_pix);
		listener->fMap = named_map_pix;	/* cache serced map */
		TPageDepot_UnlocateItem(depot, listener_pix);
	}
	area_pix = TPageDepot_FindMapArea(depot, named_map_pix, in_target_x, in_target_y, event_target_pix);
	if (area_pix == slim_pix_nil)
		return in_element_pix;
	area = TPageDepot_LocateItem(depot, area_pix);
	area_element_pix = area->fEditorElement;
	TPageDepot_UnlocateItem(depot, area_pix);
	if (area_element_pix != slim_pix_nil)
		return area_element_pix;
	return in_element_pix;
}

slim_int
TPageEditor_GetCursorStyleShape(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	slim_int style_shape;

	if (in_element_pix == slim_pix_nil) {
		style_shape = SLIM_CURSOR_SHAPE_AUTO;
	} else {
		element = TPageEditor_LocateItem(self, in_element_pix);
		switch (element->fCursorEnum) {
		case SLIM_STYLE_ENUM_DEFAULT:		style_shape = SLIM_CURSOR_SHAPE_DEFAULT; break;
		case SLIM_STYLE_ENUM_CROSSHAIR:		style_shape = SLIM_CURSOR_SHAPE_CROSSHAIR; break;
		case SLIM_STYLE_ENUM_POINTER:		style_shape = SLIM_CURSOR_SHAPE_POINTER; break;
		case SLIM_STYLE_ENUM_MOVE:			style_shape = SLIM_CURSOR_SHAPE_MOVE; break;
		case SLIM_STYLE_ENUM_E_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_E_RESIZE; break;
		case SLIM_STYLE_ENUM_NE_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_NE_RESIZE; break;
		case SLIM_STYLE_ENUM_NW_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_NW_RESIZE; break;
		case SLIM_STYLE_ENUM_N_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_N_RESIZE; break;
		case SLIM_STYLE_ENUM_SE_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_SE_RESIZE; break;
		case SLIM_STYLE_ENUM_SW_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_SW_RESIZE; break;
		case SLIM_STYLE_ENUM_S_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_S_RESIZE; break;
		case SLIM_STYLE_ENUM_W_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_W_RESIZE; break;
		case SLIM_STYLE_ENUM_TEXT:			style_shape = SLIM_CURSOR_SHAPE_TEXT; break;
		case SLIM_STYLE_ENUM_WAIT:			style_shape = SLIM_CURSOR_SHAPE_WAIT; break;
		case SLIM_STYLE_ENUM_PROGRESS:		style_shape = SLIM_CURSOR_SHAPE_PROGRESS; break;
		case SLIM_STYLE_ENUM_HELP:			style_shape = SLIM_CURSOR_SHAPE_HELP; break;
		case SLIM_STYLE_ENUM_NONE:			style_shape = SLIM_CURSOR_SHAPE_NONE; break;
		case SLIM_STYLE_ENUM_CONTEXT_MENU:	style_shape = SLIM_CURSOR_SHAPE_CONTEXT_MENU; break;
		case SLIM_STYLE_ENUM_CELL:			style_shape = SLIM_CURSOR_SHAPE_CELL; break;
		case SLIM_STYLE_ENUM_VERTICAL_TEXT:	style_shape = SLIM_CURSOR_SHAPE_VERTICAL_TEXT; break;
		case SLIM_STYLE_ENUM_ALIAS:			style_shape = SLIM_CURSOR_SHAPE_ALIAS; break;
		case SLIM_STYLE_ENUM_COPY:			style_shape = SLIM_CURSOR_SHAPE_COPY; break;
		case SLIM_STYLE_ENUM_NO_DROP:		style_shape = SLIM_CURSOR_SHAPE_NO_DROP; break;
		case SLIM_STYLE_ENUM_NOT_ALLOWED:	style_shape = SLIM_CURSOR_SHAPE_NOT_ALLOWED; break;
		case SLIM_STYLE_ENUM_EW_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_EW_RESIZE; break;
		case SLIM_STYLE_ENUM_NS_RESIZE:		style_shape = SLIM_CURSOR_SHAPE_NS_RESIZE; break;
		case SLIM_STYLE_ENUM_NESW_RESIZE:	style_shape = SLIM_CURSOR_SHAPE_NESW_RESIZE; break;
		case SLIM_STYLE_ENUM_NWSE_RESIZE:	style_shape = SLIM_CURSOR_SHAPE_NWSE_RESIZE; break;
		case SLIM_STYLE_ENUM_COL_RESIZE:	style_shape = SLIM_CURSOR_SHAPE_COL_RESIZE; break;
		case SLIM_STYLE_ENUM_ROW_RESIZE:	style_shape = SLIM_CURSOR_SHAPE_ROW_RESIZE; break;
		case SLIM_STYLE_ENUM_ALL_SCROLL:	style_shape = SLIM_CURSOR_SHAPE_ALL_SCROLL; break;
		case SLIM_STYLE_ENUM_HAND:			style_shape = SLIM_CURSOR_SHAPE_HAND; break;
		case SLIM_STYLE_ENUM_GRAB:			style_shape = SLIM_CURSOR_SHAPE_GRAB; break;
		case SLIM_STYLE_ENUM_GRABBING:		style_shape = SLIM_CURSOR_SHAPE_GRABBING; break;
		case SLIM_STYLE_ENUM_ZOOM_IN:		style_shape = SLIM_CURSOR_SHAPE_ZOOM_IN; break;
		case SLIM_STYLE_ENUM_ZOOM_OUT:		style_shape = SLIM_CURSOR_SHAPE_ZOOM_OUT; break;
		case SLIM_STYLE_ENUM_AUTO:
		default:							style_shape = SLIM_CURSOR_SHAPE_AUTO; break;
		}
		TPageEditor_UnlocateItem(self, in_element_pix);
	}
	return style_shape;
}

slim_int
TPageEditor_GetCursorContextShape(TPageEditor *self, slim_pix in_element_pix,
								  slim_pix in_box_pix, slim_pix in_page_input_pix)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TEditorItem *item;
	TEditorItem_Element *element;
	TPageEventListener *listener;
	TPageEventTarget *target;
	TPageImage *page_image;
	slim_int context_shape, evt_flag;
	slim_pix element_pix, listener_pix;
	slim_bool br;

	if (in_box_pix == slim_pix_nil) {
		context_shape = SLIM_CURSOR_SHAPE_DEFAULT;
	} else {
		if (in_page_input_pix != slim_pix_nil) {
			context_shape = SLIM_CURSOR_SHAPE_UNCERTAIN;
		} else {
			context_shape = SLIM_CURSOR_SHAPE_DEFAULT;
			br = slim_false;

			item = TPageEditor_LocateItem(self, in_box_pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				context_shape = SLIM_CURSOR_SHAPE_TEXT;
				break;
			case SLIM_EDITOR_TYPEID_IMAGE:
				page_image = TPageDepot_LocateItem(depot, item->uImage.fPageImage);
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT) {
					/* special case: image input */
					context_shape = SLIM_CURSOR_SHAPE_POINTER;
					br = slim_true;
				}
				TPageDepot_UnlocateItem(depot, item->uImage.fPageImage);
				break;
			default:
				break;
			}
			TPageEditor_UnlocateItem(self, in_box_pix);

			if (!br) {
				element_pix = in_element_pix;
				while (element_pix) {
					element = TPageEditor_LocateItem(self, element_pix);
					if (element->fType->fID == SLIM_EDITOR_TYPEID_ROOT) {
						br = slim_true;
					} else if ((element->fElementFlag & SLIM_EDITOR_ELEM_MASK_ANCHOR) != SLIM_FLAG_NONE) {
						context_shape = SLIM_CURSOR_SHAPE_POINTER;
						br = slim_true;
					} else if (element->fEventTarget != slim_pix_nil) {
						target = TPageDepot_LocateItem(depot, element->fEventTarget);
						evt_flag = target->fEventTargetFlag;
						TPageDepot_UnlocateItem(depot, element->fEventTarget);
						if (evt_flag & SLIM_EVT_MASK_ANCHOR) {
							listener_pix = TPageDepot_FirstChild(depot, element->fEventTarget);
							while (listener_pix){
								listener = TPageDepot_LocateItem(depot, listener_pix);
								if (listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR) {
									context_shape = SLIM_CURSOR_SHAPE_POINTER;
									br = slim_true;
								}
								TPageDepot_UnlocateItem(depot, listener_pix);
								if (br)
									break;
								listener_pix = TPageDepot_NextItem(depot, listener_pix);
							}
						} else if ((evt_flag & (SLIM_PAGEEVENT_TARGET_BUTTON|SLIM_PAGEEVENT_TARGET_DISABLED)) == SLIM_PAGEEVENT_TARGET_BUTTON) {
							/* enabled button */
							br = slim_true;
						}
					}
					TPageEditor_UnlocateItem(self, element_pix);
					if (br)
						break;
					element_pix = TPageEditor_ParentItem(self, element_pix);
				}
			}
		}
	}
	return context_shape;
}

void
TPageEditor_SetCursorContextShape(TPageEditor *self, slim_pix in_page_input_pix, slim_pix in_plugin_pix,
								  slim_int in_context_shape, slim_opaque in_userdata)
{
	self->fPane->fBrowserWindow->fCursorPane = self->fPane;
	self->fCursorPageInputPix = in_page_input_pix;
	self->fCursorPluginPix = in_plugin_pix;
	self->fCursorContextShape = in_context_shape;
	self->fCursorContextAux = in_userdata;
}

void
TPageEditor_ClearCursorContextShape(TPageEditor *self)
{
	self->fCursorPageInputPix = slim_pix_nil;
	self->fCursorPluginPix = slim_pix_nil;
	self->fCursorContextShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	self->fCursorContextAux = slim_nil;
}

static void
TPageEditor_AdjustCursor(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix,
						 TAWSEvent *in_aws_event, TPageEvent *in_page_event)
{
	TPageInput_Common *page_input;
	TAWSCursorInfo info;
	TAWSControl aws_control;
	slim_int style_shape, context_shape;
	slim_pix control_element_pix;

	control_element_pix = slim_nil;
	if (in_element_pix){
		aws_control = TPageEditor_ElementAWSControl(self, in_element_pix, &control_element_pix);
		if (!aws_control){
			control_element_pix = in_aws_event->fPageInputPix;
		}
	}else{
		control_element_pix = in_aws_event->fPageInputPix;
	}

	if (self->fPane->fBrowserWindow->fCursorPane != self->fPane ||
		self->fCursorPageInputPix != control_element_pix ||
		self->fCursorPluginPix != slim_pix_nil) {
		if (self->fPane->fBrowserWindow->fCursorPane != slim_nil &&
			self->fPane->fBrowserWindow->fCursorPane != self->fPane) {
			TPageEditor_ClearCursorContextShape(TBrowserPane_PageEditor(self->fPane->fBrowserWindow->fCursorPane));
		}
		TPageEditor_SetCursorContextShape(self, in_aws_event->fPageInputPix, slim_pix_nil, SLIM_CURSOR_SHAPE_UNCERTAIN, slim_nil);
	}

	if (!TPageEditor_Browser(self)->fPref.fEnableCursor)
		return;

	if (in_box_pix == slim_pix_nil) {
		style_shape = SLIM_CURSOR_SHAPE_AUTO;
	} else {
		style_shape = TPageEditor_GetCursorStyleShape(self, in_element_pix);
	}
	if (self->fCursorContextShape != SLIM_CURSOR_SHAPE_UNCERTAIN) {
		context_shape = self->fCursorContextShape;
	} else if (self->fClass->fGetCursorContextShapeProc) {
		context_shape = (*self->fClass->fGetCursorContextShapeProc)(self, in_element_pix, in_box_pix, in_aws_event, in_page_event);
	} else {
		context_shape = TPageEditor_GetCursorContextShape(self, in_element_pix, in_box_pix, in_aws_event->fPageInputPix);
	}
	if (in_box_pix != slim_pix_nil && in_aws_event->fPageInputPix != slim_pix_nil) {
		page_input = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_aws_event->fPageInputPix);
		aws_control = page_input->fAWSControl;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_aws_event->fPageInputPix);
	} else {
		aws_control = slim_nil;
	}

	info.fStyleShape = style_shape;
	info.fContextShape = context_shape;
	info.fAWSControl = aws_control;
	info.fOptionIndex = in_aws_event->fOptionIndex;
	info.fAWSOptGroup = in_aws_event->fAWSOptGroup;
	info.fAWSEmbedWindow = slim_nil;
	info.fUserData = slim_nil;
	TBrowserPane_AWSSetCursor(self->fPane, &info);
}

#define TPageEditor_FindElementByBox(self,in_box_pix,in_target_x,in_target_y) (TPageEditor_FindElementByBoxX((self),(in_box_pix),(in_target_x),(in_target_y),slim_true))

static slim_pix
TPageEditor_FindElementByBoxX(TPageEditor *self, slim_pix in_box_pix,
							  slim_int in_target_x, slim_int in_target_y, slim_bool in_search_map)
{
	TEditorItem *item, *item2, *item3;
	TEditorItem_CloseInline *close;
	slim_pix element_pix, parent_pix;

	item = TPageEditor_LocateItem(self, in_box_pix);
	switch (item->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		parent_pix = TPageEditor_ParentItem(self, in_box_pix);
		SLIM_ASSERT(parent_pix != slim_pix_nil);
		item3 = TPageEditor_LocateItem(self, parent_pix);
		item2 = TPageEditor_LocateItem(self, item3->uText.fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, item3->uText.fInline);
		TPageEditor_UnlocateItem(self, parent_pix);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
		item2 = TPageEditor_LocateItem(self, item->uReplaced.fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
		if (in_search_map)
			element_pix = TPageEditor_CheckUseMap(self, element_pix, in_target_x, in_target_y);
		break;
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_PROGRESS:
		item2 = TPageEditor_LocateItem(self, item->uReplaced.fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
		break;
	case SLIM_EDITOR_TYPEID_MARQUEE:
	case SLIM_EDITOR_TYPEID_SCROLL:
		parent_pix = TPageEditor_ParentItem(self, in_box_pix);
		item3 = TPageEditor_LocateItem(self, parent_pix);
		element_pix = item3->uBlock.fElement;
		TPageEditor_UnlocateItem(self, parent_pix);
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		element_pix = TPageEditor_AncestorElementOfAnonBox(self, in_box_pix);
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		item2 = TPageEditor_LocateItem(self, item->uInlineBase.fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, item->uInlineBase.fInline);
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		close = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
		item2 = TPageEditor_LocateItem(self, close->fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, close->fInline);
		TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		item2 = TPageEditor_LocateItem(self, item->uLineBGMark.fInline);
		element_pix = item2->uInline.fElement;
		TPageEditor_UnlocateItem(self, item->uLineBGMark.fInline);
		break;
	default:
		SLIM_ASSERT(slim_false);
		element_pix = slim_pix_nil;
		break;
	}
	TPageEditor_UnlocateItem(self, in_box_pix);
	return element_pix;
}

TAWSControl
TPageEditor_ElementAWSControl(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_page_input_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem *item;
	TPageImage *page_image;
	TPageInput_Common *page_input;
	slim_pix inline_item_pix, input_pix;
	TAWSControl awscontrol;

	awscontrol = slim_nil;
	*out_page_input_pix = slim_pix_nil;
	element = TPageEditor_LocateItem(self, in_element_pix);
	inline_item_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (inline_item_pix){
		inline_item = TPageEditor_LocateItem(self, inline_item_pix);
		if (inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE)
			input_pix = inline_item->fParagraphItem;
		else
			input_pix = slim_pix_nil;
		TPageEditor_UnlocateItem(self, inline_item_pix);
		if (input_pix){
			item = TPageEditor_LocateItem(self, input_pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INPUT) {
				*out_page_input_pix = item->uInput.fPageInput;
			} else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE) {
				page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), item->uImage.fPageImage);
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT)
					*out_page_input_pix = ((TPageImageInput *)page_image)->fPageInput;
				TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), item->uImage.fPageImage);
			}
			TPageEditor_UnlocateItem(self, input_pix);
			if (*out_page_input_pix){
				page_input = TPageDepot_LocateItem(TPageEditor_PageDepot(self), *out_page_input_pix);
				awscontrol = page_input->fAWSControl;
				TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), *out_page_input_pix);
			}
		}
	}
	return awscontrol;
}

static slim_pix
TPageEditor_FindButtonPageInputPix(TPageEditor *self, slim_pix in_editor_element_pix)
{
	TOutlineItem *item;
	TPageOutline *outline = TPageEditor_PageOutline(self);
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *target;
	TEditorItem_Element *element;
	slim_pix input_pix, outline_pix, event_target_pix, element_pix;

	/* Ugh!: PageInput of <button> can be referred only from HTMLBox */
	input_pix = slim_pix_nil;
	element_pix = in_editor_element_pix;
	while (outline && element_pix) {
		element = TPageEditor_LocateItem(self, element_pix);
		if (element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT)
			event_target_pix = element->fEventTarget;
		else
			event_target_pix = slim_pix_nil;
		TPageEditor_UnlocateItem(self, element_pix);

		if (event_target_pix) {
			target = TPageDepot_LocateItem(depot, event_target_pix);
			outline_pix = target->fCommon.fOutlinePix;
			if (outline_pix) {
				item = TPageOutline_LocateItem(outline, outline_pix);
				if (TOutlineItem_IsHTMLElement(item)){
					if (TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_button) {
						input_pix = ((THTMLBox*)item)->uInputElement.fPageInput;
						TPageOutline_UnlocateItem(outline, outline_pix);
						TPageDepot_UnlocateItem(depot, event_target_pix);
						break;
					}
				}
				TPageOutline_UnlocateItem(outline, outline_pix);
			}
			TPageDepot_UnlocateItem(depot, event_target_pix);
		}
		element_pix = TPageEditor_ParentItem(self, element_pix);
	}
	return input_pix;	
}

static void
TPageEditor_InheritInvokerInfo(TPageEditor *self, TPageEvent *in_dst_event, TPageEvent *in_src_event)
{
	TInvokerInfo *src_info;

	if (!in_src_event)
		return;
	if (in_src_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO)
		src_info = &in_src_event->u.Object.fInvokerInfo;
	else
		src_info = slim_nil;
	in_dst_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO;
	TInvokerInfo_Duplicate(&in_dst_event->u.Object.fInvokerInfo, src_info);
}

void
TPageEditor_EnterControlEditX(TPageEditor *self, slim_pix in_editor_element_pix, TPageEvent *in_event, slim_bool in_click)
{
	TPageDepot *depot;
	TAWSPane awspane;
	TAWSInterface *awsif;
	TAWSControl control;
	slim_pix input_pix, element_pix = slim_pix_nil;
	slim_bool with_activate;
	TOutlineItem_Element *item;
	TPageInput_Common *page_input;

	SLIM_ASSERT(in_editor_element_pix);
	depot = TPageEditor_PageDepot(self);
	awspane = self->fPane->fAWSPane;
	awsif = TPageEditor_AWSIF(self);
	control = TPageEditor_ElementAWSControl(self, in_editor_element_pix, &input_pix);
	if (control) {
		SLIM_LOG_FUNCENTER(AWS, EnterControlEdit, control, ("(TPageEditor_EnterControlEditX)"));
		(*awsif->fEnterControlEditProc)(awspane, control);
		SLIM_LOG_FUNCEXIT((""));
	}
	/* if control is button (submit, reset, radio, checkbox) activate it */
	if (in_click) {
		if (input_pix == slim_pix_nil)
			input_pix = TPageEditor_FindButtonPageInputPix(self, in_editor_element_pix);
		if (input_pix) {
			page_input = TPageDepot_LocateItem(depot, input_pix);
			if (page_input->fControlType == SLIM_PAGEINPUT_HIDDEN
				|| (page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {
				with_activate = slim_false;
			} else {
				with_activate = slim_true;
			}

			if (page_input->fOutlinePix != slim_pix_nil) {
				item = TPageOutline_LocateItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
				element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
			}
			
			TPageDepot_UnlocateItem(depot, input_pix);

			if (element_pix && with_activate) {
				TPageEvent event;
#ifdef SLIM_CONFIG_REDUCE_MEMSET
				event.u.Object.fParamHolderPix = slim_pix_nil;
				event.u.Object.fCloneProc = slim_nil;
				event.u.Object.fTidyProc = slim_nil;
#else
				slim_memset(&event, 0, sizeof(TPageEvent));
#endif
				event.u.Mouse.fX = event.u.Mouse.fY = event.u.Mouse.fTargetX = event.u.Mouse.fTargetY = 0;
				event.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
				event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
				event.u.Mouse.fRelatedTarget = slim_pix_nil;
				event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
				event.u.Mouse.fCurrentFlag = event.u.Mouse.fEventType->fFlag;
				TPageEditor_InheritInvokerInfo(self, &event, in_event);
				TPageEditor_FireEventAtElement(self, element_pix, &event);
			}
		}
	}
}

/* API */


void 
TPageDepot_FreeStreamEventData(TPageEvent *in_event)
{
	int i = 0;

	slim_opaque value = slim_nil;
	SLIM_ASSERT(SLIM_PAGEEVENT_IS_HBBTV_EVENT(in_event->u.Object.fEventType->fID));

	for ( i ; i < in_event->u.Stream.eventData.nCount; ++i)
	{
		value = in_event->u.Stream.eventData.data[i].pParam;
		switch(in_event->u.Stream.eventData.data[i].nType)
		{
			case HBBTV_EVENT_PARAM_DOUBLE:
			case HBBTV_EVENT_PARAM_INT:
				break;
			case HBBTV_EVENT_PARAM_STRING:
				/* This parameter is not optional, this is a programming error */
				/* fallthrough */
			case HBBTV_EVENT_PARAM_STRING_OPTIONAL:
				if ( slim_nil != value)
						TString_Delete((slim_vhandle)value);
				break;
			case HBBTV_EVENT_PARAM_OBJ:
				/*@TODO - free objects*/
				{
				//	TDOMObj obj = (TDOMObj) value;
				//	TJSObject_Finalize(obj->fJSClass,obj);
				}

		}
	}

}

slim_int
TPageEditor_FireStreamEvent(TPageEditor *self, slim_pix in_element_pix, slim_int id, slim_char *in_name, slim_opaque *in_values, slim_int in_nvalues)
{
	int err = SLIM_E_OK;
#ifdef SLIM_CONFIG_USE_HBBTV
	int i, pi;
#endif /*SLIM_CONFIG_USE_HBBTV*/
	TPageEvent event;
	TPageEvent_StreamData* event_data;

#ifdef SLIM_CONFIG_USE_HBBTV
	/* Sanity check */
	SLIM_ASSERT(in_nvalues <= HBBTV_MAX_PARAMS_NUMBER);
#endif
	SLIM_DP(("TPageEditor_FireStreamEvent(*self[0x%08x], in_element_pix[0x%08x], id[%d], *in_name[%s], *in_values[0x%08x], in_nvalues[%d])", self, in_element_pix, id, in_name, in_values, in_nvalues));

#ifdef SLIM_CONFIG_REDUCE_MEMSET
	event.u.Stream.fCloneProc = slim_nil;
	event.u.Stream.fTidyProc = slim_nil;
#else
	slim_memset(&event, 0, sizeof(TPageEvent));
#endif

	/* Event structure */
	event.u.Stream.fEventType = &cSlim_PageEventType[id];
	event.u.Stream.fTarget = in_element_pix;
	event.u.Stream.fCurrentFlag = SLIM_FLAG_NONE;
	event.u.Stream.fCurrentTarget = slim_pix_nil;	/* element pix */
	event.u.Stream.fCurrentListener = slim_pix_nil;	/* depot pix */
	event.u.Stream.fEventPhase = SLIM_PAGEEVENT_PHASE_AT_TARGET;
	event.u.Stream.fParamHolderPix = slim_pix_nil; /* That pix is freed after the event is processed */
	event.u.Stream.fEventTypeName = slim_nil;
	
	if(in_name)
		event.u.Stream.fEventTypeName = FixedString_NewSS(in_name, slim_strlen(in_name));

	/* Event additional data construction */
	in_nvalues = SLIM_MIN(in_nvalues,HBBTV_MAX_PARAMS_NUMBER);
	event.u.Stream.eventData.nCount = in_nvalues;
	
	event_data = &event.u.Stream.eventData;

#ifdef SLIM_CONFIG_USE_HBBTV
	for (i=0, pi=0; i < in_nvalues; ++i,++pi)
	{
		SLIM_ROM HBBTVParamsInfo *paramInfo = HBBTVEvent_GetParametersInfo(id, pi);
		SLIM_ASSERT(paramInfo);
		event_data->data[i].nType = paramInfo->type;
		switch(paramInfo->type) 
		{
			case HBBTV_EVENT_PARAM_INT:
			case HBBTV_EVENT_PARAM_DOUBLE:
				event_data->data[i].pParam = in_values[i];
				break;
			case HBBTV_EVENT_PARAM_STRING:
				/* This parameter is not optional, this is a programming error */
				SLIM_ASSERT(in_values[i]);
				/* fallthrough */
			case HBBTV_EVENT_PARAM_STRING_OPTIONAL:
				event_data->data[i].pParam = in_values[i] ?  (slim_opaque)String_NewCS((slim_char*)(in_values[i])) : slim_nil;
				break;
			case HBBTV_EVENT_PARAM_OBJ:
				event_data->data[i].pParam = in_values[i];
				break;

		}
					
	}
#endif
	if(!err) {
		if(!TPageDepot_RegisterEventX(TPageEditor_PageDepot(self), &event, slim_pix_nil,slim_false)) {
			err = SLIM_E_NOMEM;
		}
	}

	return err;
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_int
TPageEditor_VideoBroadcast_FireOnPlayStateChangeX(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error, slim_int in_size)
{
	
	slim_opaque values[2];

	if(in_size < 0 || in_size > 2) 
		return SLIM_E_INVAL;

	values[0] = (slim_opaque)in_state;
	values[1] = (slim_opaque)in_error;
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnPlayStateChange(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error)
{
	slim_int size;

	size = 2;

	return TPageEditor_VideoBroadcast_FireOnPlayStateChangeX(self, in_element_pix, in_state, in_error, size);
}

slim_int
TPageEditor_VideoBroadcast_FireOnChannelChangeSucceeded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_channel)
{
	slim_opaque values[1];
#ifdef STB_PATCHES_225
	if(in_channel){
#endif /* STB_PATCHES_225 */
	values[0] = in_channel;
#ifdef STB_PATCHES_225
	}
	else values[0] = slim_nil;
#endif /* STB_PATCHES_225 */
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnChannelChangeError(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_channel, slim_int in_error)
{

	slim_opaque values[2];

	values[0] = in_channel;
	values[1] = (slim_opaque)in_error;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnFullScreenChange(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE, slim_nil, slim_nil, 0);
}

slim_int
TPageEditor_VideoBroadcast_FireOnPlaySpeedChanged(TPageEditor *self, slim_pix in_element_pix, slim_double in_speed)
{
	slim_opaque values[1];
	values[0] = (slim_opaque)((slim_int)SLIM_DECIMAL_FIXED_POINT(in_speed,1));

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED, slim_nil, values, 1);
}

slim_int
TPageEditor_VideoBroadcast_FireOnPlayPositionChanged(TPageEditor *self, slim_pix in_element_pix, slim_int in_position)
{
	slim_opaque values[1];

	values[0] = (slim_opaque)in_position;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnRecordingEvent(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error, slim_char* in_recordingID)
{
	slim_opaque values[3];

	values[0] = (slim_opaque)in_state;
	values[1] = (slim_opaque)in_error;
	values[2] = (slim_opaque)in_recordingID;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnProgrammesChanged(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED, slim_nil, slim_nil, 0);
}

slim_int
TPageEditor_VideoBroadcast_FireOnParentalRatingChange(TPageEditor *self, slim_pix in_element_pix, slim_char* in_contentID, slim_opaque in_class, slim_opaque in_rating, slim_char* in_DRMSystemID)
{
	slim_opaque values[3];

	values[0] = (slim_opaque)in_contentID;
	values[1] = in_rating;
	values[2] = (slim_opaque)in_DRMSystemID;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnParentalRatingError(TPageEditor *self, slim_pix in_element_pix, slim_char* in_contentID, slim_opaque in_class, slim_opaque in_rating, slim_char* in_DRMSystemID)
{
	slim_opaque values[3];

	values[0] = (slim_opaque)in_contentID;
	values[1] = in_rating;
	values[2] = (slim_opaque)in_DRMSystemID;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_VideoBroadcast_FireOnStreamEvent(TPageEditor *self, slim_pix in_element_pix, slim_char *in_url, slim_char *in_name, slim_char *in_data, slim_char *in_text, slim_char *in_status)
{
	slim_int result;
	slim_opaque values[4];
	slim_bool format;

	TString string;
	TStringFormatCookie cookie;
	slim_char *content;

	string = String_NewCS(SLIM_T("StreamEventListener::"));
	if (!string)
		return SLIM_E_NOMEM;

	TString_StartFormat(string, &cookie);
	format = TString_FormatSS(string, &cookie, in_url, slim_strlen(in_url));
	format = format && TString_FormatCS(string, &cookie, SLIM_T("::"));
	format = format && TString_FormatSS(string, &cookie, in_name, slim_strlen(in_name));
	TString_EndFormat(string, &cookie);

	if(format) {
		values[0] = (slim_opaque)in_name;
		values[1] = (slim_opaque)in_data;
		values[2] = (slim_opaque)in_text;
		values[3] = (slim_opaque)in_status;

		content = TString_Lock(string);

		result = TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, content, values, sizeof(values)/sizeof(*values));

		TString_Unlock(string);
	} else {
		result = SLIM_E_NOMEM;
	}

	TString_Delete(string);

	return result;
}


slim_int
TPageEditor_ApplicationManager_FireOnLowMemory(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY, slim_nil, slim_nil, 0);
}

slim_int
TPageEditor_ApplicationManager_FireOnApplicationLoaded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application)
{
	slim_opaque values[2];

	values[0] = (slim_opaque)in_class;
	values[1] = (slim_opaque)in_application;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int
TPageEditor_ApplicationManager_FireOnApplicationUnloaded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application)
{
	slim_opaque values[2];

	values[0] = (slim_opaque)in_class;
	values[1] = (slim_opaque)in_application;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED, slim_nil, values, sizeof(values)/sizeof(*values));
}
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_int
TPageEditor_ApplicationManager_FireOnApplicationLoadError(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application)
{
	slim_opaque values[1];
	
	values[0] = (slim_opaque)in_application;
	
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR, slim_nil, values, sizeof(values)/sizeof(*values));
}

slim_int TPageEditor_SearchManager_FireOnMetadataUpdate(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_searchManager)
{
	slim_opaque values[1];

	values[0] = (slim_opaque)in_searchManager;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_METADATA_UPDATE, slim_nil, values, sizeof(values)/sizeof(*values));
}
slim_int TPageEditor_SearchManager_FireOnMetadataSearch(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_searchManager)
{
	slim_opaque values[1];
	
	values[0] = (slim_opaque)in_searchManager;
	
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_METADATA_SEARCH, slim_nil, values, sizeof(values)/sizeof(*values));
}
#endif

slim_int
TPageEditor_DownloadManager_FireOnDownloadStateChange(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_download, slim_int in_state, slim_int in_reason)
{
	slim_opaque values[3];

	values[0] = (slim_opaque)in_download;
	values[1] = (slim_opaque)in_state;
	values[2] = (slim_opaque)in_reason;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE, slim_nil, values, sizeof(values)/sizeof(*values));
}

/*DRM events*/
slim_int
TPageEditor_FireOnDRMMessageResult(TPageEditor *self, slim_pix in_element_pix, slim_char *in_msgID, slim_char *resultMSg, slim_int resultCode)
{
	slim_opaque values[3];
	
	values[0] = (slim_opaque) in_msgID;
	values[1] = (slim_opaque) resultMSg;
	values[2] = (slim_opaque) resultCode;
	
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT, slim_nil, values, sizeof(values)/sizeof(*values));
}
slim_int
TPageEditor_FireOnDRMRightsError(TPageEditor *self, slim_pix in_element_pix, slim_int in_errorState, slim_char *in_contentID, slim_char *in_DRMSystemID, slim_char *in_rightsIssuerURL)
{
	slim_opaque values[4];
	
	values[0] = (slim_opaque) in_errorState;
	values[1] = (slim_opaque) in_contentID;
	values[2] = (slim_opaque) in_DRMSystemID;
	values[3] = (slim_opaque) in_rightsIssuerURL;
	
	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR, slim_nil, values, sizeof(values)/sizeof(*values));
}
slim_int
TPageEditor_FireOnContentPurchase(TPageEditor *self, slim_pix in_element_pix, slim_int in_cpEventID, slim_char *in_DRMSystemID)
{
	slim_opaque values[2];

	values[0] = (slim_opaque) in_cpEventID;
	values[1] = (slim_opaque) in_DRMSystemID;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE, slim_nil, values, sizeof(values)/sizeof(*values));
}
slim_int
TPageEditor_FireOnContentPurchaseMessageReceived(TPageEditor *self, slim_pix in_element_pix, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID)
{
	slim_opaque values[3];

	values[0] = (slim_opaque) in_messageNb;
	values[1] = (slim_opaque) in_messageBytes;
	values[2] = (slim_opaque) in_DRMSystemID;

	return TPageEditor_FireStreamEvent(self, in_element_pix, SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED, slim_nil, values, sizeof(values)/sizeof(*values));
}

#endif /* SLIM_CONFIG_USE_HBBTV */
#define TPageDepot_RegisterEvent(self, event, pix) (TPageDepot_RegisterEventX((self), (event), (pix), slim_false))

void
TPageEditor_FireEventAtElement(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event)
{
	in_event->u.Object.fTarget = in_element_pix;
	TPageDepot_RegisterEvent(TPageEditor_PageDepot(self), in_event, slim_pix_nil);
}

void
TPageEditor_FireEventAtElementFast(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event)
{
	in_event->u.Object.fTarget = in_element_pix;
	TPageDepot_RegisterEventX(TPageEditor_PageDepot(self), in_event, slim_pix_nil, slim_true);
}

void
TPageEditor_FireEventAtElementWait(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event, TPageEventWait in_event_wait)
{
	in_event->u.Object.fTarget = in_element_pix;
	TPageDepot_RegisterEventWait(TPageEditor_PageDepot(self), in_event, in_event_wait);
}

void
TPageEditor_FireEventAtElementX(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event, slim_pix in_before_this)
{
	slim_int sleep;

	in_event->u.Object.fTarget = in_element_pix;
	if (in_element_pix)
		TPageDepot_RegisterEvent(TPageEditor_PageDepot(self), in_event, in_before_this);
	else
		TPageEditor_EventDefaultAction(self, in_event, &sleep);
}

static void
TPageEditor_ActivateElement(TPageEditor *self, slim_pix in_element_pix, slim_pix in_input_pix, TPageEvent *in_event)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *target;
	TPageEvent event;
	TPageFrame *page_frame;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_IFrame *iframe_item;
	TBrowserPane *pane, *focused_pane;
	TBrowserWindow *window;
	TNSPlugin *plugin;
	slim_int n, i;
	slim_pix event_target_pix, plugin_pix, inline_pix;
	slim_bool isanchor, iscontrol, isiframe, isplugin, isoption;

	if (in_element_pix == slim_pix_nil)
		return;

	window = self->fPane->fBrowserWindow;
	/* SLIM_DP(("[BEPI] window=0x%08x",window)); */
	element = TPageEditor_LocateItem(self, in_element_pix);
	/* SLIM_DP(("[TPageEditor_ActivateElement] element=0x%08x",element)); */
	event_target_pix = element->fEventTarget;
	/* SLIM_DP(("[TPageEditor_ActivateElement] event_target_pix=0x%08x",event_target_pix)); */
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (event_target_pix) {
		target = TPageDepot_LocateItem(depot, event_target_pix);
		/* SLIM_DP(("[TPageEditor_ActivateElement] Flag:=0x%08x",target->fEventTargetFlag)); */
		isanchor  = ((target->fEventTargetFlag & SLIM_EVT_MASK_ANCHOR) != SLIM_FLAG_NONE);
		iscontrol = ((target->fEventTargetFlag & SLIM_EVT_MASK_CONTROL) != SLIM_FLAG_NONE);
		isiframe  = ((target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_IFRAME) != SLIM_FLAG_NONE);
		isplugin  = ((target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_PLUGIN) != SLIM_FLAG_NONE);
		TPageDepot_UnlocateItem(depot, event_target_pix);
		/* SLIM_DP(("[TPageEditor_ActivateElement] isanchor=%d iscontrol=%d isiframe=%d isplugin=%d",isanchor,iscontrol,isiframe,isplugin)); */
	} else {
		isanchor = iscontrol = isiframe = isplugin = slim_false;
	}
	isoption = (in_event->u.Key.fCurrentFlag & (SLIM_PAGEEVENT_FLAG_AT_OPTION|SLIM_PAGEEVENT_FLAG_AT_OPTGROUP));

	if (isanchor || isoption) {
#ifdef SLIM_CONFIG_REDUCE_MEMSET
		event.u.Object.fParamHolderPix = slim_pix_nil;
		event.u.Object.fCloneProc = slim_nil;
		event.u.Object.fTidyProc = slim_nil;
#else
		slim_memset(&event, 0, sizeof(TPageEvent));
#endif
		event.u.Mouse.fX = event.u.Mouse.fY = event.u.Mouse.fTargetX = event.u.Mouse.fTargetY = 0;
		event.u.Mouse.fTarget = in_element_pix;
		event.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
		event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
		event.u.Mouse.fRelatedTarget = slim_pix_nil;
		event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
		event.u.Mouse.fCurrentFlag = event.u.Object.fEventType->fFlag;
		TPageEditor_InheritInvokerInfo(self, &event, in_event);
		TPageEditor_FireEventAtElement(self, in_element_pix, &event);
	} else if (iscontrol) {
		TPageEditor_EnterControlEditX(self, in_element_pix, in_event, slim_true);
	} else if (isiframe) {
		inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		inline_item = TPageEditor_LocateItem(self, inline_pix);
		iframe_item = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_frame = TPageDepot_LocateItem(depot, iframe_item->fPageFrame);
		pane = page_frame->fBrowserPane;
		TPageDepot_UnlocateItem(depot, iframe_item->fPageFrame);
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		TPageEditor_UnlocateItem(self, inline_pix);
		if (pane) {
			for (;;) {
				if (!TBrowserPane_IsFrameSet(pane)) {
					if (pane->fContent) {
						TBrowserWindow_SetFocus(window, pane, pane->fFocusedEventTarget);
					} else {
						focused_pane = window->fFocusedPane;
						window->fFocusedPane = pane;
						TBrowserWindow_NextSplitFrame(window);
						if (window->fFocusedPane == pane)
							window->fFocusedPane = focused_pane;
					}
					break;
				}
				n = pane->fFrameSetFocusedPane;
				pane = pane->fFirstChild;
				for (i = 0; i < n; i++) {
					if (!pane)
						break;
					pane = pane->fNextSibling;
				}
				if (!pane)
					break;
			}
		}
	} else if (isplugin) {
		/* Ugh!: should make plugin-listener? */
		plugin = TPageEditor_NSPlugin(self);
		plugin_pix = TNSPlugin_ElementPluginPix(plugin, self, in_element_pix);

		TNSPlugin_RequestNativeFocus(plugin, plugin_pix); 
	} else {
		/* otherwise -> action */
#ifdef SLIM_CONFIG_REDUCE_MEMSET
		event.u.Object.fParamHolderPix = slim_pix_nil;
		event.u.Object.fCloneProc = slim_nil;
		event.u.Object.fTidyProc = slim_nil;
#else
		slim_memset(&event, 0, sizeof(TPageEvent));
#endif
		event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_ACTIVATE];
		event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
		TPageEditor_InheritInvokerInfo(self, &event, in_event);
		TPageEditor_FireEventAtElement(self, in_element_pix, &event);
	}
}

void
TPageEditor_MouseOutOver(TPageEditor *self, slim_pix in_pix, slim_pix in_event_pix, TPageEvent *in_event)
{
	TPageEvent event;
	TBrowserPane *pane;
	slim_pix pix, before_this;

	if (in_event) {
		event = *in_event; /* fX, fY, ... */
	} else {
#ifdef SLIM_CONFIG_REDUCE_MEMSET
		event.u.Object.fParamHolderPix = slim_pix_nil;
		event.u.Object.fCloneProc = slim_nil;
		event.u.Object.fTidyProc = slim_nil;
#else
		slim_memset(&event, 0, sizeof(TPageEvent));
#endif
		event.u.Mouse.fX = 0; /* Ugh!: coordinate relative to pane */
		event.u.Mouse.fY = 0;
		event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
		/* Ugh!: others? */
	}
	event.u.Mouse.fButton = SLIM_MOUSEBUTTON_NONE;

	pane = self->fPane->fBrowserWindow->fMouseMovePane;
	if (pane)
		pix = pane->fPageLayout.fPageEditor.fLastMouseMovePix;
	else
		pix = slim_pix_nil;
	if ((pane != self->fPane) || (pix != in_pix)) {
		before_this = in_event_pix ? TPageDepot_NextItem(TPageEditor_PageDepot(self), in_event_pix) : slim_pix_nil;
		if (pane && pix) {
			event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_MOUSEOUT];
			event.u.Mouse.fCurrentFlag = event.u.Mouse.fEventType->fFlag;
			if (pane == self->fPane)
				event.u.Mouse.fRelatedTarget = in_pix;
			else
				event.u.Mouse.fRelatedTarget = slim_pix_nil;
			TPageEditor_FireEventAtElementX(&pane->fPageLayout.fPageEditor, pix, &event, (pane == self->fPane) ? before_this : slim_pix_nil);
		}
		if (in_pix){
			event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_MOUSEOVER];
			event.u.Mouse.fCurrentFlag = event.u.Mouse.fEventType->fFlag;
			if (pane == self->fPane)
				event.u.Mouse.fRelatedTarget = pix;
			else
				event.u.Mouse.fRelatedTarget = slim_pix_nil;
			TPageEditor_FireEventAtElementX(self, in_pix, &event, before_this);
		}
		self->fLastMouseMovePix = in_pix;
		self->fPane->fBrowserWindow->fMouseMovePane = self->fPane;
	}
}

void
TPageEditor_FireEventAtEventTarget(TPageEditor *self, slim_pix in_target_pix, slim_int in_type_id)
{
	TPageDepot *depot;
	TPageEvent event;
	TPageEventTarget *event_target;

	depot = TPageEditor_PageDepot(self);
	event_target = TPageDepot_LocateItem(depot, in_target_pix);
#ifdef SLIM_CONFIG_REDUCE_MEMSET
	event.u.Object.fParamHolderPix = slim_pix_nil;
	event.u.Object.fCloneProc = slim_nil;
	event.u.Object.fTidyProc = slim_nil;
#else
	slim_memset(&event, 0, sizeof(TPageEvent));
#endif
	event.u.Object.fTarget = event_target->fEditorElement;
	event.u.Object.fEventType = &cSlim_PageEventType[in_type_id];
	event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageDepot_UnlocateItem(depot, in_target_pix);
	TPageEditor_FireEventAtElement(self, event.u.Object.fTarget, &event);
}

slim_pix
TPageEditor_KeyTargetElement(TPageEditor *self)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageEventTarget *event_target;
	slim_pix event_target_pix, pix, element_pix;

	pane = self->fPane;
	depot = &pane->fPageDepot;
	if (pane != pane->fBrowserWindow->fFocusedPane)
		return slim_pix_nil;
	event_target_pix = pane->fFocusedEventTarget;
	element_pix = slim_pix_nil;
	if (event_target_pix) {
		event_target = TPageDepot_LocateItem(depot, event_target_pix);
		if (!(event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED))
			element_pix = event_target->fEditorElement;
		TPageDepot_UnlocateItem(depot, event_target_pix);
	}
	if (element_pix == slim_pix_nil) {
		/* post to root element pix */
		pix = TPageEditor_Root(self);
		if (!pix)
			return slim_pix_nil;
		element_pix = TPageEditor_FirstChild(self, pix);
	}
	return element_pix;
}

static slim_pix
TPageEditor_BindedControlElementPix(TPageEditor *self, slim_pix in_event_target_pix)
{
	TPageDepot *depot;
	TPageOutline *outline;
	TOutlineItem_Element *ol_item;
	slim_pix list_pix, info_pix, outline_pix;
	slim_pix listener_pix, control_element_pix;
	TPageEventListener_Label *listener;
	TFixedString name;

	if (in_event_target_pix == slim_pix_nil)
		return slim_pix_nil;
	depot = TPageEditor_PageDepot(self);
	control_element_pix = slim_pix_nil;
	listener_pix = TPageDepot_FindEventListenerByType(depot,
		in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_LABEL);
	if (listener_pix != slim_pix_nil) {
		listener = TPageDepot_LocateItem(depot, listener_pix);
		name = listener->fName;
		control_element_pix = listener->fControlElement;
		TPageDepot_UnlocateItem(depot, listener_pix);
		if (name && control_element_pix == slim_pix_nil) {
			outline = TPageDepot_PageOutline(depot);
			list_pix = TPageOutline_FindNamedElemCSListByFS(outline, name);
			if (list_pix != slim_pix_nil) {
				info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true,
					slim_pix_nil, SLIM_OLGREL_SRC_ID, SLIM_MLAT_EXFLAG_CONTROL, &outline_pix);
				if (info_pix != slim_pix_nil) {
					SLIM_ASSERT(outline_pix != slim_pix_nil);
					ol_item = TPageOutline_LocateItem(outline, outline_pix);
					control_element_pix = ol_item->fEditorElement;
					TPageOutline_UnlocateItem(outline, outline_pix);
					if (control_element_pix != slim_pix_nil) {
						listener = TPageDepot_LocateItem(depot, listener_pix);
						listener->fControlElement = control_element_pix;	/* cache searched control */
						TPageDepot_UnlocateItem(depot, listener_pix);
					}
				}
			}
		}
	}
	return control_element_pix;
}

slim_bool
TPageEditor_NotifyAccessKey(TPageEditor *self, slim_int in_access_key)
{
	TBrowserWindow *window;
	TPageDepot *depot;
	TPageEventTarget *event_target;
	TPageInput_Common *page_input;
	TEditorItem_Element *element;
	TPageEvent event;
	slim_pix pix, element_pix, event_target_pix, control_element_pix, input_pix;
	slim_pix mapanchor_evt_pix, mapanchor_elem_pix = slim_pix_nil;
	slim_int c1, c2, evt_flag, input_type;
	slim_bool change, is_submit_reset = slim_false;

	SLIM_PIX_UNINITIALIZE(element_pix);
	SLIM_PIX_UNINITIALIZE(event_target_pix);

	depot = TPageEditor_PageDepot(self);
	window = self->fPane->fBrowserWindow;
	mapanchor_evt_pix = slim_pix_nil;

	if (self->fPane->fContent == slim_nil
		|| !(depot->fFlag & SLIM_DEPOT_STARTED)
		|| self->fContextRoot == slim_pix_nil
		|| TPageEditor_IsSelectImageMode(self))
		return slim_false;

	if (in_access_key >= 0 && in_access_key <= 0xff)
		c1 = slim_tolower(in_access_key);
	else
		c1 = in_access_key;

	/* process accesskey */
	pix = depot->fEventTargetList;
	pix = TPageDepot_FirstChild(depot, pix);
	while (pix) {
		event_target = TPageDepot_LockItem(depot, pix);
		event_target_pix = pix;
		element_pix = event_target->fEditorElement;
		if (event_target->fAccessKey >= 0 && event_target->fAccessKey <= 0xff)
			c2 = slim_tolower(event_target->fAccessKey);
		else
			c2 = event_target->fAccessKey;
		if (element_pix && (c1 == c2)) {
			/* if label element, redirect event to control element */
			control_element_pix = TPageEditor_BindedControlElementPix(self, event_target_pix);
			if (control_element_pix == slim_pix_nil) {
				TPageDepot_SyncEventTargetRectOne(depot, event_target_pix);
				evt_flag = event_target->fEventTargetFlag;
			} else {
				element = TPageEditor_LocateItem(self, control_element_pix);
				if (element->fEventTarget == slim_pix_nil) {
					TPageDepot_SyncEventTargetRectOne(depot, event_target_pix);
					evt_flag = event_target->fEventTargetFlag;
				} else {
					element_pix = control_element_pix;
					event_target_pix = element->fEventTarget;
					TPageDepot_SyncEventTargetRectOne(depot, event_target_pix);
					event_target = TPageDepot_LocateItem(depot, event_target_pix);
					evt_flag = event_target->fEventTargetFlag;
					TPageDepot_UnlocateItem(depot, event_target_pix);
				}
				TPageEditor_UnlocateItem(self, control_element_pix);
			}

			/* skip disabled or not-tabstoppable event target */
			if ((evt_flag & (/* SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP| */
							 SLIM_PAGEEVENT_TARGET_INVALIDATED|
							 SLIM_PAGEEVENT_TARGET_DISABLED|
							 SLIM_PAGEEVENT_TARGET_DISABLETABSTOP)) == SLIM_FLAG_NONE &&
				(evt_flag & SLIM_PAGEEVENT_TARGET_TABSTOP)) {
				if ((evt_flag & SLIM_PAGEEVENT_TARGET_MAPANCHOR) &&
					(evt_flag & SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP)) {
					/* special: if the mapanchor has no bound rect, skip it at first */
					/* however, save mapanchor pix for the case there is no areainstance (area without usemap) */
					if (mapanchor_evt_pix == slim_pix_nil) {
						mapanchor_evt_pix = event_target_pix;
						mapanchor_elem_pix = element_pix;
					}
				} else {
					/* found */
					TPageDepot_UnlockItem(depot, pix);
					break;
				}
			}
		}
		TPageDepot_UnlockItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}

	if (pix == slim_pix_nil) {
		pix = event_target_pix = mapanchor_evt_pix;
		if (pix)
			element_pix = mapanchor_elem_pix;
	}
	if (pix) {
		input_pix = slim_pix_nil;
		if (element_pix) {
			TPageEditor_ElementAWSControl(self, element_pix, &input_pix);
			if (input_pix == slim_pix_nil)
				input_pix = TPageEditor_FindButtonPageInputPix(self, element_pix);
		}
		if (input_pix) {
			page_input = TPageDepot_LocateItem(TPageEditor_PageDepot(self), input_pix);
			input_type = page_input->fControlType;
			TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), input_pix);
			switch (input_type) {
			case SLIM_PAGEINPUT_SUBMIT:
			case SLIM_PAGEINPUT_RESET:
			case SLIM_PAGEINPUT_IMAGE:
				is_submit_reset = slim_true;
				break;
			default:
				break;
			}
		}

		/* first of all, set focus on it */
		if (is_submit_reset && TPageEditor_Browser(self)->fPref.fAccesskeyFocusOnlySubmitReset) {
			TBrowserWindow_SetFocusX(window, self->fPane, event_target_pix, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
		} else {
			change = TBrowserWindow_SetFocusX(window, self->fPane, event_target_pix, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL|
				SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT|SLIM_WINDOW_SETFOCUS_FLAG_CLICK);
			if (!change) {
				if (input_pix != slim_pix_nil) {
					/* control/button */
					/* onclick (cancellable) -> activate/submit/reset */
					TPageEditor_EnterControlEdit(self, element_pix, slim_true);
				} else {
					/* other, anchor/area */
					/* onclick (cancellable) -> activate */
#ifdef SLIM_CONFIG_REDUCE_MEMSET
					event.u.Object.fParamHolderPix = slim_pix_nil;
					event.u.Object.fCloneProc = slim_nil;
					event.u.Object.fTidyProc = slim_nil;
#else
					slim_memset(&event, 0, sizeof(TPageEvent));
#endif
					event.u.Mouse.fX = event.u.Mouse.fY = event.u.Mouse.fTargetX = event.u.Mouse.fTargetY = 0;
					event.u.Mouse.fTarget = element_pix;
					event.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
					event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
					event.u.Mouse.fRelatedTarget = slim_pix_nil;
					event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
					event.u.Mouse.fCurrentFlag = event.u.Object.fEventType->fFlag;
					TPageEditor_FireEventAtElement(self, element_pix, &event);
				}
			}
		}
		return slim_true;
	}
	return slim_false;
}

void
TPageEditor_SelectTextByDragging(TPageEditor *self, slim_pix in_element_pix, slim_int in_x, slim_int in_y)
{
	TRect r;
	slim_int dx, dy;
	slim_bool scrolled;

	TPageLayout_ContentRect(self->fPageLayout, &r);
	if (!TRect_IsPointIn(&r, in_x, in_y)) {
		dx = 0; dy = 0;
		if (in_y < r.fY)
			dy = -r.fHeight / 5; /* Ugh!: pref */
		else if (r.fY + r.fHeight < in_y)
			dy = r.fHeight / 5; /* Ugh!: pref */
		if (in_x < r.fX)
			dx = -r.fWidth / 5; /* Ugh!: pref */
		else if (r.fX + r.fWidth < in_x)
			dx = r.fWidth / 5; /* Ugh!: pref */
		TPageLayout_ScrollBy(self->fPageLayout, dx, dy);
		scrolled = slim_true;
	} else {
		scrolled = slim_false;
	}
	TPageEditor_ProceedTextSelection(self, in_x, in_y);
	if ((self->fEditorFlag & SLIM_EDITOR_MOUSEDRAGGING) == SLIM_FLAG_NONE) {
		if (scrolled || self->fPane->fPageLayout.fPageEditor.fLastMouseDownPix != in_element_pix) {
			self->fEditorFlag |= SLIM_EDITOR_MOUSEDRAGGING;
		} else {
			dx = in_x - self->fPane->fLastMouseDownX;
			dy = in_y - self->fPane->fLastMouseDownY;
			if (dx * dx + dy * dy > self->fClass->fMouseDragThreshold * self->fClass->fMouseDragThreshold)
				self->fEditorFlag |= SLIM_EDITOR_MOUSEDRAGGING;
		}
	}
}

static slim_pix
TPageEditor_FindEventTarget(TPageEditor *self, slim_pix in_usemap_element_pix, slim_pix in_area_element_pix)
{
	TPageDepot *depot;
	TPageEventTarget *event_target;
	TEditorItem_Element *element;
	slim_int evt_flag;
	slim_pix event_target_pix, element_pix;

	if (in_usemap_element_pix == slim_pix_nil || in_area_element_pix == slim_pix_nil)
		return slim_pix_nil;

	depot = TPageEditor_PageDepot(self);
	element_pix = in_usemap_element_pix;
	if (in_usemap_element_pix != in_area_element_pix) {
		/* search area instance */
		element = TPageEditor_LocateItem(self, element_pix);
		event_target_pix = element->fEventTarget;	/* usemap (img) event target */
		TPageEditor_UnlocateItem(self, element_pix);
		if (event_target_pix != slim_pix_nil)
			event_target_pix = TPageDepot_PrevItem(depot, event_target_pix);
		for (;;) {
			if (event_target_pix == slim_pix_nil)
				break;
			event_target = TPageDepot_LocateItem(depot, event_target_pix);
			evt_flag = event_target->fEventTargetFlag;
			element_pix = event_target->fEditorElement;
			TPageDepot_UnlocateItem(depot, event_target_pix);
			if (!(evt_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)) {
				event_target_pix = slim_pix_nil;
				break;
			}
			if (element_pix == in_area_element_pix)
				return event_target_pix;	/* area instance event target is found */
			event_target_pix = TPageDepot_PrevItem(depot, event_target_pix);
		}
	}

	element_pix = in_usemap_element_pix;
	while (element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(self, element_pix);
		if (element->fType->fID == SLIM_EDITOR_TYPEID_ROOT){
			TPageEditor_UnlocateItem(self, element_pix);
			break;
		}
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(self, element_pix);
		if (event_target_pix) {
			event_target = TPageDepot_LocateItem(depot, event_target_pix);
			evt_flag = event_target->fEventTargetFlag;
			TPageDepot_UnlocateItem(depot, event_target_pix);
			if ((evt_flag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
				return event_target_pix;
		}
		element_pix = TPageEditor_ParentItem(self, element_pix);
	}
	return slim_pix_nil;
}

static slim_pix
TPageEditor_FindElementByPageInput(TPageEditor *self, slim_pix in_page_input,
								   slim_int in_option_index, slim_opaque in_awsoptgroup,
								   slim_pix *out_inline_pix, slim_pix *out_box_pix, slim_bool *out_disabled)
{
	TPageDepot *depot;
	TPageInput *page_input;
	TEditorItem_Inline *inline_item;
	TOutlineItem_Element *item;
	slim_pix outline_pix, element_pix, opt_pix;
	slim_int input_type;

	*out_inline_pix = *out_box_pix = slim_pix_nil;
	depot = TPageEditor_PageDepot(self);
	page_input = TPageDepot_LocateItem(depot, in_page_input);
	*out_disabled = (page_input->uCommon.fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED);
	outline_pix = page_input->uCommon.fOutlinePix;
	input_type = page_input->uCommon.fControlType;
	TPageDepot_UnlocateItem(depot, in_page_input);

	if (input_type == SLIM_PAGEINPUT_SELECT) {
		if (in_option_index >= 0) {
			SLIM_ASSERT(in_awsoptgroup == slim_nil);
			opt_pix = TPageDepot_NthOption(depot, in_page_input, in_option_index);
		} else if (in_awsoptgroup) {
			opt_pix = TPageDepot_FindOptGroupPix(depot, in_page_input, in_awsoptgroup);
		} else {
			opt_pix = slim_pix_nil;
		}
		if (opt_pix) {
			page_input = TPageDepot_LocateItem(depot, opt_pix);
			if (page_input->uCommon.fOutlinePix)
				outline_pix = page_input->uCommon.fOutlinePix;
			TPageDepot_UnlocateItem(depot, opt_pix);
		}
	}
	if (outline_pix == slim_pix_nil)
		return slim_pix_nil;

	item = TPageOutline_LocateItem(TPageEditor_PageOutline(self), outline_pix);
	element_pix = item->fEditorElement;
	TPageOutline_UnlocateItem(TPageEditor_PageOutline(self), outline_pix);
	if (element_pix != slim_pix_nil) {
		*out_inline_pix = TPageEditor_ElementBoxPix(self, element_pix);
		if (*out_inline_pix != slim_pix_nil) {
			inline_item = TPageEditor_LocateItem(self, *out_inline_pix);
			SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
			*out_box_pix = inline_item->fParagraphItem;
			TPageEditor_UnlocateItem(self, *out_inline_pix);
		}
	}
	return element_pix;
}

static void
TPageEvent_SetParamByAWSEvent(TPageEvent *self, TAWSEvent *in_event, slim_int in_type_id)
{
	self->u.Object.fEventType = &cSlim_PageEventType[in_type_id];
	self->u.Object.fEventTypeName = slim_nil;
	self->u.Object.fCurrentFlag = self->u.Object.fEventType->fFlag;
	if (in_event->fPageInputPix) {
		self->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL;
		if (in_event->fOptionIndex >= 0)
			self->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_AT_OPTION;
		else if (in_event->fAWSOptGroup)
			self->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_AT_OPTGROUP;
	}
	self->u.Object.fParamHolderPix = in_event->fParamHolderPix;
}

static void
TPageEditor_InitPageMouseEvent(TPageEditor *self, slim_bool in_pane_started, TAWSEvent *in_event,
	TPageEvent *out_event, slim_pix *out_element_pix, slim_pix *out_usemap_element_pix, slim_pix *out_box_pix)
{
	slim_pix pix, usemap_element_pix, element_pix, inline_pix;
	TRect r;
	slim_int dx, dy;
	slim_bool disabled = slim_false;

	out_event->u.Mouse.fX = out_event->u.Mouse.fTargetX
		= out_event->u.Mouse.fDocumentX = out_event->u.Mouse.fScreenX
		= in_event->fX;
	out_event->u.Mouse.fY = out_event->u.Mouse.fTargetY
		= out_event->u.Mouse.fDocumentY = out_event->u.Mouse.fScreenY
		= in_event->fY;
	out_event->u.Mouse.fRelatedTarget = slim_pix_nil;
	out_event->u.Mouse.fButton = in_event->fButton;
	out_event->u.Mouse.fModifiers = in_event->fModifiers;
	out_event->u.Mouse.fWheelDelta = in_event->fWheelDelta;
	out_event->u.Mouse.fDetail = in_event->fDetail;
	if (TBrowserPane_AWSGetPanePosition(self->fPane, slim_nil, SLIM_FLAG_NONE, &dx, &dy)) {
		out_event->u.Mouse.fScreenX += dx;
		out_event->u.Mouse.fScreenY += dy;
	}
	*out_element_pix = slim_pix_nil;
	*out_usemap_element_pix = slim_pix_nil;
	*out_box_pix = slim_pix_nil;
	if (!in_pane_started) {
		if (in_event->fType == SLIM_EVENT_MOUSEMOVE && in_event->fPageInputPix == slim_pix_nil) {
			TPageEditor_AdjustCursor(self, slim_pix_nil, slim_pix_nil, in_event, out_event);
		}
		return;
	}

	element_pix = usemap_element_pix = pix = slim_pix_nil;
	if (in_event->fPageInputPix) {
		element_pix = TPageEditor_FindElementByPageInput(self, in_event->fPageInputPix,
			in_event->fOptionIndex, in_event->fAWSOptGroup, &inline_pix, &pix, &disabled);
		usemap_element_pix = element_pix;

		if (pix != slim_pix_nil) {
			SLIM_ASSERT(inline_pix != slim_pix_nil);
			/* dx and dy are re-initialized by TPageEditor_InlineRelativeOffsetToParagraph(). */
			TPageEditor_InlineRelativeOffsetToParagraph(self, inline_pix, &dx, &dy);
			TPageEditor_TransCoordToDoc(self, pix, &dx, &dy);
			out_event->u.Mouse.fDocumentX += dx;
			out_event->u.Mouse.fDocumentY += dy;

			dx -= self->fPageLayout->fDisplayLeft;
			dy -= self->fPageLayout->fDisplayTop;
			out_event->u.Mouse.fX += dx;
			out_event->u.Mouse.fY += dy;
			out_event->u.Mouse.fScreenX += dx;
			out_event->u.Mouse.fScreenY += dy;			
		} else {
			out_event->u.Mouse.fDocumentX += self->fPageLayout->fDisplayLeft;
			out_event->u.Mouse.fDocumentY += self->fPageLayout->fDisplayTop;
		}
	} else {
		pix = TPageEditor_FindItemAtXY(self, in_event->fX, in_event->fY, &r);
		if (pix) {
			out_event->u.Mouse.fTargetX -= r.fX;
			out_event->u.Mouse.fTargetY -= r.fY;
			usemap_element_pix = TPageEditor_FindElementByBoxX(self, pix, 0, 0, slim_false);
			element_pix = TPageEditor_CheckUseMap(self, usemap_element_pix, out_event->u.Mouse.fTargetX, out_event->u.Mouse.fTargetY);
		} else {
			/* Ugh!: should blur focus? */
		}
		out_event->u.Mouse.fDocumentX += self->fPageLayout->fDisplayLeft;
		out_event->u.Mouse.fDocumentY += self->fPageLayout->fDisplayTop;
	}
	switch (in_event->fType) {
	case SLIM_EVENT_CLICK:
		if ((self->fEditorFlag & SLIM_EDITOR_MOUSEDOWNPASSED) == SLIM_FLAG_NONE) {
			disabled = slim_true;
			break;
		}
		/* fall through */
	case SLIM_EVENT_DBLCLICK:
		if (self->fNextClickEventElementPix == slim_pix_nil) {
			disabled = slim_true;
		} else {
			element_pix = self->fNextClickEventElementPix;
		}
		break;
	default:
		break;
	}
	if (!disabled) {
		*out_element_pix = element_pix;
		*out_usemap_element_pix = usemap_element_pix;
		*out_box_pix = pix;
		/* 'pix' is invalid after FireEvent() because some event listeners call TPageEditor_FormatAll() */
	}
	if (in_event->fType == SLIM_EVENT_MOUSEMOVE) {
		TPageEditor_AdjustCursor(self, element_pix, pix, in_event, out_event);
	}
}

static slim_bool
TPageEditor_NotifyPluginEvent(TPageEditor *self, slim_pix in_element_pix, TAWSEvent *in_event, slim_bool in_is_mouse)
{
	TNSPlugin *nsplugin;
	slim_pix plugin_pix;

	/* Notify AWSEvent of mouse to window-less plugin */
	nsplugin = TPageEditor_NSPlugin(self);
	plugin_pix = TNSPlugin_ElementPluginPix(nsplugin, self, in_element_pix);
	if (plugin_pix != slim_pix_nil &&
		TNSPlugin_IsWindowLess(nsplugin, plugin_pix)) {
		if (in_event->fType == SLIM_EVENT_MOUSEDOWN)
			self->fFocusedPluginPix = in_element_pix;
		return TNSPlugin_HandleEvent2(nsplugin, plugin_pix, in_event, slim_true);
	} else {
		if (in_event->fType == SLIM_EVENT_MOUSEDOWN)
			self->fFocusedPluginPix = slim_pix_nil;
		return slim_false;
	}
}

static void
TPageEditor_FireAWSEvent(TPageEditor *self, slim_bool in_pane_started, TAWSEvent *in_event)
{
	slim_pix element_pix, usemap_element_pix, pix;
	TPageEvent event;
	slim_int type_id;
	TPageDepot *depot = TPageEditor_PageDepot(self);
	
#ifdef SLIM_CONFIG_REDUCE_MEMSET
	event.u.Object.fCloneProc = slim_nil;
	event.u.Object.fTidyProc = slim_nil;
#else
	slim_memset(&event, 0, sizeof(TPageEvent));
#endif
	switch(in_event->fType) {
	case SLIM_EVENT_MOUSEDOWN:
		type_id = SLIM_PAGEEVENT_TYPEID_MOUSEDOWN;
		break;
	case SLIM_EVENT_MOUSEUP:
		type_id = SLIM_PAGEEVENT_TYPEID_MOUSEUP;
		break;
	case SLIM_EVENT_CLICK:
		type_id = SLIM_PAGEEVENT_TYPEID_CLICK;
		break;
	case SLIM_EVENT_MOUSEMOVE:
		type_id = SLIM_PAGEEVENT_TYPEID_MOUSEMOVE;
		break;
	case SLIM_EVENT_MOUSEWHEEL:
		type_id = SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL;
		break;
	case SLIM_EVENT_DBLCLICK:
		type_id = SLIM_PAGEEVENT_TYPEID_DBLCLICK;
		break;
	case SLIM_EVENT_CONTEXTMENU:
		type_id = SLIM_PAGEEVENT_TYPEID_CONTEXTMENU;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	TPageEvent_SetParamByAWSEvent(&event, in_event, type_id);
	if (!in_pane_started) {
		TPageEditor_InitPageMouseEvent(self, in_pane_started, in_event, &event, &element_pix, &usemap_element_pix, &pix);
		TPageEditor_FireEventAtElementX(self, element_pix, &event, slim_pix_nil);
		return;
	}
	event.u.Object.fTarget = slim_pix_nil;
	TPageDepot_RegisterAWSEvent(depot, in_event, &event);
}

void
TPageEditor_PrepareEventProgress(TPageEditor *self, slim_pix in_event_pix, TAWSEvent *in_event, TPageEvent *out_event)
{
	TBrowserWindow *window;
	TPageDepot *depot = TPageEditor_PageDepot(self);
	slim_pix element_pix, usemap_element_pix, pix, event_target_pix;
	TPageEvent pageevent;

	switch(in_event->fType) {
	case SLIM_EVENT_MOUSEDOWN:
		TPageEditor_InitPageMouseEvent(self, slim_true, in_event, out_event, &element_pix, &usemap_element_pix, &pix);
		out_event->u.Object.fTarget = element_pix;
		TPageDepot_InitPageEventState(depot, out_event);

		if (in_event->fButton == SLIM_MOUSEBUTTON_LEFT) {
			self->fNextClickEventElementPix = element_pix;
			self->fEditorFlag |= SLIM_EDITOR_MOUSEDOWNPASSED;
		}

		if (element_pix != slim_pix_nil)
			TPageEditor_NotifyPluginEvent(self, element_pix, in_event, slim_true);

		/* usually, MouseDown causes focus change after onMouseDown if target is tabstoppable */
		/* It is difficult to focus an anchor as onClick default event,
		    because the focus should be blured if no focused item is. */
		event_target_pix = TPageEditor_FindEventTarget(self, usemap_element_pix, element_pix);
		window = self->fPane->fBrowserWindow;

		if (self->fPane->fFocusedEventTarget != event_target_pix)
		{
			/* no focused item, it blur the focus */
			TBrowserWindow_SetFocus(window, self->fPane, event_target_pix);
			/* Focus is set. Now we press the OK button. */
			TPageEditor_FireAWSEvent(self, slim_true, in_event);
			break;
		}
		else {
			/* no focused item, it blur the focus */
			TBrowserWindow_SetFocus(window, self->fPane, event_target_pix);
		}
		
		if (event_target_pix) {
				TPageEditor_EnterControlEdit(self, element_pix, slim_false);
		} else {
			SLIM_LOG_FUNCENTER(AWS, EnterControlEdit, 0, ("slim_nil (TPageEditor_NotifyUIEvent)"));
			(TPageEditor_AWSIF(self)->fEnterControlEditProc)(self->fPane->fAWSPane, slim_nil);
			SLIM_LOG_FUNCEXIT((""));
		}
		break;
	case SLIM_EVENT_MOUSEUP:
		TPageEditor_InitPageMouseEvent(self, slim_true, in_event, out_event, &element_pix, &usemap_element_pix, &pix);
		out_event->u.Object.fTarget = element_pix;
		TPageDepot_InitPageEventState(depot, out_event);
		if (in_event->fButton == SLIM_MOUSEBUTTON_LEFT) {
			if (self->fNextClickEventElementPix == element_pix) {
				if (element_pix != slim_pix_nil)
					TPageEditor_NotifyPluginEvent(self, element_pix, in_event, slim_true);

				if (depot->fClass->fFlag & SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK) {
					slim_memcpy(&pageevent, out_event, sizeof(TPageEvent));
					TPageEvent_SetParamByAWSEvent(&pageevent, in_event, SLIM_PAGEEVENT_TYPEID_CLICK);
					TPageEditor_FireEventAtElementX(self, element_pix, &pageevent, in_event_pix);
				}
			} else {
				self->fNextClickEventElementPix = slim_pix_nil;
			}
		}

		/* no mouse move event device, convert mouse down -> mouse over, mouse up -> mouse out */
		/* mouse out from it to slim_pix_nil */
		if (self->fClass->fFlag & SLIM_EDITOR_FLAG_NO_MOUSE_MOVE)
			TPageEditor_MouseOutOver(self, slim_pix_nil, in_event_pix, out_event);
		break;
	case SLIM_EVENT_CLICK:
		TPageEditor_InitPageMouseEvent(self, slim_true, in_event, out_event, &element_pix, &usemap_element_pix, &pix);
		out_event->u.Object.fTarget = element_pix;
		TPageDepot_InitPageEventState(depot, out_event);

		if (in_event->fButton == SLIM_MOUSEBUTTON_LEFT) {
			self->fEditorFlag &= ~SLIM_EDITOR_MOUSEDOWNPASSED;
		} else {
			SLIM_ASSERT(!(self->fEditorFlag & SLIM_EDITOR_MOUSEDOWNPASSED));
		}

		if (element_pix != slim_pix_nil)
			TPageEditor_NotifyPluginEvent(self, element_pix, in_event, slim_true);
		break;
	case SLIM_EVENT_MOUSEMOVE:
		TPageEditor_InitPageMouseEvent(self, slim_true, in_event, out_event, &element_pix, &usemap_element_pix, &pix);
		out_event->u.Object.fTarget = element_pix;
		TPageDepot_InitPageEventState(depot, out_event);

		if (element_pix != slim_pix_nil)
			TPageEditor_NotifyPluginEvent(self, element_pix, in_event, slim_true);

		/* mouse out or mouse over */
		if (element_pix)
			TPageEditor_MouseOutOver(self, element_pix, in_event_pix, out_event);
		break;
	case SLIM_EVENT_MOUSEWHEEL:
	case SLIM_EVENT_DBLCLICK:
	case SLIM_EVENT_CONTEXTMENU:
		TPageEditor_InitPageMouseEvent(self, slim_true, in_event, out_event, &element_pix, &usemap_element_pix, &pix);
		out_event->u.Object.fTarget = element_pix;
		TPageDepot_InitPageEventState(depot, out_event);
		if (element_pix != slim_pix_nil)
			TPageEditor_NotifyPluginEvent(self, element_pix, in_event, slim_true);
		break;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TPageEditor_NotifyUIEvent(TPageEditor *self, TAWSEvent *in_event)
{
	TPageEvent event;
	slim_pix element_pix, select_element_pix, usemap_element_pix;
	slim_pix pix, inline_pix;
	TPageDepot *depot;
	TPageInput_Common *page_input;
	TOutlineItem_Element *item;
	slim_int type;
	slim_bool ok, nomouse, disabled;

	depot = TPageEditor_PageDepot(self);
	ok = (self->fPane->fContent && (depot->fFlag & SLIM_DEPOT_STARTED) && self->fContextRoot);
	nomouse = TPageEditor_BrowserPref(self)->fPDConfig & SLIM_EDITOR_FLAG_NO_POINTING_DEVICE;
#ifdef SLIM_CONFIG_REDUCE_MEMSET
	event.u.Object.fParamHolderPix = slim_pix_nil;
	event.u.Object.fCloneProc = slim_nil;
	event.u.Object.fTidyProc = slim_nil;
#else
	slim_memset(&event, 0, sizeof(TPageEvent));
#endif
	event.u.Object.fX = in_event->fX;
	event.u.Object.fY = in_event->fY;

	switch (in_event->fType){
	case SLIM_EVENT_MOUSEDOWN:
		if (nomouse)
			break;
		/* no mouse move event device, convert mouse down -> mouse over, mouse up -> mouse out */
		/* mouse over on it */
		if (ok && self->fClass->fFlag & SLIM_EDITOR_FLAG_NO_MOUSE_MOVE) {
			TPageEditor_InitPageMouseEvent(self, ok, in_event, &event, &element_pix, &usemap_element_pix, &pix);
			TPageEditor_MouseOutOver(self, element_pix, slim_pix_nil, &event);
		}
		TPageEditor_FireAWSEvent(self, ok, in_event);
		break;

	case SLIM_EVENT_MOUSEUP:
		if (nomouse)
			break;
		TPageEditor_FireAWSEvent(self, ok, in_event);
		break;

	case SLIM_EVENT_CLICK:
		if (nomouse)
			break;

		SLIM_ASSERT(!(depot->fClass->fFlag & SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK));
		if (!(depot->fClass->fFlag & SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK)) {
			TPageEditor_FireAWSEvent(self, ok, in_event);
		}
		break;

	case SLIM_EVENT_MOUSEDRAG:
		SLIM_ASSERT(slim_false);
		in_event->fType = SLIM_EVENT_MOUSEMOVE;	/* Ugh!: */
		in_event->fModifiers |= SLIM_MOUSE_LEFT_MASK;	/* Ugh!: */
		/* fall through */
	case SLIM_EVENT_MOUSEMOVE:
	case SLIM_EVENT_MOUSEWHEEL:
	case SLIM_EVENT_DBLCLICK:
	case SLIM_EVENT_CONTEXTMENU:
		if (nomouse)
			break;
		TPageEditor_FireAWSEvent(self, ok, in_event);
		break;

	case SLIM_EVENT_KEYPRESS:
		if (!ok || TPageEditor_IsSelectImageMode(self)) {
			element_pix = slim_pix_nil;
		} else if (self->fFocusedPluginPix != slim_pix_nil) {
			if (TPageEditor_NotifyPluginEvent(self, self->fFocusedPluginPix, in_event, slim_false))
				break; /* DOM and app handler won't be notified */
			break; /* not implemented: fire DOM event but doesn't take
					  default action */
		} else if (in_event->fPageInputPix) {
			element_pix = TPageEditor_FindElementByPageInput(self, in_event->fPageInputPix,
				in_event->fOptionIndex, in_event->fAWSOptGroup, &inline_pix, &pix, &disabled);
			if (disabled)
				element_pix = slim_pix_nil;
		} else {
			element_pix = TPageEditor_KeyTargetElement(self);
		}
		if (in_event->fKeyCode != SLIM_AWS_VK_UNDEFINED) {
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYDOWN);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			TPageEditor_FireEventAtElementX(self, element_pix, &event, slim_pix_nil);
		}
		if (in_event->fKeyChar != SLIM_CHAR_UNDEFINED) {
			/* fire keypress */
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYPRESS);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			TPageEditor_FireEventAtElementX(self, element_pix, &event, slim_pix_nil);
		}

		break;

	case SLIM_EVENT_KEYRELEASE:
		if (!ok || TPageEditor_IsSelectImageMode(self)) {
			element_pix = slim_pix_nil;
		} else if (self->fFocusedPluginPix != slim_pix_nil) {
			if (TPageEditor_NotifyPluginEvent(self, self->fFocusedPluginPix, in_event, slim_false))
				break; /* DOM and app handler won't be notified */
			break; /* not implemented: fire DOM event but doesn't take
					  default action */
		} else if (in_event->fPageInputPix) {
			element_pix = TPageEditor_FindElementByPageInput(self, in_event->fPageInputPix,
				in_event->fOptionIndex, in_event->fAWSOptGroup, &inline_pix, &pix, &disabled);
			if (disabled)
				element_pix = slim_pix_nil;
		} else {
			element_pix = TPageEditor_KeyTargetElement(self);
		}
		/* fire keyup event */
		if (in_event->fKeyCode != SLIM_AWS_VK_UNDEFINED) {
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYUP);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			TPageEditor_FireEventAtElementX(self, element_pix, &event, slim_pix_nil);
		}

		break;

	case SLIM_EVENT_PICK:
		if (in_event->fPageInputPix) {
			slim_pix outline_pix;
			page_input = TPageDepot_LocateItem(depot, in_event->fPageInputPix);
			type = page_input->fControlType;
			outline_pix = page_input->fOutlinePix;
			TPageDepot_UnlocateItem(depot, in_event->fPageInputPix);
			if (type == SLIM_PAGEINPUT_SELECT && outline_pix != slim_pix_nil) {
				item = TPageOutline_LocateItem(TPageEditor_PageOutline(self), outline_pix);
				select_element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(TPageEditor_PageOutline(self), outline_pix);
				if (select_element_pix) {
					if (TPageDepot_CheckChangeInputValue(depot, in_event->fPageInputPix)) {
						event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CHANGE];
						event.u.Object.fCurrentFlag = (event.u.Object.fEventType->fFlag  |
													   SLIM_PAGEEVENT_FLAG_SELECT_CHANGE |
													   SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL );
						TPageEditor_FireEventAtElement(self, select_element_pix, &event);
					}
#ifdef SLIM_CONFIG_USE_WML
					event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_PICK];
					event.u.Object.fCurrentFlag = (event.u.Object.fEventType->fFlag |
												   SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL);
					TPageEditor_FireEventAtElement(self, select_element_pix, &event);
#endif
				}
			}
		}

		break;

#ifdef SLIM_CONFIG_USE_WML
	case SLIM_EVENT_WML_ACTION:
		if (ok && in_event->fPageInputPix) {
			event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_WML_ACTION];
			event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag | SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL;
			TPageEditor_FireEventAtElement(self, in_event->fPageInputPix, &event);
		}

		break;
#endif
	}
}

slim_int
TPageEditor_EventDefaultAction(TPageEditor *self, TPageEvent *in_event, slim_int *out_sleep)
{
	TPageEvent event, event2, *page_event;
	slim_pix element_pix, input_pix, event_target_pix, event_pix, form_pix;
	slim_pix control_element_pix;
	TOutlineItem_Element *item;
	TPageInput_Common *page_input;
	TPageForm *page_form;
	TPageDepot *depot;
	TPageEventTarget *target;
	TPageDepot *target_depot;
	TBrowserWindow *window;
	TBrowserPane *target_pane;
	TEditorItem_Element *element;
	slim_int poll = SLIM_POLL_DONE, sleep;
	slim_bool canceled, change, clickable, submit_xy;

	*out_sleep = SLIM_INT_MAX;
	event = *in_event;
	depot = TPageEditor_PageDepot(self);
	window = self->fPane->fBrowserWindow;
	element_pix = event.u.Object.fTarget;
	input_pix = slim_pix_nil;

	if (element_pix) {
		TPageEditor_ElementAWSControl(self, element_pix, &input_pix);
		if (input_pix == slim_pix_nil)
			input_pix = TPageEditor_FindButtonPageInputPix(self, element_pix);
	}

	if (self->fClass->fEventDefaultActionProc)
		canceled = (*self->fClass->fEventDefaultActionProc)(self, &event, input_pix, slim_pix_nil);
	else
		canceled = (in_event->u.Object.fCurrentFlag & (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED))
			== (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED);

	switch(event.u.Object.fEventType->fID) {
	case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
		if (event.u.Mouse.fButton != SLIM_MOUSEBUTTON_LEFT)
			break;
		if (self->fContextRoot == slim_pix_nil)
			break;
		if (self->fPane->fContent == slim_nil)
			break;

		self->fEditorFlag &= ~SLIM_EDITOR_MOUSEDRAGGING;
		if (canceled || input_pix != slim_pix_nil) {
			TPageEditor_SelectNone(self, slim_true);
		} else {
			TPageEditor_StartTextSelection(self, event.u.Mouse.fX, event.u.Mouse.fY);
		}
		self->fLastMouseDownPix = element_pix;
		self->fPane->fBrowserWindow->fMouseDownPane = self->fPane;
		self->fPane->fLastMouseDownX = event.u.Mouse.fX;
		self->fPane->fLastMouseDownY = event.u.Mouse.fY;
		break;

	case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
		if (event.u.Mouse.fButton != SLIM_MOUSEBUTTON_LEFT)
			break;
		if (self->fContextRoot == slim_pix_nil)
			break;
		if (self->fPane->fContent == slim_nil)
			break;

		self->fEditorFlag &= ~SLIM_EDITOR_MOUSEDRAGGING;
		self->fLastMouseDownPix = slim_pix_nil;
		break;

	case SLIM_PAGEEVENT_TYPEID_MOUSEMOVE:
		if (!(event.u.Mouse.fModifiers & SLIM_MOUSE_LEFT_MASK))
			break;
		if (input_pix != slim_pix_nil)
			break;
		if (self->fContextRoot == slim_pix_nil)
			break;
		if (self->fPane->fContent == slim_nil)
			break;

		TPageEditor_SelectTextByDragging(self, element_pix, event.u.Mouse.fX, event.u.Mouse.fY);
		break;

	case SLIM_PAGEEVENT_TYPEID_CLICK:
		if (canceled)
			break;
		if (element_pix == slim_pix_nil)
			break;
		if (event.u.Mouse.fButton != SLIM_MOUSEBUTTON_LEFT)
			break;

		element = TPageEditor_LocateItem(self, element_pix);
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(self, element_pix);
		if (event_target_pix) {
			control_element_pix = TPageEditor_BindedControlElementPix(self, event_target_pix);
			if (control_element_pix) {
				/* if target is label, focus and click the binded control */
				element = TPageEditor_LocateItem(self, control_element_pix);
				if (element->fEventTarget != slim_pix_nil) {
					event_target_pix = element->fEventTarget;
					target = TPageDepot_LocateItem(depot, event_target_pix);
					clickable = ((target->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE)
										== SLIM_PAGEEVENT_TARGET_TABSTOP)
									&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)target);
					TPageDepot_UnlocateItem(depot, event_target_pix);
				} else {
					event_target_pix = slim_pix_nil;
					clickable = slim_false;
				}
				TPageEditor_UnlocateItem(self, control_element_pix);
				if (event_target_pix && clickable) {
#ifdef SLIM_CONFIG_REDUCE_MEMSET
					event2.u.Object.fParamHolderPix = slim_pix_nil;
					event2.u.Object.fCloneProc = slim_nil;
					event2.u.Object.fTidyProc = slim_nil;
#else
					slim_memset(&event2, 0, sizeof(TPageEvent));
#endif
					event2.u.Mouse.fX = event2.u.Mouse.fY = event2.u.Mouse.fTargetX = event2.u.Mouse.fTargetY = 0;
					event2.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
					event2.u.Mouse.fModifiers = SLIM_FLAG_NONE;
					event2.u.Mouse.fRelatedTarget = slim_pix_nil;
					event2.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
					event2.u.Mouse.fCurrentFlag = event2.u.Mouse.fEventType->fFlag;
					TPageEditor_InheritInvokerInfo(self, &event2, &event);
					TPageEditor_FireEventAtElement(self, control_element_pix, &event2);

					change = TBrowserWindow_SetFocusX(window, self->fPane, event_target_pix, 0, 0,
						SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL|SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT);
					if (!change)
						TPageEditor_EnterControlEdit(self, control_element_pix, slim_false);
				}
				break;
			} else if (input_pix != slim_pix_nil) {
				/* if target is submit or reset, fire it again */
				page_input = TPageDepot_LockItem(depot, input_pix);
				if ((page_input->fFormPix != slim_pix_nil) &&
					!(page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {
					if ((page_input->fControlType == SLIM_PAGEINPUT_RESET) ||
						   	(page_input->fControlType == SLIM_PAGEINPUT_SUBMIT) || (page_input->fControlType == SLIM_PAGEINPUT_IMAGE)) {
						page_form = TPageDepot_LocateItem(depot, page_input->fFormPix);
#ifdef SLIM_CONFIG_REDUCE_MEMSET
						event2.u.Object.fParamHolderPix = slim_pix_nil;
						event2.u.Object.fTidyProc = slim_nil;
						event2.u.Object.fCloneProc = slim_nil;
#else
						slim_memset(&event2, 0, sizeof(TPageEvent));
#endif
						event2.u.Object.fTarget = page_form->fEditorElement;
						if (page_input->fControlType == SLIM_PAGEINPUT_RESET) {
							event2.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_RESET];
						} else {
							event2.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_SUBMIT];
						}
						event2.u.Object.fCurrentFlag = event2.u.Object.fEventType->fFlag;
						event2.u.Object.fX = event.u.Object.fX;
						event2.u.Object.fY = event.u.Object.fY;
						event2.u.Object.fTargetX = event.u.Object.fTargetX;
						event2.u.Object.fTargetY = event.u.Object.fTargetY;
						event2.u.Form.fForm = TPageDepot_ParentItem(depot, input_pix);
						event2.u.Form.fFiredInput = input_pix;
						TPageDepot_UnlocateItem(depot, page_input->fFormPix);
						TPageEditor_InheritInvokerInfo(self, &event2, &event);
						TPageEditor_FireEventAtElement(self, event2.u.Object.fTarget, &event2);
					}
				}
				TPageDepot_UnlockItem(depot, input_pix);
				break;
			}
		}

		/* otherwise -> action */
#ifdef SLIM_CONFIG_REDUCE_MEMSET
		event2.u.Object.fParamHolderPix = slim_pix_nil;
		event2.u.Object.fCloneProc = slim_nil;
		event2.u.Object.fTidyProc = slim_nil;
#else
		slim_memset(&event2, 0, sizeof(TPageEvent));
#endif
		event2.u.Object.fTarget = event.u.Object.fTarget;
		event2.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_ACTIVATE];
		event2.u.Object.fCurrentFlag = event2.u.Object.fEventType->fFlag;
		event2.u.Object.fX = event.u.Object.fX;
		event2.u.Object.fY = event.u.Object.fY;
		event2.u.Object.fTargetX = event.u.Object.fTargetX;
		event2.u.Object.fTargetY = event.u.Object.fTargetY;
		TPageEditor_InheritInvokerInfo(self, &event2, &event);
		TPageEditor_FireEventAtElement(self, event2.u.Object.fTarget, &event2);
		break;

	case SLIM_PAGEEVENT_TYPEID_CHANGE:
		if (canceled)
			break;
		if (event.u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_SELECT_CHANGE)
			break;

		/* after onchange, change focus */
#ifdef SLIM_CONFIG_ONCHANGE_IECOMPATIBLE
		TBrowserWindow_UpdateFocus(window,
								   event.u.Change.fFocusPane, event.u.Change.fFocusTarget, 
								   event.u.Change.fBlurPane, event.u.Change.fBlurTarget,
								   event.u.Change.fFocusFlag, 0, 0);
#endif		
		if (event.u.Change.fFocusTarget) {
			depot = &event.u.Change.fFocusPane->fPageDepot;
			self = &depot->fPane->fPageLayout.fPageEditor;
			target = TPageDepot_LockItem(depot, event.u.Change.fFocusTarget);
			TPageEditor_ElementAWSControl(self, target->fEditorElement, &input_pix);
			if (input_pix) {
#ifdef SLIM_CONFIG_ONCHANGE_IECOMPATIBLE
				if (event.u.Change.fFocusFlag & SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT) {
					TPageEditor_EnterControlEdit(self, target->fEditorElement,
						(event.u.Change.fFocusFlag & SLIM_WINDOW_SETFOCUS_FLAG_CLICK));
				}
#endif		
			} else if (event.u.Change.fFocusFlag & SLIM_WINDOW_SETFOCUS_FLAG_CLICK) {
				/* other, anchor */
				/* onclick (cancellable) -> activate */
#ifdef SLIM_CONFIG_REDUCE_MEMSET
				event2.u.Object.fParamHolderPix = slim_pix_nil;
				event2.u.Object.fCloneProc = slim_nil;
				event2.u.Object.fTidyProc = slim_nil;
#else
				slim_memset(&event2, 0, sizeof(TPageEvent));
#endif
				event2.u.Mouse.fX = event2.u.Mouse.fY = event2.u.Mouse.fTargetX = event2.u.Mouse.fTargetY = 0;
				event2.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
				event2.u.Mouse.fModifiers = SLIM_FLAG_NONE;
				event2.u.Mouse.fRelatedTarget = slim_pix_nil;
				event2.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
				event2.u.Mouse.fCurrentFlag = event2.u.Mouse.fEventType->fFlag;
				TPageEditor_FireEventAtElement(self, target->fEditorElement, &event2);
			}
			TPageDepot_UnlockItem(depot, event.u.Change.fFocusTarget);
		}
		break;

	case SLIM_PAGEEVENT_TYPEID_SUBMIT:
		if (canceled)
			break;

		input_pix = event.u.Form.fFiredInput;
		if (input_pix) {
			page_input = TPageDepot_LockItem(depot, input_pix);
			if (page_input->fControlType == SLIM_PAGEINPUT_SUBMIT) {
				TPageDepot_SubmitFormWithXY(depot, event.u.Form.fForm, input_pix,
							slim_false /* normal submit */, 0, 0, slim_false, &event.u.Form.fInvokerInfo);

			} else if (page_input->fControlType == SLIM_PAGEINPUT_IMAGE
				&& page_input->fOutlinePix != slim_pix_nil) {
				slim_int x = 0, y = 0;
				/* input type = image, submit form with &name.x=x&name.y=y. if name == "" -> &x=x&y=y */
				page_form = TPageDepot_LockItem(depot, event.u.Form.fForm);
				submit_xy = TPageOutline_IsAncestorOf(TPageEditor_PageOutline(self), page_form->fOutlinePix, page_input->fOutlinePix);
				TPageDepot_UnlockItem(depot, event.u.Form.fForm);
				if (submit_xy) {
					x = event.u.Object.fTargetX;
					y = event.u.Object.fTargetY;
					item = TPageOutline_LockItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
					if (item->fEditorElement)
						TPageDepot_CalcTargetXY(depot, item->fEditorElement, &x, &y);
					TPageOutline_UnlockItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
				}
				TPageDepot_SubmitFormWithXY(depot, event.u.Form.fForm, input_pix,
											submit_xy, x, y,
											slim_false /* not by script */, &event.u.Form.fInvokerInfo);
			}
			TPageDepot_UnlockItem(depot, input_pix);
		} else {
			/* fired input is not specified (eg. KEYACTION of text/password) */
			TPageDepot_SubmitFormWithXY(depot, event.u.Form.fForm, slim_pix_nil,
										slim_false /* normal submit */, 0, 0,
										slim_false /* not by script */, &event.u.Form.fInvokerInfo);
		}
		break;

	case SLIM_PAGEEVENT_TYPEID_RESET:
		if (canceled)
			break;

		TPageDepot_ResetForm(depot, event.u.Form.fForm);
		break;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	case SLIM_PAGEEVENT_TYPEID_POPSTATE:
		if (canceled)
			break;
		break;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	case SLIM_PAGEEVENT_TYPEID_LOAD:
		TPageDepot_LoadEventDefaultAction(depot, &event, &sleep);
		if (*out_sleep > sleep)
			*out_sleep = sleep;
		break;

	case SLIM_PAGEEVENT_TYPEID_UNLOAD:
		/* Ugh!: cancel? */
		target_pane = event.u.Unload.fTargetPane;
		if (target_pane == self->fPane) {
			if (event.u.Unload.fDescendants > 1) {
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else {
				target_pane->fPaneFlag |= SLIM_PANE_UNLOAD_DONE;
				switch(event.u.Unload.fFiredBy) {
				case SLIM_PAGEEVENT_UNLOAD_BY_CHANGECONTENT:
					break;
				case SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW:
					TBrowser_PostDeleteWindow(target_pane->fBrowserWindow->fApp, event.u.Unload.fWindow);
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				return SLIM_POLL_DONE;
			}
		} else {
			self->fPane->fPaneFlag |= SLIM_PANE_UNLOAD_DONE;
			target_depot = &target_pane->fPageDepot;
			event_pix = TPageDepot_FirstChild(target_depot, target_depot->fEventList);
			while(event_pix) {
				page_event = TPageDepot_LocateItem(target_depot, event_pix);
				if (page_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_UNLOAD) {
					page_event->u.Unload.fDescendants--;
					TPageDepot_UnlocateItem(target_depot, event_pix);
					return SLIM_POLL_DONE;
				}
				TPageDepot_UnlocateItem(target_depot, event_pix);
				event_pix = TPageDepot_NextItem(target_depot, event_pix);
			}
			target_pane->fPaneFlag |= SLIM_PANE_UNLOAD_DONE; /* for safety */
			SLIM_ASSERT_MSG(slim_false, "Missing unload event !!");
			return SLIM_POLL_DONE;
		}
		break;

	case SLIM_PAGEEVENT_TYPEID_KEYPRESS:
		if (canceled)
			break;
		if (element_pix == slim_pix_nil)
			break;

		if (event.u.Key.fKeyChar < 0 || event.u.Key.fKeyChar > 255 || !slim_iseol(event.u.Key.fKeyChar))
			break;
		if ((event.u.Key.fCurrentFlag & SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL) && input_pix) {
			element_pix = slim_pix_nil;
			/* special case, text and password return input will be notified by KEYPRESS */
			page_input = TPageDepot_LocateItem(depot, input_pix);
			form_pix = (((page_input->fControlType == SLIM_PAGEINPUT_TEXT) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_PASSWORD) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_NUMBER) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_DATETIME) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_DATE) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_MONTH) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_WEEK) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_TIME) ||
						 (page_input->fControlType == SLIM_PAGEINPUT_DATETIME_LOCAL)) ? page_input->fFormPix : slim_pix_nil);
			TPageDepot_UnlocateItem(depot, input_pix);
			if (form_pix) {
				/* IE6 multiple text, password OK, if multiple submit, do not send submit
				   NS6 sigle test or password only OK, if multiple submit, do not send submit
				   Opera6 multiple text, password, if multiple submit, the first one is sent */
				/* for NF3, follows IE */
				/* find form and submit, if multiple submit or no submit, without fired submit */
				input_pix = TPageDepot_FirstChild(depot, form_pix);
				while (input_pix) {
					page_input = TPageDepot_LocateItem(depot, input_pix);
					if (!(page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED) &&
						page_input->fOutlinePix != slim_pix_nil &&
						(page_input->fControlType == SLIM_PAGEINPUT_SUBMIT ||
						 page_input->fControlType == SLIM_PAGEINPUT_IMAGE)) {
						/* first submit or image */
						item = TPageOutline_LocateItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
						element_pix = item->fEditorElement;
						TPageOutline_UnlocateItem(TPageEditor_PageOutline(self), page_input->fOutlinePix);
						TPageDepot_UnlocateItem(depot, input_pix);
						break;
					}
					TPageDepot_UnlocateItem(depot, input_pix);
					input_pix = TPageDepot_NextItem(depot, input_pix);
				}
			}
		}

		if (element_pix)
			TPageEditor_ActivateElement(self, element_pix, input_pix, &event);

		break;
	}
	return poll;
}

void
TPageEditor_NotifyPluginUIEvent(TPageEditor *self, TAWSEvent *in_event, slim_pix in_plugin_pix)
{
	TPageEvent event;
	slim_int type_id;

#ifdef SLIM_CONFIG_REDUCE_MEMSET
	event.u.Object.fCloneProc = slim_nil;
	event.u.Object.fTidyProc = slim_nil;
#else
	slim_memset(&event, 0, sizeof(TPageEvent));
#endif
	if (in_event->fType == SLIM_EVENT_KEYPRESS) {
		if (in_event->fKeyCode != SLIM_AWS_VK_UNDEFINED) {
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYDOWN);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			if (self->fClass->fEventDefaultActionProc)
				(*self->fClass->fEventDefaultActionProc)(self, &event, slim_pix_nil, in_plugin_pix);
		}
		if (in_event->fKeyChar != SLIM_CHAR_UNDEFINED) {
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYPRESS);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			if (self->fClass->fEventDefaultActionProc)
				(*self->fClass->fEventDefaultActionProc)(self, &event, slim_pix_nil, in_plugin_pix);
		}
	} else if (in_event->fType == SLIM_EVENT_KEYRELEASE) {
		if (in_event->fKeyCode != SLIM_AWS_VK_UNDEFINED) {
			TPageEvent_SetParamByAWSEvent(&event, in_event, SLIM_PAGEEVENT_TYPEID_KEYUP);
			event.u.Key.fKeyCode = in_event->fKeyCode;
			event.u.Key.fKeyChar = in_event->fKeyChar;
			event.u.Key.fModifiers = in_event->fModifiers;
			if (self->fClass->fEventDefaultActionProc)
				(*self->fClass->fEventDefaultActionProc)(self, &event, slim_pix_nil, in_plugin_pix);
		}
	} else {
		switch (in_event->fType) {
		case SLIM_EVENT_MOUSEDOWN:
			type_id = SLIM_PAGEEVENT_TYPEID_MOUSEDOWN;
			break;
		case SLIM_EVENT_MOUSEUP:
			type_id = SLIM_PAGEEVENT_TYPEID_MOUSEUP;
			break;
		case SLIM_EVENT_CLICK:
			type_id = SLIM_PAGEEVENT_TYPEID_CLICK;
			break;
		case SLIM_EVENT_MOUSEMOVE:
			type_id = SLIM_PAGEEVENT_TYPEID_MOUSEMOVE;
			break;
		case SLIM_EVENT_MOUSEWHEEL:
			type_id = SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL;
			break;
		case SLIM_EVENT_DBLCLICK:
			type_id = SLIM_PAGEEVENT_TYPEID_DBLCLICK;
			break;
		case SLIM_EVENT_CONTEXTMENU:
			type_id = SLIM_PAGEEVENT_TYPEID_CONTEXTMENU;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return;
		}
		TPageEvent_SetParamByAWSEvent(&event, in_event, type_id);
		event.u.Mouse.fX = in_event->fX;
		event.u.Mouse.fY = in_event->fY;
		event.u.Mouse.fButton = in_event->fButton;
		event.u.Mouse.fWheelDelta = in_event->fWheelDelta;
		event.u.Mouse.fModifiers = in_event->fModifiers;
		event.u.Mouse.fDetail = in_event->fDetail;
		if (self->fClass->fEventDefaultActionProc)
			(*self->fClass->fEventDefaultActionProc)(self, &event, slim_pix_nil, in_plugin_pix);
	}
}

slim_pix
TPageEditor_ElementEventTarget(TPageEditor *self, slim_pix in_element_pix, slim_pix in_outline_pix)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *evt;
	slim_pix event_target_pix;
	TEditorItem_Element *elem;
	TEditorItem *box_item;
	slim_int flag;
	slim_bool include_self = slim_false, is_block = slim_false;

	elem = TPageEditor_LocateItem(self, in_element_pix);
	event_target_pix = elem->fEventTarget;
	if (elem->fBox != slim_pix_nil) {
		box_item = TPageEditor_LocateItem(self, elem->fBox);
		switch (box_item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_INLINE:
			include_self = (box_item->uInline.fParagraphItem != slim_pix_nil);
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			include_self = slim_true;
			is_block = slim_true;
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, elem->fBox);
	}
	TPageEditor_UnlocateItem(self, in_element_pix);

	if (event_target_pix) {
		evt = TPageDepot_LocateItem(depot, event_target_pix);
		if (include_self)
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INCLUDESELF;
		else
			evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INCLUDESELF;
		if (is_block)
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_BLOCK;
		else
			evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_BLOCK;
		if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED)
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
		evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INVALIDATED;
		TPageDepot_UnlocateItem(depot, event_target_pix);
	} else {
		flag = SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
		if (include_self)
			flag |= SLIM_PAGEEVENT_TARGET_INCLUDESELF;
		if (is_block)
			flag |= SLIM_PAGEEVENT_TARGET_BLOCK;
		event_target_pix = TPageDepot_NewEventTarget(depot, in_element_pix, in_outline_pix, flag);
		if (event_target_pix == slim_pix_nil)
			return slim_pix_nil;
		elem = TPageEditor_LocateItem(self, in_element_pix);
		elem->fEventTarget = event_target_pix;
		TPageEditor_UnlocateItem(self, in_element_pix);
	}
	return event_target_pix;
}

void
TPageEditor_ElementValidateEventTarget(TPageEditor *self, slim_pix in_element_pix)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *evt;
	slim_pix event_target_pix, box_pix;
	TEditorItem_Element *elem;
	TEditorItem *box_item;
	slim_bool include_self = slim_false, is_block = slim_false;

	elem = TPageEditor_LocateItem(self, in_element_pix);
	event_target_pix = elem->fEventTarget;
	box_pix = elem->fBox;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (event_target_pix == slim_pix_nil)
		return;
	if (box_pix != slim_pix_nil) {
		box_item = TPageEditor_LocateItem(self, box_pix);
		switch (box_item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_INLINE:
			include_self = (box_item->uInline.fParagraphItem != slim_pix_nil);
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			include_self = slim_true;
			is_block = slim_true;
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, box_pix);
	}

	evt = TPageDepot_LocateItem(depot, event_target_pix);
	if (include_self)
		evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INCLUDESELF;
	else
		evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INCLUDESELF;
	if (is_block)
		evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_BLOCK;
	else
		evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_BLOCK;
	if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED)
		evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
	evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INVALIDATED;
	TPageDepot_UnlocateItem(depot, event_target_pix);
}

slim_bool
TPageEditor_ChildIsViewable(TPageEditor *self, slim_pix in_inline_pix, TRect *in_r)
{
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TEditorItem *item, *inline_item;
	TRect r;
	slim_bool viewable;

	disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
	viewable = (disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE);
	TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);
	if (viewable) {
		inline_item = TPageEditor_LocateItem(self, in_inline_pix);
		item = TPageEditor_LocateItem(self, inline_item->uInline.fParagraphItem);
		TRect_SetRect(&r, &item->uReplaced.fInnerRect);
		TRect_Offset(&r, item->uReplaced.fRect.fX, item->uReplaced.fRect.fY);
		TPageEditor_OffsetRectAsRelativeInline(self, in_inline_pix, &r);
		TPageEditor_TransCoordToDoc(self, inline_item->uInline.fParagraphItem, &r.fX, &r.fY);
		TPageEditor_UnlocateItem(self, inline_item->uInline.fParagraphItem);
		TPageEditor_UnlocateItem(self, in_inline_pix);
		viewable = TRect_IntersectRect(in_r, &r, slim_nil);
	}
	return viewable;
}

/* in_r must be transrated as document coordinate system */
slim_bool
TPageEditor_RectIsViewable(TPageEditor *self, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect vr;
	TPageLayout *layout;
	slim_int top, left;

	layout = self->fPageLayout;
	TPageLayout_ContentRect(layout, &vr);
	TPageLayout_CalcScrolledPosition(layout, in_dx, in_dy, &left, &top);
	TRect_Offset(&vr, left, top);
	return TRect_IntersectRect(&vr, in_r, slim_nil);
}

void
TPageEditor_PrepareFocusOutlineInfo(TPageEditor *self, slim_pix in_target_pix, slim_bool in_need_ctx,
									TPageEditorFocusOutlineInfo *out_info)
{
	TPageDepot *depot;
	TPageFocusTarget *target;
	TPageEventTarget *evt;
	TPageImage *page_image;
	TPageEmbed *page_embed;
	TEditorItem *item;
	slim_pix ctx_pix, target_pix, cur_target_pix, element_pix, box_pix, page_image_pix, page_embed_pix;
	slim_int bind_type, ol_width, ol_extent;
	slim_bool dummy, area_instance;

	out_info->fFocusOutlineTargetPix = slim_pix_nil;
	out_info->fFocusOutlineElementPix = slim_pix_nil;
	out_info->fFocusOutlineBoxPix = slim_pix_nil;
	out_info->fFocusOutlineContextPix = slim_pix_nil;
	out_info->fFocusOutlineWidth = 0;
	out_info->fFocusOutlineExtent = 0;
	out_info->fFocusTargetIsAreaInstance = slim_false;

	if (self->fElementRoot == slim_pix_nil || self->fContextRoot == slim_pix_nil)
		return;

	depot = TPageEditor_PageDepot(self);
	if (in_target_pix == slim_pix_nil) {
		if (self->fPane->fBrowserWindow->fFocusedPane != self->fPane)
			return;
		if (TPageEditor_IsSelectImageMode(self)) {
			target_pix = depot->fSelectedImageEntry;
		} else {
			target_pix = self->fPane->fFocusedEventTarget;
		}
		if (target_pix == slim_pix_nil)
			return;
	} else {
		target_pix = in_target_pix;
	}

	cur_target_pix = target_pix;
	target = TPageDepot_LocateItem(depot, cur_target_pix);
	ol_width = TPageDepot_FocusTargetFocusOutlineWidth(depot, target);
	ol_extent = 0;
	element_pix = slim_pix_nil;
	area_instance = slim_false;
	switch (target->uCommon.fType) {
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
		page_image_pix = target->uImageEntry.fPageImage;
		if (page_image_pix != slim_pix_nil) {
			page_image = TPageDepot_LocateItem(depot, page_image_pix);
			element_pix = page_image->fImageElement;
			TPageDepot_UnlocateItem(depot, page_image_pix);
		}
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		page_embed_pix = target->uNPStreamEntry.fPageEmbed;
		if (page_embed_pix != slim_pix_nil) {
			page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
			if (page_embed->fPluginPix != slim_pix_nil) {
				element_pix = TNSPlugin_ElementPix(TPageEditor_NSPlugin(self), page_embed->fPluginPix, slim_nil);
			}
			TPageDepot_UnlocateItem(depot, page_embed_pix);
		}
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
		evt = &target->uEventTarget;
		TPageDepot_SyncEventTargetRectOne(depot, target_pix);
		if (!(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP) &&
			!(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED)) {
			if ((evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)) &&
				!(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BLOCK)) {
				ol_width = 0;
				if ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR)
#ifdef SLIM_CONFIG_USE_CANVAS
					|| (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASCANVAS)
#endif /* SLIM_CONFIG_USE_CANVAS */
					|| (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT)) {
					ol_extent = SLIM_MAX(ol_extent,
						depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC]);
				}
				if ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASINPUT)
					&& (depot->fClass->fFlag & SLIM_DEPOT_DRAWOL_INPUTINANCHOR)) {
					ol_extent = SLIM_MAX(ol_extent,
						depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_INPUT]);
				}
				if ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASIFRAME)
					&& (depot->fClass->fFlag & SLIM_DEPOT_DRAWOL_IFRAMEINANCHOR)) {
					ol_extent = SLIM_MAX(ol_extent,
						depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_IFRAME]);
				}
				if ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASEMBED)
					&& (depot->fClass->fFlag & SLIM_DEPOT_DRAWOL_EMBEDINANCHOR)) {
					ol_extent = SLIM_MAX(ol_extent,
						depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN]);
				}
			} else {
				while (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
					area_instance = slim_true;
					TPageDepot_UnlocateItem(depot, cur_target_pix);
					cur_target_pix = TPageDepot_NextItem(depot, cur_target_pix);
					if (cur_target_pix == slim_pix_nil)
						return;
					target = TPageDepot_LocateItem(depot, cur_target_pix);
					evt = &target->uEventTarget;
				}
			}
			element_pix = evt->fEditorElement;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlocateItem(depot, cur_target_pix);

	if (element_pix == slim_pix_nil)
		return;
	box_pix = TPageEditor_ElementBoxPix(self, element_pix);
	if (box_pix == slim_pix_nil)
		return;

	out_info->fFocusOutlineTargetPix = target_pix;
	out_info->fFocusOutlineElementPix = element_pix;
	out_info->fFocusOutlineWidth = ol_width;
	out_info->fFocusOutlineExtent = ol_extent;
	out_info->fFocusTargetIsAreaInstance = area_instance;
	item = TPageEditor_LocateItem(self, box_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE) {
		out_info->fFocusOutlineBoxPix = TPageEditor_ParentItem(self, item->uInline.fParagraphItem);
	} else {
		out_info->fFocusOutlineBoxPix = box_pix;
	}
	TPageEditor_UnlocateItem(self, box_pix);
	SLIM_ASSERT(out_info->fFocusOutlineBoxPix != slim_pix_nil);

	if (in_need_ctx) {
		bind_type = TPageEditor_ElementBindType(self, element_pix);
		ctx_pix = TPageEditor_ElementZOrderContextPix(self, element_pix, bind_type, slim_true, &dummy);
		if (ctx_pix == slim_pix_nil) {
			ctx_pix = TPageEditor_CurrentContext(self, box_pix);
		}
		out_info->fFocusOutlineContextPix = ctx_pix;
	}
}

void
TPageEditor_AdjustFocusOutlineRectByClip(TPageEditor *self,
	TRect *in_r, slim_int in_outline_width, TRect *in_clip_r,
	TRect *out_r)
{
	slim_int tmp, tmp2;
	slim_int left, right, top, bottom;

	SLIM_ASSERT(in_r->fWidth >= in_outline_width * 2);
	SLIM_ASSERT(in_r->fHeight >= in_outline_width * 2);

	tmp = in_r->fX + in_r->fWidth - in_outline_width;
	tmp = SLIM_MIN(tmp, in_clip_r->fX) - in_outline_width;
	left = SLIM_MAX(tmp, in_r->fX);

	tmp = in_r->fY + in_r->fHeight - in_outline_width;
	tmp = SLIM_MIN(tmp, in_clip_r->fY) - in_outline_width;
	top = SLIM_MAX(tmp, in_r->fY);

	tmp = in_r->fX + in_outline_width;
	tmp2 = in_clip_r->fX + in_clip_r->fWidth;
	tmp = SLIM_MAX(tmp, tmp2) + in_outline_width;
	tmp2 = in_r->fX + in_r->fWidth;
	right = SLIM_MIN(tmp, tmp2);

	tmp = in_r->fY + in_outline_width;
	tmp2 = in_clip_r->fY + in_clip_r->fHeight;
	tmp = SLIM_MAX(tmp, tmp2) + in_outline_width;
	tmp2 = in_r->fY + in_r->fHeight;
	bottom = SLIM_MIN(tmp, tmp2);

	TRect_SetXYXY(out_r, left, top, right, bottom);
}

static void
TPageEditor_AddRectForInval(TPageEditor *self, slim_pix in_box_pix, slim_int in_focus_outline_width,
							TRect *in_r, TRect *inout_inval_r)
{
	TRect r, clip_r;
	slim_int dx, dy;
	slim_bool clipped;

	clipped = TPageEditor_TransCoordToView(self, in_box_pix, &dx, &dy, &clip_r);
	TRect_Offset(in_r, dx, dy);
	if (clipped) {
		if (TRect_IntersectRect(in_r, &clip_r, &r)) {
			if (in_focus_outline_width > 0) {
				TPageEditor_AdjustFocusOutlineRectByClip(self,
					in_r, in_focus_outline_width, &clip_r, &r);
			}
			TRect_UnionRect(inout_inval_r, &r, inout_inval_r);
		}
	} else {
		TRect_UnionRect(inout_inval_r, in_r, inout_inval_r);
	}
}

static void
TPageEditor_ElementRectForInvalX(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type, TRect *out_r)
{
	TEditorItem_Element *element;
	slim_pix box_pix, para_pix, evt_pix, end_para_pix, block_pix;
	TEditorItem *box, *para_item;
	TEditorItem_Paragraph *para;
	TEditorItem_InlineContext *inline_ctx;
	TRect r, rr, rrr;
	TEditorBlockInfoEx *block_info_ex;
	TEditorParagraphInfoEx *para_info_ex;
	TEditorStyle_InlineEx *i_style_ex;
	TEditorStyle_InlineDisplayEx *i_disp_style_ex;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;
	TPageEditorFocusOutlineInfo info;
	slim_int fo_width, ext, tmp, top, bottom, right, left;

	TRect_SetXYWH(&r, 0, 0, 0, 0);
	element = TPageEditor_LocateItem(self, in_element_pix);
	SLIM_ASSERT(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	SLIM_ASSERT(element->fBindType == in_bind_type);
	box_pix = element->fBox;
	evt_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (box_pix == slim_pix_nil) {
		TRect_SetRect(out_r, &r);
		return;
	}
	if (evt_pix != slim_pix_nil) {
		TPageEditor_PrepareFocusOutlineInfo(self, evt_pix, slim_false, &info);
		fo_width = info.fFocusOutlineWidth;
		ext = SLIM_MAX(fo_width, info.fFocusOutlineExtent);
	} else {
		ext = fo_width = 0;
	}

	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
	case SLIM_EDITOR_BIND_TROW:
	case SLIM_EDITOR_BIND_TCOL:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_TBODY:
	case SLIM_EDITOR_BIND_TCOLGROUP:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		break;
	default:
		break;
	}
	SLIM_ASSERT(box_pix != slim_pix_nil);

	box = TPageEditor_LocateItem(self, box_pix);
	switch (box->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_BLOCK:
		TRect_SetXYWH(&rr, 0, 0, box->uBlock.fRect.fWidth, box->uBlock.fRect.fHeight);
		if (box->uBlock.fInfoEx != slim_pix_nil) {
			block_info_ex = TPageEditor_LocateItem(self, box->uBlock.fInfoEx);
			TRect_InsetEdges(&rr,
				SLIM_MIN(-ext, -block_info_ex->fUnderhangHeight),
				SLIM_MIN(-ext, -block_info_ex->fOverhangWidth),
				SLIM_MIN(-ext, -block_info_ex->fOverhangHeight),
				SLIM_MIN(-ext, -block_info_ex->fUnderhangWidth));
			TPageEditor_UnlocateItem(self, box->uBlock.fInfoEx);
		} else {
			if (ext > 0) {
				TRect_Inset(&rr, -ext, -ext);
			}
		}
		TPageEditor_AddRectForInval(self, box_pix, fo_width, &rr, &r);
		break;
	case SLIM_EDITOR_TYPEID_INLINE:
		if (box->uInline.fParagraphItem == slim_pix_nil)
			break;
		para_pix = TPageEditor_AncestorParagraph(self, box->uInline.fParagraphItem);
		if (para_pix == slim_pix_nil)
			break;
		para_item = TPageEditor_LocateItem(self, box->uInline.fParagraphItem);
		switch (para_item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			if (box->uInline.fInlineContext == slim_pix_nil) {
				block_pix = TPageEditor_ParentItem(self, para_pix);
				if (para_item->uOpenInline.fCloseInline == slim_pix_nil) {
					end_para_pix = para_pix;
				} else {
					end_para_pix = TPageEditor_AncestorParagraph(self, para_item->uOpenInline.fCloseInline);
				}
				TRect_SetXYWH(&rr, 0, 0, 0, 0);
				while (para_pix != slim_pix_nil) {
					para = TPageEditor_LocateItem(self, para_pix);
					if (para->fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
						TRect_SetRect(&rrr, &para->fRect);
						if (para->fInfoEx) {
							para_info_ex = TPageEditor_LocateItem(self, para->fInfoEx);
							TRect_InsetEdges(&rrr, -para_info_ex->fUnderhangHeight, -para_info_ex->fOverhangWidth,
									-para_info_ex->fOverhangHeight, -para_info_ex->fUnderhangWidth);
							TPageEditor_UnlocateItem(self, para->fInfoEx);
						}
						TRect_UnionRect(&rr, &rrr, &rr);
					}
					TPageEditor_UnlocateItem(self, para_pix);
					if (para_pix == end_para_pix)
						break;
					para_pix = TPageEditor_NextItem(self, para_pix);
				}
			} else {
				inline_ctx = TPageEditor_LocateItem(self, box->uInline.fInlineContext);
				TRect_SetRect(&rr, &inline_ctx->fBoundRect);
				block_pix = inline_ctx->fBlockPix;
				TPageEditor_OffsetRectAsRelativeInline(self, box_pix, &rr);
				TPageEditor_UnlocateItem(self, box->uInline.fInlineContext);
			}
			if (ext > 0) {
				TRect_Inset(&rr, -ext, -ext);
			}
			TPageEditor_AddRectForInval(self, block_pix, fo_width, &rr, &r);
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			rr = para_item->uReplaced.fRect;
			i_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, box_pix);
			if (i_disp_style_ex->fOutlineWidth > 0) {
				tmp = i_disp_style_ex->fOutlineWidth + i_disp_style_ex->fOutlineOffset;
				if (ext < tmp)
					ext = tmp;
			}
			TPageEditor_UnlocateInlineDisplayStyleEx(self, box_pix);
			i_style_ex = TPageEditor_LocateInlineStyleEx(self, box_pix);
			top = rr.fY;
			if (i_style_ex->fMargin[SLIM_STYLE_TOP] < ext)
				top = top + i_style_ex->fMargin[SLIM_STYLE_TOP] - ext;
			bottom = rr.fY + rr.fHeight;
			if (i_style_ex->fMargin[SLIM_STYLE_BOTTOM] < ext)
				bottom = bottom - i_style_ex->fMargin[SLIM_STYLE_BOTTOM] + ext;
			left = rr.fX;
			if (i_style_ex->fMargin[SLIM_STYLE_LEFT] < ext)
				left = left + i_style_ex->fMargin[SLIM_STYLE_LEFT] - ext;
			right = rr.fX + rr.fWidth;
			if (i_style_ex->fMargin[SLIM_STYLE_RIGHT] < ext)
				right = right - i_style_ex->fMargin[SLIM_STYLE_RIGHT] + ext;
			TRect_SetXYWH(&rr, left, top, right - left, bottom - top);
			TPageEditor_UnlocateInlineStyleEx(self, box_pix);
			TPageEditor_OffsetRectAsRelativeInline(self, box_pix, &rr);
			TPageEditor_AddRectForInval(self, para_pix, fo_width, &rr, &r);
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, box->uInline.fParagraphItem);
		break;
	default:
		break;
	}
	TPageEditor_UnlocateItem(self, box_pix);

	if (in_bind_type == SLIM_EDITOR_BIND_TCELL || in_bind_type == SLIM_EDITOR_BIND_TCAPTION) {
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box = TPageEditor_LocateItem(self, box_pix);
		if (in_bind_type == SLIM_EDITOR_BIND_TCELL) {
			SLIM_ASSERT(box->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCELL);
			tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, box_pix);
			if (tcell_disp_style_ex->fOutlineWidth > ext) {
				tmp = tcell_disp_style_ex->fOutlineWidth + tcell_disp_style_ex->fOutlineOffset;
				if (ext < tmp)
					ext = tmp;
			}
			TPageEditor_UnlocateTCellDisplayStyleEx(self, box_pix);
			rr = box->uTCell.fRect;
		} else {
			SLIM_ASSERT(box->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCAPTION);
			if (box->uTCaption.fDisplayStyle.fOutlineWidth > ext) {
				tmp = box->uTCaption.fDisplayStyle.fOutlineWidth + box->uTCaption.fDisplayStyle.fOutlineOffset;
				if (ext < tmp)
					ext = tmp;
			}
			rr = box->uTCaption.fRect;
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (ext > 0) {
			TRect_Inset(&rr, -ext, -ext);
		}
		TPageEditor_AddRectForInval(self, TPageEditor_ParentItem(self, box_pix), fo_width, &rr, &r);
	}

	*out_r = r;
}

void
TPageEditor_ElementRectForInval(TPageEditor *self, slim_pix in_element_pix, TRect *out_r)
{
	slim_pix pix, ctx_pix, top_block_pix;
	slim_int dir, bind_type;
	TEditorItem *item;
	TRect r;
	TPageEditorTraverse trav;
	slim_bool skip, need_union;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	if (bind_type == SLIM_EDITOR_BIND_ROOT) {
		/* root is canvas */
		TPageLayout_ContentRect(self->fPageLayout, out_r);
		return;
	}
	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	TPageEditor_ElementRectForInvalX(self, pix, bind_type, out_r);
	if (bind_type != SLIM_EDITOR_BIND_INLINE) {
		top_block_pix = pix;
	} else {
		top_block_pix = slim_pix_nil;
		/* <div> of "<span>a<div>b</div>c</span>" should be invalidated additionally */
	}

	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
				bind_type = TPageEditor_ElementBindType(self, pix);
				ctx_pix = TPageEditor_ElementZOrderContextPix(self, pix, bind_type, slim_false, &skip);
				if (top_block_pix != slim_pix_nil) {
					need_union = (ctx_pix != slim_pix_nil);
				} else {
					switch (bind_type) {
					case SLIM_EDITOR_BIND_NONE:
					case SLIM_EDITOR_BIND_INLINE:
					case SLIM_EDITOR_BIND_IMAGE:
					case SLIM_EDITOR_BIND_CANVAS:
					case SLIM_EDITOR_BIND_INPUT:
					case SLIM_EDITOR_BIND_IMAGEINPUT:
					case SLIM_EDITOR_BIND_IFRAME:
					case SLIM_EDITOR_BIND_EMBED:
					case SLIM_EDITOR_BIND_PROG:
					case SLIM_EDITOR_BIND_LINEBREAK:
					case SLIM_EDITOR_BIND_OPTION:
					case SLIM_EDITOR_BIND_OPTGROUP:
					case SLIM_EDITOR_BIND_FRAMESET:
					case SLIM_EDITOR_BIND_FRAME:
						need_union = (ctx_pix != slim_pix_nil);
						break;
					default:
						need_union = slim_true;
						top_block_pix = pix;
						break;
					}
				}
				if (need_union) {
					TPageEditor_ElementRectForInvalX(self, pix, bind_type, &r);
					TRect_UnionRect(out_r, &r, out_r);
				}
				if (skip) {
					TPageEditorTraverse_SkipDescendants(&trav);
				}
			}
			TPageEditor_UnlocateItem(self, pix);
		} else if (pix == top_block_pix) {
			top_block_pix = slim_pix_nil;
		}
	}
}

slim_pix
TPageEditor_CollectElemRect_GetBoxPix(TPageEditor *self, TEditorItem *in_item)
{
	slim_pix box_pix;
	TEditorItem *box_item;

	box_pix = slim_pix_nil;
	switch (in_item->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_ELEMENT:
		if (in_item->uElement.fBox != slim_pix_nil) {
			box_item = TPageEditor_LocateItem(self, in_item->uElement.fBox);
			switch (box_item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_INLINE:
				box_pix = box_item->uInline.fParagraphItem;
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				box_pix = in_item->uElement.fBox;
				switch (in_item->uElement.fBindType) {
				case SLIM_EDITOR_BIND_MARQUEE:
				case SLIM_EDITOR_BIND_INLINEMARQUEE:
				case SLIM_EDITOR_BIND_FLOATMARQUEE:
				case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
				case SLIM_EDITOR_BIND_SCROLL:
				case SLIM_EDITOR_BIND_INLINESCROLL:
				case SLIM_EDITOR_BIND_FLOATSCROLL:
				case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
					box_pix = TPageEditor_ParentItem(self, box_pix);
					box_pix = TPageEditor_ParentItem(self, box_pix);
					box_pix = TPageEditor_ParentItem(self, box_pix);
					break;
				default:
					break;
				}
				break;
			default:
				break;
			}
			TPageEditor_UnlocateItem(self, in_item->uElement.fBox);
		}
		break;
	case SLIM_EDITOR_TYPEID_TEXTNODE:
		box_pix = in_item->uTextNode.fBox;
		break;
	}
	return box_pix;
}

void
TCollectElementRectArg_Initialize(TCollectElementRectArg *self, slim_int in_type)
{
	self->fFlag = (in_type & SLIM_EDITOR_COLEMRARG_FOR_MASK);
	SLIM_ASSERT(self->fFlag != SLIM_FLAG_NONE);
	self->fTopBaseline = SLIM_INT_MAX;
	self->fFirstLineLeft = SLIM_INT_MIN;
	TRect_SetXYWH(&self->fRect, 0, 0, 0, 0);
	self->fRegion = slim_nil;
}

#define TPageEditor_CollectTextRect(self, in_pix, in_text, inout_arg) TPageEditor_CollectTextRectX((self), (in_pix), (in_text), (inout_arg), slim_false)

static slim_int
TPageEditor_CollectTextRectX(TPageEditor *self, slim_pix in_pix, TEditorItem_Text *in_text, TCollectElementRectArg *inout_arg, slim_bool in_omit_outside)
{
	slim_int ascent, err, x, rdx, rdy, first_line_left;
	slim_pix text_frag_pix;
	TEditorItem *text_frag;
	TEditorStyle_InlineEx *style_ex;
	TRect rr, rrr;
	TRegion region;
	slim_int is_transcoord;

	SLIM_ASSERT((in_text->fType->fID == SLIM_EDITOR_TYPEID_TEXT)
				|| (in_text->fType->fID == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT));

	err = SLIM_E_OK;
	first_line_left = SLIM_INT_MIN;
	region = inout_arg->fRegion;
	TPageEditor_InlineRelativeOffsetToParagraph(self, in_text->fInline, &rdx, &rdy);
	text_frag_pix = TPageEditor_FirstChild(self, in_pix);
	style_ex = TPageEditor_LocateInlineStyleEx(self, in_text->fInline);
	ascent = style_ex->fAscent;
	TPageEditor_UnlocateInlineStyleEx(self, in_text->fInline);
	TRect_SetXYWH(&rr, 0, 0, 0, 0);
	while (text_frag_pix){
		text_frag = TPageEditor_LocateItem(self, text_frag_pix);
		switch(text_frag->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			if(text_frag->uTextFragmentBase.fText.len < 1){
				/* empty fragment; skip */
				TPageEditor_UnlocateItem(self, text_frag_pix);
				break;
			}
			if(text_frag->uTextFragmentBase.fY == SLIM_INT_MIN){
				/* not yet formatted */
				err = SLIM_E_WOULDBLOCK;
				TPageEditor_UnlocateItem(self, text_frag_pix);
				break;
			}
			if(text_frag->uTextFragmentBase.fWidth <= 0 || text_frag->uTextFragmentBase.fHeight <= 0 ){
				/* empty fragment; skip */
				TPageEditor_UnlocateItem(self, text_frag_pix);
				break;
			}
			TRect_SetXYWH(&rrr, text_frag->uTextFragmentBase.fX + rdx, text_frag->uTextFragmentBase.fY + rdy,
						  text_frag->uTextFragmentBase.fWidth, text_frag->uTextFragmentBase.fHeight);
			TPageEditor_UnlocateItem(self, text_frag_pix);
			TRect_UnionRect(&rr, &rrr, &rr);
			if (first_line_left == SLIM_INT_MIN) {
				first_line_left = rrr.fX;
			}
			if (region != slim_nil) {
				TPageEditor_TransCoordToDoc(self, in_pix, &rrr.fX, &rrr.fY);
				if (!TRegion_AddRect(region, &rrr)) {
					err = SLIM_E_NOMEM;
				}
			}
			break;
		default:
			TPageEditor_UnlocateItem(self, text_frag_pix);
			break;
		}
		text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
		if(err != SLIM_E_OK)
			break;
	}
	x = rr.fX;
	is_transcoord = TPageEditor_TransCoordToDoc(self, in_pix, &rr.fX, &rr.fY);
	if (in_omit_outside) {
		if (rr.fX + rr.fWidth <= 0 || rr.fY + rr.fHeight <= 0) {
			return err;
		}
	}
	if (is_transcoord & SLIM_EDITOR_TRANSCOORD_INFIXED) {
		inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS;
	}
	if (inout_arg->fFirstLineLeft == SLIM_INT_MIN && first_line_left != SLIM_INT_MIN) {
		inout_arg->fFirstLineLeft = first_line_left + (rr.fX - x);
	}
	TRect_UnionRect(&inout_arg->fRect, &rr, &inout_arg->fRect);
	if (rr.fWidth != 0 && rr.fHeight != 0) {
		inout_arg->fTopBaseline = SLIM_MIN(rr.fY + ascent, inout_arg->fTopBaseline);
	}
	return err;
}

#define TPageEditor_CollectElemRect_BoxRect(self, in_pix, in_item, inout_arg) TPageEditor_CollectElemRect_BoxRectX((self), (in_pix), (in_item), (inout_arg), slim_false)
#define TPageEditor_CollectElemRect_BoxRect_OmitOutside(self, in_pix, in_item, inout_arg) TPageEditor_CollectElemRect_BoxRectX((self), (in_pix), (in_item), (inout_arg), slim_true)

static slim_int
TPageEditor_CollectElemRect_BoxRectX(TPageEditor *self, slim_pix in_pix, TEditorItem *in_item, TCollectElementRectArg *inout_arg, slim_bool in_omit_outside)
{
	slim_int ascent, err, left, right, x, y, rdx, rdy, margin_left, margin_right;
	TEditorItem *close;
	TEditorStyle_InlineEx *style_ex;
	TRect rr;
	slim_int top_baseline;
	slim_int arg_flag = SLIM_FLAG_NONE;

	err = SLIM_E_OK;
	switch (in_item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXT:
	case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
		err = TPageEditor_CollectTextRectX(self, in_pix, &in_item->uText, inout_arg, in_omit_outside);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		switch (in_item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_IMAGE:
			inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_HAS_IMAGE;
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_EDITOR_TYPEID_CANVAS:
			inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_HAS_CANVAS;
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
		case SLIM_EDITOR_TYPEID_INPUT:
			inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_HAS_INPUT;
			break;
		case SLIM_EDITOR_TYPEID_IFRAME:
			inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_HAS_IFRAME;
			break;
		case SLIM_EDITOR_TYPEID_EMBED:
			inout_arg->fFlag |= SLIM_EDITOR_COLEMRARG_HAS_EMBED;
			break;
		}
		if (in_item->uReplaced.fRect.fY == SLIM_INT_MIN) {
			/* not yet formatted */
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		if (in_item->uReplaced.fInnerRect.fWidth != 0 && in_item->uReplaced.fInnerRect.fHeight != 0) {
			rr = in_item->uReplaced.fRect;
			if (TPageEditor_TransCoordToDoc(self, in_pix, &rr.fX, &rr.fY) & SLIM_EDITOR_TRANSCOORD_INFIXED) {
				arg_flag |= SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS;
			}
			style_ex = TPageEditor_LocateInlineStyleEx(self, in_item->uReplaced.fInline);
			ascent = style_ex->fAscent;
			top_baseline = SLIM_MIN(rr.fY + ascent, inout_arg->fTopBaseline);
			TPageEditor_InlineRelativeOffsetToParagraph(self, in_item->uReplaced.fInline, &x, &y);
			x += rr.fX;
			y += rr.fY;
			rr.fX = x + style_ex->fMargin[SLIM_STYLE_LEFT];
			rr.fY = y + style_ex->fMargin[SLIM_STYLE_TOP];
			rr.fWidth -= style_ex->fMargin[SLIM_STYLE_LEFT] + style_ex->fMargin[SLIM_STYLE_RIGHT];
			rr.fHeight -= style_ex->fMargin[SLIM_STYLE_TOP] + style_ex->fMargin[SLIM_STYLE_BOTTOM];
			if (in_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE) {
				TPageDepot *depot = TPageEditor_PageDepot(self);
				TRect image_r;
				slim_int focus_width;

				image_r = rr;
				focus_width = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
				TRect_InsetEdges(&image_r,
					style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
					style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);				
				if (focus_width * 2 > image_r.fWidth || focus_width * 2 > image_r.fHeight) {
					arg_flag |= SLIM_EDITOR_COLEMRARG_FOR_EXTEND;
				}
			}
			TPageEditor_UnlocateInlineStyleEx(self, in_item->uReplaced.fInline);
			if (in_omit_outside) {
				if (rr.fX + rr.fWidth <= 0 || rr.fY + rr.fHeight <= 0) {
					return err;
				}
			}
			inout_arg->fFlag |= arg_flag;
			inout_arg->fTopBaseline = top_baseline;
			TRect_UnionRect(&inout_arg->fRect, &rr, &inout_arg->fRect);
			if (inout_arg->fFirstLineLeft == SLIM_INT_MIN) {
				inout_arg->fFirstLineLeft = rr.fX;
			}
			if (inout_arg->fRegion != slim_nil) {
				if ((inout_arg->fFlag & SLIM_EDITOR_COLEMRARG_FOR_FOCUS) == SLIM_EDITOR_COLEMRARG_FOR_FOCUS) {
					TRect_SetXYWH(&rr, x + in_item->uReplaced.fInnerRect.fX, y + in_item->uReplaced.fInnerRect.fY,
						in_item->uReplaced.fInnerRect.fWidth, in_item->uReplaced.fInnerRect.fHeight);
				}
				if (!TRegion_AddRect(inout_arg->fRegion, &rr)) {
					err = SLIM_E_NOMEM;
				}
			}
		}
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		TRect_SetXYWH(&rr, 0, 0, in_item->uBlock.fRect.fWidth, in_item->uBlock.fRect.fHeight);
		if (TPageEditor_TransCoordToDoc(self, in_pix, &rr.fX, &rr.fY) & SLIM_EDITOR_TRANSCOORD_INFIXED) {
			arg_flag |= SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS;
		}
		if (in_omit_outside) {
			if (rr.fX + rr.fWidth <= 0 || rr.fY + rr.fHeight <= 0) {
				return err;
			}
		}
		inout_arg->fFlag |= arg_flag;
		TRect_UnionRect(&inout_arg->fRect, &rr, &inout_arg->fRect);
		if (rr.fWidth != 0 && rr.fHeight != 0) {
			inout_arg->fTopBaseline = SLIM_MIN(rr.fY + rr.fHeight, inout_arg->fTopBaseline);
			if (inout_arg->fFirstLineLeft == SLIM_INT_MIN) {
				inout_arg->fFirstLineLeft = rr.fX;
			}
			if (inout_arg->fRegion != slim_nil) {
				if (!TRegion_AddRect(inout_arg->fRegion, &rr)) {
					err = SLIM_E_NOMEM;
				}
			}
		}
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		if (in_item->uOpenInline.fRect.fY == SLIM_INT_MIN) {
			/* not yet formatted */
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		style_ex = TPageEditor_LocateInlineStyleEx(self, in_item->uOpenInline.fInline);
		margin_left = style_ex->fMargin[SLIM_STYLE_LEFT];
		margin_right = style_ex->fMargin[SLIM_STYLE_RIGHT];
		ascent = style_ex->fAscent;
		TPageEditor_UnlocateInlineStyleEx(self, in_item->uOpenInline.fInline);
		TPageEditor_InlineRelativeOffsetToParagraph(self, in_item->uOpenInline.fInline, &rdx, &rdy);
		if (in_item->uOpenInline.fCloseInline) {
			/* Union BG rect on the last line (only if it is not on the first line) */
			close = TPageEditor_LocateItem(self, in_item->uOpenInline.fCloseInline);
			if (close->uCloseInline.fRect.fY == SLIM_INT_MIN) {
				/* not yet formatted */
				TPageEditor_UnlocateItem(self, in_item->uOpenInline.fCloseInline);
				err = SLIM_E_WOULDBLOCK;
			} else if (close->uCloseInline.fBGLeft == SLIM_INT_MAX) {
				TPageEditor_UnlocateItem(self, in_item->uOpenInline.fCloseInline);
			} else {
				rr = close->uCloseInline.fRect;
				left = close->uCloseInline.fBGLeft;
				TPageEditor_UnlocateItem(self, in_item->uOpenInline.fCloseInline);
				right = rr.fX + rr.fWidth - margin_right;
				rr.fX = left; rr.fWidth = right - left;
				TRect_Offset(&rr, rdx, rdy);
				if (TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, in_item->uOpenInline.fCloseInline), &rr.fX, &rr.fY) & SLIM_EDITOR_TRANSCOORD_INFIXED) {
					arg_flag |= SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS;
				}
				if (in_omit_outside) {
					if (rr.fX + rr.fWidth <= 0 || rr.fY + rr.fHeight <= 0) {
						return err;
					}
				}
				inout_arg->fFlag |= arg_flag;
				TRect_UnionRect(&inout_arg->fRect, &rr, &inout_arg->fRect);
				if (inout_arg->fRegion != slim_nil &&
					(inout_arg->fFlag & SLIM_EDITOR_COLEMRARG_FOR_INVAL) == SLIM_EDITOR_COLEMRARG_FOR_INVAL) {
					if (!TRegion_AddRect(inout_arg->fRegion, &rr)) {
						err = SLIM_E_NOMEM;
					}
				}
			}
		}

		if (err == SLIM_E_OK) {
			/* Union BG rect on the first line */
			rr = in_item->uOpenInline.fRect;
			left = rr.fX + margin_left;
			if (in_item->uOpenInline.fBGRight == SLIM_INT_MIN)
				right = rr.fX + rr.fWidth;
			else
				right = in_item->uOpenInline.fBGRight;
			rr.fX = left; rr.fWidth = right - left;
			TRect_Offset(&rr, rdx, rdy);
			if (TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, in_pix), &rr.fX, &rr.fY) & SLIM_EDITOR_TRANSCOORD_INFIXED) {
				arg_flag |= SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS;
			}
			if (in_omit_outside) {
				if (rr.fX + rr.fWidth <= 0 || rr.fY + rr.fHeight <= 0) {
					return err;
				}
			}
			inout_arg->fFlag |= arg_flag;
			TRect_UnionRect(&inout_arg->fRect, &rr, &inout_arg->fRect);
			if (rr.fWidth != 0 && rr.fHeight != 0) {
				inout_arg->fTopBaseline = SLIM_MIN(rr.fY + ascent, inout_arg->fTopBaseline);
				if (inout_arg->fFirstLineLeft == SLIM_INT_MIN)
					inout_arg->fFirstLineLeft = rr.fX;
				if (inout_arg->fRegion != slim_nil &&
					(inout_arg->fFlag & SLIM_EDITOR_COLEMRARG_FOR_INVAL) == SLIM_EDITOR_COLEMRARG_FOR_INVAL) {
					if (!TRegion_AddRect(inout_arg->fRegion, &rr)) {
						err = SLIM_E_NOMEM;
					}
				}
			}
		}
		break;
	}

	return err;
}

slim_int
TPageEditor_CollectElementRectX(TPageEditor *self, slim_pix in_element_pix, slim_bool in_include_self, TCollectElementRectArg *inout_arg)
{
	slim_pix pix, box_pix;
	slim_int dir, err;
	TPageEditorTraverse trav;
	TEditorItem *item;

	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	if (!in_include_self)
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);

	if (inout_arg->fRegion == slim_nil) {
		for (;;) {
			if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
				break;
			TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
			if (dir != SLIM_DOWN)
				continue;
			item = TPageEditor_LocateItem(self, pix);
			box_pix = TPageEditor_CollectElemRect_GetBoxPix(self, item);
			TPageEditor_UnlocateItem(self, pix);
			if (box_pix == slim_pix_nil)
				continue;
			item = TPageEditor_LocateItem(self, box_pix);
			err = TPageEditor_CollectElemRect_BoxRect_OmitOutside(self, box_pix, item, inout_arg);
			if (err != SLIM_E_OK) {
				/* not formatted yet */
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
				TPageEditor_UnlocateItem(self, box_pix);
				return err;
			}
			if ((item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) &&
				(item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			TPageEditor_UnlocateItem(self, box_pix);
		}
	} else {
		for (;;) {
			if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
				break;
			TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
			if (dir != SLIM_DOWN)
				continue;
			item = TPageEditor_LocateItem(self, pix);
			box_pix = TPageEditor_CollectElemRect_GetBoxPix(self, item);
			TPageEditor_UnlocateItem(self, pix);
			if (box_pix == slim_pix_nil)
				continue;
			item = TPageEditor_LockItem(self, box_pix);
			err = TPageEditor_CollectElemRect_BoxRect_OmitOutside(self, box_pix, item, inout_arg);
			if (err != SLIM_E_OK) {
				/* not formatted yet or memory error */
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_NOMEM);
				TPageEditor_UnlockItem(self, box_pix);
				return err;
			}
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
				(item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
			}
			TPageEditor_UnlockItem(self, box_pix);
		}
	}

	return SLIM_E_OK;
}

slim_bool
TPageEditor_CollectElementRect(TPageEditor *self, slim_pix in_element_pix, TRect *out_r, slim_int *out_left, slim_int *out_baseline, slim_bool *out_pos_fixed, slim_bool in_include_self)
{
	slim_int err;
	TCollectElementRectArg arg;

	/* This function is "locate-safe" because we don't set arg.fRegion. */

	TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);

	err = TPageEditor_CollectElementRectX(self, in_element_pix, in_include_self, &arg);
	if(err != SLIM_E_OK){
		/* reset */
		TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);
	}
	*out_r = arg.fRect;
	if (out_left)
		*out_left = arg.fFirstLineLeft;
	if (out_baseline)
		*out_baseline = arg.fTopBaseline;
	if (out_pos_fixed)
		*out_pos_fixed = (arg.fFlag & SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS);
	return (err == SLIM_E_OK);
}

void
TPageEditor_ElementBlinkerUpdateRect(TPageEditor *self, slim_pix in_element_pix, TRect *out_r)
{
	slim_pix pix, box_pix, block_pix;
	slim_int dir;
	TPageEditorTraverse trav;
	TEditorItem *item, *box_item;
	TEditorItem_Block *block;
	TRect rr;
	TEditorBlockInfoEx *block_info_ex;
	TCollectElementRectArg arg;

	TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);
	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	for (;;){
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN){
			item = TPageEditor_LocateItem(self, pix);
			box_pix = slim_pix_nil;
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				box_pix = item->uTextNode.fBox;
				break;
			case SLIM_EDITOR_TYPEID_ELEMENT:
				switch (item->uElement.fBindType) {
				case SLIM_EDITOR_BIND_MARQUEE:
				case SLIM_EDITOR_BIND_INLINEMARQUEE:
				case SLIM_EDITOR_BIND_FLOATMARQUEE:
				case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
				case SLIM_EDITOR_BIND_SCROLL:
				case SLIM_EDITOR_BIND_INLINESCROLL:
				case SLIM_EDITOR_BIND_FLOATSCROLL:
				case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
					box_pix = item->uElement.fBox;
					box_pix = TPageEditor_ParentItem(self, box_pix);
					box_pix = TPageEditor_ParentItem(self, box_pix);
					TPageEditorTraverse_SkipDescendants(&trav);
					break;
				default:
					if (item->uElement.fBox){
						block = TPageEditor_LocateItem(self, item->uElement.fBox);
						if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK)
							box_pix = item->uElement.fBox;
						TPageEditor_UnlocateItem(self, item->uElement.fBox);
					}
					break;
				}
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (box_pix){
				/* We can use "locate/unlocate" because we don't set arg.fRegion. */
				box_item = TPageEditor_LocateItem(self, box_pix);
				switch (box_item->uObject.fType->fID){
				case SLIM_EDITOR_TYPEID_TEXT:
				case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
					TPageEditor_CollectTextRect(self, box_pix, &box_item->uText, &arg);
					break;
				case SLIM_EDITOR_TYPEID_MARQUEE:
				case SLIM_EDITOR_TYPEID_SCROLL:
					block_pix = TPageEditor_ParentItem(self, box_pix);
					block = TPageEditor_LocateItem(self, block_pix);
					SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
					TRect_SetXYWH(&rr, 0, 0, block->fRect.fWidth, block->fRect.fHeight);
					TPageEditor_UnlocateItem(self, block_pix);
					TPageEditor_TransCoordToDoc(self, block_pix, &rr.fX, &rr.fY);
					TRect_UnionRect(&arg.fRect, &rr, &arg.fRect);
					break;
				case SLIM_EDITOR_TYPEID_BLOCK:
					block = TPageEditor_LocateItem(self, box_pix);
					TRect_SetXYWH(&rr, 0, 0, block->fRect.fWidth, block->fRect.fHeight);
					if (block->fInfoEx){
						block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
						TRect_InsetEdges(&rr, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
								-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
						TPageEditor_UnlocateItem(self, block->fInfoEx);
					}
					TPageEditor_UnlocateItem(self, box_pix);
					TPageEditor_TransCoordToDoc(self, box_pix, &rr.fX, &rr.fY);
					TRect_UnionRect(&arg.fRect, &rr, &arg.fRect);
					TPageEditorTraverse_SkipDescendants(&trav);
					break;
				}
				TPageEditor_UnlocateItem(self, box_pix);
			}
		}
	}
	*out_r = arg.fRect;
}

void CallbackEventListener_ViewerSrcAnchor_Handle(TPageDepot* self, slim_pix in_pix, TPageEventListener_CallBack* in_listener, TPageEvent* in_event);

slim_bool
TPageDepot_IsKindOfAnchorListener(TPageDepot *self, slim_pix in_listener_pix, TURLString *out_url)
{
	TPageEventListener *listener;
	slim_bool found = slim_false;

	listener = TPageDepot_LocateItem(self, in_listener_pix);
	if(listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR) {
		*out_url = listener->uSrcAnchor.fURL;
		found = slim_true;
	}else if(listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK){
		/* Ugh! needs fundamental solution */
		if(listener->uCallBack.fHandleProc == CallbackEventListener_ViewerSrcAnchor_Handle){
			TPageEventListener_ViewerSrcAnchor *viewer_listener = (TPageEventListener_ViewerSrcAnchor *)listener;
			*out_url = viewer_listener->fURL;
			found = slim_true;
		}
	}
	TPageDepot_UnlocateItem(self, in_listener_pix);
	return found;
}


static slim_pix
TPageEditor_PageElementInfo_FindBoxItem(TPageEditor *self, slim_pix in_focustarget_pix,
										slim_int *inout_x, slim_int *inout_y,
										TRect *out_box_r, slim_pix *out_elem_pix)
{
	slim_pix element_pix, item_pix;
	TPageDepot *depot;
	TPageFocusTarget *focus_target;
	TPageEmbed *page_embed;
	TEditorItem *item;

	depot = TPageEditor_PageDepot(self);
	item_pix = element_pix = slim_pix_nil;

	if (in_focustarget_pix != slim_pix_nil) {
		focus_target = TPageDepot_LocateItem(depot, in_focustarget_pix);
		switch (focus_target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			item_pix = TPageDepot_PageImageBoxPix(depot, focus_target->uImageEntry.fPageImage);
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			page_embed = TPageDepot_LocateItem(depot, focus_target->uNPStreamEntry.fPageEmbed);
			if (page_embed->fPluginPix != slim_pix_nil) {
				item_pix = TNSPlugin_EmbedPix(TPageEditor_NSPlugin(self), page_embed->fPluginPix, slim_nil);
			}
			TPageDepot_UnlocateItem(depot, focus_target->uNPStreamEntry.fPageEmbed);
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
			element_pix = focus_target->uEventTarget.fEditorElement;
			item = TPageEditor_LocateItem(self, element_pix);
			item_pix = TPageEditor_CollectElemRect_GetBoxPix(self, item);
			TPageEditor_UnlocateItem(self, element_pix);
			break;
		}
		TPageDepot_UnlocateItem(depot, in_focustarget_pix);
	} else {
		item_pix = TPageEditor_FindItemAtXY(self, *inout_x, *inout_y, out_box_r);
		if (item_pix != slim_pix_nil) {
			*inout_x -= out_box_r->fX;
			*inout_y -= out_box_r->fY;
		}
	}
	*out_elem_pix = element_pix;
	return item_pix;
}

static slim_bool
TPageEditor_SetPageElementInfo(TPageEditor *self, slim_pix in_box_pix, TPageElementInfo *out_info, slim_bool in_get_extra_info)
{
	slim_bool ok;
	TEditorItem *item;
	TPageDepot *depot;
	slim_pix incl_pix;
	TPageInclusion *incl;

	depot = TPageEditor_PageDepot(self);

	ok = slim_true;
	item = TPageEditor_LockItem(self, in_box_pix);

	switch(item->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_IMAGE:
	{
		TPageImage *image;
			
		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_IMAGE;

		incl_pix = TPageDepot_ParentItem(depot, item->uImage.fPageImage);
		
		incl = TPageDepot_LocateItem(depot, incl_pix);
		out_info->u.Image.fContent = incl->fContent;
		TPageDepot_UnlocateItem(depot, incl_pix);

		image = TPageDepot_LocateItem(depot, item->uImage.fPageImage);
		out_info->u.Image.fAltText = image->fAltText;
		TPageDepot_UnlocateItem(depot, item->uImage.fPageImage);

		if(TPageEditor_IsSelectImageMode(self)){
			if (TPageDepot_IsValidImage(depot, incl_pix)) {
				out_info->fFocusTargetPix = TPageDepot_FindFocusTargetByPageImage(depot, item->uImage.fPageImage);
			}
		}

		/* obsolete */
		if(out_info->u.Image.fContent){
			out_info->fImg = TContent_URL(out_info->u.Image.fContent);
			out_info->fImgContent = out_info->u.Image.fContent;
		}
		break;
	}
	case SLIM_EDITOR_TYPEID_EMBED:
	{
		TPageEmbed *page_embed;

		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_EMBED;
		page_embed = TPageDepot_LocateItem(depot, item->uEmbed.fPageEmbed);
		if (page_embed->fPluginPix) {
			out_info->u.Embed.fAWSEmbedWindow = TNSPlugin_Window(TPageEditor_NSPlugin(self), page_embed->fPluginPix);
		}
		incl_pix = page_embed->fNPStreamInclusionPix;
		TPageDepot_UnlocateItem(depot, item->uEmbed.fPageEmbed);
		if(incl_pix){
			incl = TPageDepot_LocateItem(depot, incl_pix);
			SLIM_ASSERT((((TPageInclusion_NPStream *)incl)->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY) != 0);
			out_info->u.Embed.fContent = incl->fContent;
			TPageDepot_UnlocateItem(depot, incl_pix);
			if(TPageEditor_IsSelectImageMode(self)){
				if (TPageDepot_IsValidImage(depot, incl_pix)) {
					out_info->fFocusTargetPix = TPageDepot_FindFocusTargetByPageEmbed(depot, item->uEmbed.fPageEmbed);
				}
			}
		}

		/* obsolete */
		if(out_info->u.Embed.fContent){
			out_info->fImg = TContent_URL(out_info->u.Embed.fContent);
			out_info->fImgContent = out_info->u.Embed.fContent;
		}
		break;
	}
	case SLIM_EDITOR_TYPEID_INPUT:
	{
		TPageInput *input;
		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_INPUT;
		input = TPageDepot_LocateItem(depot, item->uInput.fPageInput);
		out_info->u.Input.fType = input->uCommon.fControlType;
		out_info->u.Input.fName = input->uCommon.fName;
		out_info->u.Input.fAWSControl = input->uInputCommon.fAWSControl;
		TPageDepot_UnlocateItem(depot, item->uInput.fPageInput);
		break;
	}
	case SLIM_EDITOR_TYPEID_IFRAME:
	{
		TPageFrame *frame;
		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_IFRAME;
		frame = TPageDepot_LocateItem(depot, item->uIFrame.fPageFrame);
		out_info->u.IFrame.fPane = frame->fBrowserPane;
		TPageDepot_UnlocateItem(depot, item->uIFrame.fPageFrame);
		break;
	}
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_TEXT;
		break;
	default:
		out_info->fFlag |= SLIM_PAGEELEMINFO_TYPE_ELEMENT;
		break;
	}

	TPageEditor_UnlockItem(self, in_box_pix);

	if((out_info->fFocusTargetPix) && (!in_get_extra_info)){
		SLIM_ASSERT(TPageEditor_IsSelectImageMode(self));
		if((self->fPane->fBrowserWindow->fFocusedPane == self->fPane) &&
		   depot->fSelectedImageEntry == out_info->fFocusTargetPix){
			out_info->fFlag |= SLIM_PAGEELEMINFO_IS_FOCUSED;
			/* obsolete */
			out_info->fFocused = slim_true;
		}
	}
	return ok;
}

static TString
TPageEditor_PageElementInfo_MakeAnchorString(TPageEditor *self, slim_pix in_element_pix)
{
	TPageOutline *outline = TPageEditor_PageOutline(self);
	TTreeTraverse trav;
	slim_pix pix, box_pix, image_pix, page_image_pix;
	slim_int dir, off, len;
	TPageImage *page_image;
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	TEditorItem_Image *image;
	TString string, alt_text;
	TStringFormatCookie cookie;
	slim_char *content;

	string = String_NewSS(slim_nil, 0);
	if (!string)
		return slim_nil;
	TString_ContinueFormat(string, &cookie, 0);
	content = TPageOutline_LockContentString(outline, 0);
	TTreeTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_ELEMENT:
				if (!(self->fClass->fFlag & SLIM_EDITOR_FLAG_ANCHORSTR_WITH_IMGALT))
					break;
				box_pix = item->uElement.fBox;
				if (box_pix == slim_pix_nil)
					break;
				inline_item = TPageEditor_LocateItem(self, box_pix);
				if (inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE)
					image_pix = inline_item->fParagraphItem;
				else
					image_pix = slim_pix_nil;
				TPageEditor_UnlocateItem(self, box_pix);
				if (image_pix == slim_pix_nil)
					break;
				image = TPageEditor_LocateItem(self, image_pix);
				if (image->fType->fID == SLIM_EDITOR_TYPEID_IMAGE)
					page_image_pix = image->fPageImage;
				else
					page_image_pix = slim_pix_nil;
				TPageEditor_UnlocateItem(self, image_pix);
				if (page_image_pix == slim_pix_nil)
					break;
				page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), page_image_pix);
				alt_text = page_image->fAltText;
				TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), page_image_pix);
				if (alt_text != slim_nil && !TString_FormatTS(string, &cookie, alt_text)) {
					goto exit_loop;
				}
				break;
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				box_pix = item->uTextNode.fBox;
				if (box_pix == slim_pix_nil)
					break;
				off = item->uTextNode.fText.off;
				len = item->uTextNode.fText.len;
				if (!TString_FormatSS(string, &cookie, content + off, len)) {
					TPageEditor_UnlockItem(self, pix);
					goto exit_loop;
				}
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		}
	}
exit_loop:
	TPageOutline_UnlockContentString(outline);
	TString_EndFormat(string, &cookie);
	return string;
}

static void
TPageEditor_PageElementInfo_GetAnchorInfo(TPageEditor *self, slim_pix in_element_pix, slim_int in_map_x, slim_int in_map_y, TPageElementInfo *out_info)
{
	slim_pix element_pix, pix, evt_pix, area_instance_pix, anchor_pix;
	TEditorItem_Element *element;
	TPageEventTarget *event_target;
	TPageDepot *depot;
	slim_pix listener_pix;
	TPageEventListener *listener;
	slim_bool found;
	slim_int event_target_flag;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	anchor_pix = slim_pix_nil;
#endif

	SLIM_PIX_UNINITIALIZE(anchor_pix);

	depot = TPageEditor_PageDepot(self);
	element_pix = TPageEditor_CheckUseMap(self, in_element_pix, in_map_x, in_map_y);

	found = slim_false;
	for (pix = element_pix; pix != slim_pix_nil; pix = TPageEditor_ParentItem(self, pix)){
		switch(TPageEditor_ItemTypeID(self, pix)){
		case SLIM_EDITOR_TYPEID_ELEMENT:
			element = TPageEditor_LocateItem(self, pix);
			evt_pix = element->fEventTarget;
			TPageEditor_UnlocateItem(self, pix);
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* fall through */
		case SLIM_EDITOR_TYPEID_ROOT:
			goto exit_loop;
		}

		if(!evt_pix)
			continue;

		event_target = TPageDepot_LocateItem(depot, evt_pix);
		event_target_flag = event_target->fEventTargetFlag;
		area_instance_pix = slim_pix_nil;
		if (element_pix != in_element_pix &&
			(event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR)) {
			/* set area instance pix as event target */
			SLIM_ASSERT(pix == element_pix);
			area_instance_pix = TPageEditor_FindEventTarget(self, in_element_pix, element_pix); 
			if (area_instance_pix) {
				TPageEventTarget *area_event_target = TPageDepot_LocateItem(depot, area_instance_pix);
				event_target_flag = area_event_target->fEventTargetFlag;
				TPageDepot_UnlocateItem(depot, area_instance_pix);
			}
		}

		if ((event_target_flag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP ||
			(event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR)) {
			if((event_target->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)) /* kind of anchor */){
				out_info->fFlag |= SLIM_PAGEELEMINFO_ANCHOR;
				anchor_pix = pix;
			}
			if (area_instance_pix) {
				out_info->fFocusTargetPix = area_instance_pix;
			} else {
				out_info->fFocusTargetPix = evt_pix;
			}
			if(!TPageEditor_IsSelectImageMode(self) &&
			   (self->fPane->fBrowserWindow->fFocusedPane == self->fPane) &&
			   (self->fPane->fFocusedEventTarget == out_info->fFocusTargetPix)){
				out_info->fFlag |= SLIM_PAGEELEMINFO_IS_FOCUSED;
				/* obsolete */
				out_info->fFocused = slim_true;
			}
		}

		TPageDepot_UnlocateItem(depot, evt_pix);

		listener_pix = TPageDepot_FirstChild(depot, evt_pix);
		while (listener_pix){
			if(out_info->fFocusTargetPix){
				/* try to get URL from event listener */
				if(TPageDepot_IsKindOfAnchorListener(depot, listener_pix, &out_info->fAnchor)){
					found = slim_true;
					break;
				}
			}else{
				/* find ismap listener and make URL */
				/* Ugh!: there is no way to get "ismap" infomation from event target */
				listener = TPageDepot_LockItem(depot, listener_pix);
				if (out_info->fImg != slim_nil &&
				    listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR) {
					TString str;
					slim_bool ok;
					ok = TPageDepot_MakeIsMapAnchorString(depot, listener_pix,
							(TPageEventListener_IsMapAnchor *)listener, in_map_x, in_map_y, &str);
					TPageDepot_UnlockItem(depot, listener_pix);
					if (!ok || !str)
						goto exit_loop;
					out_info->fAnchor = URLString_NewTS(str);
					TString_Delete(str);
					if(!out_info->fAnchor)
						goto exit_loop;
					out_info->fFlag |= SLIM_PAGEELEMINFO_ANCHOR_IS_ALLOCATED;
					out_info->fFlag |= SLIM_PAGEELEMINFO_ISMAP;
					found = slim_true;
					break;
				}
				TPageDepot_UnlockItem(depot, listener_pix);
			}
			listener_pix = TPageDepot_NextItem(depot, listener_pix);
		}

		if(found)
			break;
	}
exit_loop:
	if(!TPageElementInfo_IsAnchor(out_info))
		return;

	if(!out_info->fAnchor){
		/* must be using a customized event listener(ex. WML) */
		/* make blank URL */
		out_info->fAnchor = URLString_NewCS(SLIM_T(""));
		if(!out_info->fAnchor)
			return;
		out_info->fFlag |= SLIM_PAGEELEMINFO_ANCHOR_IS_ALLOCATED;
	}

	out_info->fAnchorString = TPageEditor_PageElementInfo_MakeAnchorString(self, anchor_pix);
}

static void
TPageEditor_PageElementInfo_GetPageEventTargetByType(TPageEditor *self, slim_pix *inout_event_target_pix, slim_int in_type)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *event_target;
	while(*inout_event_target_pix){
		event_target = TPageDepot_LocateItem(depot, *inout_event_target_pix);
		if (event_target->fEventTargetFlag & in_type){
			TPageDepot_UnlocateItem(depot, *inout_event_target_pix);
			break;
		}
		TPageDepot_UnlocateItem(depot, *inout_event_target_pix);
		*inout_event_target_pix = TPageDepot_NextItem(depot, *inout_event_target_pix);
	}
}

void
TPageEditor_PageElementInfo(TPageEditor *self, slim_pix in_focustarget_pix, slim_int in_x, slim_int in_y, TPageElementInfo *out_info)
{
	slim_int x, y;
	slim_pix box_pix, elem_pix;
	TRect r;
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageFocusTarget *focus_target;
	slim_int event_target_flag = SLIM_FLAG_NONE;
	slim_pix event_target_pix;

	TRect_SetXYWH(&r, 0, 0, 0, 0);

#ifdef SLIM_CONFIG_REDUCE_MEMSET
	out_info->fFlag = SLIM_FLAG_NONE;
	out_info->fAnchorString = slim_nil;
	out_info->fAnchor = slim_nil;
	out_info->u.Embed.fContent = slim_nil;
#else
	slim_memset(out_info, 0, sizeof(TPageElementInfo));
#endif

	x = in_x;
	y = in_y;
	elem_pix = slim_pix_nil;
	box_pix = TPageEditor_PageElementInfo_FindBoxItem(self, in_focustarget_pix, &x, &y, &r, &elem_pix);
	if(!box_pix)
		return;

	if(!elem_pix)
		elem_pix = TPageEditor_FindElementByBoxX(self, box_pix, 0, 0, slim_false);

	if(!TPageEditor_SetPageElementInfo(self, box_pix, out_info, slim_false))
		return;

	if(!out_info->fFocusTargetPix && !TPageEditor_IsSelectImageMode(self)){
		TPageEditor_PageElementInfo_GetAnchorInfo(self, elem_pix, x, y, out_info);
	}

	if(in_focustarget_pix){
		focus_target = TPageDepot_LocateItem(depot, in_focustarget_pix);
		if(focus_target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET){
			event_target_flag = focus_target->uEventTarget.fEventTargetFlag;
		}
		TPageDepot_UnlocateItem(depot, in_focustarget_pix);
		if(event_target_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE){
			event_target_pix = TPageDepot_NextItem(depot, in_focustarget_pix);
			TPageEditor_PageElementInfo_GetPageEventTargetByType(self, &event_target_pix, SLIM_PAGEEVENT_TARGET_USEMAP);
		
			if(event_target_pix){
				elem_pix = slim_pix_nil;
				box_pix = TPageEditor_PageElementInfo_FindBoxItem(self, event_target_pix, &x, &y, &r, &elem_pix);
				TPageEditor_SetPageElementInfo(self, box_pix, out_info, slim_true);
			}
		}
	}
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageEditor_PageElementDebugInfo(TPageEditor *self, slim_int in_x, slim_int in_y, TPageElementDebugInfo *out_info)
{
	slim_int x, y;
	slim_pix box_pix, elem_pix;
	TRect r;
	TEditorItem_Element *elem;

	slim_memset(out_info, 0, sizeof *out_info);
	TRect_SetXYWH(&r, 0, 0, 0, 0);
	x = in_x;
	y = in_y;
	elem_pix = slim_pix_nil;
	box_pix = TPageEditor_PageElementInfo_FindBoxItem(self, slim_pix_nil, &x, &y, &r, &elem_pix);
	if(!box_pix)
		return;

	if(!elem_pix)
		elem_pix = TPageEditor_FindElementByBoxX(self, box_pix, 0, 0, slim_false);

	out_info->fEditorElementPix = elem_pix;
	if (elem_pix){
		elem = TPageEditor_LockItem(self, elem_pix);
		out_info->fOutlinePix = elem->fDebugOutlinePix;
		TPageEditor_UnlockItem(self, elem_pix);
	}
}
#endif

SLIM_API void
TPageElementInfo_Tidy(TPageElementInfo *self)
{
	if (self->fAnchorString) {
		TString_Delete(self->fAnchorString);
		self->fAnchorString = slim_nil;
	}
	if(self->fAnchor && (self->fFlag & SLIM_PAGEELEMINFO_ANCHOR_IS_ALLOCATED)){
		TURLString_Delete(self->fAnchor);
		self->fAnchor = slim_nil;
	}
}

static slim_bool
TPageEditor_ReplacedItemRect(TPageEditor *self, slim_pix in_para_pix, TRect *out_r)
{
	TEditorItem *item;
	slim_int err;
	TCollectElementRectArg arg;

	TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);
	/* We can use "locate/unlocate" because we don't set arg.fRegion. */
	item = TPageEditor_LocateItem(self, in_para_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE ||
		    item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INPUT ||
		    item->uObject.fType->fID == SLIM_EDITOR_TYPEID_EMBED ||
		    item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IFRAME);

	err = TPageEditor_CollectElemRect_BoxRect(self, in_para_pix, item, &arg);
	TPageEditor_UnlocateItem(self, in_para_pix);

	/*
	 * TPageEditor_CollectElemRect_BoxRect doesn't return SLIM_E_NOMEM
	 * because we don't set arg.fRegion.
	 */
	if (err == SLIM_E_WOULDBLOCK || TRect_IsEmpty(&arg.fRect))
		return slim_false;

	*out_r = arg.fRect;
	return slim_true;
}

slim_bool
TPageEditor_PluginInstanceRect(TPageEditor *self, slim_pix in_npp_pix, TRect *out_r)
{
	slim_pix box_pix;

	box_pix = TNSPlugin_EmbedPix(TPageEditor_NSPlugin(self), in_npp_pix, slim_nil);
	if (box_pix == slim_pix_nil)
		return slim_false;

	return TPageEditor_ReplacedItemRect(self, box_pix, out_r);
}

void
TPageEditor_AdjustImageFocusRect(TPageEditor *self, TEditorItem_Image *in_image, slim_int in_outline_bw, TRect *out_r)
{
	TEditorStyle_InlineEx *style_ex;

	style_ex = TPageEditor_LocateInlineStyleEx(self, in_image->fInline);
#ifdef STB_PATCHES_112
	if (!TPageEditor_BrowserPref(self)->fFocusOutlineCSSOverwrite)
	{
#endif
	TRect_InsetEdges(out_r,
		style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
		style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
#ifdef STB_PATCHES_112
	}
#endif

	if(in_outline_bw > 0)
		TRect_Inset(out_r, SLIM_MIN(out_r->fWidth/2, in_outline_bw), SLIM_MIN(out_r->fHeight/2, in_outline_bw));
	TPageEditor_UnlocateInlineStyleEx(self, in_image->fInline);
}

/* only for TPageDepot_FocusTargetRectX() */
slim_bool
TPageEditor_ImgEmbedEntryRectX(TPageEditor *self, TPageFocusTarget *in_target, TRect *out_r, slim_int *out_border_width, slim_int in_type)
{
	TPageDepot *depot;
	TPageInclusion_NPStream *incl_npstream;
	TPageEmbed *page_embed;
	slim_pix page_image_pix, incl_pix, plugin_pix, image_box_pix;
	slim_bool ok;

	depot = TPageEditor_PageDepot(self);
	*out_border_width = TPageDepot_FocusTargetFocusOutlineWidth(depot, in_target);

	if (self->fElementRoot == slim_pix_nil || self->fContextRoot == slim_pix_nil)
		return slim_false;

	incl_pix = page_image_pix = slim_pix_nil;
	switch (in_target->uCommon.fType) {
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
		page_image_pix = in_target->uImageEntry.fPageImage;
		if (page_image_pix)
			incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		if (in_target->uNPStreamEntry.fPageEmbed) {
			page_embed = TPageDepot_LocateItem(depot, in_target->uNPStreamEntry.fPageEmbed);
			if (page_embed->fNPStreamInclusionPix)
				incl_pix = page_embed->fNPStreamInclusionPix;
			TPageDepot_UnlocateItem(depot, in_target->uNPStreamEntry.fPageEmbed);
		}
		break;
	default:
		break;
	}
	if (!incl_pix)
		return slim_false;

	ok = slim_true;
	switch (in_target->uCommon.fType) {
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
		image_box_pix = TPageDepot_PageImageBoxPix(depot, page_image_pix);
		if (image_box_pix){
#if 1
			ok = TPageEditor_ReplacedItemRect(self, image_box_pix, out_r);
#else
			/* for backward compatibility */
			TEditorItem *item;
			TEditorStyle_InlineEx *style_ex;

			item = TPageEditor_LocateItem(self, image_box_pix);
			/* this code must be same as in TPageEditor_CollectElemRect_BoxRect() except the case that its width or height is zero. */
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE);
			*out_r = item->uReplaced.fRect;
			TPageEditor_OffsetRectAsRelativeInline(self, item->uReplaced.fInline, out_r);
			TPageEditor_TransCoordToDoc(self, image_box_pix, &out_r->fX, &out_r->fY);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
			out_r->fX += style_ex->fMargin[SLIM_STYLE_LEFT];
			out_r->fY += style_ex->fMargin[SLIM_STYLE_TOP];
			out_r->fWidth -= style_ex->fMargin[SLIM_STYLE_LEFT] + style_ex->fMargin[SLIM_STYLE_RIGHT];
			out_r->fHeight -= style_ex->fMargin[SLIM_STYLE_TOP] + style_ex->fMargin[SLIM_STYLE_BOTTOM];
			TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
			TPageEditor_UnlocateItem(self, image_box_pix);
			ok = slim_true;
#endif
			if(ok && in_type != SLIM_DEPOT_FOCUSTRGRCT_BOX){
				TEditorItem *item;
				item = TPageEditor_LocateItem(self, image_box_pix);
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE);
				TPageEditor_AdjustImageFocusRect(self, &item->uImage, *out_border_width, out_r);
				TPageEditor_UnlocateItem(self, image_box_pix);
			}
		}else{
			ok = slim_false;
		}
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		incl_npstream = TPageDepot_LocateItem(depot, incl_pix);
		plugin_pix = incl_npstream->fNPInstancePix;
		TPageDepot_UnlocateItem(depot, incl_pix);
		if (plugin_pix) {
			ok = TPageEditor_PluginInstanceRect(self, plugin_pix, out_r);
		} else {
			ok = slim_false;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		ok = slim_false;
		break;
	}

	return ok;
}
