/*
	slim_smil_animation.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/www/ml/svg/smiltmng.h>
#include <slim/private/www/ml/svg/smilanim.h>

#ifdef   SLIM_CONFIG_USE_SVG

slim_bool
TSMILAnimationItem_SetTypeSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len)
{
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("animate"), 7)) {
		TSMILAnimationItem_SetType(self, SLIM_SMIL_ANIMATION_TYPE_ANIMATE);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("set"), 3)) {
		TSMILAnimationItem_SetType(self, SLIM_SMIL_ANIMATION_TYPE_SET);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("animateColor"), 12)) {
		TSMILAnimationItem_SetType(self, SLIM_SMIL_ANIMATION_TYPE_ANIMATECOLOR);
		return slim_true;
	}

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("animateTransform"), 16)) {
		TSMILAnimationItem_SetType(self, SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM);
		return slim_true;
	}

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("animateMotion"), 13)) {
		TSMILAnimationItem_SetType(self, SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION);
		return slim_true;
	} 

	return slim_false;
}

slim_bool
TSMILAnimationItem_SetAdditiveSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len)
{
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("sum"), 3)) {
		TSMILAnimationItem_SetAdditive(self, SLIM_SMIL_ANIMATION_ADDITIVE_SUM);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("replace"), 7)) {
		TSMILAnimationItem_SetAdditive(self, SLIM_SMIL_ANIMATION_ADDITIVE_REPLACE);
		return slim_true;
	} 

	return slim_false;
}

slim_bool
TSMILAnimationItem_SetAccumulateSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len)
{
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("none"), 4)) {
		TSMILAnimationItem_SetAccumulate(self, SLIM_SMIL_ANIMATION_ACCUMULATE_NONE);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("sum"), 3)) {
		TSMILAnimationItem_SetAccumulate(self, SLIM_SMIL_ANIMATION_ACCUMULATE_SUM);
		return slim_true;
	} 

	return slim_false;
}

slim_bool
TSMILAnimationItem_SetCalcModeSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len)
{
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("linear"), 6)) {
		TSMILAnimationItem_SetCalcMode(self, SLIM_SMIL_ANIMATION_CALCMODE_LINEAR);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("discrete"), 8)) {
		TSMILAnimationItem_SetCalcMode(self, SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("paced"), 5)) {
		TSMILAnimationItem_SetCalcMode(self, SLIM_SMIL_ANIMATION_CALCMODE_PACED);
		return slim_true;
	} 

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("spline"), 6)) {
		TSMILAnimationItem_SetCalcMode(self, SLIM_SMIL_ANIMATION_CALCMODE_SPLINE);
		return slim_true;
	} 

	return slim_false;
}

#if 0

/*
 * usage:
 *  Initialize
 *
 *  NewAnimationItem
 *  RegisterAnimationItem
 *  ...
 *
 *  Progress
 *  ActiveAnimationList
 *  ...
 *
 *  Finalize
 */


slim_bool
TSMILAnimation_Initialize(TSMILAnimation *self, slim_vhandle in_contstr)
{
	if (!TSMILAnimationTree_Initialize(&self->fTree))
		return slim_false;

	if (!TSMILTimingManager_Initialize(&self->fTimingManager, in_contstr)) {
		TSMILAnimationTree_Finalize(&self->fTree);
		return slim_false;
	}

	self->fAnimationItemList = TSMILAnimation_NewItem(self, 1);
	if (!self->fAnimationItemList) {
		TSMILTimingManager_Finalize(&self->fTimingManager);
		TSMILAnimationTree_Finalize(&self->fTree);
		return slim_false;
	}

	return slim_true;
}

void
TSMILAnimation_Finalize(TSMILAnimation *self)
{
	TSMILTimingManager_Finalize(&self->fTimingManager);
	TSMILAnimationTree_Finalize(&self->fTree);
}

slim_int
TSMILAnimation_Progress(TSMILAnimation *self, slim_int in_doc_time)
{
	slim_int res;

	res = TSMILTimingManager_Update(TSMILAnimation_TimingManager(self), in_doc_time);

	return res;
}

slim_pix
TSMILAnimation_NewAnimationItem(TSMILAnimation *self)
{
	slim_pix anim_pix;
	slim_pix timing_pix;
	TSMILAnimationItem *anim_item;

	anim_pix = TSMILAnimation_NewItem(self, sizeof(TSMILAnimationItem));
	if (!anim_pix)
		return slim_pix_nil;

	timing_pix = TSMILTimingManager_NewTimingItem(TSMILAnimation_TimingManager(self));
	if (!timing_pix) {
		TSMILAnimation_RemoveItem(self, anim_pix);
		return slim_pix_nil;
	}

	anim_item = TSMILAnimation_LocateItem(self, anim_pix);
	TSMILAnimation_UnlocateItem(self, anim_pix);

	return anim_pix;
}

slim_bool
TSMILAnimation_RegisterAnimationItem(TSMILAnimation *self, slim_pix in_anim_pix)
{
	SLIM_ASSERT(self->fAnimationItemList);

	TSMILAnimation_ChainChildLast(self, self->fAnimationItemList, in_anim_pix);

	/* check item attributes */

	return slim_true;
}

slim_pix
TSMILAnimation_ActiveAnimationList(TSMILAnimation *self)
{
	return slim_pix_nil;
}

#endif

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
