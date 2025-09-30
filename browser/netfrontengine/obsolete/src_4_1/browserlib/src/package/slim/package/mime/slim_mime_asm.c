/*
	slim_mime_asm.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>

extern slim_pix TMIMEOpaque_NthPix(TMIMEOpaque *self, slim_int in_idx);


SLIM_API slim_bool
TMIMEData_AddRoot(TMIMEData self)
{
  iTMIMEData *iself;
  TMIMETree *tree;
  slim_pix dummy_root, root;
  slim_bool res = slim_false;

  SLIM_ASSERT(self);

  iself = TMIMEData_Lock(self);
  tree = iTMIMEData_MIMETree(iself);
  SLIM_ASSERT(tree);
  dummy_root = iTMIMEData_Data(iself);
  if (dummy_root == slim_pix_nil) {
    SLIM_DP(("TMIMEData 0x%08x is illegal entity.", self));
    goto final;
  }
  root = TMIMETree_FirstChild(tree, dummy_root);
  if (root != slim_pix_nil) {
    SLIM_DP(("TMIMEData 0x%08x already has root.", self));
    goto final;
  }
  root = TMIMETree_NewPart(tree);
  if (root != slim_pix_nil) {
    TMIMETree_ChainChildFirst(tree, dummy_root, root);
    res = slim_true;
  }
 final:
  TMIMEData_Unlock(self);
  return res;
}

extern void iTMIMEData_Finalize(iTMIMEData *iself); /* Ugh!: */
void
TMIMEData_DeleteRoot(TMIMEData self)
{  /* do finalize */
  iTMIMEData *iself;

  iself = TMIMEData_Locate(self);
  iTMIMEData_Finalize(iself);
  slim_memset(iself, 0, sizeof(iTMIMEData)); /* for safe */
  TMIMEData_Unlocate(self);
}

SLIM_API slim_int
TMIMEParts_AddPart(TMIMEParts *self)
{
  TMIMETree *tree;
  slim_pix new_part, parent;
  slim_int count;

  SLIM_ASSERT(self);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  parent = TMIMEParts_Root(self);
  SLIM_ASSERT(parent != slim_pix_nil);

  new_part = TMIMETree_NewPart(tree);
  if (new_part == slim_pix_nil)
    return -1; /* failed */

  count = TMIMEParts_Length(self);
  TMIMETree_ChainChildLast(tree, parent, new_part);
  return count;
}


extern void TMIMETree_FinalizePartRec(TMIMETree *self, slim_pix in_part);
void
TMIMEParts_DeletePart(TMIMEParts *self, slim_int in_index)
{
  TMIMETree *tree;
  slim_pix dst;

  SLIM_ASSERT(self);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  dst = TMIMEOpaque_NthPix(self, in_index);
  /* finalize recursive */
  TMIMETree_FinalizePartRec(tree, dst);
  TMIMETree_Remove(tree, dst);
}

slim_bool
TMIMEParts_MovePart(TMIMEParts *self, slim_int in_from, slim_int in_to)
{
  TMIMETree *tree;
  slim_pix parent, dst, before;
  slim_int count;

  SLIM_ASSERT(self);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  parent = TMIMEParts_Root(self);
  SLIM_ASSERT(parent != slim_pix_nil);

  count = TMIMETree_CountItem(tree, parent, slim_false);
  if (in_to < 0 || in_to >= count || in_from < 0 || in_from >= count)
    return slim_false; /* illegal request */

  if (in_to == in_from)
    return slim_true;

  dst = TMIMEOpaque_NthPix(self, in_from);
  if (dst == slim_pix_nil) /* illegal sequence... */
    return slim_false;

  TMIMETree_Unchain(tree, dst);
  if (in_to == 0) { /* re-chain as first child */
    TMIMETree_ChainChildFirst(tree, parent, dst);
  } else {
    before = TMIMEOpaque_NthPix(self, in_to-1);
    SLIM_ASSERT(before != slim_pix_nil);
    TMIMETree_ChainChildAfter(tree, parent, before, dst);
  }
  return slim_true;
}

SLIM_API slim_int
TMIMEHeaders_AddHeaderSS(TMIMEHeaders *self,
			 slim_char *in_name, slim_int in_namelen,
			 slim_char *in_val, slim_int in_vallen, slim_int in_chset)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix new_header;
  slim_bool ans = slim_false;
  slim_int res = -1;

  SLIM_ASSERT(self);
  SLIM_ASSERT(in_name);
  SLIM_ASSERT(in_namelen > 0);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);
  new_header = TMIMETree_NewHeader(tree);
  if (!new_header)
    return -1;

  header = TMIMETree_LockHeader(tree, new_header);
  if (!TMIMEHeader_SetNameSS(header, in_name, in_namelen))
    goto final;
  if (in_val && in_vallen > 0 &&
      !TMIMEHeader_SetValueSS(header, in_val, in_vallen)) {
    TMIMEHeader_Finalize(header);
    goto final;
  }
  TMIMEHeader_SetCharset(header, in_chset);
  ans = slim_true;

final:
  TMIMETree_UnlockHeader(tree, new_header);
  if (ans) {
    res = TMIMEHeaders_Length(self);
    TMIMETree_ChainChildLast(tree, TMIMEHeaders_Root(self), new_header);
  } else {
    TMIMETree_Remove(tree, new_header);
  }
  return res;
}

SLIM_API slim_int
TMIMEHeaders_AddHeaderIS(TMIMEHeaders *self,
			 slim_int in_name_reg, slim_int in_name_id,
			 slim_char *in_val, slim_int in_vallen, slim_int in_chset)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix new_header;
  slim_bool ans = slim_false;
  slim_int res = -1;

  SLIM_ASSERT(self);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);
  new_header = TMIMETree_NewHeader(tree);
  if (!new_header)
    return -1;

  header = TMIMETree_LockHeader(tree, new_header);
  if (in_val && in_vallen >= 0 &&
      !TMIMEHeader_SetValueSS(header, in_val, in_vallen)) {
    TMIMEHeader_Finalize(header);
    goto final;
  }
  TMIMEHeader_SetNameSpecID(header, in_name_reg, in_name_id);
  TMIMEHeader_SetCharset(header, in_chset);
  ans = slim_true;

final:
  TMIMETree_UnlockHeader(tree, new_header);
  if (ans) {
    res = TMIMEHeaders_Length(self);
    TMIMETree_ChainChildLast(tree, TMIMEHeaders_Root(self), new_header);
  } else {
    TMIMETree_Remove(tree, new_header);
  }
  return res;
}

SLIM_API slim_int
TMIMEHeaders_AddHeaderII(TMIMEHeaders *self,
			 slim_int in_name_reg, slim_int in_name_id,
			 slim_int in_val_reg, slim_int in_val_id)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix new_header;
  slim_int res = -1;

  SLIM_ASSERT(self);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);
  new_header = TMIMETree_NewHeader(tree);
  if (!new_header)
    return -1;

  header = TMIMETree_LockHeader(tree, new_header);
  TMIMEHeader_SetNameSpecID(header, in_name_reg, in_name_id);
  TMIMEHeader_SetValueSpecID(header, in_val_reg, in_val_id);
  TMIMETree_UnlockHeader(tree, new_header);
  res = TMIMEHeaders_Length(self);
  TMIMETree_ChainChildLast(tree, TMIMEHeaders_Root(self), new_header);

  return res;
}

slim_bool
TMIMEHeaders_SetHeaderValueSS(TMIMEHeaders *self, slim_int in_index,
			      slim_char *in_val, slim_int in_vallen, slim_int in_chset)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix dst;
  slim_bool res = slim_false;

  SLIM_ASSERT(self);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);

  dst = TMIMEOpaque_NthPix(self, in_index);
  if (dst == slim_pix_nil) /* illegal index */
    return slim_false;

  header = TMIMETree_LockHeader(tree, dst);
  res = TMIMEHeader_SetValueSS(header, in_val, in_vallen);
  TMIMEHeader_SetCharset(header, in_chset);
  TMIMETree_UnlockHeader(tree, dst);
  return res;
}

slim_bool
TMIMEHeaders_SetHeaderValueSpecID(TMIMEHeaders *self, slim_int in_index,
				  slim_int in_reg, slim_int in_id)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix dst;

  SLIM_ASSERT(self);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);

  dst = TMIMEOpaque_NthPix(self, in_index);
  if (dst == slim_pix_nil) /* illegal index */
    return slim_false;

  header = TMIMETree_LockHeader(tree, dst);
  TMIMEHeader_SetValueSpecID(header, in_reg, in_id);
  TMIMETree_UnlockHeader(tree, dst);
  return slim_true;
}


extern void TMIMETree_FinalizeHeaderRec(TMIMETree *self, slim_pix in_header);
void
TMIMEHeaders_DeleteHeader(TMIMEHeaders *self, slim_int in_index)
{
  TMIMETree *tree;
  slim_pix dst;

  SLIM_ASSERT(self);

  tree = TMIMEHeaders_MIMETree(self);
  SLIM_ASSERT(tree);
  dst = TMIMEOpaque_NthPix(self, in_index);
  if (dst == slim_pix_nil) return;/* illegal index */

  /* finalize recursive... params of this headers */
  TMIMETree_FinalizeHeaderRec(tree, dst);
  TMIMETree_Remove(tree, dst);
}

void
TMIMEParams_DeleteParam(TMIMEParams *self, slim_int in_index)
{
  TMIMETree *tree;
  TMIMEHeader *header;
  slim_pix dst;

  SLIM_ASSERT(self);

  tree = TMIMEParams_MIMETree(self);
  SLIM_ASSERT(tree);
  dst = TMIMEOpaque_NthPix(self, in_index);
  if (dst == slim_pix_nil) return;/* illegal index */
  header = TMIMETree_LocateHeader(tree, dst);
  TMIMEHeader_Finalize(header);
  TMIMETree_UnlocateHeader(tree, dst);
  TMIMETree_Remove(tree, dst);
}

  /* common API for body */
slim_int
TMIMEParts_GetBodyEncode(TMIMEParts *self, slim_int in_index)
{
  SLIM_DP(("TMIMEParts_GetBodyEncode(0x%08x, %d) : not implemented yet.", self, in_index));
  return -1;
}

void
TMIMEParts_DeleteBody(TMIMEParts *self, slim_int in_index)
{
  TMIMETree *tree;
  TMIMEBody *body;
  slim_pix parent, part_pix, body_pix;

  SLIM_ASSERT(self);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  parent = TMIMEParts_Root(self);
  SLIM_ASSERT(parent);
  part_pix = TMIMEOpaque_NthPix(self, in_index);
  if (part_pix == slim_pix_nil)
    return;
  body_pix = TMIMETree_BodyByPart(tree, part_pix);
  if (body_pix != slim_pix_nil) {
    body = TMIMETree_LocateBody(tree, body_pix);
    TMIMEBody_Finalize(body);
    TMIMETree_UnlocateBody(tree, body_pix);    
    TMIMETree_Remove(tree, body_pix);
  }
}

THStream
TMIMEParts_GetBodyStream(TMIMEParts *self, slim_int in_index)
{ /* get THStream from any entity of MIMEFragment */
  SLIM_DP(("TMIMEParts_GetBodyStream(0x%08x, %d) : not implemented yet.", self, in_index));
  return slim_nil;
}

  /* setter */
static slim_bool
TMIMEParts_SetBodyFragment(TMIMEParts *self, slim_int in_index, slim_int in_type,
			   slim_opaque in_data, slim_int in_len,
			   slim_int in_codec, slim_bool in_ref)
{
  TMIMETree *tree;
  TMIMEBody *body;
  slim_pix part_pix, body_pix;

  SLIM_ASSERT(self);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  part_pix = TMIMEOpaque_NthPix(self, in_index);
  if (part_pix == slim_pix_nil)
    return slim_false;
  body_pix = TMIMETree_BodyByPart(tree, part_pix);
  if (body_pix == slim_pix_nil) {
    /* create new body pix */
    body_pix = TMIMETree_NewBody(tree);
    if (body_pix == slim_pix_nil) {
      SLIM_DP(("TMIMEParts_SetBodyFragment : nomem."));
      return slim_false;
    }
    TMIMETree_SetBodyToPart(tree, part_pix, body_pix);
  }
  body = TMIMETree_LocateBody(tree, body_pix);
  TMIMEBody_ResetData(body, in_type, in_data, in_len, in_ref);
  TMIMEBody_SetEntityEncoding(body, in_codec);
  TMIMETree_UnlocateBody(tree, body_pix);
  return slim_true;
}


slim_bool
TMIMEParts_NewBodyStream(TMIMEParts *self, slim_int in_index, THStream in_stream,
			 slim_int in_codec, slim_bool in_delegate)
{ /* can be MACRO */
  slim_int len;

  SLIM_ASSERT(in_stream);

  len = THStream_Length(in_stream);
  SLIM_ASSERT(len >= 0);
  return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_STREAM,
				    (slim_opaque)in_stream, len,
				    in_codec, in_delegate);
}

SLIM_API slim_bool
TMIMEParts_NewBodySS(TMIMEParts *self, slim_int in_index,
		     slim_char *in_data, slim_int in_len, slim_int in_codec,
		     slim_bool in_dup)
{
  TString str;

  SLIM_ASSERT(in_data);
  SLIM_ASSERT(in_len >= 0);

  if (in_dup) {
    str = String_NewSS(in_data, in_len);
    if (!str) {
      SLIM_DP(("TMIMEParts_NewBodySS : nomem"));
      return slim_false;
    }
    return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_STRING,
				      (slim_opaque)str, in_len,
									  in_codec, slim_false);
  } else {
    return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_PTR,
				      (slim_opaque)in_data, in_len,
									  in_codec, slim_true);
  }
}

slim_bool
TMIMEParts_NewBodyPtr(TMIMEParts *self, slim_int in_index,
		      slim_char *in_ptr, slim_int in_len, slim_int in_codec,
		      slim_bool in_delegate)
{ /* can be MACRO */
  SLIM_ASSERT(in_ptr);
  SLIM_ASSERT(in_len >= 0);

  return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_PTR,
				    (slim_opaque)in_ptr, in_len,
				    in_codec, in_delegate);
}

slim_bool
TMIMEParts_NewBodyVH(TMIMEParts *self, slim_int in_index,
		     slim_vhandle in_v, slim_int in_len, slim_int in_codec,
		     slim_bool in_delegate)
{ /* can be MACRO */
  SLIM_ASSERT(in_v);
  SLIM_ASSERT(in_len >= 0);

  return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_VHANDLE,
				    (slim_opaque)in_v, in_len,
				    in_codec, in_delegate);
}

slim_bool
TMIMEParts_NewBodyTS(TMIMEParts *self, slim_int in_index,
		     TString in_str, slim_int in_codec, slim_bool in_delegate)
{ /* can be MACRO */
  slim_int len;

  SLIM_ASSERT(in_str);

  len = TString_Length(in_str);
  return TMIMEParts_SetBodyFragment(self, in_index, SLIM_MIMEFRAGMENT_TYPE_STRING,
				    (slim_opaque)in_str, len,
				    in_codec, in_delegate);
}

slim_bool
TMIMEParts_NewBodyMIMEFrag(TMIMEParts *self, slim_int in_index,
			   TMIMEFragment *in_frag, slim_bool in_delegate)
{
  TMIMEFragment *frag;
  TMIMETree *tree;
  TMIMEBody *body;
  slim_pix part_pix, body_pix;

  SLIM_ASSERT(self);
  SLIM_ASSERT(in_frag);

  tree = TMIMEParts_MIMETree(self);
  SLIM_ASSERT(tree);
  part_pix = TMIMEOpaque_NthPix(self, in_index);
  if (part_pix == slim_pix_nil)
    return slim_false;
  body_pix = TMIMETree_BodyByPart(tree, part_pix);
  if (body_pix == slim_pix_nil) {
    /* create new body pix */
    body_pix = TMIMETree_NewBody(tree);
    if (body_pix == slim_pix_nil) {
      SLIM_DP(("TMIMEParts_SetBodyFragment : nomem."));
      return slim_false;
    }
    TMIMETree_SetBodyToPart(tree, part_pix, body_pix);
  }
  body = TMIMETree_LocateBody(tree, body_pix);
  TMIMEBody_Tidy(body);
  frag = TMIMEBody_Fragment(body);
  *frag = *in_frag;
  if (!in_delegate) { /* check RefSwitch : if ON, turn off it. */
      TMIMEFragment_RefSwitchOff(frag);
  } else { /* turn off preempted fragment's RefSwitch */
      TMIMEFragment_RefSwitchOff(in_frag);
  }
  TMIMETree_UnlocateBody(tree, body_pix);
  return slim_true;
}
