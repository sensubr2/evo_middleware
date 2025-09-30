/*
	plsplitter.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

struct TPLSplitterContext_ {
	TPLPlate fRootPane;
	TOpaqueArray fPanes;
};
typedef struct TPLSplitterContext_ TPLSplitterContext;

static void TPLClassSplitter_SetInterface(TPLClass *in_cls);

slim_bool
TPLGlobal_ClassSplitter_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}

	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLSplitterContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLGlobal_Class_Register(self, cls);

	TPLClassSplitter_SetInterface(cls);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassSplitter_Finalize(TPLGlobal *self)
{
}

static slim_bool
TPLSplitter_Initialize(TPLPlate self)
{
	TPLSplitterContext *ctx;
	slim_bool ret;

	ctx = (TPLSplitterContext *)TPLPlate_LockContext(self);
	ret = TOpaqueArray_Initialize(&(ctx->fPanes));
	if (!ret){
		TPLPlate_UnlockContext(self);
		return slim_false;
	}
	TOpaqueArray_MakeEmpty(&(ctx->fPanes));
	ctx->fRootPane = slim_nil;
	TPLPlate_UnlockContext(self);

	return slim_true;
}

static void
TPLSplitter_Finalize(TPLPlate self)
{
	TPLSplitterContext *ctx;

	ctx = (TPLSplitterContext *)TPLPlate_LockContext(self);
	TOpaqueArray_MakeEmpty(&(ctx->fPanes));
	TOpaqueArray_Finalize(&(ctx->fPanes));
	TPLPlate_UnlockContext(self);
}

slim_bool
TPLSplitter_AddPane(TPLPlate self, TPLPlate in_pane)
{
	TPLSplitterContext *ctx;

	ctx = (TPLSplitterContext *)TPLPlate_LockContext(self);
	TOpaqueArray_Append(&(ctx->fPanes), (slim_opaque)in_pane);
	TPLPlate_UnlockContext(self);

	return slim_true;
}

void
TPLSplitter_SetRoot(TPLPlate self, TPLPlate in_rootpane)
{
	TPLSplitterContext *ctx;

	ctx = (TPLSplitterContext *)TPLPlate_LocateContext(self);
	ctx->fRootPane = in_rootpane;
	TPLPlate_UnlocateContext(self);
}

TPLPlate
TPLSplitter_GetRoot(TPLPlate self)
{
	TPLPlate pane;
	TPLSplitterContext *ctx;

	ctx = (TPLSplitterContext *)TPLPlate_LocateContext(self);
	pane = ctx->fRootPane;
	TPLPlate_UnlocateContext(self);
	return pane;
}

slim_bool
TPLSplitter_IsRoot(TPLPlate self)
{
	TPLSplitterContext *ctx;
	slim_bool is_root;

	ctx = (TPLSplitterContext *)TPLPlate_LocateContext(self);
	if (ctx->fRootPane){
		is_root = slim_false;
	}else{
		is_root = slim_true;
	}
	TPLPlate_UnlocateContext(self);
	return is_root;
}

static void
TPLClassSplitter_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	interface.fInitializeProc = TPLSplitter_Initialize;
	interface.fFinalizeProc = TPLSplitter_Finalize;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
