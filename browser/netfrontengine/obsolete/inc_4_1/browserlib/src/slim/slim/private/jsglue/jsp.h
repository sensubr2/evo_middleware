/*
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* jsobj.c */

slim_bool TJSObjectSet_Initialize(TJSClass *self);
void TJSObjectSet_Finalize(TJSClass *self);
slim_bool TJSCell_BelongsToTJSClassGC(TJSCell self);
#define TJSObject_BelongsToTJSClassGC(self) TJSCell_BelongsToTJSClassGC(iTJSObject_Cell(self))

/* jscontext.c */

TJSContext TJSContextObject_Context(TJSClass *in_class, TJSObject self);
TJSObject JSContextObject_New(TJSClass *in_class, TJSContext in_context);
TJSObject TJSContextObject_ObjectPrototype(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_FunctionPrototype(TJSClass *in_class, TJSObject self);

/* jsobjobj.c */

void TJSObject_ResetClass(TJSClass *in_class, TJSObject self, slim_bool in_finalize);
