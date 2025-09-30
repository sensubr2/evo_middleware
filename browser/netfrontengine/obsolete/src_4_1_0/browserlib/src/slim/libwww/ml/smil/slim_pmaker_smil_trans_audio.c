/*
	slim_pmaker_smil_trans_audio.c
	Copyright(c) 1996-2005 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL


static slim_int
TTransitionAudioCtx_TransitionOne(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	slim_bool ok;
	TTransitionAudioCtx *audio_ctx = (TTransitionAudioCtx *)self;
	slim_int type, subtype;
	slim_int cur_level;

	TSMILPageMaker_PeekTypeSubType(in_maker, &audio_ctx->fBase, &type, &subtype);

	/* TODO: check type and subtype */

	if (audio_ctx->fBase.fIsTransIn)
		cur_level = (audio_ctx->fOrigLevel * in_cur_percent) / 100;
	else
		cur_level = (audio_ctx->fOrigLevel * (100 - in_cur_percent)) / 100;

	ok = TSMILPageMaker_PluginSetSoundLevel(in_maker, in_pix, &cur_level);
	if (!ok)
		return SLIM_E_GENERIC;

	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_AudioTransitionPrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	return SLIM_POLL_DONE;
}

static void
TTransitionAudioCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	return;
}

static slim_pix
TransitionAudioCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_bool ok;
	slim_pix ctx_pix;
	TTransitionAudioCtx *ctx;
	slim_int sound_level;

	ctx_pix = TSMILPageMaker_NewItem(in_maker, sizeof(TTransitionAudioCtx));
	if (slim_pix_nil == ctx_pix)
		return slim_pix_nil;

	ctx = TSMILPageMaker_LockItem(in_maker, ctx_pix);
	ctx->fBase.fOutlinePix = in_pix;
	TTransitionCtx_BaseInitialize(&ctx->fBase, in_trans_pix, in_maker,
		SLIM_E_SMIL_TRANS_CTX_AUDIO, TTransitionAudioCtx_TransitionOne,
		TSMILPageMaker_AudioTransitionPrepareProgress, TTransitionAudioCtx_Finalize);

	ok = TSMILPageMaker_PeekRegionSoundLevel(in_maker, in_pix, in_box, &sound_level);
	if (ok)
		ctx->fOrigLevel = sound_level;
	else
		ctx->fOrigLevel = SLIM_SMIL_DEFAULT_SOUND_LEVEL;

	TSMILPageMaker_UnlockItem(in_maker, ctx_pix);

	return ctx_pix;
}

static slim_bool
TSMILPageMaker_PlayAudioWithTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_dummy, slim_pix in_trans_pix)
{
	slim_bool ok;
	slim_pix ctx_pix;

	ok = TSMILPageMaker_PlayAudioDefault(self, in_pix, in_box, in_dummy);
	if (!ok)
		return slim_false;

	/* TODO: set soundLevel to 0? */

	ctx_pix = TransitionAudioCtx_New(self, in_pix, in_box, in_trans_pix);
	if (slim_pix_nil == ctx_pix)
		return slim_false;
	in_box->uMediaElement.fTransitionCtxPix = ctx_pix;

	if (!TSMILPageMaker_StartTransition(self, in_pix, in_box)) {
		TSMILPageMaker_RemoveItem(self, in_box->uMediaElement.fTransitionCtxPix);
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TSMILPageMaker_TransitionPlayAudio(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_dummy)
{
	slim_pix transition_pix;
	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_pix, in_box, SLIM_TKID_SMILAT_transIn);
	if (transition_pix)
		return TSMILPageMaker_PlayAudioWithTransition(self, in_pix, in_box, in_dummy, transition_pix);
	else
		return TSMILPageMaker_PlayAudioDefault(self, in_pix, in_box, in_dummy);
}





static slim_pix
TransOutAudioCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_pix ctx_pix;
	TTransitionAudioCtx *ctx;

	ctx_pix = TransitionAudioCtx_New(in_maker, in_pix, in_box, in_trans_pix);
	if (slim_pix_nil == ctx_pix)
		return slim_pix_nil;

	ctx = TSMILPageMaker_LockItem(in_maker, ctx_pix);
	ctx->fBase.fIsTransIn = slim_false;
	TSMILPageMaker_UnlockItem(in_maker, ctx_pix);
	return ctx_pix;
}

slim_bool
TSMILPageMaker_StartTransOutAudio(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	slim_pix transition_pix;

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_box_pix, in_box, SLIM_TKID_SMILAT_transOut);
	SLIM_ASSERT(transition_pix);

	in_box->uMediaElement.fTransitionCtxPix =
		TransOutAudioCtx_New(self, in_box_pix, in_box, transition_pix);

	if (!TSMILPageMaker_StartTransition(self, in_box_pix, in_box)) {
		/* you mustn't delete fTrancitionCtxPix */
		TSMILPageMaker_RemoveItem(self, in_box->uMediaElement.fTransitionCtxPix);
		return slim_false;
	}

	return slim_true;
}

void
SMILPageMaker_TransitionAudioInitialize (TSMILPageMakerClass *in_class)
{
	in_class->fPlayAudioProc = TSMILPageMaker_TransitionPlayAudio;
}


#endif
