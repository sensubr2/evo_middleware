/*
	slim_mime_parser.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>

/* prototypes */
/* Maker */
    /* construct */
slim_pix iTMIMEMaker_NewChildPart(iTMIMEMaker *self, slim_pix in_parent); /* chain child last */
slim_pix iTMIMEMaker_NewHeader(iTMIMEMaker *self, slim_pix in_parent); /* chain child last */
slim_pix iTMIMEMaker_NewBody(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec); /* chain child last */
    /* setter/append */
slim_int  iTMIMEMaker_AppendContent(iTMIMEMaker *self, slim_pix in_body, slim_byte *in_data, slim_int in_len, slim_int in_codec);


/* Reader */

/* Director */


/* macro */
#ifdef SLIM_CONFIG_DEBUG
#define METHODCHECK(c,m,ret) {if (!(c) || !(c)->m) return ret;}
#else
#define METHODCHECK(c,m,ret)
#endif

#define ERRORCHECK(self,ret) {if (iTMIMEParser_State((self)) == SLIM_MIMEParser_STATE_ERROR) { \
SLIM_ASSERT(slim_false); SLIM_DP(("TMIMEParser 0x%08x has encounted an error %d", (self), iTMIMEParser_Error((self)))); return ret; }}
/* */

/* Factory */
#if 1
#define TMIMEMaker_Locate(self) (iTMIMEMaker*)slim_handle_locate((slim_handle)(self))
#define TMIMEMaker_Unlocate(self) slim_handle_unlocate((slim_handle)(self))

TMIMEMaker
MIMEMaker_New(TMIMEMakerClass *classe, TMIMETree *in_tree)
{
    TMIMEMaker res;
    iTMIMEMaker *ires;
    slim_int size;

    SLIM_ASSERT(classe);
    SLIM_ASSERT(in_tree);

    size = TMIMEMakerClass_InstanceSize(classe);
    SLIM_ASSERT(size > 0);
    res = (TMIMEMaker)slim_handle_zeroalloc(size);
    if (!res) return res;

    ires = TMIMEMaker_Lock(res);
    if (classe->fInitialize) {
      if (!(*classe->fInitialize)(ires, in_tree))
	goto failed;
    }
    /* set base */
    iTMIMEMaker_SetClass(ires, classe);
    iTMIMEMaker_SetMIMETree(ires, in_tree);
    TMIMEMaker_Unlock(res);
    return res;

  failed:
    TMIMEMaker_Unlock(res);
    slim_handle_free((slim_handle)res);
    return slim_nil;
}

void
TMIMEMaker_Delete(TMIMEMaker self)
{
    iTMIMEMaker *iself;
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    iself = TMIMEMaker_Lock(self);
    classe = iTMIMEMaker_Class(iself);
    SLIM_ASSERT(classe);
    if (classe->fFinalize) (*classe->fFinalize)(iself);
    slim_memset(iself, 0, sizeof(iTMIMEMaker)); /* for safe... */
    TMIMEMaker_Unlock(self);
    slim_handle_free((slim_handle)self);
}


#else
slim_bool
TMIMEMaker_Initialize(TMIMEMaker *self, TMIMEMakerClass *classe, TMIMEDataClass *in_mime_class)
{
    TTree *tree;

    SLIM_ASSERT(self);
    SLIM_ASSERT(classe);

    TMIMEMaker_SetClass(self, classe);
    tree = MIMEData_Tree(in_mime_class);
    SLIM_ASSERT(tree);
    TMIMEMaker_SetTree(self, tree);
    return TTree_Initialize(tree);
}

void
TMIMEMaker_Finalize(TMIMEMaker *self)
{
    TMIMEMakerClass *classe;
    TTree *tree;

    SLIM_ASSERT(self);
    tree = TMIMEMaker_Tree(self);
    TTree_Finalize(tree);
    classe = TMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    if (classe->fFinalize) (*classe->fFinalize)(self);
}
#endif

void
TMIMEMaker_SetParser(TMIMEMaker self, TMIMEParser in_parser)
{
  iTMIMEMaker *iself;

  SLIM_ASSERT(self);
  SLIM_ASSERT(in_parser);

  iself = TMIMEMaker_Locate(self);
  iTMIMEMaker_SetDirector(iself, in_parser);
  TMIMEMaker_Unlocate(self);
}


/* construct */
slim_pix
iTMIMEMaker_NewChildPart(iTMIMEMaker *self, slim_pix in_parent)
{ /* chain child last */
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_parent != slim_pix_nil);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewChildPart);
    METHODCHECK(classe,fNewChildPart,slim_pix_nil);
    return (*classe->fNewChildPart)(self, in_parent);
}

slim_pix
iTMIMEMaker_NewHeader(iTMIMEMaker *self, slim_pix in_part)
{ /* chain child last */
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_part != slim_pix_nil);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewHeader);
    METHODCHECK(classe,fNewHeader,slim_pix_nil);
    return (*classe->fNewHeader)(self, in_part);
}

slim_pix
iTMIMEMaker_NewParam(iTMIMEMaker *self, slim_pix in_header)
{ /* chain child last */
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_header != slim_pix_nil);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewHeader);
    METHODCHECK(classe,fNewParam,slim_pix_nil);
    return (*classe->fNewParam)(self, in_header);
}

slim_pix
iTMIMEMaker_NewBody(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec)
{ /* chain child last */
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_part != slim_pix_nil);

    classe = iTMIMEMaker_Class(self);
    
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewBody);

    METHODCHECK(classe,fNewBody,slim_pix_nil);
    return (*classe->fNewBody)(self, in_part, in_charset, in_codec);
}

/* setter/append */
slim_bool
iTMIMEMaker_SetHeaderSrcSS(iTMIMEMaker *self, slim_pix in_header,
                            slim_int in_src, slim_char *in_data, slim_int in_len)
{
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_header != slim_pix_nil);
    SLIM_ASSERT(in_data);
    SLIM_ASSERT(in_len > 0);

    classe = iTMIMEMaker_Class(self);

    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fSetHeaderSrcSS);

    METHODCHECK(classe,fSetHeaderSrcSS,slim_false);
    return (*classe->fSetHeaderSrcSS)(self, in_header, in_src, in_data, in_len);
}

slim_bool
iTMIMEMaker_SetHeaderSrcSpecID(iTMIMEMaker *self, slim_pix in_header,
                                slim_int in_src, slim_short in_reg, slim_short in_idx)
{
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_header != slim_pix_nil);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fSetHeaderSrcSpecID);
    METHODCHECK(classe,fSetHeaderSrcSpecID,slim_false);
    return (*classe->fSetHeaderSrcSpecID)(self, in_header, in_src, in_reg, in_idx);
}

slim_bool
iTMIMEMaker_AppendHeaderValue(iTMIMEMaker *self, slim_pix in_target, slim_char *in_val, slim_int in_len)
{
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_target != slim_pix_nil);
    SLIM_ASSERT(in_val);
    SLIM_ASSERT(in_len > 0);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fAppendHeaderValue);
    METHODCHECK(classe,fAppendHeaderValue,slim_false);
    return (*classe->fAppendHeaderValue)(self, in_target, in_val, in_len);
}


slim_int
iTMIMEMaker_AppendContent(iTMIMEMaker *self, slim_pix in_body,
                           slim_byte *in_data, slim_int in_len, slim_int in_codec)
{
    TMIMEMakerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_body != slim_pix_nil);
    SLIM_ASSERT(in_data);
    SLIM_ASSERT(in_len >= 0);

    classe = iTMIMEMaker_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fAppendContent);
    METHODCHECK(classe,fAppendContent,-1);
    return (*classe->fAppendContent)(self, in_body, in_data, in_len, in_codec);
}

/* helper */
#if 0
TString
iTMIMEMaker_Boundary(iTMIMEMaker *self, slim_pix in_part)
{
    SLIM_ASSERT(self);
    SLIM_ASSERT(in_part != slim_pix_nil);
    return TMIMETree_BoundaryByPart(iTMIMEMaker_MIMETree(self), in_part);
}
#endif

/* Reader */
#define TMIMETokenizer_Locate(self) (iTMIMETokenizer*)slim_handle_locate((slim_handle)(self))
#define TMIMETokenizer_Unlocate(self) slim_handle_unlocate((slim_handle)(self))

TMIMETokenizer
MIMETokenizer_New(TMIMETokenizerClass *classe)
{
    TMIMETokenizer res;
    iTMIMETokenizer *ires;
    slim_int size;

    SLIM_ASSERT(classe);

    size = TMIMETokenizerClass_InstanceSize(classe);
    SLIM_ASSERT(size);
    res = (TMIMETokenizer)slim_handle_zeroalloc(size);
    if (!res) return slim_nil;
    ires = TMIMETokenizer_Lock(res);
    if (classe->fInitialize) {
      if (!(*classe->fInitialize)(ires)) goto failed;
    }
    /* set base */
    iTMIMETokenizer_SetClass(ires, classe);
    TMIMETokenizer_Unlock(res);
    return res;

  failed:
    TMIMETokenizer_Unlock(res);
    slim_handle_free((slim_handle)res);
    return slim_nil;
}

void
TMIMETokenizer_Delete(TMIMETokenizer self)
{
    iTMIMETokenizer *iself;
    TMIMETokenizerClass *classe;

    SLIM_ASSERT(self);

    iself = TMIMETokenizer_Locate(self);
    classe = iTMIMETokenizer_Class(iself);

    SLIM_ASSERT(classe);
    if (classe && classe->fFinalize) (*classe->fFinalize)(iself);
    slim_memset(iself, 0, sizeof(iTMIMETokenizer)); /* for safe... */
    TMIMETokenizer_Unlocate(self);
    slim_handle_free((slim_handle)self);
}

void
TMIMETokenizer_SetParser(TMIMETokenizer self, TMIMEParser in_parser)
{
  iTMIMETokenizer *iself;

  SLIM_ASSERT(self);
  SLIM_ASSERT(in_parser);

  iself = TMIMETokenizer_Locate(self);
  iTMIMETokenizer_SetDirector(iself, in_parser);
  TMIMETokenizer_Unlocate(self);
}


slim_int
iTMIMETokenizer_Read(iTMIMETokenizer *self, slim_int in_state, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
    TMIMETokenizerClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_data);
    SLIM_ASSERT(in_len > 0 || in_eod);

    classe = iTMIMETokenizer_Class(self);

    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fRead);

    METHODCHECK(classe,fRead,-1);
    return (*classe->fRead)(self, in_state, in_data, in_len, in_eod);
}


/* Director */
#if 1
#define TMIMEParser_Locate(self) (iTMIMEParser*)slim_handle_locate((slim_handle)(self))
#define TMIMEParser_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEParser_Lock(self) (iTMIMEParser*)slim_handle_lock((slim_handle)(self))
#define TMIMEParser_Unlock(self) slim_handle_unlock((slim_handle)(self))

TMIMEParser
MIMEParser_New(TMIMEParserClass *classe, TMIMEDataClass *in_mimeclass, slim_int in_mode)
{
    TMIMEParser res;
    iTMIMEParser *ires;
    slim_int size;

    SLIM_ASSERT(classe);
    SLIM_ASSERT(in_mimeclass);

    size = TMIMEParserClass_InstanceSize(classe);
    SLIM_ASSERT(size > 0);
    res = (TMIMEParser)slim_handle_zeroalloc(size);
    if (!res) return slim_nil;
    ires = TMIMEParser_Lock(res);
    if (classe->fInitialize) { /* Initialize MUST make and set maker and tokenizer */
      if (!(*classe->fInitialize)(ires, in_mimeclass)) 
	goto failed;
    }

    iTMIMEParser_SetClass(ires, classe);
    iTMIMEParser_SetMIMEClass(ires, in_mimeclass);
    iTMIMEParser_SetMode(ires, in_mode);
    iTMIMEParser_SetCurrentPosition(ires, 0);
    if (iTMIMEParser_Factory(ires))
      TMIMEMaker_SetParser(iTMIMEParser_Factory(ires), res);
    if (iTMIMEParser_Reader(ires))
      TMIMETokenizer_SetParser(iTMIMEParser_Reader(ires), res);
    TMIMEParser_Unlock(res);
    return res;

  failed:
    TMIMEParser_Unlock(res);
    slim_handle_free((slim_handle)res);
    return slim_nil;
}

void
TMIMEParser_Delete(TMIMEParser self)
{
    iTMIMEParser *iself;
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    iself = TMIMEParser_Locate(self);
    classe = iTMIMEParser_Class(iself);
    SLIM_ASSERT(classe);
    if (classe && classe->fFinalize) (*classe->fFinalize)(iself);
    /* tidy base */
    slim_memset(iself, 0, sizeof(iTMIMEParser));
    TMIMEParser_Unlocate(self);
    slim_handle_free((slim_handle)self);
}

#else
slim_bool
TMIMEParser_Initialize(TMIMEParser *self, TMIMEParserClass *in_classe, TMIMEDataClass *in_mimeclass)
{
    SLIM_ASSERT(self);
    SLIM_ASSERT(in_classe);
    SLIM_ASSERT(in_mimeclass);

    slim_memset(self, 0, sizeof(TMIMEParser)); /* for safe */
    iTMIMEParser_SetClass(self, in_classe);
    iTMIMEParser_SetMIMEClass(self, in_mimeclass);

    /* other members will be initialized in each sub-class initializer */
    SLIM_ASSERT(in_classe->fInitialize);
    return (in_classe->fInitialize) ? (*in_classe->fInitialize)(self) : slim_true;
}

void
TMIMEParser_Finalize(TMIMEParser *self)
{
    TMIMEParserClass *classe;
    TMIMEMaker factory;
    TMIMETokenizer reader;
    TMIMEData data;

    SLIM_ASSERT(self);

    factory = TMIMEParser_Factory(self);
    if (factory) TMIMEMaker_Delete(factory);
    reader = TMIMEParser_Reader(self);
    if (reader) TMIMETokenizer_Delete(reader);
    data = TMIMEParser_Result(self);
    if (data) TMIMEData_Delete(data);

    /* other members will be finalized in each sub-class finalizer */
    classe = TMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    if (classe->fFinalize) (*classe->fFinalize)(self);

    slim_memset(self, 0, sizeof(TMIMEParser)); /* for safe... */
}
#endif

/* CallBack */
slim_bool
iTMIMEParser_NotMIMEData(iTMIMEParser *self, slim_char *in_str, slim_int in_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_str);
    SLIM_ASSERT(in_len > 0);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);

    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNotMIMEData);

    METHODCHECK(classe,fNotMIMEData,slim_false);
    return (*classe->fNotMIMEData)(self, in_str, in_len);
}

slim_bool
iTMIMEParser_NotifyVersion(iTMIMEParser *self, slim_char *in_str, slim_int in_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_str);
    SLIM_ASSERT(in_len > 0);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);

    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNotifyVersion);

    METHODCHECK(classe,fNotifyVersion,slim_false);
    return (*classe->fNotifyVersion)(self, in_str, in_len);
}

slim_bool
iTMIMEParser_FoundHeader(iTMIMEParser *self)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fFoundHeader);

    METHODCHECK(classe,fFoundHeader,slim_false);
    return (*classe->fFoundHeader)(self);
}

slim_bool
iTMIMEParser_NewHeaderSS(iTMIMEParser *self,
                          slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_name);
    SLIM_ASSERT(in_name_len > 0);
    SLIM_ASSERT(in_val);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewHeaderSS);

    METHODCHECK(classe,fNewHeaderSS,slim_false);
    return (*classe->fNewHeaderSS)(self, in_name, in_name_len, in_val, in_val_len);
}

slim_bool
iTMIMEParser_NewHeaderIS(iTMIMEParser *self,
                           slim_short in_name_reg, slim_short in_name_idx, slim_char *in_val, slim_int in_val_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewHeaderIS);

    METHODCHECK(classe,fNewHeaderIS,slim_false);
    return (*classe->fNewHeaderIS)(self, in_name_reg, in_name_idx, in_val, in_val_len);
}

slim_bool
iTMIMEParser_NewHeaderII(iTMIMEParser *self,
                           slim_short in_name_reg, slim_short in_name_idx, slim_short in_val_reg, slim_short in_val_idx)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fNewHeaderII);

    METHODCHECK(classe,fNewHeaderII,slim_false);
    return (*classe->fNewHeaderII)(self, in_name_reg, in_name_idx, in_val_reg, in_val_idx);
}

slim_bool
iTMIMEParser_AppendHeaderValue(iTMIMEParser *self, slim_char *in_val, slim_int in_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fAppendHeaderValue);

    METHODCHECK(classe,fAppendHeaderValue,slim_false);
    return (*classe->fAppendHeaderValue)(self, in_val, in_len);
}

slim_bool
iTMIMEParser_EndCurrentHeader(iTMIMEParser *self)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fEndCurrentHeader);

    METHODCHECK(classe,fEndCurrentHeader,slim_false);
    return (*classe->fEndCurrentHeader)(self);
}

slim_bool
iTMIMEParser_EndHeader(iTMIMEParser *self, slim_opaque out_info)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fEndHeader);

    METHODCHECK(classe,fEndHeader,slim_false);
    return (*classe->fEndHeader)(self, out_info);
}

slim_int
iTMIMEParser_AppendBody(iTMIMEParser *self, slim_byte *in_data, slim_int in_len)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);
    SLIM_ASSERT(in_data);
    SLIM_ASSERT(in_len >= 0);

    ERRORCHECK(self,-1);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fAppendBody);

    METHODCHECK(classe,fAppendBody,-1);
    return (*classe->fAppendBody)(self, in_data, in_len);
}

slim_bool
iTMIMEParser_EndCurrentPart(iTMIMEParser *self, slim_opaque inout_info)
{
    TMIMEParserClass *classe;

    SLIM_ASSERT(self);

    ERRORCHECK(self, slim_false);

    classe = iTMIMEParser_Class(self);
    SLIM_ASSERT(classe);
    SLIM_ASSERT(classe->fEndCurrentPart);
    METHODCHECK(classe,fEndCurrentPart,slim_false);
    return (*classe->fEndCurrentPart)(self, inout_info);
}

/* API */

slim_int
TMIMEParser_Progress(TMIMEParser self)
{
    iTMIMEParser *iself;
    TMIMEParserClass *classe;
    slim_int res;

    SLIM_ASSERT(self);
    iself = TMIMEParser_Lock(self);

#if 1
    if (iTMIMEParser_State((iself)) == SLIM_MIMEParser_STATE_ERROR) {
        SLIM_ASSERT(slim_false);
        SLIM_DP(("TMIMEParser 0x%08x has encounted an error %d",
            self, iTMIMEParser_Error(iself)));
		res = SLIM_E_GENERIC;
        goto final;
    }
#else
    ERRORCHECK(iself, iTMIMEParser_Error(iself));
#endif

    classe = iTMIMEParser_Class(iself);
    SLIM_ASSERT(classe);
    if (!classe->fProgress) {
        res = SLIM_E_GENERIC;
    } else {
        iTMIMEParser_LockFactory(iself);
        iTMIMEParser_LockReader(iself);
        res = (*classe->fProgress)(iself);
        iTMIMEParser_UnlockReader(iself);
        iTMIMEParser_UnlockFactory(iself);
    }
final:
    TMIMEParser_Unlock(self);
    return res;
}

slim_int
TMIMEParser_State(TMIMEParser self)
{
    slim_int res;

    SLIM_ASSERT(self);
    res = iTMIMEParser_State(TMIMEParser_Locate(self));
    TMIMEParser_Unlocate(self);
    return res;
}

TMIMEData
TMIMEParser_Result(TMIMEParser self)
{
  iTMIMEParser *iself;
  TMIMEData res = slim_nil;

  SLIM_ASSERT(self);
  iself = TMIMEParser_Locate(self);
  if (iTMIMEParser_State(iself) == SLIM_MIMEParser_STATE_ERROR) {
    SLIM_ASSERT(slim_false);
    SLIM_DP(("TMIMEParser 0x%08x has encounted an error %d",
	     self, iTMIMEParser_Error(iself)));
    goto final;
  }
  res = iTMIMEParser_Result(iself);
 final:
  TMIMEParser_Unlocate(self);
  return res;
}

TMIMEData
TMIMEParser_GetResult(TMIMEParser self)
{
    iTMIMEParser *iself;
    TMIMEData res = slim_nil;

    SLIM_ASSERT(self);
    iself = TMIMEParser_Locate(self);

#if 1
    if (iTMIMEParser_State(iself) == SLIM_MIMEParser_STATE_ERROR) {
        SLIM_ASSERT(slim_false);
        SLIM_DP(("TMIMEParser 0x%08x has encounted an error %d",
            self, iTMIMEParser_Error(iself)));
        goto final;
    }
#else
    ERRORCHECK(iself, slim_nil);
#endif

    iTMIMEParser_WithDrawResult(iself, &res); /* nurse it off. forget it. */

final:
    TMIMEParser_Unlocate(self);
    return res;
}

/* utils */
slim_bool
iTMIMEParser_IsMultipart(iTMIMEParser *self)
{
    TTree *tree;
    slim_pix ctype_pix;
    slim_byte *label;
    slim_int len;
    slim_bool res;

    SLIM_ASSERT(self);

    /* check the content-type of current-part */
    res = slim_false;
    tree = MIMEData_MIMETree(iTMIMEParser_MIMEClass(self));
    SLIM_ASSERT(tree);
    ctype_pix = TMIMETree_HeaderByPartID(tree, iTMIMEParser_CurrentPart(self),
        SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Type);
    if (ctype_pix == slim_pix_nil) return slim_false;
    label = TMIMETree_LocateHeaderValue(tree, ctype_pix, &len, slim_nil);
    if (label) {
        res = (len >= 10 && !slim_strncmp_nocase(label, SLIM_T("multipart/"), 10));
        TMIMETree_UnlocateHeaderValue(tree, ctype_pix);
    }

    return res;
}


/*
 * in_eol : line terminater(C string).
 */
slim_int
slim_QP_decode(slim_byte *in_src, slim_int in_src_len, slim_byte *out_dst, slim_int in_dst_len)
{
    slim_byte *src, *dst, hex;
    slim_int len, step_len, tmp;
    slim_int res;

    SLIM_ASSERT(in_src);
    SLIM_ASSERT(in_src_len > 0);
    SLIM_ASSERT(!out_dst || in_dst_len > 0);

    for (src = in_src, len = in_src_len, dst = out_dst, res = 0; len > 0; ) {
        if (*src == 0x0d) { /* end of line check */
            step_len = (len >= 2 && (*(src+1) == 0x0a)) ? 2 : 1;
            if (dst) slim_memcpy(dst, src, step_len);
            INCREMENT(dst, step_len); res += step_len;
            src+=step_len; len-=step_len; continue;
        }
        if (*src == SLIM_C('=')) {
            if (*(src+1) == 0x0d) {
                step_len = (len >= 3 && (*(src+2) == 0x0a)) ? 3 : 2;
                src += step_len; len -= step_len; continue;
            } else if (len < 3) {
                return -1;
            }
            hex = (slim_byte)slim_ss_strtoi(src+1, 2, slim_nil, slim_nil, 16);
            SET_VAL(dst,hex);
	    src += 3; len -= 3;
	    if (len >= 1 && *src == 0x0d &&
		(hex == 0x20 || hex == 0x0a || hex == 0x09)) {
	      tmp = (len >= 2 && (*(src+1) == 0x0a)) ? 2 : 1;
	      src += tmp; len -= tmp;
	    }
        } else {
            SET_VAL(dst,*src); ++src; --len;
        }
        INCREMENT(dst,1); ++res;
        if (res > in_dst_len)
            return -1; /* size over */
    }
    return res;
}

/*
 * format one-line.
 * return-value : the length of written string in QP format.
 */
slim_int
slim_format_QP(slim_byte *in_src, slim_int in_src_len,
	       slim_byte *out_dst, slim_int in_linelen,
	       slim_char *in_eol, slim_int *out_cons)
{
  slim_int hex[2];
  slim_byte *src, *dst;
  slim_int len, eol_len, rest;
  slim_int res;

  SLIM_ASSERT(in_src);
  SLIM_ASSERT(in_src_len > 0);
  SLIM_ASSERT(!out_dst || in_linelen > 0);
  SLIM_ASSERT(in_linelen > 3);

  eol_len = (in_eol) ? slim_strlen(in_eol) : 0;
  SET_VAL(out_cons, 0);

  SLIM_ASSERT(in_linelen > eol_len);

  if (in_linelen < 1) return 0;

  for (src = in_src, len = in_src_len, dst = out_dst, res = 0, rest = in_linelen;
       len > 0; ) {

    if (rest <= 1)
      goto write_trailing_equal;

    if ((len > 1 && (*src == 0x09 || *src == 0x20) && *(src+1) == 0x0d) ||
	((*src < 0x20 && *src != 0x09) || *src > 0x7e || *src == 0x3d)) {
      /* encode it */
      if (*src == SLIM_C('\015')) {
	if (dst && in_eol) {
	  slim_memcpy(dst, in_eol, eol_len);
	  dst += eol_len;
	}
	res += eol_len; rest -= eol_len; ++src;
	if (len > 1 && *src == SLIM_C('\012'))
	  ++src;
	goto final;
      } 
      if (rest < 3)
	goto write_trailing_equal; /* force re-line */
      hex[0] = *src % 16;
      hex[1] = (*src - hex[0]) / 16;
      if (dst) {
	slim_format_char(dst++, SLIM_C('='));
	if (hex[1] < 10) slim_format_int(dst++, hex[1]); else slim_format_char(dst++, (SLIM_C('A')+hex[1]-10));
	if (hex[0] < 10) slim_format_int(dst++, hex[0]); else slim_format_char(dst++, (SLIM_C('A')+hex[0]-10));
      }
      res += 3; rest -= 3;
    } else {
      SET_VAL(dst, *src);
      INCREMENT(dst, 1);
      ++res; --rest;
    }
    ++src; --len;
  }

 final:
  SET_VAL(out_cons, src-in_src);
  return res;

 write_trailing_equal:
  if (dst) {
    *dst = SLIM_C('=');
    ++dst;
  }
  ++res;
  if (dst && in_eol) {
    slim_memcpy(dst, in_eol, eol_len);
  }
  res += eol_len;
  goto final;
}
