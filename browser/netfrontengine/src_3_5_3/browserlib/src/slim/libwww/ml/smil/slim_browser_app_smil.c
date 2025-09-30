/*
	slim_browser_app_smil.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL


static slim_bool
TBrowserPane_IsSMILPageMaker(TBrowserPane *self)
{
	if (self->fPageMakerStore.uPageMaker.fClass) {
		if (self->fPageMakerStore.uPageMaker.fClass->fPageMakerType == SLIM_PAGEMAKER_SMIL) {
			return slim_true;
		}
	}

	return slim_false;
}


slim_bool
TBrowserPane_SMILSaveOne(TBrowserPane *self, TSMILContext *out_context)
{
	if (TBrowserPane_IsSMILPageMaker(self))
		return TSMILPageMaker_Save((TSMILPageMaker *)&self->fPageMakerStore, out_context);
	return slim_false;
}

slim_bool
TBrowserPane_SMILRestoreOne(TBrowserPane *self, TSMILContext *in_context)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_Restore((TSMILPageMaker *)&self->fPageMakerStore, in_context);
}

slim_bool
TBrowserPane_SMILRestoreToNextOne(TBrowserPane *self, TSMILContext *in_context)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_RestoreToNext((TSMILPageMaker *)&self->fPageMakerStore, in_context);
}

slim_int
TBrowserPane_SMILTopSeqNum(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return -1; /* ugh! */
	return TSMILPageMaker_TopSeqNum((TSMILPageMaker *)&self->fPageMakerStore);
}

slim_int
TBrowserPane_SMILCurrentSeqIndex(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return -1; /* ugh! */
	return TSMILPageMaker_CurrentSeqIndex((TSMILPageMaker *)&self->fPageMakerStore);
}

slim_bool
TBrowserPane_SMILPlayIndexNodeOne(TBrowserPane *self, slim_int in_index)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_PlayIndexNode((TSMILPageMaker *)&self->fPageMakerStore, in_index);
}

slim_bool
TBrowserPane_SMILReplayCurrentNodeOne(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_ReplayCurrentNode((TSMILPageMaker *)&self->fPageMakerStore);
}


slim_bool
TBrowserPane_SMILPlayPrevNodeOne(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_PrevNode((TSMILPageMaker *)&self->fPageMakerStore);
}

slim_bool
TBrowserPane_SMILPlayNextNodeOne(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return slim_false;
	return TSMILPageMaker_NextNode((TSMILPageMaker *)&self->fPageMakerStore);
}


slim_int
TBrowserPane_SMILGetMinTimerCount(TBrowserPane *self)
{
	if (!TBrowserPane_IsSMILPageMaker(self))
		return -1; /* ugh! */
	return TSMILPageMaker_GetMinTimerCount((TSMILPageMaker *)&self->fPageMakerStore);
}


/* now, not support frame. */
#define TBrowserPane_SMILReplayCurrentNode(self) TBrowserPane_SMILReplayCurrentNodeOne(self)
#define TBrowserPane_SMILPlayPrevNode(self) TBrowserPane_SMILPlayPrevNodeOne(self)
#define TBrowserPane_SMILPlayNextNode(self) TBrowserPane_SMILPlayNextNodeOne(self)
#define TBrowserPane_SMILPlayIndexNode(self, index) TBrowserPane_SMILPlayIndexNodeOne((self), (index))
#define TBrowserPane_SMILSave(self, out_context) TBrowserPane_SMILSaveOne((self), (out_context))
#define TBrowserPane_SMILRestore(self, in_context) TBrowserPane_SMILRestoreOne((self), (in_context))
#define TBrowserPane_SMILRestoreToNext(self, in_context) TBrowserPane_SMILRestoreToNextOne((self), (in_context))

SLIM_API slim_int
TBrowser_WindowSMILTopSeqNum(TBrowser *self, TBrowserWindow *in_window)
{
	if (!in_window) {
		return -1;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return -1;
	}
	if ((in_window)->fRootPane->fContent)
		return TBrowserPane_SMILTopSeqNum((in_window)->fRootPane);
	return -1;
}

SLIM_API slim_int
TBrowser_WindowSMILCurrentSeqIndex(TBrowser *self, TBrowserWindow *in_window)
{
	if (!in_window) {
		return -1;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return -1;
	}
	if ((in_window)->fRootPane->fContent)
		return TBrowserPane_SMILCurrentSeqIndex((in_window)->fRootPane);
	return -1;
}

SLIM_API slim_bool
TBrowser_WindowSMILPlayIndexSeq(TBrowser *self, TBrowserWindow *in_window, slim_int in_index)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILPlayIndexNode((in_window)->fRootPane, in_index);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}

SLIM_API slim_bool
TBrowser_WindowSMILPlayFirstSeq(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool res;

	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	res = TBrowser_WindowSMILPlayIndexSeq(self, in_window, 0);
	TBrowser_WakeUpApplication(self);
	return res;
}

SLIM_API slim_bool
TBrowser_WindowSMILPlayLastSeq(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool res;

	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	res = TBrowser_WindowSMILPlayIndexSeq(self, in_window, TBrowser_WindowSMILTopSeqNum(self, in_window));
	TBrowser_WakeUpApplication(self);
	return res;
}

SLIM_API slim_bool
TBrowser_WindowSMILReplayCurrentSeq(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILReplayCurrentNode((in_window)->fRootPane);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}


SLIM_API slim_bool
TBrowser_WindowSMILPlayPrevSeq(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILPlayPrevNode((in_window)->fRootPane);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}


SLIM_API slim_bool
TBrowser_WindowSMILPlayNextSeq(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILPlayNextNode((in_window)->fRootPane);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}


SLIM_API slim_bool
TBrowser_WindowSMILSave(TBrowser *self, TBrowserWindow *in_window, TSMILContext *out_context)
{
	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent)
		return TBrowserPane_SMILSave((in_window)->fRootPane, out_context);
	return slim_false;
}


SLIM_API slim_bool
TBrowser_WindowSMILRestore(TBrowser *self, TBrowserWindow *in_window, TSMILContext *in_context)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILRestore((in_window)->fRootPane, in_context);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}


SLIM_API slim_bool
TBrowser_WindowSMILRestoreToNext(TBrowser *self, TBrowserWindow *in_window, TSMILContext *in_context)
{
	slim_bool res;

	if (!in_window) {
		return slim_false;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return slim_false;
	}
	if ((in_window)->fRootPane->fContent) {
		res = TBrowserPane_SMILRestoreToNext((in_window)->fRootPane, in_context);
		TBrowser_WakeUpApplication(self);
		return res;
	}
	return slim_true;
}


SLIM_API slim_int
TBrowser_WindowSMILGetMinTimerCount(TBrowser *self, TBrowserWindow *in_window)
{
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return -1;
	}
	return TBrowserPane_SMILGetMinTimerCount(in_window->fRootPane);
}


SLIM_API void
TBrowser_WindowSMILGetScrollInfo(TBrowser *self, TBrowserWindow *in_window, 
								 slim_int *out_document_height, slim_int *out_viewport_height, slim_int *out_display_top,
								 slim_int *out_document_width, slim_int *out_viewport_width, slim_int *out_display_left)
{
	TBrowserPane *pane;
	TPageLayout *layout;

	if (!in_window)
		return;
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return;
	}

	*out_document_height = *out_viewport_height = *out_display_top = 
	*out_document_width = *out_viewport_width = *out_display_left = 0;
	pane = in_window->fRootPane;
	if (!pane->fContent)
		return;
	layout = &pane->fPageLayout;

	*out_document_height = layout->fDocumentHeight;
	*out_viewport_height = layout->fViewPortHeight;
	*out_display_top = layout->fDisplayTop;
	*out_document_width = layout->fDocumentWidth;
	*out_viewport_width = layout->fViewPortWidth;
	*out_display_left = layout->fDisplayLeft;
}


SLIM_API void
TBrowser_WindowSMILDeactivate(TBrowser *self, TBrowserWindow *in_window)
{
	TSMILPageMaker *maker;

	if (!in_window) {
		return;
	}
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return;
	}

	if ((in_window)->fRootPane->fContent){
		maker = (TSMILPageMaker *)&in_window->fRootPane->fPageMakerStore;
		TSMILPageMaker_UnactivateAll(maker);
	}
}


SLIM_API void
TBrowser_WindowSMILActivate(TBrowser *self, TBrowserWindow *in_window)
{
	if (!TBrowserPane_IsSMILPageMaker(in_window->fRootPane)) {
		return;
	}
	TBrowser_WakeUpApplication(self);
	self->fSMILPageMakerClass.fImmediate = slim_true;
}

SLIM_API void
TBrowser_Stop(TBrowser *self)
{
	self->fBrowserStop = slim_true;
	slimSuspendTickCountPeer();
}

SLIM_API void
TBrowser_Continue(TBrowser *self)
{
	self->fBrowserStop = slim_false;
	slimResumeTickCountPeer();
	TBrowser_WakeUpApplication(self);
}

SLIM_API slim_int
TBrowserPane_SMILPause(TBrowserPane *self)
{
	slim_int iret;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;
	iret = TSMILPageMaker_Pause(pmaker);

	return iret;
}

SLIM_API slim_int
TBrowserPane_SMILResume(TBrowserPane *self)
{
	slim_int iret;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;
	iret = TSMILPageMaker_Resume(pmaker);

	TBrowser_WakeUpApplication(TBrowserPane_Browser(self));

	return iret;
}

SLIM_API slim_bool
TBrowserPane_SMILIsPaused(TBrowserPane *self)
{
	TSMILPageMaker *pmaker;

	SLIM_ASSERT(TBrowserPane_IsSMILPageMaker(self));
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	return TSMILPageMaker_IsPaused(pmaker);
}

static void
TSMILPref_Initialize(TSMILPref *self)
{
	slim_memset(self, 0, sizeof(TSMILPref));
}


static void
TSMILPref_Finalize(TSMILPref *self)
{
}


SLIM_API void
TSMILPrefSet_Initialize(TSMILPrefSet *self)
{
	TSMILPref_Initialize(&self->fPref);
	slim_memset(&self->fFlag, 0, sizeof(TSMILPrefFlag));
}


SLIM_API void
TSMILPrefSet_Finalize(TSMILPrefSet *self)
{
	TSMILPref_Finalize(&self->fPref);
}


SLIM_API void
TBrowser_SetSMILPrefSet(TBrowser *self, TSMILPrefSet *in_set)
{
	TSMILParserClass *parser_class = &(self->fSMILParserClass);
	TSMILPageMakerClass *pmaker_class = &(self->fSMILPageMakerClass);

	if (in_set->fFlag.fCheckNameSpace) {
		parser_class->fCheckNameSpace = in_set->fPref.fCheckNameSpace;
	}

	if (in_set->fFlag.fExpireTimerMaxStay) {
		pmaker_class->fExpireTimerMaxStay = in_set->fPref.fExpireTimerMaxStay;
	}

	if (in_set->fFlag.fPluginNoIncl) {
		pmaker_class->fPluginNoIncl = in_set->fPref.fPluginNoIncl;
	}

	if (in_set->fFlag.fAnimateDefaultDur) {
		pmaker_class->fAnimateDefaultDur = in_set->fPref.fAnimateDefaultDur;
	}

	if (in_set->fFlag.fMaxTextSize) {
		pmaker_class->fMaxTextSize = in_set->fPref.fMaxTextSize;
	}

	if (in_set->fFlag.fEnableLineFeed) {
		pmaker_class->fEnableLineFeed = in_set->fPref.fEnableLineFeed;
	}
}


SLIM_API slim_int
TBrowserPane_SMILGetMetaContent(TBrowserPane *self, slim_char *in_s, slim_int in_len, slim_char *in_buf, slim_int in_buf_len, slim_int *out_len)
{
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &(self->fPageMakerStore.uSMILPageMaker);
	return TSMILPageMaker_GetMetaContent(pmaker, in_s, in_len, in_buf, in_buf_len, out_len);
}

SLIM_API slim_int
TBrowser_SMILSetSysSoundVolume(TBrowser *self, slim_int in_volume)
{
	slim_int err;
	TBrowserWindow *window, *start;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	TSMILPageMakerClass *pmaker_class = &(self->fSMILPageMakerClass);

	pmaker_class->fSoundVolume = in_volume;
	window = start = self->fBrowserWindowClass.fBrowserWindow;
	err = SLIM_E_OK;
	while (window) {
		slim_int dir;
		root = pane = TBrowserWindow_RootPane(window);
		if (root) {
			TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
			dir = SLIM_DOWN;
			while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
				if (dir == SLIM_DOWN) {
					if (TBrowserPane_IsSMILPageMaker(pane)) {
						TSMILPageMaker *pmaker;
						pmaker = &(pane->fPageMakerStore.uSMILPageMaker);
						err = TSMILPageMaker_SetSystemSoundVolume(pmaker, in_volume);
						if (SLIM_E_OK != err)
							break;
					}
				}
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			}
		}
		if (SLIM_E_OK != err)
			break;
		window = window->fNext;
		if (window == start)
			break;
	}
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILGetCurrMediaInfoIter(TBrowserPane *self, TSMILMediaInfoIterator *out_iter)
{
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;
	return TSMILPageMaker_GetCurrMediaInfoIter(pmaker, out_iter);
}

SLIM_API slim_int
TBrowserPane_SMILGetMediaInfoIterByIndex(TBrowserPane *self, slim_int in_index, TSMILMediaInfoIterator *out_iter)
{
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;
	return TSMILPageMaker_GetMediaInfoIterByIndex(pmaker, in_index, out_iter);
}

SLIM_API slim_bool
TSMILMediaInfoIterator_Next(TSMILMediaInfoIterator *self, TSMILMediaInfo *out_info)
{
	TSMILPageMaker *pmaker;
	TPageOutline *outline;
	slim_pix box_pix;
	slim_bool found;
	slim_int dir;
	TSMILBox *box;
	slim_pix media_info_pix;
	TSMILMediaInfo *info;

	pmaker = self->fPageMaker;
	outline = TSMILPageMaker_Outline(pmaker);
	do {
		found = slim_false;
		TPageOutlineTraverse_Next(&self->fOutlineTrav, outline, &box_pix, &dir);
		if (dir == SLIM_UP && box_pix == self->fTopLevelSeqBoxPix)
			return slim_false;

		if (dir == SLIM_UP) {
			box = TPageOutline_LocateItem(outline, box_pix);
			found = TSMILBox_IsMedia(box);
			TPageOutline_UnlocateItem(outline, box_pix);
		}
	} while (!found);

	box = TPageOutline_LocateItem(outline, box_pix);
	SLIM_ASSERT(TSMILBox_IsMedia(box));
	media_info_pix = box->uMediaElement.fMediaInfoPix;
	TPageOutline_UnlocateItem(outline, box_pix);

	if (slim_pix_nil == media_info_pix)
		return slim_false;

	info = TSMILPageMaker_LocateItem(pmaker, box->uMediaElement.fMediaInfoPix);
	*out_info = *info;
	TSMILPageMaker_UnlocateItem(pmaker, box->uMediaElement.fMediaInfoPix);

	return slim_true;
}

SLIM_API slim_int
TBrowserPane_SMILRenderFirstFrame(TBrowserPane *self, slim_int in_index)
{
	slim_int err;
	slim_bool ok;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	ok = TBrowserPane_SMILPlayIndexNodeOne(self, in_index);
	if (!ok)
		return SLIM_E_INVAL;

	err = TSMILPageMaker_ExpireTimerBurst(pmaker);
	TSMILPageMaker_FormatAllIfNecessory(pmaker);

	SLIM_ASSERT(SLIM_E_OK == err || SLIM_E_WOULDBLOCK == err);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetNoDrawArea(TBrowserPane *self, TRect *in_rect)
{
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;

	pmaker = &self->fPageMakerStore.uSMILPageMaker;
	TSMILPageMaker_SetNoDrawArea(pmaker, in_rect);

	return SLIM_E_OK;
}

/*
 * content control API
 */
SLIM_API slim_int
TBrowserPane_SMILSetSystemAudioDesc(TBrowserPane *self, slim_int in_enum)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (SLIM_SMIL_TEST_VALUE_ENUM_ON != in_enum && SLIM_SMIL_TEST_VALUE_ENUM_OFF != in_enum)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemAudioDesc(&pmaker->fTestValueDB, in_enum);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemBitrate(TBrowserPane *self, slim_int in_bitrate)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (0 >= in_bitrate)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemBitrate(&pmaker->fTestValueDB, in_bitrate);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemCaptions(TBrowserPane *self, slim_int in_enum)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (SLIM_SMIL_TEST_VALUE_ENUM_ON != in_enum && SLIM_SMIL_TEST_VALUE_ENUM_OFF != in_enum)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemCaptions(&pmaker->fTestValueDB, in_enum);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemComponent(TBrowserPane *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	err = TSMILTestValueDB_SetSystemComponentList(&pmaker->fTestValueDB, in_s, in_len);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemCPU(TBrowserPane *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	err = TSMILTestValueDB_SetSystemCPU(&pmaker->fTestValueDB, in_s, in_len);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemLanguage(TBrowserPane *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	err = TSMILTestValueDB_SetSystemLanguageList(&pmaker->fTestValueDB, in_s, in_len);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemOperatingSystem(TBrowserPane *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	err = TSMILTestValueDB_SetSystemOperatingSystem(&pmaker->fTestValueDB, in_s, in_len);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemOverdubOrSubtitle(TBrowserPane *self, slim_int in_enum)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB != in_enum && SLIM_SMIL_TEST_VALUE_ENUM_SUBTITLE != in_enum)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemOverdubOrSubtitle(&pmaker->fTestValueDB, in_enum);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemOverdubOrCaption(TBrowserPane *self, slim_int in_enum)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB != in_enum && SLIM_SMIL_TEST_VALUE_ENUM_CAPTION != in_enum)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemOverdubOrCaption(&pmaker->fTestValueDB, in_enum);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemRequired(TBrowserPane *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	err = TSMILTestValueDB_SetSystemRequiredList(&pmaker->fTestValueDB, in_s, in_len);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemScreenDepth(TBrowserPane *self, slim_int in_depth)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (0 >= in_depth)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemScreenDepth(&pmaker->fTestValueDB, in_depth);
	return err;
}

SLIM_API slim_int
TBrowserPane_SMILSetSystemScreenSize(TBrowserPane *self, slim_int in_width, slim_int in_height)
{
	slim_int err;
	TSMILPageMaker *pmaker;

	if (!TBrowserPane_IsSMILPageMaker(self))
		return SLIM_E_INVAL;
	pmaker = &self->fPageMakerStore.uSMILPageMaker;

	if (0 >= in_width || 0 >= in_height)
		return SLIM_E_INVAL;
	err = TSMILTestValueDB_SetSystemScreenSize(&pmaker->fTestValueDB, in_width, in_height);
	return err;
}

#endif /* SLIM_CONFIG_USE_SMIL */
