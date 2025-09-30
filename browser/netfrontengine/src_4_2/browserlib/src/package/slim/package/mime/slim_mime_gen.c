/*
	slim_mime_gen.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>

slim_int iTMIMEGenerator_EndCurrentPart(iTMIMEGenerator *self, slim_opaque inout_info);

/* Scriptor */
TMIMEScriptor
MIMEScriptor_New(TMIMEScriptorClass *classe)
{
	TMIMEScriptor obj;
	iTMIMEScriptor *iobj;
	slim_int size;
	
	SLIM_ASSERT(classe);
	
	if (!classe) return slim_nil;
	size = TMIMEScriptorClass_InstanceSize(classe);
	SLIM_ASSERT(size > 0);
	obj = (TMIMEScriptor)slim_handle_zeroalloc(size);
	if (!obj) return slim_nil;
	
	iobj = TMIMEScriptor_Lock(obj);
	if (classe->fInitialize) {
		if (!(*classe->fInitialize)(iobj)) goto failed;
	}
	iTMIMEScriptor_SetClass(iobj, classe);
	iTMIMEScriptor_SetTrailing(iobj, slim_false);
	iTMIMEScriptor_SetTotal(iobj, 0);
	TMIMEScriptor_Unlock(obj);
	
	return obj;
	
failed:
	TMIMEScriptor_Unlock(obj);
	slim_handle_free((slim_handle)obj);
	return slim_nil;
}

void
TMIMEScriptor_Delete(TMIMEScriptor self)
{
	iTMIMEScriptor *iself;
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEScriptor_Locate(self);
	classe = iTMIMEScriptor_Class(iself);
	if (classe && classe->fFinalize) (*classe->fFinalize)(iself);
	slim_memset(iself, 0, sizeof(iTMIMEScriptor));
	TMIMEScriptor_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

slim_bool
TMIMEScriptor_SetStream(TMIMEScriptor self, THStream in_stream)
{
	iTMIMEScriptor *iself;
	slim_bool ans = slim_true;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEScriptor_Locate(self);
	iTMIMEScriptor_SetStream(iself, in_stream);
	TMIMEScriptor_Unlocate(self);
	return ans;
}

slim_int
TMIMEScriptor_Total(TMIMEScriptor self)
{
	iTMIMEScriptor *iself;
	slim_int res;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEScriptor_Locate(self);
	res = iTMIMEScriptor_Total(iself);
	TMIMEScriptor_Unlocate(self);
	return res;
}

slim_int
iTMIMEScriptor_ScriptVersion(iTMIMEScriptor *self, slim_opaque in_version)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fScriptVersion) return 0;
	return (*classe->fScriptVersion)(self, in_version);
}

slim_int
iTMIMEScriptor_ScriptHeaderII(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fScriptHeaderII) return 0;
	return (*classe->fScriptHeaderII)(self, in_mode, in_name_id,
				    in_val_reg, in_val_id);
}

slim_int
iTMIMEScriptor_ScriptHeaderIS(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fScriptHeaderIS) return 0;
	return (*classe->fScriptHeaderIS)(self, in_mode, in_name_id,
				    in_val, in_vallen, in_valchset);
}

slim_int
iTMIMEScriptor_ScriptHeaderSS(iTMIMEScriptor *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fScriptHeaderSS) return 0;
	return (*classe->fScriptHeaderSS)(self, in_mode, in_name, in_namelen,
				    in_val, in_vallen, in_valchset);
}

slim_int
iTMIMEScriptor_EndHeader(iTMIMEScriptor *self, slim_opaque inout_info)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fEndHeader) return 0;
	return (*classe->fEndHeader)(self, inout_info);
}

slim_int
iTMIMEScriptor_ScriptBody(iTMIMEScriptor *self, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fScriptBody) return 0;
	return (*classe->fScriptBody)(self, in_stream, in_off, out_cons);
}

slim_int
iTMIMEScriptor_EndCurrentPart(iTMIMEScriptor *self, slim_opaque inout_info)
{
	TMIMEScriptorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEScriptor_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fEndCurrentPart) return 0;
	return (*classe->fEndCurrentPart)(self, inout_info);
}



/* Reciter */
TMIMEReciter
MIMEReciter_New(TMIMEReciterClass *classe, TMIMEGenerator in_gen)
{
	TMIMEReciter obj;
	iTMIMEReciter *iobj;
	slim_int size;
	
	SLIM_ASSERT(classe);
	
	if (!classe) return slim_nil;
	size = TMIMEReciterClass_InstanceSize(classe);
	obj = (TMIMEReciter)slim_handle_zeroalloc(size);
	if (!obj) return slim_nil;
	
	iobj = TMIMEReciter_Lock(obj);
	if (classe->fInitialize) {
		if (!(*classe->fInitialize)(iobj)) goto failed;
	}
	iTMIMEReciter_SetClass(iobj, classe);
	iTMIMEReciter_SetGenerator(iobj, in_gen);
	iTMIMEReciter_SetState(iobj, SLIM_MIMERECITER_STATE_UNREADY);
	iTMIMEReciter_SetDirection(iobj, SLIM_DOWN);
	iTMIMEReciter_SetMode(iobj, SLIM_MIME_RECITER_MODE_ITERATE);
	TMIMEReciter_Unlock(obj);
	
	return obj;
	
failed:
	TMIMEReciter_Unlock(obj);
	slim_handle_free((slim_handle)obj);
	return slim_nil;
}

void
TMIMEReciter_Delete(TMIMEReciter self)
{
	iTMIMEReciter *iself;
	TMIMEReciterClass *classe;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEReciter_Locate(self);
	classe = iTMIMEReciter_Class(iself);
	if (classe && classe->fFinalize) (*classe->fFinalize)(iself);
	slim_memset(iself, 0, sizeof(iTMIMEReciter));
	TMIMEReciter_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

slim_bool
TMIMEReciter_SetGenerator(TMIMEReciter self, TMIMEGenerator in_gen)
{
	iTMIMEReciter *iself;
	slim_bool ans = slim_true;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEReciter_Locate(self);
	iTMIMEReciter_SetGenerator(iself, in_gen);
	TMIMEReciter_Unlocate(self);
	return ans;
}

slim_bool
TMIMEReciter_SetMIMEData(TMIMEReciter self, TMIMEData in_data)
{
	iTMIMEReciter *iself;
	slim_bool ans = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	
	iself = TMIMEReciter_Locate(self);
	if (!iTMIMEReciter_MIMEData(iself)) {
		iTMIMEReciter_SetMIMEData(iself, in_data);
		ans = slim_true;
	}
	TMIMEReciter_Unlocate(self);
	return ans;
}

slim_int
iTMIMEReciter_Recite(iTMIMEReciter *iself)
{
	TMIMEEPInfo info;
	TMIMEReciterClass *classe;
	TMIMEIterator *iter;
	TString bound;
	void *foo;
	slim_bool ans, body;
	slim_int type, len, res;
	
	SLIM_ASSERT(iself);
	iter = iTMIMEReciter_Iterator(iself);

entry:
	type = SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY;
	body = slim_false;
	switch (iTMIMEReciter_Mode(iself)) {
	case SLIM_MIME_RECITER_MODE_ITERATE:
		goto recite;
	case SLIM_MIME_RECITER_MODE_TOCHILDREN:
		res = TMIMEIterator_GetSelfBoundary(iter, &bound);
		iself->fPartsCount++;
		break;
	case SLIM_MIME_RECITER_MODE_TOPARENT:
		iself->fPartsCount--;
		if(iself->fPartsCount)
			type = SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_NEXT;
		else{
			type = SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY;
/*			body = slim_true; */
			/* force insert an empty line */
		}
	case SLIM_MIME_RECITER_MODE_TOBROTHER:
		res = TMIMEIterator_GetParentsBoundary(iter, &bound);
		break;
	default:
		SLIM_ASSERT(0);
		return SLIM_E_GENERIC;
	}

	if (res != SLIM_E_OK) { /* something wrong */
		goto final;
	}
	TMIMEEPInfo_SetType(&info, type);
	TMIMEEPInfo_SetpBoundary(&info, &bound);
	if (!body) { /* check body */
		foo = TMIMEIterator_LocateBody(iter, &len, slim_nil, slim_nil);
		if (!foo) {
			len = 0;
			TMIMEEPInfo_SetHasBody(&info, slim_false);
		} else {
			TMIMEIterator_UnlocateBody(iter);
			TMIMEEPInfo_SetHasBody(&info, slim_true);
		}
		body = (len != 0);
	}
/*	TMIMEEPInfo_SetHasBody(&info, body);*/

	res = iTMIMEGenerator_EndCurrentPart(iTMIMEReciter_IGenerator(iself), (slim_opaque)&info);
	TString_Delete(bound);
	if (res != SLIM_E_OK)
		return res;

	switch (iTMIMEReciter_Mode(iself)) {
	case SLIM_MIME_RECITER_MODE_TOCHILDREN:
		ans = TMIMEIterator_VisitFirstChild(iter); /* move */
		SLIM_ASSERT(ans);
		iTMIMEReciter_SetDirection(iself, SLIM_DOWN);
		break;
	case SLIM_MIME_RECITER_MODE_TOBROTHER:
		ans = TMIMEIterator_VisitNext(iter); /* move */
		SLIM_ASSERT(ans);
		iTMIMEReciter_SetDirection(iself, SLIM_DOWN);
		break;
	case SLIM_MIME_RECITER_MODE_TOPARENT:
		ans = TMIMEIterator_VisitParent(iter); /* move */
		SLIM_ASSERT(ans);
		iTMIMEReciter_SetDirection(iself, SLIM_RIGHT);
		iTMIMEReciter_SetMode(iself, SLIM_MIME_RECITER_MODE_ITERATE);
		goto traverse;
	default:
		SLIM_ASSERT(0);
		return SLIM_E_GENERIC;
	}
	iTMIMEReciter_SetMode(iself, SLIM_MIME_RECITER_MODE_ITERATE);
	/* go through */

recite:
	classe = iTMIMEReciter_Class(iself);
	if (!classe || !classe->fRecite) return SLIM_E_GENERIC;
	res = (*classe->fRecite)(iself);
	
	if (res != SLIM_E_OK) 
		goto final;
	
	/* traverse next */
traverse:
	SLIM_ASSERT(iTMIMEReciter_Mode(iself) == SLIM_MIME_RECITER_MODE_ITERATE);
	res = SLIM_E_WOULDBLOCK;
	switch (iTMIMEReciter_Direction(iself)) {
	case SLIM_DOWN:
		ans = TMIMEIterator_VisitFirstChild(iter);
		if (ans) { /* change mode */
			TMIMEIterator_VisitParent(iter); /* back */
			iTMIMEReciter_SetMode(iself, SLIM_MIME_RECITER_MODE_TOCHILDREN);
			goto entry;
		}
		iTMIMEReciter_SetDirection(iself, SLIM_RIGHT);
		/* go through */
	case SLIM_RIGHT:
		while (1) {
			ans = TMIMEIterator_VisitNext(iter);
			if (ans) { /* change mode */
				TMIMEIterator_VisitPrev(iter); /* back */
				iTMIMEReciter_SetMode(iself, SLIM_MIME_RECITER_MODE_TOBROTHER);
				goto entry;
			}
			ans = TMIMEIterator_VisitParent(iter);
			if (!ans) { /* its a root part.,,no more part */
				iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_DONE);
				return SLIM_E_OK; /* escape */
			} else { /* change mode */
				TMIMEIterator_VisitLastChild(iter); /* back */
				iTMIMEReciter_SetMode(iself, SLIM_MIME_RECITER_MODE_TOPARENT);
				goto entry;
			}
		}
		SLIM_ASSERT(slim_false);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
final:
	return res;
}


/* Generator */
TMIMEGenerator
MIMEGenerator_New(TMIMEGeneratorClass *classe)
{
	TMIMEGenerator obj;
	iTMIMEGenerator *iobj;
	TMIMEScriptorClass *scriptor_class;
	TMIMEReciterClass *reciter_class;
	TMIMEScriptor scriptor = slim_nil;
	TMIMEReciter reciter = slim_nil;
	slim_int size;
	
	SLIM_ASSERT(classe);
	size = TMIMEGeneratorClass_InstanceSize(classe);
	SLIM_ASSERT(size > 0);
	obj = (TMIMEGenerator)slim_handle_zeroalloc(size);
	if (!obj) return slim_nil;
	
	iobj = TMIMEGenerator_Lock(obj);
	iTMIMEGenerator_SetClass(iobj,classe);
	
	if (classe->fInitialize) {
		if (!(*classe->fInitialize)(iobj)) /* it set classes both Reciter and Scriptor */
			goto failed;
	}
	scriptor_class = iTMIMEGenerator_ScriptorClass(iobj);
	if (scriptor_class) {
		scriptor = MIMEScriptor_New(scriptor_class);
		if (!scriptor) goto failed;
	}
	reciter_class = iTMIMEGenerator_ReciterClass(iobj);
	if (reciter_class) {
		reciter = MIMEReciter_New(reciter_class, obj);
		if (!reciter) goto failed;
	}
	iTMIMEGenerator_SetScriptor(iobj, scriptor);
	iTMIMEGenerator_SetReciter(iobj, reciter);
	
	TMIMEGenerator_Unlock(obj);
	return obj;
	
failed:
	TMIMEGenerator_Unlock(obj);
	TMIMEGenerator_Delete(obj);
	return slim_nil;
}

void
TMIMEGenerator_Delete(TMIMEGenerator self)
{
	iTMIMEGenerator *iself;
	TMIMEGeneratorClass *classe;
	TMIMEScriptor scr;
	TMIMEReciter rct;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEGenerator_Locate(self);
	classe = iTMIMEGenerator_Class(iself);
	if (classe && classe->fFinalize) (*classe->fFinalize)(iself);
	/* finalize base member */
	scr = iTMIMEGenerator_Scriptor(iself);
	rct = iTMIMEGenerator_Reciter(iself);
	if (scr) TMIMEScriptor_Delete(scr);
	if (rct) TMIMEReciter_Delete(rct);
	slim_memset(iself, 0, sizeof(iTMIMEGenerator));
	TMIMEGenerator_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

/*
* set only once.
*/
slim_bool
TMIMEGenerator_SetMIMEData(TMIMEGenerator self, TMIMEData in_data)
{
	iTMIMEGenerator *iself;
	slim_bool ans;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	
	iself = TMIMEGenerator_Locate(self);
	ans = iTMIMEGenerator_SetMIMEData(iself, in_data);
	TMIMEGenerator_Unlocate(self);
	return ans;
}

slim_bool
TMIMEGenerator_SetStream(TMIMEGenerator self, THStream in_stream)
{
	iTMIMEGenerator *iself;
	slim_bool ans;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_stream);
	
	iself = TMIMEGenerator_Locate(self);
	ans = iTMIMEGenerator_SetStream(iself, in_stream);
	TMIMEGenerator_Unlocate(self);
	return ans;
}

slim_int
TMIMEGenerator_GetWrittenLength(TMIMEGenerator self)
{
	iTMIMEGenerator *iself;
	slim_int res;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEGenerator_Locate(self);
	res = TMIMEScriptor_Total(iTMIMEGenerator_Scriptor(iself));
	TMIMEGenerator_Unlocate(self);
	return res;
}

static slim_int
iTMIMEScriptor_CheckStream(iTMIMEScriptor *self)
{
	THStream str;
	slim_int rest;
	slim_byte *dummy;
	
	SLIM_ASSERT(self);
	
	str = iTMIMEScriptor_Stream(self);
	if (!str) { /* estimate length mode */
		rest = SLIM_INT_MAX;
	} else {
		THStream_LockWriteWindow(str, &dummy, &rest, slim_nil);
		THStream_UnlockWriteWindow(str, slim_false, 0, 0);
		if (rest <= 0) return SLIM_E_WOULDBLOCK;
	}
	iTMIMEScriptor_SetCurrentRest(self, rest);
	return SLIM_E_OK;
}

slim_int
TMIMEGenerator_Progress(TMIMEGenerator self)
{
	iTMIMEGenerator *iself;
	TMIMEGeneratorClass *classe;
	slim_int res = SLIM_E_GENERIC;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEGenerator_Lock(self);
	classe = iTMIMEGenerator_Class(iself);
	if (!classe || !classe->fProgress) {
		TMIMEGenerator_Unlock(self);
		return res;
	}
	iTMIMEGenerator_LockScriptor(iself);
	iTMIMEGenerator_LockReciter(iself);
	res = iTMIMEScriptor_CheckStream(iTMIMEGenerator_IScriptor(iself));
	if (res != SLIM_E_OK) goto final;
	
	/* actually process */
	res = (*classe->fProgress)(iself);
	
final:
	iTMIMEGenerator_UnlockScriptor(iself);
	iTMIMEGenerator_UnlockReciter(iself);
	TMIMEGenerator_Unlock(self);
	
	return res;
}

/* callback */
slim_int
iTMIMEGenerator_ReciteVersion(iTMIMEGenerator *self, slim_opaque in_version)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fReciteVersion) return 0;
	return (*classe->fReciteVersion)(self, in_version);
}

slim_int
iTMIMEGenerator_ReciteHeaderNameII(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fReciteHeaderII) return 0;
	return (*classe->fReciteHeaderII)(self, in_mode, in_name_id,
		in_val_reg, in_val_id);
}

slim_int
iTMIMEGenerator_ReciteHeaderIS(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fReciteHeaderIS) return 0;
	return (*classe->fReciteHeaderIS)(self, in_mode, in_name_id,
		in_val, in_vallen, in_valchset);
}

slim_int
iTMIMEGenerator_ReciteHeaderSS(iTMIMEGenerator *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fReciteHeaderSS) return 0;
	return (*classe->fReciteHeaderSS)(self, in_mode, in_name, in_namelen,
		in_val, in_vallen, in_valchset);
}

slim_int
iTMIMEGenerator_EndHeader(iTMIMEGenerator *self, slim_opaque inout_info)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fEndHeader) return 0;
	return (*classe->fEndHeader)(self, inout_info);
}

slim_int
iTMIMEGenerator_AppendBody(iTMIMEGenerator *self, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fAppendBody) return 0;
	return (*classe->fAppendBody)(self, in_stream, in_off, out_cons);
}

slim_int
iTMIMEGenerator_EndCurrentPart(iTMIMEGenerator *self, slim_opaque inout_info)
{
	TMIMEGeneratorClass *classe;
	
	SLIM_ASSERT(self);
	
	classe = iTMIMEGenerator_Class(self);
	if (!classe) return SLIM_E_GENERIC;
	if (!classe->fEndCurrentPart) return 0;
	return (*classe->fEndCurrentPart)(self, inout_info);
}

