/*
	plcontext.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PL_COMBINE_THRESHOLD_NUMER 5
#define PL_COMBINE_THRESHOLD_DENOM 4
#define PL_COMBINE_THRESHOLD_ADDITION (20 * 20)


static void TPLGlobal_SetBrowser(TPLGlobal *self, TBrowser *inout_browser);
static void TPLPref_Initialize(TPLPref *self);
static void TPLPref_Finalize(TPLPref *self);

/* -- browser context */

slim_bool
TPLGlobal_Initialize(TPLGlobal *self, TBrowser *inout_browser, TPWSGlobalContext *in_global_context)
{
	slim_int i;
	TPLPrefSet set;

	TPLGlobal_SetBrowser(self, inout_browser);
	inout_browser->fPlateGlobalContext = in_global_context;

	for (i = 0; i < SLIM_AWS_DEVICE_TYPES; i++){
		slim_memset(&self->fAWSInterface[i], 0, sizeof(TAWSInterface));
		slim_memset(&self->fAWSEmbedInterface[i], 0, sizeof(TAWSEmbedInterface));
	}

	if (!TPLGlobal_Class_Initialize(self)) {
		goto init_error;
	}
	if (!TPLGlobal_ClassPane_Initialize(self)) {
		goto pane_init_error;
	}
	if (!TPLGlobal_ClassSplitter_Initialize(self)) {
		goto splitter_init_error;
	}
	if (!TPLGlobal_ClassBorder_Initialize(self)) {
		goto border_init_error;
	}
	if (!TPLGlobal_ClassScrollBar_Initialize(self)) {
		goto scrollbar_init_error;
	}
	if (!TPLGlobal_ClassCursor_Initialize(self)) {
		goto cursor_init_error;
	}
	if (!TPLGlobal_ClassButton_Initialize(self)) {
		goto button_init_error;
	}
	if (!TPLGlobal_ClassCheck_Initialize(self)) {
		goto check_init_error;
	}
	if (!TPLGlobal_ClassText_Initialize(self)) {
		goto text_init_error;
	}
	if (!TPLGlobal_ClassList_Initialize(self)) {
		goto list_init_error;
	}
	if (!TPLGlobal_ClassChoice_Initialize(self)) {
		goto choice_init_error;
	}
	if (!TPLGlobal_ClassFileSelect_Initialize(self)) {
		goto fileselect_init_error;
	}
	if (!TPLGlobal_ClassProg_Initialize(self)) {
		goto prog_init_error;
	}

	self->fTextControlEnterProc = slim_nil;
	self->fTextControlEnterArg = slim_nil;
	self->fTextControlLeaveProc = slim_nil;
	self->fTextControlLeaveArg = slim_nil;
	self->fFileSelectControlEnterProc = slim_nil;
	self->fFileSelectControlEnterArg = slim_nil;
	self->fFileSelectControlLeaveProc = slim_nil;
	self->fFileSelectControlLeaveArg = slim_nil;
	self->fFileSelectControlQueryNameProc = slim_nil;
	self->fFileSelectControlQueryNameArg = slim_nil;
	self->fNotifyEnterControlProc = slim_nil;
	self->fNotifyEnterControlArg = slim_nil;
	self->fNotifyControlUpdateFocusProc = slim_nil;
	self->fNotifyControlUpdateFocusArg = slim_nil;
	self->fDrawTextToOffScreenProc = slim_nil;
	self->fCalcDrawColorsProc = slim_nil;
	self->fCalcDrawColorsArg = slim_nil;

	self->fUserData = slim_nil;

	/* default preference */
	TPLPref_Initialize(&self->fPref);
	TPLPrefSet_Initialize(&set);
	TPLPrefSet_SetFocusPaneOutline(&set, 2, SLIM_COLOR_RED, SLIM_STYLE_ENUM_SOLID);
	TPLPrefSet_SetPaneScrollBarWidth(&set, -1);
	TPLPrefSet_SetInsidePaneScrollBarWidth(&set, -1);
	TPLPrefSet_TextControl_SetLengthLimit(&set, -1);
	TPLPrefSet_TextControl_SetCharsLimit(&set, -1);
	TPLPrefSet_ListControl_SetTextFoldingLimit(&set, -1);
	TPLPrefSet_ListControl_SetSkipOptGroupLabel(&set, slim_true);
	TPLPrefSet_ListControl_SetSkipDisabled(&set, slim_true);
	TPLPrefSet_FileSelectControl_SetButtonLabel(&set, slim_nil);
	TPLPrefSet_SetOffScreenFontMinSizeThreshold(&set, -1);
	TPLGlobal_SetPref(self, &set);
	TPLPrefSet_Finalize(&set);

	return slim_true;

prog_init_error:
	TPLGlobal_ClassFileSelect_Finalize(self);
fileselect_init_error:
	TPLGlobal_ClassChoice_Finalize(self);
choice_init_error:
	TPLGlobal_ClassList_Finalize(self);
list_init_error:
	TPLGlobal_ClassText_Finalize(self);
text_init_error:
	TPLGlobal_ClassCheck_Finalize(self);
check_init_error:
	TPLGlobal_ClassButton_Finalize(self);
button_init_error:
	TPLGlobal_ClassCursor_Finalize(self);
cursor_init_error:
	TPLGlobal_ClassScrollBar_Finalize(self);
scrollbar_init_error:
	TPLGlobal_ClassBorder_Finalize(self);
border_init_error:
	TPLGlobal_ClassSplitter_Finalize(self);
splitter_init_error:
	TPLGlobal_ClassPane_Finalize(self);
pane_init_error:
	TPLGlobal_Class_Finalize(self);

init_error:
	return slim_false;
}

void
TPLGlobal_Finalize(TPLGlobal *self)
{
	TPLPref_Finalize(&self->fPref);
	TPLGlobal_ClassProg_Finalize(self);
	TPLGlobal_ClassFileSelect_Finalize(self);
	TPLGlobal_ClassChoice_Finalize(self);
	TPLGlobal_ClassList_Finalize(self);
	TPLGlobal_ClassText_Finalize(self);
	TPLGlobal_ClassCheck_Finalize(self);
	TPLGlobal_ClassButton_Finalize(self);
	TPLGlobal_ClassCursor_Finalize(self);
	TPLGlobal_ClassScrollBar_Finalize(self);
	TPLGlobal_ClassBorder_Finalize(self);
	TPLGlobal_ClassSplitter_Finalize(self);
	TPLGlobal_ClassPane_Finalize(self);
	TPLGlobal_Class_Finalize(self);
}

static void
TPLGlobal_SetBrowser(TPLGlobal *self, TBrowser *inout_browser)
{
	self->fBrowser = inout_browser;
}

TBrowser *
TPLGlobal_GetBrowser(TPLGlobal *self)
{
	return self->fBrowser;
}

void
TPLGlobal_SetPWSInterfaceX(TPLGlobal *self, slim_int in_dev, TPWSInterface *in_pws, TPWSEmbedInterface *in_embed, TPWSOffScreenInterface *in_offscreen)
{
	self->fPWSInterface[in_dev] = in_pws;
	self->fPWSEmbedInterface[in_dev] = in_embed;
	self->fPWSOffScreenInterface[in_dev] = in_offscreen;
}

void
TPLGlobal_SetPWSInterface(TPLGlobal *self, TPWSInterface *in_pws, TPWSEmbedInterface *in_embed, TPWSOffScreenInterface *in_offscreen)
{
	TPLGlobal_SetPWSInterfaceX(self, SLIM_AWS_DEVICE_DISPLAY, in_pws, in_embed, in_offscreen);
}

void
TPLGlobal_GetAWSInterfaceX(TPLGlobal *self, slim_int in_dev, TAWSInterface **out_aws, TAWSEmbedInterface **out_embed)
{
	*out_aws = &(self->fAWSInterface[in_dev]);
	*out_embed = &(self->fAWSEmbedInterface[in_dev]);
}

void
TPLGlobal_GetAWSInterface(TPLGlobal *self, TAWSInterface **out_aws, TAWSEmbedInterface **out_embed)
{
	TPLGlobal_GetAWSInterfaceX(self, SLIM_AWS_DEVICE_DISPLAY, out_aws, out_embed);
}

void
TPLGlobal_SetAWSInterfaceX(TPLGlobal *self, slim_int in_dev, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed)
{
	TBrowser_SetAWSInterfaceX(self->fBrowser, in_dev, in_aws, in_embed);
}

void
TPLGlobal_SetAWSInterface(TPLGlobal *self, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed)
{
	TPLGlobal_SetAWSInterfaceX(self, SLIM_AWS_DEVICE_DISPLAY, in_aws, in_embed);
}

void
TPLGlobal_BindInterfaceX(TPLGlobal *self, slim_int in_dev)
{
	TAWSInterface *aws;
	TAWSEmbedInterface *awsembed;
	TPWSInterface *pws;
	TPWSEmbedInterface *pwsembed;

	TPLGlobal_GetAWSInterfaceX(self, in_dev, &aws, &awsembed);
	pws = self->fPWSInterface[in_dev];
	pwsembed = self->fPWSEmbedInterface[in_dev];

	/* set PWS impl to AWS interface */
	PWS_SetInterface(aws, awsembed, pws, pwsembed);	/* Ugh!: should vary for device */
	/* set AWS impl to Browser */
	TPLGlobal_SetAWSInterfaceX(self, in_dev, aws, awsembed);
}

void
TPLGlobal_BindInterface(TPLGlobal *self)
{
	TPLGlobal_BindInterfaceX(self, SLIM_AWS_DEVICE_DISPLAY);
}

void
TPLGlobal_SetTextCompoEnterProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fTextControlEnterProc = in_callback;
	self->fTextControlEnterArg = in_setarg;
}

void
TPLGlobal_SetTextCompoLeaveProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fTextControlLeaveProc = in_callback;
	self->fTextControlLeaveArg = in_setarg;
}

void
TPLGlobal_SetFileSelectCompoEnterProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fFileSelectControlEnterProc = in_callback;
	self->fFileSelectControlEnterArg = in_setarg;
}

void
TPLGlobal_SetFileSelectCompoLeaveProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fFileSelectControlLeaveProc = in_callback;
	self->fFileSelectControlLeaveArg = in_setarg;
}

void 
TPLGlobal_SetFileSelectCompoQueryNameProc(TPLGlobal *self, TString (*in_callback)(TAWSWindow in_window, TString in_fullpath, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fFileSelectControlQueryNameProc = in_callback;
	self->fFileSelectControlQueryNameArg = in_setarg;
}

void
TPLGlobal_SetNotifyEnterControlProc(TPLGlobal *self, void (*in_callback)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fNotifyEnterControlProc = in_callback;
	self->fNotifyEnterControlArg = in_setarg;
}

void
TPLGlobal_GetNotifyEnterControlProc(TPLGlobal *self, void (**out_callback)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque *out_arg)
{
	*out_callback = self->fNotifyEnterControlProc;
	*out_arg = self->fNotifyEnterControlArg;
}

void 
TPLGlobal_SetNotifyControlUpdateFocusProc(TPLGlobal *self, void (*in_callback)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	self->fNotifyControlUpdateFocusProc = in_callback;
	self->fNotifyControlUpdateFocusArg = in_setarg;
}

void 
TPLGlobal_GetNotifyControlUpdateFocusProc(TPLGlobal *self, void (**out_callback)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque *out_arg)
{
	*out_callback = self->fNotifyControlUpdateFocusProc;
	*out_arg = self->fNotifyControlUpdateFocusArg;
}

void
TPLGlobal_SetDrawTextToOffScreenProc(TPLGlobal *self, TPWSGlobalContext_DrawTextToOffScreenProc in_callback)
{
	self->fDrawTextToOffScreenProc = in_callback;
}

void
TPLGlobal_SetCalcDrawColorsProc(TPLGlobal *self, TPWSGlobalContext_CalcDrawColorsProc in_callback, slim_opaque in_setarg)
{
	self->fCalcDrawColorsProc = in_callback;
	self->fCalcDrawColorsArg = in_setarg;
}

void
TPLGlobal_GetCalcDrawColorsProc(TPLGlobal *self, TPWSGlobalContext_CalcDrawColorsProc *out_callback, slim_opaque *out_arg)
{
	*out_callback = self->fCalcDrawColorsProc;
	*out_arg = self->fCalcDrawColorsArg;
}

void
TPLGlobal_SetUserData(TPLGlobal *self, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
}

slim_opaque
TPLGlobal_GetUserData(TPLGlobal *self)
{
	return self->fUserData;
}


/* -- window context */

slim_bool
TPL_Initialize(TPL *self, TBrowser *in_browser, TBrowserWindow *in_browser_window)
{
	TPL_SetBrowserWindow(self, in_browser, in_browser_window);

	TPL_Graphics_Initialize(self);
	self->fDrawContextLockCount = 0;
	self->fDrawContext = slim_nil;
	self->fFocusedTarget = slim_nil;
	self->fFocusedPane = slim_nil;
	self->fSelectedPane = slim_nil;
	self->fCapturing = slim_nil;
	self->fPreCapturing = slim_nil;
	self->fExclusiveMode = slim_false;
	self->fUserData = slim_nil;
	self->fDropDownList = slim_nil;
	self->fMouseTargettingCompo = slim_nil;
	self->fUseVirtualVisibleRect = slim_false;
	self->fOffScreenMode = slim_false;
	TRect_SetXYWH(&self->fVirtualVisibleRect, 0, 0, 0, 0);

	if (!TPL_DrawMagInitialize(self)) {
		TPL_Graphics_Finalize(self);
		return slim_false;
	}

	if (!TOpaqueList_Initialize(&(self->fScrollPane))){
		return slim_false;
	}

	self->fInvalRectsCount = 0;
	self->fTempInvalRectsCount = 0;

	/* create cursor */
	self->fCursor = PLPlate_New(self, PLATE_CLASSID_CURSOR);
	if (!self->fCursor){
		TPL_DrawMagFinalize(self);
		TOpaqueList_Finalize(&(self->fScrollPane));
		TPL_Graphics_Finalize(self);
		return slim_false;
	}
	TPLPlate_SetHoverLevel(self->fCursor, PLATE_HOVERLEVEL_CURSOR);
	self->fCursorHotSpotX = PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION;
	self->fCursorHotSpotY = PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION;
	TPLPlate_Show(self->fCursor, slim_false);

#ifdef PLATE_CONFIG_TEST_CURSOR_FOLLOWONMOUSEMOVE
	self->fFollowOnMouseMove = slim_true;
#else
   	self->fFollowOnMouseMove = slim_false;
#endif

#ifdef SLIM_CONFIG_USE_OFFSCREEN
	if (!TPL_OffScreen_Initialize(self)){
		TPLPlate_Delete(self->fCursor);
		TPL_DrawMagFinalize(self);
		TOpaqueList_Finalize(&(self->fScrollPane));
		TPL_Graphics_Finalize(self);
		return slim_false;
	}
#endif
	return slim_true;
}

void
TPL_Finalize(TPL *self)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPL_OffScreen_Finalize(self);
#endif

	if (self->fCursor){
		TPLPlate_Delete(self->fCursor);
	}
	TPL_DrawMagFinalize(self);
	TOpaqueList_MakeEmpty(&(self->fScrollPane));
	TOpaqueList_Finalize(&(self->fScrollPane));
	TPL_Graphics_Finalize(self);
}

void
TPL_SetBrowserWindow(TPL *self, TBrowser *in_browser, TBrowserWindow *in_browser_window)
{
	self->fBrowserWindow = in_browser_window;
	self->fGlobal = in_browser->fPlateGlobalContext;
}

TBrowserWindow *
TPL_GetBrowserWindow(TPL *self)
{
	return self->fBrowserWindow;
}

TPLPlate
TPL_GetFocusedTarget(TPL *self)
{
	return self->fFocusedTarget;
}

void
TPL_SetFocusedTarget(TPL *self, TPLPlate in_plate)
{
	self->fFocusedTarget = in_plate;
}

TPLPlate
TPL_GetRootPane(TPL *self)
{
	return self->fRootPane;
}

void
TPL_SetRootPane(TPL *self, TPLPlate in_pane)
{
	self->fRootPane = in_pane;
}

TPLPlate
TPL_GetFocusedPane(TPL *self)
{
	return self->fFocusedPane;
}

void
TPL_SetFocusedPane(TPL *self, TPLPlate in_pane)
{
	self->fFocusedPane = in_pane;
}

void
TPL_SetSelectedPane(TPL *self, TPLPlate in_pane)
{
    self->fSelectedPane = in_pane;
}

TPLPlate
TPL_GetCapturing(TPL *self)
{
	return self->fCapturing;
}

void
TPL_SetCapture(TPL *self, TPLPlate in_plate)
{
	SLIM_ASSERT(self->fPreCapturing == slim_nil);
	self->fPreCapturing = self->fCapturing;
	self->fCapturing = in_plate;
}

void
TPL_ReleaseCapture(TPL *self)
{
	self->fCapturing = self->fPreCapturing;
	self->fPreCapturing = slim_nil;
}

TPLPlate
TPL_GetCursor(TPL *self)
{
	return self->fCursor;
}

void
TPL_SetDropDownList(TPL *self, TPLPlate in_dropdown)
{
	self->fDropDownList = in_dropdown;
}

TPLPlate
TPL_GetDropDownList(TPL *self)
{
	return self->fDropDownList;
}

void
TPL_SetMouseTargettingCompo(TPL *self, TPLPlate in_compo)
{
	SLIM_ASSERT(in_compo == slim_nil || !TPLPlate_IsClassId(in_compo, PLATE_CLASSID_PANE));
	self->fMouseTargettingCompo = in_compo;
}

TPLPlate
TPL_GetMouseTargettingCompo(TPL *self)
{
	return self->fMouseTargettingCompo;
}

void
TPL_CloseDropDownList(TPL *self)
{
	TPLPlate dropdown;

	dropdown = self->fDropDownList;
	if (dropdown){
		TPLChoice_SetEditing(TPLList_GetOwnerChoice(dropdown), slim_false);
		TPLList_SetClose(dropdown, slim_false);
	}
}

static void
PL_CheckHoverOverwrite(TPLPlate in_hover, TPLPlate in_pane, TRect *in_r)
{
	TRect rect, intersect;

	SLIM_ASSERT(in_hover != slim_nil);

	if (!TPLPlate_IsShow(in_hover)) {
		return;
	}
	if (in_hover == TPLPane_GetDrawingHover(in_pane)) {
		/* This case is self drawing. The check of DirtyFlag is not necessary. */
		return;
	}
	/* TODO: check hover level. */

	TPLPlate_GetBoundRect(in_hover, &rect);
	TPLPane_ConvertRectToGlobal(TPLPlate_GetParent(in_hover), &rect, &rect);
	if (TRect_IntersectRect(&rect, in_r, &intersect)){
		TPLPlate_SetDirtyRect(in_hover, &intersect);
		TPLPlate_SetDirty(in_hover, slim_true);
	}
}

static void
PL_DrawHover(TPLPlate in_hover, TPLDrawContext in_dc)
{
	TPLPlate pane;
	TRect rect, clip;

	SLIM_ASSERT(in_hover != slim_nil);

	if (!TPLPlate_IsShow(in_hover)) {
		return;
	}

	if (TPLPlate_IsDirty(in_hover)) {
		pane = TPL_GetBottomPane(TPLPlate_GetPL(in_hover));
		TPLPlate_GetDirtyRect(in_hover, &rect);
		TPLPlate_SetDirtyRect(in_hover, slim_nil);
			
		PWSGetRootPaneClipRect(pane, in_dc, &clip);
		PWSSetRootPaneClipRect(pane, in_dc, &rect);
		TPLPane_SetDrawingHover(pane, in_hover);
		TPLPlate_Draw(pane, in_dc, in_hover, slim_true);
		TPLPane_SetDrawingHover(pane, slim_nil);
		PWSSetRootPaneClipRect(pane, in_dc, &clip);

		TPLPlate_SetDirty(in_hover, slim_false);
	}
}

void
TPL_CheckGlobalHoverOverwrite(TPL *self, TPLPlate in_pane, TRect *in_r)
{
	if (self->fDropDownList) {
		PL_CheckHoverOverwrite(self->fDropDownList, in_pane, in_r);
	}

	PL_CheckHoverOverwrite(self->fCursor, in_pane, in_r);
}

void 
TPL_DrawGlobalHover(TPL *self, TPLDrawContext in_dc)
{
	if (self->fDropDownList) {
		PL_DrawHover(self->fDropDownList, in_dc);
	}

	PL_DrawHover(self->fCursor, in_dc);
}

void
TPL_SetFollowOnMouseMove(TPL *self, slim_bool in_follow)
{
	self->fFollowOnMouseMove = in_follow;
}

static void
PL_ShowHover(TPLPlate in_hover, slim_bool in_show)
{
	TPLPlate pane;
	TRect bound;

	if (in_show != TPLPlate_IsShow(in_hover)) {
		TPLPlate_Show(in_hover, in_show);
		if (in_show) {
			TPLPlate_Inval(in_hover);
			TPLPlate_SetDirty(in_hover, slim_true);
		} else {
			TPLPlate_SetDirty(in_hover, slim_false);
			TPLPlate_GetBoundRect(in_hover, &bound);
			pane = TPL_GetBottomPane(TPLPlate_GetPL(in_hover));
			SLIM_ASSERT(TPLPlate_IsClassId(pane, PLATE_CLASSID_PANE));

			TPLPane_Repaint(pane, &bound);
		}
	}
}

void
TPL_ShowDropDownList(TPL *self, slim_bool in_show)
{
	if (self->fDropDownList) {
		PL_ShowHover(self->fDropDownList, in_show);
	}
}

void
TPL_SetUserData(TPL *self, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
}

slim_opaque
TPL_GetUserData(TPL *self)
{
	return self->fUserData;
}

TPLPlate
TPL_GetBottomPane(TPL *self)
{
	TPLPlate pane, selected_pane;

	pane = TPL_GetRootPane(self);
	selected_pane = TPL_GetSelectedPane(self);
	if (selected_pane) {
		pane = selected_pane;
	}
	return pane;
}

void
TPL_NotifyPaneResize(TPL *self, TBrowserWindow *in_brwin, TBrowserPane *in_brpane)
{
	TPLPlate root_pane, selected_pane;
	slim_int width, height;

	SLIM_ASSERT((TBrowserWindow_RootPane(in_brwin) == in_brpane));
	
	root_pane = TPL_GetRootPane(self);
	PWSGetPaneGeometryIncludeScrollbar(root_pane, &width, &height);
	TPL_CloseDropDownList(self);
	TPLPlate_Resize(root_pane, width, height);

	selected_pane = TPL_GetSelectedPane(self);
	if (selected_pane) {
		TPLPlate_Resize(selected_pane, width, height);
		PWSGetPaneVirtualGeometryIncludeScrollbar(root_pane, &width, &height);
		TPLPane_SetVirtualSize(selected_pane, width, height);
	}
}

void
TPL_NotifyPaneRevalidate(TPL *self, TBrowserWindow *in_brwin, TBrowserPane *in_brpane)
{
	TPLPlate pane;
	TRect bound;

	SLIM_ASSERT((TBrowserWindow_RootPane(in_brwin) == in_brpane));
	
	pane = TPL_GetBottomPane(self);
	TPLPlate_GetBoundRect(pane, &bound);
	TPLPane_Revalidate(pane, bound.fWidth, bound.fHeight);
}

slim_pix
TPL_AppendScrollPane(TPL *self, TPLPlate in_pane)
{
	TOpaqueList *list;
	TPLPlate pane;
	slim_pix pix;

	list = &self->fScrollPane;
	pix = TOpaqueList_First(list);
	while (pix) {
		pane = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (pane == in_pane) {
			return pix;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	return TOpaqueList_Append(list, in_pane);
}

void
TPL_NotifyPaneInvalRect(TPL *self, TBrowserPane *in_brpane, TRect *in_r)
{
	TPLPlate pane;
	TRect content, view, inval;

	pane = in_brpane->fAWSPane;
	TPLPlate_GetContentRect(pane, &content);

	if (in_r) {
		TRect_SetRect(&view, in_r);
	} else {
		TPLPane_GetViewRect(pane, &view);
	}

	if (TRect_IntersectRect(&view, &content, &inval)) {
		PWSInvalRect(TPL_GetBottomPane(self), &inval);

		if (!TBrowserWindow_IsProgressActive(TBrowserPane_BrowserWindow(in_brpane))
			&& TPL_HasInvalRects(self)) {
			/*
			 * When this function is called from the application by the Browser API,
			 * there is a possibility that the TBrowser_WakeUpApplication is not called. 
			 * The function is called here for safety. 
			 */
			TBrowser_WakeUpApplication(TBrowserPane_Browser(in_brpane));
		}
	}
}

struct TPLCombineRectInfo_ {
	slim_int fThresholdNumer;
	slim_int fThresholdDenom;
	slim_int fThresholdAddition;
};
typedef struct TPLCombineRectInfo_ TPLCombineRectInfo;

static void TPL_AddTempInvalRect(TPL *self, TRect *in_rect);

static slim_bool
PL_DetermineCombine(TRect *in_rect0, TRect *in_rect1, slim_opaque in_aux)
{
	TPLCombineRectInfo *info;
	TRect bound_rect;
	slim_int rect0_area, rect1_area, bound_area, intersect_area, evaluate_area;
	TRect intersect_rect;
	slim_bool is_intersected;

	TRect_UnionRect(in_rect0, in_rect1, &bound_rect);
	is_intersected = TRect_IntersectRect(in_rect0, in_rect1, &intersect_rect);

	rect0_area = in_rect0->fWidth * in_rect0->fHeight;
	rect1_area = in_rect1->fWidth * in_rect1->fHeight;
	bound_area = bound_rect.fWidth * bound_rect.fHeight;
	if (is_intersected) {
		intersect_area = intersect_rect.fWidth * intersect_rect.fHeight;
	} else {
		intersect_area = 0;
	}

	if (in_aux != slim_nil) {
		info = (TPLCombineRectInfo *)in_aux;
		evaluate_area = info->fThresholdAddition +
			(rect0_area + rect1_area + intersect_area) * info->fThresholdNumer / info->fThresholdDenom;
	} else {
		evaluate_area = rect0_area + rect1_area + intersect_area;
	}

	return (evaluate_area >= bound_area) ? slim_true : slim_false;
}

static void
PL_CombineRect(TRect *in_new_rect, TRect *inout_rects, int *inout_rects_count,
			   slim_bool (*in_determine_combine_proc)(TRect *in_rect0, TRect *in_rect1, slim_opaque in_aux),
			   slim_opaque in_aux)
{
	TRect *cur_rect_p, new_rect, bound_rect;
	int i, j;

	SLIM_ASSERT(in_new_rect);
	SLIM_ASSERT(inout_rects);
	SLIM_ASSERT(inout_rects_count);
	SLIM_ASSERT(in_determine_combine_proc);

	TRect_SetRect(&new_rect, in_new_rect);

	/* combine */
	i = 0;
	while (i < *inout_rects_count) {
		cur_rect_p = &inout_rects[i];
		if (in_determine_combine_proc(&new_rect, cur_rect_p, in_aux)) {
			/* new_rect is combined rect */
			TRect_UnionRect(&new_rect, cur_rect_p, &bound_rect);
			TRect_SetRect(&new_rect, &bound_rect);
			/* remove combined left rect */
			*inout_rects_count -= 1;
			for (j = i; j < *inout_rects_count; j++) {
				inout_rects[j] = inout_rects[j + 1];
			}
			/* now combine loop will be restart */
			i = 0;
		} else {
			i += 1;
		}
	}

	/* append new rect */
	TRect_SetRect(&inout_rects[*inout_rects_count], &new_rect);
	*inout_rects_count += 1;
}

void
TPL_NotifyUpdate(TPL *self)
{
	TAWSDrawContext dc;
	TBrowserPane *brpane;
	TOpaqueList *list;
	TPLCombineRectInfo combine_info;
	TPLPlate pane, scroll_pane;
	TRect *rectp;
	TRect view;
	TRect bound_rect;
	slim_int i;
	slim_pix pix;
#ifdef STB_PATCHES_111
		slim_int focusOutlineWidth; /*block dao, todo:analyse which bug is fixed by that*/
#endif /* STB_PATCHES_111 */

	if (!TPL_HasInvalRects(self)) {
		return;
	}

	pane = TPL_GetBottomPane(self);
	TPLPlate_GetBoundRect(pane, &bound_rect);

	dc = PWSGetDrawContext(pane, &bound_rect);
	if (!dc) {
		return;
	}

	/* scroll */
	list = &self->fScrollPane;
	pix = TOpaqueList_First(list);
	while (pix) {
		scroll_pane = (TPLPlate)TOpaqueList_GetItem(list, pix);
		TPLPane_GetViewRect(scroll_pane, &view);
		PWSSetRootPaneClipRect(scroll_pane, dc, &view);
		TPLPane_DisplayScroll(scroll_pane, dc);
		pix = TOpaqueList_Next(list, pix);
	}
	TOpaqueList_MakeEmpty(list);

	/* combine inval-rects */
	combine_info.fThresholdNumer = PL_COMBINE_THRESHOLD_NUMER;
	combine_info.fThresholdDenom = PL_COMBINE_THRESHOLD_DENOM;
	combine_info.fThresholdAddition = PL_COMBINE_THRESHOLD_ADDITION;
	self->fTempInvalRectsCount = 0;
	for (i = 0; i < self->fInvalRectsCount; i++) {
		rectp = &self->fInvalRects[i];
		PL_CombineRect(rectp, self->fTempInvalRects, &self->fTempInvalRectsCount, PL_DetermineCombine, (slim_opaque)&combine_info);
	}

	/* paint */
	brpane = TPLPane_GetBrowserPane(pane);
#ifdef STB_PATCHES_111
		if (!TPageEditor_BrowserPref(&brpane->fPageLayout.fPageEditor)->fFocusOutlineInside)
	focusOutlineWidth=-TPageEditor_BrowserPref(&brpane->fPageLayout.fPageEditor)->fFocusOutlineWidth;/*block dao, todo:analyse which bug is fixed by that*/
#endif /* STB_PATCHES_111 */
	for (i = 0; i < self->fTempInvalRectsCount; i++) {
		rectp = &self->fTempInvalRects[i];
#ifdef STB_PATCHES_111
		if (!TPageEditor_BrowserPref(&brpane->fPageLayout.fPageEditor)->fFocusOutlineInside){
				slim_int vwidth , hheight;
				slim_bool hscrollbar, vscrollbar;
				hscrollbar = TPLPane_IsScrollBarShown(pane, slim_false);
				vscrollbar = TPLPane_IsScrollBarShown(pane, slim_true);
				vwidth = (&brpane->fPageLayout)->fViewPortWidth;
				hheight = (&brpane->fPageLayout)->fViewPortHeight;
				if (!hscrollbar)
					hheight += (&brpane->fPageLayout)->fHScrollBarHeight;
				if (!vscrollbar)
					vwidth += (&brpane->fPageLayout)->fVScrollBarWidth;
				/* Trect_inset is used if it is not the fullscreen rect, scrollbar will be considered */
				if (!(rectp->fX == 0 && rectp->fY == 0 && rectp->fWidth >= vwidth && rectp->fHeight >= hheight))
					TRect_Inset(rectp, focusOutlineWidth, focusOutlineWidth);
			}
#endif /* STB_PATCHES_111 */
		PWSSetClipRect(pane, dc, rectp);
		TBrowser_PanePaintByOriginalCoordinate(TBrowserPane_Browser(brpane), brpane, dc, rectp);
	}

	self->fTempInvalRectsCount = 0;
	self->fInvalRectsCount = 0;
	PWSReleaseDrawContext(pane, dc);
}

void
TPL_ScrollInvalRegion(TPL *self, TPLPlate in_pane, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect content_rect, intersect_rect, scrolled_rect;
	TRect sub_rects[4];
	slim_int i, j;
	slim_int n;

	if (!TPL_HasInvalRects(self)) {
		return;
	}

	TPLPlate_GetContentRect(in_pane, &content_rect);

	/* add scroll_rects */
	for (i = 0; i < self->fInvalRectsCount; i++) {
		if (TRect_IntersectRect(&self->fInvalRects[i], in_r, &intersect_rect)) {
			TRect_SetRect(&scrolled_rect, &intersect_rect);
			TRect_Offset(&scrolled_rect, in_dx, in_dy);
			if (TRect_IntersectRect(&scrolled_rect, &content_rect, &scrolled_rect)) {
				TPL_AddTempInvalRect(self, &scrolled_rect);
			}
		}
	}
	/* remove in_r from the inval_rects */
	for (i = 0; i < self->fInvalRectsCount; i++) {
		if (TRect_IntersectRect(&self->fInvalRects[i], in_r, &intersect_rect)) {
			n = TRect_SubRect(&self->fInvalRects[i], in_r, sub_rects);
			TRect_SetRect(&self->fInvalRects[i], &self->fInvalRects[self->fInvalRectsCount - 1]);
			self->fInvalRectsCount -= 1;
			for (j = 0; j < n; j++) {
				TPL_AddTempInvalRect(self, &sub_rects[j]);
			}
		}
	}
	/* add inval_rect */
	for (i = 0; i < self->fTempInvalRectsCount; i++) {
		TPL_AddInvalRect(self, &self->fTempInvalRects[i]);
	}
	self->fTempInvalRectsCount = 0;
}

static void
PL_AddRectX(TRect *inout_rects, slim_int *inout_count, TRect *in_rect)
{
	if (*inout_count >= PLATE_CONFIG_WINDOW_INVALRECT_NUM) {		/* union all */
		slim_int i;
		for (i = 1; i < *inout_count; i++) {
			TRect_UnionRect(&inout_rects[0], &inout_rects[i], &inout_rects[0]);
		}
		*inout_count = 1;
	}
	
	TRect_SetRect(&inout_rects[*inout_count], in_rect);
	*inout_count += 1;
}

void
TPL_AddInvalRect(TPL *self, TRect *in_rect)
{
	PL_AddRectX(self->fInvalRects, &self->fInvalRectsCount, in_rect);
}

static void
TPL_AddTempInvalRect(TPL *self, TRect *in_rect)
{
	PL_AddRectX(self->fTempInvalRects, &self->fTempInvalRectsCount, in_rect);
}

slim_bool
TPL_HasInvalRects(TPL *self)
{
	return (self->fInvalRectsCount != 0) ? slim_true : slim_false;
}

void
TPL_SetOffScreenMode(TPL *self, slim_bool in_mode)
{
	self->fOffScreenMode = in_mode;
}

slim_bool
TPL_IsOffScreenMode(TPL *self)
{
	return self->fOffScreenMode;
}

/* -- soft cursors */

void
TPL_ShowCursor(TPL *self, slim_bool in_show)
{
	TPLPlate cursor;

	cursor = TPL_GetCursor(self);
	if (cursor) {
		PL_ShowHover(cursor, in_show);
	}
}

void
TPL_MoveCursorTo(TPL *self, slim_int in_x, slim_int in_y)
{
	TRect rect;
	TPLPlate cursor, pane, selected_pane;
	slim_int hotspot_x, hotspot_y;

	cursor = self->fCursor;

	selected_pane = TPL_GetSelectedPane(TPLPlate_GetPL(cursor));
	if (selected_pane){
		pane = selected_pane;
	}else{
		pane = TPLPlate_GetParent(cursor);
	}
	if (self->fCursorHotSpotX == PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION){
		if (TPLCursor_HotSpotInfo_GetPosition(cursor, &hotspot_x, &hotspot_y)){
			self->fCursorHotSpotX = hotspot_x;
			self->fCursorHotSpotY = hotspot_y;
		}
	}
	TPLPlate_GetBoundRect(cursor, &rect);
	if (TPLPlate_IsShow(cursor)){
		PWSInvalRect(pane, &rect);
	}

	TRect_SetXYWH(&rect, in_x, in_y, rect.fWidth, rect.fHeight);
	TRect_Offset(&rect, -self->fCursorHotSpotX, -self->fCursorHotSpotY);	
	TPLPlate_SetBoundRect(cursor, &rect);

	if (TPLPlate_IsShow(cursor)){
		PWSInvalRect(pane, &rect);
		PWSUpdatePane(pane);
	}
}

void
TPL_SwitchCursor(TPL *self, slim_int in_type)
{
	TPLPlate cursor;
	slim_int prev_type;
	slim_int hotspot_x, hotspot_y;

	cursor = self->fCursor;

	if (in_type < 0){
		return;
	}

	prev_type = TPLCursor_GetType(cursor);
	if (prev_type != in_type){
		TPLCursor_SetType(cursor, in_type);
		if (TPLCursor_HotSpotInfo_GetPosition(cursor, &hotspot_x, &hotspot_y)){
			self->fCursorHotSpotX = hotspot_x;
			self->fCursorHotSpotY = hotspot_y;
		}
		if (TPLPlate_IsShow(cursor)){
			TPLPlate_Inval(cursor);
			PWSUpdatePane(TPLPlate_GetParent(cursor));
		}
	}
}


/* -- preference */

static void
TPLPref_Initialize(TPLPref *self)
{
	slim_memset(self, 0, sizeof(TPLPref));
}

static void
TPLPref_Finalize(TPLPref *self)
{
	if (self->fFileSelectControlButtonLabel != slim_nil) {
		TString_Delete(self->fFileSelectControlButtonLabel);
		self->fFileSelectControlButtonLabel = slim_nil;
	}
}

void
TPLPrefSet_Initialize(TPLPrefSet *self)
{
	TPLPref_Initialize(&self->fPref);
	slim_memset(&self->fFlag, 0, sizeof(TPLPrefFlag));
}

void
TPLPrefSet_Finalize(TPLPrefSet *self)
{
	TPLPref_Finalize(&self->fPref);
}

void
TPLGlobal_SetPref(TPLGlobal *self, TPLPrefSet *in_set)
{
	TPLPref *pref;
	pref = &self->fPref;
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fFrameSelectType);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fFrameSelectBorderWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fFrameSelectBorderStyle);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fFrameSelectNormalColor);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fFrameSelectFocusColor);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fTextControlBytesLimit);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fTextControlCharsLimit);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fListControlSkipOptGroupLabel);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fListControlSkipDisabled);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fListControlTextFoldingLimit);
	SLIM_PREF_TEST_AND_SET_STRING(pref,in_set,fFileSelectControlButtonLabel);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fPaneScrollBarWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fInsidePaneScrollBarWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(pref,in_set,fOffScreenFontMinSizeThreshold);
}

void
TPLPrefSet_SetFocusPaneOutline(TPLPrefSet *self, slim_int in_width, TColor in_color, slim_int in_style)
{
	if (in_width < 0){
		SLIM_ASSERT(slim_false);
		self->fFlag.fFrameSelectType = slim_false;
		self->fFlag.fFrameSelectBorderWidth = slim_false;
		self->fFlag.fFrameSelectFocusColor = slim_false;
		self->fFlag.fFrameSelectBorderStyle = slim_false;
	} else {
		self->fPref.fFrameSelectType = PLATE_FRAMESELECTTYPE_OUTLINE;
		self->fPref.fFrameSelectBorderWidth = in_width;
		self->fPref.fFrameSelectFocusColor = in_color;
		self->fPref.fFrameSelectBorderStyle = in_style;

		self->fFlag.fFrameSelectType = slim_true;
		self->fFlag.fFrameSelectBorderWidth = slim_true;
		self->fFlag.fFrameSelectFocusColor = slim_true;
		self->fFlag.fFrameSelectBorderStyle = slim_true;
	}
}

void
TPLPrefSet_SetPaneScrollBarWidth(TPLPrefSet *self, slim_int in_width)
{
	self->fPref.fPaneScrollBarWidth = in_width;
	self->fFlag.fPaneScrollBarWidth = slim_true;
}

void
TPLPrefSet_SetInsidePaneScrollBarWidth(TPLPrefSet *self, slim_int in_width)
{
	self->fPref.fInsidePaneScrollBarWidth = in_width;
	self->fFlag.fInsidePaneScrollBarWidth = slim_true;
}

void
TPLPrefSet_TextControl_SetLengthLimit(TPLPrefSet *self, slim_int in_limit)
{
	if (in_limit != -1 && in_limit <= 0){
		SLIM_ASSERT(slim_false);
		self->fFlag.fTextControlBytesLimit = slim_false;
	} else {
		self->fPref.fTextControlBytesLimit = in_limit;
		self->fFlag.fTextControlBytesLimit = slim_true;
	}
}

void
TPLPrefSet_TextControl_SetCharsLimit(TPLPrefSet *self, slim_int in_limit)
{
	if (in_limit != -1 && in_limit <= 0){
		SLIM_ASSERT(slim_false);
		self->fFlag.fTextControlCharsLimit = slim_false;
	} else {
		self->fPref.fTextControlCharsLimit = in_limit;
		self->fFlag.fTextControlCharsLimit = slim_true;
	}
}

void
TPLPrefSet_ListControl_SetSkipOptGroupLabel(TPLPrefSet *self, slim_bool in_skip_optlabel)
{
	self->fPref.fListControlSkipOptGroupLabel = in_skip_optlabel;
	self->fFlag.fListControlSkipOptGroupLabel = slim_true;
}

void
TPLPrefSet_ListControl_SetTextFoldingLimit(TPLPrefSet *self, slim_int in_limit)
{
	self->fPref.fListControlTextFoldingLimit = in_limit;
	self->fFlag.fListControlTextFoldingLimit = slim_true;
}

void
TPLPrefSet_ListControl_SetSkipDisabled(TPLPrefSet *self, slim_bool in_skip_disabled)
{
	self->fPref.fListControlSkipDisabled = in_skip_disabled;
	self->fFlag.fListControlSkipDisabled = slim_true;
}

void
TPLPrefSet_FileSelectControl_SetButtonLabel(TPLPrefSet *self, TString in_text)
{
	self->fPref.fFileSelectControlButtonLabel = in_text;
	self->fFlag.fFileSelectControlButtonLabel = slim_true;
}

void
TPLPrefSet_SetOffScreenFontMinSizeThreshold(TPLPrefSet *self, slim_int in_limit)
{
	self->fPref.fOffScreenFontMinSizeThreshold = in_limit;
	self->fFlag.fOffScreenFontMinSizeThreshold = slim_true;
}
#endif
