/*
	slim_attributed_string.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* variable */

/* macro */

#define TAttributedStringAttr_IsEqual(a,b)	((a) == (b))
#define TAttributedStringAttr_Override(a,b,m)	(TAttributedStringAttr)(((slim_int)(a) & (slim_int)(m)) | (slim_int)(b))

/* function */

#ifdef SLIM_CONFIG_DEBUG
void
TAttributedString_DebugDump(TAttributedString *self)
{
	TStringAttribute *iattr;
	slim_pix p;
	slim_char *s;
	slim_int pos;

	s = TString_Lock(self->fString);
	SLIM_DP(("attributed string info"));
	SLIM_DP(("[\"%s\"; self=%08X; len=%d]", s, self, slim_strlen(s)));
	TString_Unlock(self->fString);

	pos = 0;
	p = String_AttributeListFirst(&(self->fAttributes));
	while (p != slim_pix_nil) {
		iattr = String_AttributeListLockItem(&(self->fAttributes), p);
		SLIM_DP(("    pos=%d; len=%d; attr=%08X", pos, iattr->fLen, (slim_int)iattr->fAttr));
		pos += iattr->fLen;
		String_AttributeListUnlockItem(&(self->fAttributes), p);
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
}
#endif

/* API */

slim_bool
TAttributedString_Initialize(TAttributedString *self)
{
	SLIM_ENTER(TAttributedString_Initialize);
	return TAttributedString_InitSS(self, SLIM_T(""), 0, SLIM_STRING_ATTRIBUTE_DEFAULT);
} 

static slim_bool
TAttributedString_InitX(TAttributedString *self, slim_int in_len, TAttributedStringAttr in_attr)
{
	TStringAttribute attr;
	SLIM_ENTER(TAttributedString_InitX);

	if(!String_AttributeListInitialize(&(self)->fAttributes))
	   return slim_false;

	attr.fLen = in_len;
	attr.fAttr = TAttributedStringAttr_IsEqual(in_attr, SLIM_STRING_ATTRIBUTE_ANON) ? SLIM_STRING_ATTRIBUTE_DEFAULT : in_attr;
	String_AttributeListAppend(&(self->fAttributes), &attr);
	return slim_true;
}

slim_bool
TAttributedString_InitSS(TAttributedString *self, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr)
{
    SLIM_ENTER(TAttributedString_InitSS);
    self->fString = String_NewSS(in_str,in_len);
    if (self->fString == slim_nil)
		return slim_false;
    return TAttributedString_InitX(self, in_len, in_attr);
}

slim_bool
TAttributedString_InitCS(TAttributedString *self, slim_char *in_str, TAttributedStringAttr in_attr)
{
    SLIM_ENTER(TAttributedString_InitCS);
    return TAttributedString_InitSS(self, in_str, slim_strlen(in_str), in_attr);
}

slim_bool
TAttributedString_InitTS(TAttributedString *self, TString in_ts, TAttributedStringAttr in_attr)
{
    SLIM_ENTER(TAttributedString_InitTS);
    self->fString = String_NewTS(in_ts);
    if (self->fString == slim_nil)
		return slim_false;
    return TAttributedString_InitX(self, TString_Length(in_ts), in_attr);
}

void
TAttributedString_Finalize(TAttributedString *self)
{
	SLIM_ENTER(TAttributedString_Finalize);
	String_AttributeListFinalize(&(self)->fAttributes);
	if (self->fString != slim_nil)
		TString_Delete(self->fString);
}

static slim_bool
TAttributedString_SetX(TAttributedString *self, slim_int in_len, TAttributedStringAttr in_attr)
{
	TStringAttribute attr;
	SLIM_ENTER(TAttributedString_SetX);

	String_AttributeListMakeEmpty(&(self->fAttributes)); 

	attr.fLen = in_len;
	attr.fAttr = TAttributedStringAttr_IsEqual(in_attr, SLIM_STRING_ATTRIBUTE_ANON) ? SLIM_STRING_ATTRIBUTE_DEFAULT : in_attr;
	String_AttributeListAppend(&(self->fAttributes), &attr);
	return slim_true;
}

void
TAttributedString_SetSS(TAttributedString *self, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr)
{
	SLIM_ENTER(TAttributedString_SetSS);
	TString_SetSS(self->fString, in_str, in_len);
	TAttributedString_SetX(self, in_len, in_attr);
}

void
TAttributedString_SetCS(TAttributedString *self, slim_char *in_str, TAttributedStringAttr in_attr)
{
	SLIM_ENTER(TAttributedString_SetCS);
	TAttributedString_SetSS(self, in_str, slim_strlen(in_str), in_attr);
}

void
TAttributedString_SetTS(TAttributedString *self, TString in_str, TAttributedStringAttr in_attr)
{
	SLIM_ENTER(TAttributedString_SetTS);
	TString_SetTS(self->fString, in_str);
	TAttributedString_SetX(self, TString_Length(in_str), in_attr);
}

static void
TAttributedString_AttributeListCompaction(TAttributedString *self, slim_pix in_pix, slim_bool in_recurse)
{
	slim_pix p, q;

	if (in_pix == slim_pix_nil) {
		p = String_AttributeListFirst(&(self->fAttributes));
	} else {
		p = in_pix;
	}

	while (p != slim_pix_nil) {
		TStringAttribute *iattr;
		slim_int len;
		TAttributedStringAttr rattr;
		slim_pix pix = slim_pix_nil;

		/* compaction following attribute */
		iattr = String_AttributeListLocateItem(&(self->fAttributes), p);
		rattr = iattr->fAttr;
		String_AttributeListUnlocateItem(&(self->fAttributes), p);

		/* search same attribute */
		len = 0;
		q = String_AttributeListNext(&(self->fAttributes), p);
		while (q != slim_pix_nil) {
			iattr = String_AttributeListLocateItem(&(self->fAttributes), q);
			if (TAttributedStringAttr_IsEqual(iattr->fAttr, rattr)) {
				pix = q;
				len += iattr->fLen;
			} else {
				pix = slim_pix_nil;
			}
			String_AttributeListUnlocateItem(&(self->fAttributes), q);
			if (pix == slim_pix_nil)
				break;
			q = String_AttributeListNext(&(self->fAttributes), q);
			String_AttributeListRemove(&(self->fAttributes), pix);
		}
		if (len > 0) {
			iattr = String_AttributeListLocateItem(&(self->fAttributes), p);
			iattr->fLen += len;
			String_AttributeListUnlocateItem(&(self->fAttributes), p);
		}
		if (!in_recurse)
			break;
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
}

static void
TAttributedString_AddAttribute(TAttributedString *self, slim_int in_start, slim_int in_length, TAttributedStringAttr in_attr)
{
	TStringAttribute *iattr;
	slim_int pos, len;
	slim_pix p;

	SLIM_ENTER(TAttributedString_AddAttribute);

	SLIM_ASSERT((0 <= in_start) && (in_start < TAttributedString_Length(self)));

	pos = 0;
	p = String_AttributeListFirst(&(self->fAttributes));
	while (p != slim_pix_nil) {
		iattr = String_AttributeListLockItem(&(self->fAttributes), p);
		if (in_start <= (pos + iattr->fLen)) {
			TStringAttribute new_attr;

			if (TAttributedStringAttr_IsEqual(in_attr, SLIM_STRING_ATTRIBUTE_ANON) ||
					TAttributedStringAttr_IsEqual(iattr->fAttr, in_attr)) {
				iattr->fLen += in_length;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				return;
			}
			/* attribute is divided into two pieces */
			len = in_start - pos;
			if (len > 0) {
				/* trailer */
				new_attr.fLen = iattr->fLen - len;
				new_attr.fAttr = iattr->fAttr;
				/* header */
				iattr->fLen = len;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				if (new_attr.fLen > 0)
					String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
				/* new attribute */
				new_attr.fLen = in_length;
				new_attr.fAttr = in_attr;
				p = String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
			} else {
				/* in_start equals to pos */
				if (iattr->fLen == 0) {
					/* override dummy attribute */
					iattr->fLen = in_length;
					iattr->fAttr = in_attr;
					String_AttributeListUnlockItem(&(self->fAttributes), p);
					return;
				}
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				/* new attribute */
				new_attr.fLen = in_length;
				new_attr.fAttr = in_attr;
				p = String_AttributeListInsertBefore(&(self->fAttributes), p, &new_attr);
			}
			if (p != slim_pix_nil) {
				TAttributedString_AttributeListCompaction(self, p, slim_false);
			}
			return;
		}
		pos += iattr->fLen;
		String_AttributeListUnlockItem(&(self->fAttributes), p);
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
}

void
TAttributedString_OverrideAttribute(TAttributedString *self, slim_int in_start, slim_int in_length, TAttributedStringAttr in_attr, TAttributedStringAttr in_mask)
{
	TStringAttribute new_attr, *iattr;
	slim_pix p, q, pix;
	slim_int pos, len;
	TAttributedStringAttr rattr;

	SLIM_ENTER(TAttributedString_ClearAttribute);

	if (in_start < 0 || in_length <= 0)
		return;

	SLIM_ASSERT((in_start + in_length) <= TAttributedString_Length(self));

	pos = 0;
	q = slim_pix_nil;
	p = String_AttributeListFirst(&(self->fAttributes));
	while (p != slim_pix_nil) {
		iattr = String_AttributeListLockItem(&(self->fAttributes), p);
		if (in_start <= (pos + iattr->fLen)) {
			/* attribute is divided into two pieces */
			len = in_start - pos;
			if (len > 0) {
				pos += iattr->fLen;
				/* trailer */
				new_attr.fLen = iattr->fLen - len;
				new_attr.fAttr = rattr = iattr->fAttr;
				/* header */
				iattr->fLen = len;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				if (new_attr.fLen >= in_length) {
					/* shrink trailer */
					new_attr.fLen -= in_length;
					if (new_attr.fLen > 0)
						String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
					/* new attribute */
					new_attr.fLen = in_length;
					new_attr.fAttr = TAttributedStringAttr_Override(rattr, in_attr, in_mask);
					String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
					goto compaction;
				}
				new_attr.fAttr = TAttributedStringAttr_Override(rattr, in_attr, in_mask);
				/* trailer */
				pix = String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
				if (q == slim_pix_nil)
					q = TAttributedStringAttr_IsEqual(rattr, new_attr.fAttr) ? p : pix;
				p = pix;
				in_length -= new_attr.fLen;
				in_start += new_attr.fLen;
				if (in_length == 0)
					goto compaction;
				pos += new_attr.fLen;
			} else {
				/* in_start equals to pos */
				if (iattr->fLen > in_length) {
					new_attr.fLen = in_length;
					new_attr.fAttr = TAttributedStringAttr_Override(iattr->fAttr ,in_attr, in_mask);
					iattr->fLen -= in_length;
					String_AttributeListUnlockItem(&(self->fAttributes), p);
					String_AttributeListInsertBefore(&(self->fAttributes), p, &new_attr);
					goto compaction;
				}
				if (q == slim_pix_nil)
					q = p;
				/* in_length >= iattr->fLen */
				iattr->fAttr = TAttributedStringAttr_Override(iattr->fAttr ,in_attr, in_mask);
				in_length -= iattr->fLen;
				in_start += iattr->fLen;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				if (in_length == 0)
					goto compaction;
				pos += iattr->fLen;
			}
			p = String_AttributeListNext(&(self->fAttributes), p);
			continue;
		}
		pos += iattr->fLen;
		String_AttributeListUnlockItem(&(self->fAttributes), p);
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
compaction:
	if (q != slim_pix_nil) {
		TAttributedString_AttributeListCompaction(self, q, slim_false);
	}
}

TAttributedStringAttr
TAttributedString_Attribute(TAttributedString *self, slim_int in_pos)
{
	TStringAttribute *iattr;
	TStringAttributeList *list;
	TStringAttributeListVisit visit;
	slim_int pos, len;
	TAttributedStringAttr attr;
	SLIM_ENTER(TAttributedString_Attribute);

	if (in_pos < 0 || in_pos > TAttributedString_Length(self))
		goto error_exit;

	list = &(self->fAttributes);
	if (String_AttributeListBeginVisit(list, slim_pix_nil, &visit)) {
		pos = 0;
		iattr = String_AttributeListVisitFirst(list, &visit);
		while (iattr != slim_nil) {
			len = iattr->fLen;
			attr = iattr->fAttr;
			if (in_pos <= (pos + len)) {
				String_AttributeListEndVisit(list, &visit);
				return attr;
			}
			iattr = String_AttributeListVisitNext(list, &visit);
			if (iattr != slim_nil)
				pos += len;
		}
		String_AttributeListEndVisit(list, &visit);
		return attr;
	}
error_exit:
	return SLIM_STRING_ATTRIBUTE_DEFAULT;
}

TAttributedStringAttr
TAttributedString_AttributeSegment(TAttributedString *self, slim_int in_pos, slim_int *out_start, slim_int *out_len)
{
	TStringAttribute *iattr;
	TStringAttributeList *list;
	TStringAttributeListVisit visit;
	slim_int pos, len;
	TAttributedStringAttr attr;
	SLIM_ENTER(TAttributedString_AttributeSegment);

	if (in_pos < 0 || in_pos > TAttributedString_Length(self))
		goto error_exit;

	list = &(self->fAttributes);
	if (String_AttributeListBeginVisit(list, slim_pix_nil, &visit)) {
		pos = 0;
		iattr = String_AttributeListVisitFirst(list, &visit);
		while (iattr != slim_nil) {
			len = iattr->fLen;
			attr = iattr->fAttr;
			if (in_pos < (pos + len)) {
				String_AttributeListEndVisit(list, &visit);
				if (out_start)
					*out_start = pos;
				if (out_len)
					*out_len = len;
				return attr;
			}
			iattr = String_AttributeListVisitNext(list, &visit);
			if (iattr != slim_nil)
				pos += len;
		}
		String_AttributeListEndVisit(list, &visit);
		if (out_start)
			*out_start = pos;
		if (out_len)
			*out_len = TAttributedString_Length(self) - pos;
		return attr;
	}
error_exit:
	if (out_start)
		*out_start = 0;
	if (out_len)
		*out_len = 0;
	return SLIM_STRING_ATTRIBUTE_DEFAULT;
}

slim_int
TAttributedString_InsertSS(TAttributedString *self, slim_int in_pos, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr)
{
	slim_int slen;
	slim_bool ok;

	SLIM_ENTER(TAttributedString_InsertSS);

	slen = TString_Length(self->fString);
	if (in_len <= 0 || in_pos > slen)
		return SLIM_E_GENERIC;
	if (in_pos < 0)
		in_pos = slen;

	ok = TString_InsertSS(self->fString, in_pos, in_str, in_len);

	if (ok) {
		TAttributedString_AddAttribute(self, in_pos, in_len, in_attr);
		return in_len;
	}
	return 0;	/* insufficient memory */
}

slim_int
TAttributedString_InsertCS(TAttributedString *self, slim_int in_pos, slim_char *in_str, TAttributedStringAttr in_attr)
{
	SLIM_ENTER(TAttributedString_InsertCS);
	return TAttributedString_InsertSS(self, in_pos, in_str, slim_strlen(in_str), in_attr);
}

slim_int
TAttributedString_InsertTS(TAttributedString *self, slim_int in_pos, TString in_str, TAttributedStringAttr in_attr)
{
	slim_int len, slen;
	slim_bool ok;

	SLIM_ENTER(TAttributedString_InsertTS);

	slen = TString_Length(self->fString);
	len = TString_Length(in_str);
	if (len <= 0 || in_pos > slen)
		return SLIM_E_GENERIC;
	if (in_pos < 0)
		in_pos = slen;

	ok = TString_InsertSS(self->fString, in_pos, TString_Lock(in_str), TString_Length(in_str));
	TString_Unlock(in_str);

	if (ok) {
		TAttributedString_AddAttribute(self, in_pos, len, in_attr);
		return len;
	}
	return 0;	/* insufficient memory */
}

static void
TAttributedString_InsertASS_UpdateAttr(TAttributedString *self, slim_int in_pos, TStringAttributeList *in_attrs, slim_int in_len)
{
	TStringAttribute new_attr, *iattr;
	TStringAttributeListVisit visit;
	slim_pix p, q;
	slim_int pos, len;
	TAttributedStringAttr last_attr;

	SLIM_ENTER(TAttributedString_InsertAS_UpdateAttr);

	pos = 0;
	p = String_AttributeListFirst(&(self->fAttributes));
	while (p != slim_pix_nil) {
		iattr = String_AttributeListLockItem(&(self->fAttributes), p);
		if (in_pos <= (pos + iattr->fLen)) {
			len = in_pos - pos;
			if (len > 0) {
				/* trailer */
				new_attr.fLen = iattr->fLen - len;
				new_attr.fAttr = last_attr = iattr->fAttr;
				/* header */
				iattr->fLen = len;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				if (new_attr.fLen > 0) {
					String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
				}
			} else {
				last_attr = (iattr->fLen > 0) ? iattr->fAttr : SLIM_STRING_ATTRIBUTE_ANON;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
			}
			break;
		}
		String_AttributeListUnlockItem(&(self->fAttributes), p);
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
	if (p == slim_pix_nil) {
		p = String_AttributeListLast(&(self->fAttributes));
	}
	if (String_AttributeListBeginVisit(in_attrs, slim_pix_nil, &visit)) {
		iattr = String_AttributeListVisitFirst(in_attrs, &visit);
		while (iattr != slim_nil || in_len > 0) {
			if (TAttributedStringAttr_IsEqual(last_attr, SLIM_STRING_ATTRIBUTE_ANON) ||
					TAttributedStringAttr_IsEqual(last_attr, iattr->fAttr)) {
				/* combine same attribute */
				TStringAttribute *rattr = String_AttributeListLockItem(&(self->fAttributes), p);
				if (in_len > iattr->fLen) {
					rattr->fLen += iattr->fLen;
				} else {
					rattr->fLen += in_len;
				}
				in_len -= rattr->fLen;
				last_attr = iattr->fAttr;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
			} else {
				if (in_len > iattr->fLen) {
					new_attr.fLen = iattr->fLen;
				} else {
					new_attr.fLen = in_len;
				}
				in_len -= new_attr.fLen;
				new_attr.fAttr = last_attr = iattr->fAttr;
				if (new_attr.fLen > 0) {
					p = String_AttributeListInsertAfter(&(self->fAttributes), p, &new_attr);
				}
			}
			iattr = String_AttributeListVisitNext(in_attrs, &visit);
		}
		String_AttributeListEndVisit(in_attrs, &visit);
	}
	q = String_AttributeListNext(&(self->fAttributes), p);
	if (q != slim_pix_nil) {
		/* adjust following attribute */
		iattr = String_AttributeListLocateItem(&(self->fAttributes), q);
		len = TAttributedStringAttr_IsEqual(iattr->fAttr, last_attr) ? iattr->fLen : 0;
		String_AttributeListUnlocateItem(&(self->fAttributes), q);
		if (len > 0) {
			iattr = String_AttributeListLocateItem(&(self->fAttributes), p);
			iattr->fLen += len;
			String_AttributeListUnlocateItem(&(self->fAttributes), p);
			String_AttributeListRemove(&(self->fAttributes), q);
		}
	}
}

slim_int
TAttributedString_InsertASS(TAttributedString *self, slim_int in_pos, TAttributedString *in_as, slim_int in_len)
{
	slim_int len, slen;
	slim_bool ok;

	SLIM_ENTER(TAttributedString_InsertASS);

	slen = TString_Length(self->fString);
	len = TString_Length(in_as->fString);
	in_len = SLIM_MIN(in_len, len);
	if (in_len <= 0 || in_pos > slen)
		return SLIM_E_GENERIC;
	if (in_pos < 0)
		in_pos = slen;

	ok = TString_InsertSS(self->fString, in_pos, TString_Lock(in_as->fString), in_len);
	TString_Unlock(in_as->fString);

	if (ok) {
		TAttributedString_InsertASS_UpdateAttr(self, in_pos, &(in_as->fAttributes), in_len);
		return in_len;
	}
	return 0;	/* insufficient memory */
}

slim_int
TAttributedString_InsertAS(TAttributedString *self, slim_int in_pos, TAttributedString *in_as)
{
	slim_int len;

	SLIM_ENTER(TAttributedString_InsertAS);

	len = TString_Length(in_as->fString);
	return TAttributedString_InsertASS(self, in_pos, in_as, len);
}

static void
TAttributedString_Splice_UpdateAttr(TAttributedString *self, slim_int in_pos, slim_int in_len)
{
	TStringAttribute *iattr;
	slim_pix p, q;
	slim_int pos, len, slen;

	pos = 0;
	p = String_AttributeListFirst(&(self->fAttributes));
	while (p != slim_pix_nil) {
		iattr = String_AttributeListLockItem(&(self->fAttributes), p);
		if (in_pos <= (pos + iattr->fLen)) {
			/* attribute is divided into two pieces */
			len = in_pos - pos;
			if (len > 0) {
				pos += iattr->fLen;
				slen = iattr->fLen - len;
				if (slen >= in_len) {
					/* header */
					iattr->fLen = iattr->fLen - in_len;
					String_AttributeListUnlockItem(&(self->fAttributes), p);
					return;
				}
				/* header */
				iattr->fLen = len;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				in_len -= slen;
				in_pos += slen;
				p = String_AttributeListNext(&(self->fAttributes), p);
			} else {
				/* in_pos equals to pos */
				if (iattr->fLen > in_len) {
					iattr->fLen -= in_len;
					String_AttributeListUnlockItem(&(self->fAttributes), p);
					return;
				}
				in_len -= iattr->fLen;
				in_pos += iattr->fLen;
				String_AttributeListUnlockItem(&(self->fAttributes), p);
				q = String_AttributeListNext(&(self->fAttributes), p);
				String_AttributeListRemove(&(self->fAttributes), p);
				p = q;
				if (in_len == 0) {
					if (String_AttributeListLength(&(self->fAttributes)) == 0) {
						TStringAttribute attr;
						attr.fLen = 0;
						attr.fAttr = SLIM_STRING_ATTRIBUTE_DEFAULT;
						String_AttributeListAppend(&(self->fAttributes), &attr);
					} else if (p != slim_pix_nil) {
						p = String_AttributeListPrev(&(self->fAttributes), p);
						if (p != slim_pix_nil) {
							TAttributedString_AttributeListCompaction(self, p, slim_false);
						}
					}
					return;
				}
			}
			continue;
		}
		pos += iattr->fLen;
		String_AttributeListUnlockItem(&(self->fAttributes), p);
		p = String_AttributeListNext(&(self->fAttributes), p);
	}
}

void
TAttributedString_Splice(TAttributedString *self, slim_int in_pos, slim_int in_len)
{
	slim_int slen;

	SLIM_ENTER(TAttributedString_Splice);

	slen = TString_Length(self->fString);
	if (in_len <= 0 || in_pos < 0 || in_pos >= slen)
		return;
	if ((in_pos + in_len) > slen)
		in_len = slen - in_pos;
	
	TString_Splice(self->fString, in_pos, in_len);
	TAttributedString_Splice_UpdateAttr(self, in_pos, in_len);
}

void
TAttributedString_Substr(TAttributedString *self, slim_int in_pos, slim_int in_len, TAttributedString *out_str)
{
	TStringAttribute new_attr, *iattr;
	TStringAttributeListVisit visit;
	slim_char *s;
	slim_int slen, pos;

	SLIM_ENTER(TAttributedString_Substr);

	if (out_str == slim_nil)
		return;

	slen = TString_Length(self->fString);
	if (in_len <= 0 || in_pos < 0 || in_pos >= slen) {
		TAttributedString_Initialize(out_str);
		return;
	}
	if ((in_pos + in_len) > slen)
		in_len = slen - in_pos;

	if (!String_AttributeListInitialize(&(out_str->fAttributes)))
	   return;

	s = TString_Lock(self->fString);
	out_str->fString = String_NewSS(s + in_pos, in_len);
	TString_Unlock(self->fString);

	pos = 0;
	if (String_AttributeListBeginVisit(&(self->fAttributes), slim_pix_nil, &visit)) {
		iattr = String_AttributeListVisitFirst(&(self->fAttributes), &visit);
		while (iattr != slim_nil && in_len > 0) {
			if (in_pos < (pos + iattr->fLen)) {
				slim_int chunk = pos + iattr->fLen - in_pos;
				new_attr.fAttr = iattr->fAttr;
				if (in_len < chunk) {
					new_attr.fLen = in_len;
					in_pos += in_len;
					in_len = 0;
				} else {
					new_attr.fLen = chunk;
					in_pos += chunk;
					in_len -= chunk;
				}
				String_AttributeListAppend(&(out_str->fAttributes), &new_attr);
			}
			pos += iattr->fLen;
			iattr = String_AttributeListVisitNext(&(self->fAttributes), &visit);
		}
		String_AttributeListEndVisit(&(self->fAttributes), &visit);
	}
	return;
}

slim_bool
TAttributedString_SegmentBeginVisit(TAttributedString *self, TAttributedStringSegment *out_seg)
{
	out_seg->fBuf = TString_Lock(self->fString);
	out_seg->fBufLen = TString_Length(self->fString);
	out_seg->fOffset = 0;
	out_seg->fLength = 0;
	out_seg->fAttr = SLIM_STRING_ATTRIBUTE_DEFAULT;
	out_seg->fList = self->fAttributes;
	String_AttributeListBeginVisit(&(out_seg->fList), slim_pix_nil, &(out_seg->fVisit));

	return slim_true;
}

void
TAttributedString_SegmentVisitFirst(TAttributedStringSegment *inout_seg)
{
	TStringAttribute *iattr = String_AttributeListVisitFirst(&(inout_seg->fList), &(inout_seg->fVisit));
	inout_seg->fOffset = 0;
	inout_seg->fIAttr = iattr;

	if (iattr == slim_nil) {
		inout_seg->fLength = inout_seg->fBufLen;
		inout_seg->fAttr = SLIM_STRING_ATTRIBUTE_DEFAULT;
	} else {
		inout_seg->fAttr = iattr->fAttr;
		inout_seg->fIAttr = String_AttributeListVisitNext(&(inout_seg->fList), &(inout_seg->fVisit));
		if (inout_seg->fIAttr == slim_nil) {
			inout_seg->fLength = inout_seg->fBufLen;
		} else {
			inout_seg->fLength = iattr->fLen;
		}
	}
}

void
TAttributedString_SegmentVisitNext(TAttributedStringSegment *inout_seg)
{
	TStringAttribute *iattr = inout_seg->fIAttr;
	inout_seg->fOffset += inout_seg->fLength;
	if (iattr == slim_nil) {
		inout_seg->fLength = inout_seg->fBufLen - inout_seg->fOffset;
		inout_seg->fAttr = SLIM_STRING_ATTRIBUTE_DEFAULT;
	} else {
		inout_seg->fAttr = iattr->fAttr;
		inout_seg->fIAttr = String_AttributeListVisitNext(&(inout_seg->fList), &(inout_seg->fVisit));
		if (inout_seg->fIAttr == slim_nil) {
			inout_seg->fLength = inout_seg->fBufLen - inout_seg->fOffset;
		} else {
			inout_seg->fLength = iattr->fLen;
		}
	}
}

void
TAttributedString_SegmentVisitOffset(TAttributedStringSegment *inout_seg, slim_int in_off)
{
	TStringAttribute  *iattr;
	slim_int pos;
	TAttributedStringAttr attr = SLIM_STRING_ATTRIBUTE_DEFAULT;

	inout_seg->fOffset = in_off;

	pos = 0;
	iattr = String_AttributeListVisitFirst(&(inout_seg->fList), &(inout_seg->fVisit));
	while (iattr != slim_nil) {
		attr = iattr->fAttr;
		if ((pos + iattr->fLen) > in_off) {
			inout_seg->fLength = (pos + iattr->fLen) - in_off;
			inout_seg->fAttr = attr;
			inout_seg->fIAttr = String_AttributeListVisitNext(&(inout_seg->fList), &(inout_seg->fVisit));;
			return;
		}
		pos += iattr->fLen;
		iattr = String_AttributeListVisitNext(&(inout_seg->fList), &(inout_seg->fVisit));
	}

	inout_seg->fLength = inout_seg->fBufLen - in_off;
	inout_seg->fAttr = attr;
	inout_seg->fIAttr = slim_nil;
	return;
}

void
TAttributedString_SegmentEndVisit(TAttributedString *self, TAttributedStringSegment *in_seg)
{
	TString_Unlock(self->fString);
	String_AttributeListEndVisit(&(in_seg->fList), &(in_seg->fVisit));
}

