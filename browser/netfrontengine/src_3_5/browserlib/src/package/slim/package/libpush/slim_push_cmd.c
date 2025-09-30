/*
	slim_push_cmd.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>
#include <slim/package/push/pushstd.h>

/* TPushCommand */

static void
TPushCommand_Initialize(TPushCommand *self)
{
    SLIM_ASSERT(self != slim_nil);
    slim_memset(self, 0, sizeof(TPushCommand));
}

static void
TPushCommand_Finalize(TPushCommand *self)
{
    SLIM_ASSERT(self != slim_nil);
	switch(self->fCommandID){
	case SLIM_PUSHCMD_NOTIFY_ARRIVAL:
	case SLIM_PUSHCMD_NOTIFY_DELETED:
	case SLIM_PUSHCMD_NOTIFY_CONNECTION_STATE:
	case SLIM_PUSHCMD_NOTIFY_ERROR:
		break;

	case SLIM_PUSHCMD_NOTIFY_ARRIVAL_EXTERNAL:
		if (self->u.NotifyArrivalExternal.fBody != slim_nil) {
			slim_handle_free(self->u.NotifyArrivalExternal.fBody);
		}
		break;
		
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
    slim_memset(self, 0, sizeof(TPushCommand));
}

static void
TPushCommand_Clone(TPushCommand *self, TPushCommand *out_obj)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_obj != slim_nil);
	slim_memcpy(out_obj, self, sizeof(TPushCommand));
	if (self->fCommandID == SLIM_PUSHCMD_NOTIFY_ARRIVAL_EXTERNAL
		&& self->u.NotifyArrivalExternal.fLength > 0) {
		slim_handle h;
		h = slim_handle_alloc(self->u.NotifyArrivalExternal.fLength);
		if (h == slim_nil) {
			out_obj->u.NotifyArrivalExternal.fBody = slim_nil;
			out_obj->u.NotifyArrivalExternal.fLength = 0;
		} else {
			slim_byte *p, *q;
			p = slim_handle_lock(h);
			q = slim_handle_lock(self->u.NotifyArrivalExternal.fBody);
			slim_memcpy(p, q, self->u.NotifyArrivalExternal.fLength);
			slim_handle_unlock(h);
			slim_handle_unlock(self->u.NotifyArrivalExternal.fBody);
			out_obj->u.NotifyArrivalExternal.fBody = h;
			out_obj->u.NotifyArrivalExternal.fLength = 0;
		}
	}
}

/* TPushCmdQueue */

slim_bool
TPushCmdQueue_Initialize(TPushCmdQueue *self)
{
	SLIM_ASSERT(self != slim_nil);
    if (!TSpecList_Initialize(&self->fRealQueue, sizeof(TPushCommand)))
		return slim_false;
	
	TPushCommand_Initialize(&self->fReserved);
	self->fUseReserved = slim_false;
	return slim_true;
}

void
TPushCmdQueue_Finalize(TPushCmdQueue *self)
{
	TSpecList *list = &self->fRealQueue;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	/* XXX don't use Lock/Unlock, why ? */
	while ((pix = TSpecList_First(list)) != slim_pix_nil) {
		TPushCommand cmd;
		TSpecList_GetItem(list, pix, &cmd);
		/* TPushCommand_Abort(&cmd); */
		TPushCommand_Finalize(&cmd);
		TSpecList_Remove(list, pix);
	}
	TSpecList_Finalize(list);

	if (self->fUseReserved) {
		/* TPushCommand_Abort(&self->fReserved); */
		TPushCommand_Finalize(&self->fReserved);
	}
}

slim_int
TPushCmdQueue_Length(TPushCmdQueue *self)
{
	slim_int len;
	SLIM_ASSERT(self != slim_nil);
	len = TSpecList_Length(&self->fRealQueue);
	if(self->fUseReserved){
		len += 1;
	}
	return len;
}

void
TPushCmdQueue_PostCommandNoMemory(TPushCmdQueue *self, TPushCommand *in_cmd)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(!self->fUseReserved);
	TPushCommand_Clone(in_cmd, &self->fReserved);
	self->fUseReserved = slim_true;
}

slim_bool
TPushCmdQueue_PostCommand(TPushCmdQueue *self, TPushCommand *in_cmd)
{
	slim_pix pix;
	SLIM_ASSERT(!self->fUseReserved);

	pix = TSpecList_Prepend(&self->fRealQueue, in_cmd);
	if ( pix != slim_pix_nil) {
		return slim_true;
	} else {
		return slim_false;
	}	
}

slim_bool
TPushCmdQueue_PeekCommand(TPushCmdQueue *self, TPushCommand *out_cmd)
{
	slim_pix p;

	if(self->fUseReserved){
		TPushCommand_Clone(&self->fReserved, out_cmd);
		return slim_true;
	}
	p = TSpecList_First(&self->fRealQueue);
	TSpecList_GetItem(&self->fRealQueue, p, out_cmd);
	return slim_true;
}

slim_bool
TPushCmdQueue_GetCommand(TPushCmdQueue *self, TPushCommand *out_cmd)
{
	slim_pix p;

	if(self->fUseReserved){
		TPushCommand_Clone(&self->fReserved, out_cmd);
		self->fUseReserved = slim_false;
		return slim_true;
	}
	p = TSpecList_First(&self->fRealQueue);
	TSpecList_GetItem(&self->fRealQueue, p, out_cmd);
	TSpecList_Remove(&self->fRealQueue, p);
	return slim_true;
}


/* Several Commands */

slim_bool
TPushStandard_PostNotifyArrival(TPushStandard *self, slim_pix in_pix, slim_int in_type)
{
	TPushCommand cmd;
	TPushCommand_Initialize(&cmd);

	cmd.fCommandID = SLIM_PUSHCMD_NOTIFY_ARRIVAL;
	cmd.fSubType   = in_type;
	cmd.u.NotifyArrival.fPix = in_pix;
	if(!TPushStandard_CommandPost(self, &cmd)){
		TPushCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TPushStandard_PostNotifyDeleted(TPushStandard *self, slim_pix in_pix)
{
	TPushCommand cmd;
	TPushCommand_Initialize(&cmd);

	cmd.fCommandID = SLIM_PUSHCMD_NOTIFY_DELETED;
	cmd.fSubType   = 0;
	cmd.u.NotifyArrival.fPix = in_pix;
	if(!TPushStandard_CommandPost(self, &cmd)){
		TPushCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TPushStandard_PostNotifyConnectionState(TPushStandard *self, slim_int in_state)
{
	TPushCommand cmd;
	TPushCommand_Initialize(&cmd);

	cmd.fCommandID = SLIM_PUSHCMD_NOTIFY_CONNECTION_STATE;
	cmd.fSubType   = 0;
	cmd.u.NotifyConnectionState.fState = in_state;
	if(!TPushStandard_CommandPost(self, &cmd)){
		TPushCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}


slim_bool
TPushStandard_PostNotifyError(TPushStandard *self, slim_int in_type, slim_int in_err_code)
{
	return slim_false;
}

slim_bool
TPushStandard_PostNotifyArrivalExternal(TPushStandard *self, slim_byte *in_buf, slim_int in_len, slim_int in_type, slim_int in_charset)
{
	TPushCommand cmd;
	slim_handle h;
	slim_byte *p;
	TPushCommand_Initialize(&cmd);

	if (in_len > 0 && in_buf != slim_nil) {
		h = slim_handle_alloc(in_len);
		if (h == slim_nil) return slim_false;
		p = slim_handle_lock(h);
		slim_memcpy(p, in_buf, in_len);
		slim_handle_unlock(h);
	} else {
		h = slim_nil;
		in_len = 0;
	}
	
	cmd.fCommandID = SLIM_PUSHCMD_NOTIFY_ARRIVAL_EXTERNAL;
	cmd.fSubType   = 0;
	cmd.u.NotifyArrivalExternal.fBody = h;
	cmd.u.NotifyArrivalExternal.fLength = in_len;
	cmd.u.NotifyArrivalExternal.fType = in_type;
	cmd.u.NotifyArrivalExternal.fCharset = in_charset;

	if(!TPushStandard_CommandPost(self, &cmd)){
		TPushCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

SLIM_API slim_int
TPushStandard_CommandNum(TPushStandard *self)
{
	return TPushCmdQueue_Length(&self->fCmdQueue);
}

SLIM_API slim_bool
TPushStandard_CommandGet(TPushStandard *self, TPushCommand *out_cmd)
{
	return TPushCmdQueue_GetCommand(&self->fCmdQueue, out_cmd);
}

SLIM_API slim_bool
TPushStandard_CommandPost(TPushStandard *self, TPushCommand *in_cmd)
{
	return TPushCmdQueue_PostCommand(&self->fCmdQueue, in_cmd);
}

SLIM_API slim_bool
TPushStandard_ReplyToCommand(TPushStandard *self, TPushCommand *in_cmd)
{
	TPushCommand_Finalize(in_cmd);
	return slim_true;
}
