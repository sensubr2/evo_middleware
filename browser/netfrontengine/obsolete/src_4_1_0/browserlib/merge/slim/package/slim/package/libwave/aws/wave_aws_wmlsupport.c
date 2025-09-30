/*
	wave_wmlsupport.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/package/wave/wmlspprt.h>

#ifdef SLIM_CONFIG_USE_WML

struct TWMLButton_ {
	TAWSPane fPane; /* Ugh! do not need this */
	TString fLabel;
	slim_int fCharSet;
	slim_int fType;
	slim_bool fOptional;
	slim_pix fTarget;
};
typedef struct TWMLButton_ TWMLButton;

static void 
TWMLButton_Tidy(TWMLButton * self, slim_bool in_finalize)
{
	if(in_finalize){
		if(self->fLabel)
			TString_Delete(self->fLabel);
	}
	slim_memset(self, 0, sizeof(TWMLButton));
}

slim_bool 
TWMLButton_Initialize(TWMLButton * self, TAWSPane in_pane, slim_char *in_label, slim_int in_len, slim_int in_charset, slim_int in_type, slim_bool in_optional, slim_pix in_target)
{
	SLIM_ASSERT(self);
	TWMLButton_Tidy(self, slim_false);
	self->fLabel = String_NewSS(in_label, in_len);
	if(!self->fLabel)
		return slim_false;
	self->fPane = in_pane;
	self->fCharSet = in_charset;
	self->fType = in_type;
	self->fOptional = in_optional;
	self->fTarget = in_target;

	return slim_true;
}

static void 
TWMLButton_Finalize(TWMLButton * self)
{
	SLIM_ASSERT(self);
	TWMLButton_Tidy(self, slim_true);
}

typedef TSpecList TWMLButtonList;

#define TWMLButtonList_Initialize(self) (TSpecList_Initialize((self),sizeof(TWMLButton)))
#define TWMLButtonList_Finalize(self)		{TSpecList_Finalize((self));}
#define TWMLButtonList_MakeEmpty(self)		{TSpecList_MakeEmpty((self));}
#define TWMLButtonList_IsEmpty(self)			(TSpecList_IsEmpty((self)))
#define TWMLButtonList_Length(self)			(TSpecList_Length((self)))
#define TWMLButtonList_Nth(self, in_n) (TSpecList_Nth((self), (in_n)))
#define TWMLButtonList_First(self)			(TSpecList_First(self))
#define TWMLButtonList_Last(self)			(TSpecList_Last(self))
#define TWMLButtonList_Next(self, pix)		(TSpecList_Next((self),(slim_pix)(pix)))
#define TWMLButtonList_Prev(self, pix)		(TSpecList_Prev((self),(slim_pix)(pix)))
#define TWMLButtonList_GetItem(self, pix, r)	(TSpecList_GetItem((self),(slim_pix)(pix), (r)))
#define TWMLButtonList_SetItem(self, pix, r)	(TSpecList_SetItem((self),(slim_pix)(pix), (r)))
#define TWMLButtonList_LockItem(self, pix)	((TWMLButton *)TSpecList_LockItem(self,(slim_pix)(pix)))
#define TWMLButtonList_LocateItem(self, pix)	((TWMLButton *)TSpecList_LocateItem(self,(slim_pix)(pix)))
#define TWMLButtonList_UnlockItem(self, pix)	(TSpecList_UnlockItem(self,(slim_pix)(pix)))
#define TWMLButtonList_UnlocateItem(self, pix)	(TSpecList_UnlocateItem(self,(slim_pix)(pix)))
#define TWMLButtonList_Prepend(self, r)		(TSpecList_Prepend((self), (r)))
#define TWMLButtonList_Append(self, r)		(TSpecList_Append((self), (r)))
#define TWMLButtonList_Remove(self, pix)	(TSpecList_Remove((self), (slim_pix)(pix)))
#define TWMLButtonList_RemoveFirst(self)	(TSpecList_Remove((self), TWMLButtonList_First(self)))
#define TWMLButtonList_RemoveLast(self)		(TSpecList_Remove((self), TWMLButtonList_Last(self)))

#define TWMLButtonList_BeginVisit(self, pix, visit)	(TSpecList_BeginVisit((self),(slim_pix)(pix),(visit)))
#define TWMLButtonList_EndVisit(self, visit)		(TSpecList_EndVisit((self), (visit)))
#define TWMLButtonList_VisitFirst(self, visit)		((TWMLButton *)(TSpecList_VisitFirst((self), (visit))))
#define TWMLButtonList_VisitLast(self, visit)		((TWMLButton *)(TSpecList_VisitLast((self), (visit))))
#define TWMLButtonList_VisitNext(self, visit)		((TWMLButton *)(TSpecList_VisitNext((self), (visit))))
#define TWMLButtonList_VisitPrev(self, visit)		((TWMLButton *)(TSpecList_VisitPrev((self), (visit))))
#define TWMLButtonList_VisitAt(self, pix, visit)		((TWMLButton *)(TSpecList_VisitAt((self),(slim_pix)(pix), (visit))))


struct iTWMLSupport_ {
	TAWSPane fPane;
	slim_int fCharSet;
	TWMLButtonList fButtons;
};
#define TWMLSupport_Lock(self) ((iTWMLSupport *)slim_handle_lock((slim_handle)(self)))
#define TWMLSupport_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TWMLSupport_Locate(self) ((iTWMLSupport*)slim_handle_locate((slim_handle)(self)))
#define TWMLSupport_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

#define iTWMLSupport_Buttons(iself) (&(iself->fButtons))

static void
iTWMLSupport_Tidy(iTWMLSupport * self, slim_bool in_finalize)
{
	if(in_finalize){
		TWMLButtonList_Finalize(iTWMLSupport_Buttons(self));
	}
	slim_memset(self, 0, sizeof(iTWMLSupport));
}

TWMLSupport 
WMLSupport_New(TAWSPane in_pane)
{
	TWMLSupport self;
	iTWMLSupport * iself;
	self = (TWMLSupport)slim_handle_zeroalloc(sizeof(iTWMLSupport));
	if(!self)
		return slim_nil;

	iself = TWMLSupport_Lock(self);
	iTWMLSupport_Tidy(iself, slim_false);
	if(!TWMLButtonList_Initialize(iTWMLSupport_Buttons(iself)))
		goto error_exit;
	iself->fPane = in_pane;
	TWMLSupport_Unlock(self);
	return self;

error_exit:
	TWMLSupport_Unlock(self);
	slim_handle_free((slim_handle)self);
	return slim_nil;
}

void 
TWMLSupport_Delete(TWMLSupport self)
{
	iTWMLSupport * iself;
	TWMLButtonList * buttons;
	TWMLButton * aButton;
	TListVisit visit;

	SLIM_ASSERT(self);

	iself = TWMLSupport_Lock(self);
	buttons = iTWMLSupport_Buttons(iself);
	if(!TWMLButtonList_IsEmpty(buttons)){
		TWMLButtonList_BeginVisit(buttons, slim_pix_nil, &visit);
		aButton = TWMLButtonList_VisitFirst(buttons, &visit);
		while(aButton){
			TWMLButton_Finalize(aButton);
			aButton = TWMLButtonList_VisitNext(buttons, &visit);
		}
		TWMLButtonList_EndVisit(buttons, &visit);
	}
	iTWMLSupport_Tidy(iself, slim_true);
	TWMLSupport_Unlock(self);
	slim_handle_free((slim_handle)self);
}

TAWSPane 
TWMLSupport_Pane(TWMLSupport self)
{
	return (TAWSPane) slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTWMLSupport, fPane));
}

slim_bool 
TWMLSupport_DoButtonAdd(TWMLSupport self, TAWSPane in_pane, slim_char *in_label, slim_int in_len, slim_int in_charset, slim_int in_type, slim_bool in_optional, slim_pix in_target)
{
	TWMLButton button;
	TWMLButton * aButton;
	TWMLButtonList *buttons;
	iTWMLSupport * iself;
	slim_pix pix;

	aButton = &button;

	/* assume single pane */
	SLIM_ASSERT( (TWMLSupport_Length(self) == 0 ) || (TWMLSupport_Pane(self) == in_pane));
	SLIM_ASSERT( (TWMLSupport_Length(self) == 0 ) || (TWMLSupport_CharSet(self) == in_charset));

	if(!TWMLButton_Initialize(aButton, in_pane, in_label, in_len, in_charset, in_type, in_optional, in_target))
		return slim_false;
	iself = TWMLSupport_Lock(self);
	buttons = iTWMLSupport_Buttons(iself);

	if(TWMLButtonList_Length(buttons) == 0) {
		iself->fPane = in_pane;
		iself->fCharSet = in_charset;
	}
	pix = TWMLButtonList_Append(buttons, aButton);
	if(pix == slim_pix_nil){
		TWMLButton_Finalize(aButton);
		TWMLSupport_Unlock(self);
		return slim_false;
	}
	TWMLSupport_Unlock(self);
	return slim_true;
}

slim_int 
TWMLSupport_CharSet(TWMLSupport self)
{
	return slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTWMLSupport, fCharSet));
}

slim_int 
TWMLSupport_Length(TWMLSupport self)
{
	iTWMLSupport * iself;
	slim_int length;
	iself = TWMLSupport_Locate(self);
	length = TWMLButtonList_Length(iTWMLSupport_Buttons(iself));
	TWMLSupport_Unlocate(self);
	return length;
}

slim_pix 
TWMLSupport_Nth(TWMLSupport self, slim_int in_n)
{
	iTWMLSupport * iself;
	slim_pix pix;
	iself = TWMLSupport_Locate(self);
	pix = TWMLButtonList_Nth(iTWMLSupport_Buttons(iself), in_n);
	TWMLSupport_Unlocate(self);
	return pix;
}

slim_pix 
TWMLSupport_First(TWMLSupport self)
{
	iTWMLSupport * iself;
	slim_pix pix;
	iself = TWMLSupport_Locate(self);
	pix = TWMLButtonList_First(iTWMLSupport_Buttons(iself));
	TWMLSupport_Unlocate(self);
	return pix;
}

slim_pix 
TWMLSupport_Next(TWMLSupport self, slim_pix current)
{
	iTWMLSupport * iself;
	slim_pix pix;
	iself = TWMLSupport_Locate(self);
	pix = TWMLButtonList_Next(iTWMLSupport_Buttons(iself), current);
	TWMLSupport_Unlocate(self);
	return pix;
}

TString 
TWMLSupport_GetItem(TWMLSupport self, slim_pix in_pix, TAWSPane * out_pane, slim_int * out_type, slim_bool * out_optional, slim_pix * out_pix)
{
	iTWMLSupport * iself;
	TWMLButton button;
	TWMLButton * aButton;
	aButton = &button;

	iself = TWMLSupport_Locate(self);
	TWMLButtonList_GetItem(iTWMLSupport_Buttons(iself), in_pix, aButton);
	TWMLSupport_Unlocate(self);
	if(out_pane)
		*out_pane = aButton->fPane;
	if(out_type)
		*out_type = aButton->fType;
	if(out_optional)
		*out_optional = aButton->fOptional;
	if(out_pix)
		*out_pix = aButton->fTarget;
	return aButton->fLabel;
}

#else
/*#error If you don't use WML, you don't need to compile this file.*/
#error If you don_t use WML, you don_t need to compile this file.
#endif /* SLIM_CONFIG_USE_WML */
