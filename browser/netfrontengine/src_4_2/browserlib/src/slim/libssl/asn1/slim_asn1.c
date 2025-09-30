/*
	slim_asn1.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_ASN1

/*----------
	Debug
 ----------*/
#ifdef SLIM_CONFIG_ASN1_DEBUG_TRACE

#define SLIM_ASN1_DP(arg)	SLIM_DP(arg)
#define SLIM_ASN1_DPW(arg)	SLIM_DPW(arg)

#define TASN1Decoder_ResetDebugDepth(self)	((self)->fDebugDepth = 0)
#define TASN1Decoder_DebugPepth(self)		((self)->fDebugDepth)
#define TASN1Decoder_IncrDebugDepth(self)	((self)->fDebugDepth++)
#define TASN1Decoder_DecrDebugDepth(self)	((self)->fDebugDepth--)

static void
TASN1Decoder_BeginDebugDump(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int i;

	SLIM_ASN1_DPW(("  "));

	for (i = 0; i < self->fDebugDepth; i++) {
		SLIM_ASN1_DPW(("  "));
	}

	if (in_frame->fDebugElementName != slim_nil) {
		SLIM_ASN1_DPW(("%s", in_frame->fDebugElementName));
	}
	if (in_frame->fDebugTypeName != slim_nil) {
		if (in_frame->fDebugElementName != slim_nil) {
			SLIM_ASN1_DPW((":"));
		}
		SLIM_ASN1_DPW(("%s", in_frame->fDebugTypeName));
	}
}

static void
TASN1Decoder_EndDebugDump(TASN1Decoder *self, TASN1StackFrame *in_frame, slim_int in_err)
{
	if (in_err != SLIM_E_OK) {
		SLIM_ASN1_DPW((" Err[%d]", in_err));
	}
	SLIM_ASN1_DP((""));
}

static void
TASN1Decoder_DumpObject(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ASN1_DPW((" Off[%d] Len[%d]", in_frame->fEntityOfs, 
		in_frame->fHeaderLen + in_frame->fContentLen));
}

#else

#define SLIM_ASN1_DP(arg)							((void)0)
#define SLIM_ASN1_DPW(arg)							((void)0)
#define TASN1Decoder_ResetDebugDepth(self)			((void)0)
#define TASN1Decoder_DebugPepth(self)				((void)0)
#define TASN1Decoder_IncrDebugDepth(self)			((void)0)
#define TASN1Decoder_DecrDebugDepth(self)			((void)0)
#define TASN1Decoder_BeginDebugDump(self, frame)	((void)0)
#define TASN1Decoder_EndDebugDump(self, frame, err)	((void)0)
#define TASN1Decoder_DumpObject(self, frame)		((void)0)

#endif


/*------------
	Utility
 ------------*/

#define SLIM_ASN1DEC_INCL(ptr, len, ofs)	{ (ptr) += (ofs); (len) -= (ofs); }

#define SLIM_ASN1_LOW_TAG_LIMIT				30
#define SLIM_ASN1_TID_SHIFT					7
#define SLIM_ASN1_MAX_HIGH_TAG_OCTETS		4
#define SLIM_ASN1_CID(octet)				(((slim_word)((octet) & 0xc0)) << 24)
#define SLIM_ASN1_IS_CONSTRUCTED(octet)		(((octet) & 0x20) != 0)
#define SLIM_ASN1_FIRST_TID(octet)			((slim_word)((octet) & 0x1f))
#define SLIM_ASN1_TID(octet)				((slim_word)((octet) & 0x7f))
#define SLIM_ASN1_IS_LAST_TID(octet)		(((octet) & 0x80) == 0)
#define SLIM_ASN1_IS_LOW_TAG(tid)			((tid) <= SLIM_ASN1_LOW_TAG_LIMIT)
#define SLIM_ASN1_IS_HIGH_TAG(tid)			((tid) == 0x1f)

static slim_int
slim_asn1_decode_tag(slim_byte *in_octet, slim_int in_len, TASN1Tag *out_tag)
{
	slim_byte octet;
	slim_byte *start;
	slim_int tid;
	slim_int cnt;

	SLIM_ENTER(slim_asn1_decode_tag);

	if (in_len < 1)
		return SLIM_ASN1_E_LENGTH;

	start = in_octet;
	octet = *in_octet++;

	TASN1Tag_SetCID(out_tag, SLIM_ASN1_CID(octet));
	TASN1Tag_SetConstructed(out_tag, SLIM_ASN1_IS_CONSTRUCTED(octet));

	tid = SLIM_ASN1_FIRST_TID(octet);
	if (!SLIM_ASN1_IS_LOW_TAG(tid)) {
		if (!SLIM_ASN1_IS_HIGH_TAG(tid))
			return SLIM_ASN1_E_TAG_FORMAT;

		/* high-tag */
		cnt = 0;
		tid = 0;
		do {
			++cnt;
			if (cnt > in_len - 1)
				return SLIM_ASN1_E_LENGTH;
			if (cnt > SLIM_ASN1_MAX_HIGH_TAG_OCTETS)
				return SLIM_ASN1_E_TAG_FORMAT;
			octet = *in_octet++;
			tid <<= SLIM_ASN1_TID_SHIFT;
			tid |= SLIM_ASN1_TID(octet);
		} while (!SLIM_ASN1_IS_LAST_TID(octet));
	}

	TASN1Tag_SetTID(out_tag, tid);

	return (in_octet - start);
}

#define SLIM_ASN1_LEN_SHIFT						8
#define SLIM_ASN1_IS_INDEFINITE_LENGTH(octet)	((octet) == 0x80)
#define SLIM_ASN1_IS_LONG_FORM(octet)			((octet) & 0x80)
#define SLIM_ASN1_LEN_OCTETS(octet)				((octet) & 0x7f)

static slim_int
slim_asn1_decode_length(slim_byte *in_octet, slim_int in_len, slim_int *out_len)
{
	slim_int len;
	slim_int len_octets;
	slim_int count_octet;

	SLIM_ENTER(slim_asn1_decode_length);

	SLIM_ASSERT(in_octet != slim_nil);

	if (out_len != slim_nil)
		*out_len = 0;

	if (in_len < 1)
		return SLIM_ASN1_E_LENGTH;

	if (SLIM_ASN1_IS_INDEFINITE_LENGTH(in_octet[0])) {
		/* indefinite length */
		len = -1;
		len_octets = 1;
	} else if (SLIM_ASN1_IS_LONG_FORM(in_octet[0])) {
		/* it's long form */
		count_octet = SLIM_ASN1_LEN_OCTETS(in_octet[0]);
		len_octets = count_octet + 1;
		++in_octet;

		SLIM_ASSERT(count_octet > 0);

		if (len_octets > in_len)
			return SLIM_ASN1_E_LEN_FORMAT;

		if (count_octet > sizeof(slim_int))
			return SLIM_ASN1_E_LEN_FORMAT;

		/* read length-octets */
		len = *in_octet++;
		while (--count_octet > 0)
			len = (len << SLIM_ASN1_LEN_SHIFT) + *in_octet++;

		if (len < 0)
			return SLIM_ASN1_E_LEN_FORMAT;
	} else {
		/* it's short form */
		len = in_octet[0];
		len_octets = 1;
	}

	if (out_len != slim_nil)
		*out_len = len;

	if (len_octets + len > in_len)
		return SLIM_ASN1_E_LENGTH;

	return len_octets;
}

static slim_int
slim_asn1_decode_header(slim_byte *in_ptr, slim_int in_len, TASN1Tag *out_tag, slim_int *out_content_len)
{
	slim_int tag_len;
	slim_int len_len;

	SLIM_ENTER(slim_asn1_decode_header);

	tag_len = slim_asn1_decode_tag(in_ptr, in_len, out_tag);
	if (tag_len < 0)
		return tag_len;

	SLIM_ASSERT(tag_len > 0);

	SLIM_ASN1DEC_INCL(in_ptr, in_len, tag_len);

	len_len = slim_asn1_decode_length(in_ptr, in_len, out_content_len);
	if (len_len < 0)
		return len_len;

	SLIM_ASSERT(len_len > 0);

	return (tag_len + len_len);
}

static slim_int
slim_asn1_find_eoc(slim_byte *in_asn1, slim_int in_len)
{
	slim_int ofs = 0;

	SLIM_ENTER(slim_asn1_find_eoc);

	while (ofs < in_len) {
		if (in_asn1[ofs] == SLIM_ASN1TAG_EOC && ofs < in_len - 1) {
			if (in_asn1[ofs + 1] == 0x00) {	/* len = 0 */
				/* found */
				break;
			}
			ofs += 2;
		} else {
			ofs++;
		}
	}

	return (ofs < in_len ? ofs : -1);
}

#define SLIM_ASN1_IN_LEAP_YEAR(y)	( ( ((y) % 4 != 0) || ( ((y) % 100 == 0) && ((y) % 400 != 0) ) ) ? 0 : 1 )
#define SLIM_ASN1_LEAP_OFS(y, m)	( (m) == 1 ? SLIM_ASN1_IN_LEAP_YEAR(y) : 0 )

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ASN1UTC_MDay[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

static slim_bool
slim_asn1_convert_offset(slim_char *in_str, slim_int in_len, slim_int *out_offset)
{
	slim_int len;
	slim_bool sub;
	slim_int h, m, offset;

	if (*in_str == SLIM_C('+'))
		sub = slim_false;
	else if (*in_str != SLIM_C('-'))
		sub = slim_true;
	else
		return slim_false;

	++in_str;

	h = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || h < 0 || h > 23)
		return slim_false;
	m = slim_ss_atoi(in_str, 2, slim_nil, &len);
	if (len != 0 || m < 0 || m > 59)
		return slim_false;

	offset = h * SLIM_TIME_MSECS_PER_HOUR + m * SLIM_TIME_MSECS_PER_MIN;

	if (sub)
		offset = -offset;

	*out_offset = offset;

	return slim_true;
}

static void
slim_asn1_adjust_time(slim_time *inout_time, slim_int in_offset)
{
	SLIM_ENTER(slim_asn1_adjust_time);

	inout_time->msec += in_offset;
	if (in_offset > 0 && inout_time->msec >= SLIM_TIME_MSECS_PER_DAY) {
		inout_time->day++;
		inout_time->msec -= SLIM_TIME_MSECS_PER_DAY;
	} else if (in_offset < 0 && inout_time->msec < 0) {
		inout_time->day--;
		inout_time->msec += SLIM_TIME_MSECS_PER_DAY;
	}

	SLIM_ASSERT(inout_time->msec >= 0);
	SLIM_ASSERT(inout_time->msec < SLIM_TIME_MSECS_PER_DAY);
}

static slim_bool
slim_asn1_convert_utctime(slim_char *in_str, slim_int in_len, slim_time *out_time)
{
	slim_date date;
	slim_int len;
	slim_int offset;

	SLIM_ENTER(slim_asn1_convert_utctime);

	if (in_len < 11 || in_len > 17)
		return slim_false;

	date.year = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.year < 0 || date.year > 99)
		return slim_false;
	date.year += (date.year < 50 ? 2000 : 1900);
	date.mon = slim_ss_atoi(in_str, 2, &in_str, &len) - 1;	/* January = 0, ... */
	if (len != 0 || date.mon < 0 || date.mon > 11)
		return slim_false;
	date.mday = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.mday < 1 || 
		date.mday > (cSlim_ASN1UTC_MDay[date.mon] + SLIM_ASN1_LEAP_OFS(date.year, date.mon)))
		return slim_false;
	date.hour = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.hour < 0 || date.hour > 23)
		return slim_false;
	date.min = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.min < 0 || date.min > 59)
		return slim_false;
	if (in_len == 12 || in_len == 13 || in_len == 17) {
		date.sec = slim_ss_atoi(in_str, 2, &in_str, &len);
		if (len != 0 || date.sec < 0 || date.sec > 59)
			return slim_false;
	} else {
		date.sec = 0;
	}
	date.msec = 0;

	slim_time_utctime(&date, out_time);	/* GMT */

	switch (in_len) {
	case 11:	/* YYMMDDhhmmZ */
	case 13:	/* YYMMDDhhmmssZ */
		if (*in_str != SLIM_C('Z'))
			return slim_false;
		break;
	case 12:	/* YYMMDDhhmmss */
		break;
	case 15:	/* YYMMDDhhmm[+-]hhmm */
	case 17:	/* YYMMDDhhmmss[+-]hhmm */
		if (!slim_asn1_convert_offset(in_str, 5, &offset))
			return slim_false;
		slim_asn1_adjust_time(out_time, offset);
		break;
	default:
		return slim_false;
	}

	return slim_true;
}

static slim_bool
slim_asn1_convert_generalizedtime(slim_char *in_str, slim_int in_len, slim_time *out_time)
{
	SLIM_PRIVATE SLIM_ROM slim_int cSlim_MSecMul[] = {0, 1000, 100, 10, 1};

	slim_byte *end;
	slim_date date;
	slim_int len;
	slim_int offset;
	slim_split_ss ss[2];

	SLIM_ENTER(slim_asn1_convert_generalizedtime);

	if (in_len < 14)
		return slim_false;

	end = in_str + in_len;

	date.year = slim_ss_atoi(in_str, 4, &in_str, &len);
	if (len != 0 || date.year < 0)
		return slim_false;
	date.mon = slim_ss_atoi(in_str, 2, &in_str, &len) - 1;	/* January = 0, ... */
	if (len != 0 || date.mon < 0 || date.mon > 11)
		return slim_false;
	date.mday = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.mday < 1 || 
		date.mday > (cSlim_ASN1UTC_MDay[date.mon] + SLIM_ASN1_LEAP_OFS(date.year, date.mon)))
		return slim_false;
	date.hour = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.hour < 0 || date.hour > 23)
		return slim_false;
	date.min = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.min < 0 || date.min > 59)
		return slim_false;
	date.sec = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.sec < 0 || date.sec > 59)
		return slim_false;
	if (end == in_str)
		return slim_false;
	if (*in_str == SLIM_C('.')) {
		/* msec */
		++in_str;
		SLIM_SPLIT_SS_SET(ss[0], in_str, end - in_str);
		if (!slim_splbefore_str(ss, SLIM_T("Z+-")))
			return slim_false;
		in_str = ss[0].s;
		if (ss[1].len > 4)
			ss[1].len = 4;
		date.msec = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, &len);
		if (len != 0 || date.msec < 0)
			return slim_false;
		date.msec *= cSlim_MSecMul[ss[1].len];
	} else {
		date.msec = 0;
	}

	slim_time_utctime(&date, out_time);	/* GMT */

	switch (end - in_str) {
	case 1:	/* YYYYMMDDhhmmss.dZ */
		if (*in_str != SLIM_C('Z'))
			return slim_false;
		break;
	case 5:	/* YYYYMMDDhhmmss.d[+-]hhmm */
		if (!slim_asn1_convert_offset(in_str, 5, &offset))
			return slim_false;
		slim_asn1_adjust_time(out_time, offset);
		break;
	default:
		return slim_false;
	}

	return slim_true;
}


/*-----------------
	ASN.1 Object
 -----------------*/

SLIM_API slim_int
TASN1Object_EntityLen(void *self)
{
	slim_int len;

	len = TASN1Object_HeaderLen(self) + TASN1Object_ContentLen(self);
	if (TASN1Object_IsIndefiniteLength(self)) {
		len += 2;	/* EOC */
	}

	return len;
}

SLIM_API slim_byte *
TASN1Object_EntityEnd(void *self)
{
	slim_byte *end;

	end = TASN1Object_Content(self) + TASN1Object_ContentLen(self);
	if (TASN1Object_IsIndefiniteLength(self)) {
		end += 2;	/* EOC */
	}

	return end;
}

SLIM_API slim_bool
TASN1Object_ToBool(TASN1Object *self)
{
	slim_int len, i;
	slim_byte *buf;

	SLIM_ENTER(TASN1Arena_ObjectToBool);

	SLIM_ASSERT(TASN1Object_IsBoolean(self));

	buf = TASN1Object_Content(self);
	len = TASN1Object_ContentLen(self);

	SLIM_ASSERT(len > 0);

	for (i = 0; i < len; ++i) {
		if (buf[i] != 0)
			break;
	}

	return (i < len ? slim_true : slim_false);
}

SLIM_API slim_int
TASN1Object_ToInt(TASN1Object *self)
{
	slim_int n, len;
	slim_byte *buf;

	slim_int integer = 0;

	SLIM_ENTER(TASN1Object_ToInt);

	SLIM_ASSERT(TASN1Object_IsInteger(self));

	buf = TASN1Object_Content(self);
	len = TASN1Object_ContentLen(self);

	for (n = 0; n < len; ++n) {
		integer <<= 8;
		integer |= buf[n];
	}

	return integer;
}

TASN1OIDInfo *
TASN1Object_ToOIDInfo(TASN1Object *self)
{
	SLIM_ENTER(TASN1Object_ToOIDInfo);

	SLIM_ASSERT(TASN1Object_IsObjectIdentifier(self));

	return ASN1OIDInfo_CaseFindSS((slim_char *)TASN1Object_Content(self), TASN1Object_ContentLen(self));
}

SLIM_API slim_int
TASN1Object_ToOIDInfoID(TASN1Object *self)
{
	TASN1OIDInfo *info;

	SLIM_ENTER(TASN1Object_ToOIDInfoID);

	SLIM_ASSERT(TASN1Object_IsObjectIdentifier(self));

	info = ASN1OIDInfo_CaseFindSS((slim_char *)TASN1Object_Content(self), TASN1Object_ContentLen(self));

	return (info != slim_nil ? info->fBase.fID : -1);
}

SLIM_API slim_bool
TASN1Object_ToTime(TASN1Object *self, slim_time *out_time)
{
	slim_int len;
	slim_byte *buf;
	slim_bool succeed;

	SLIM_ENTER(TASN1Object_ToTime);

	SLIM_ASSERT(TASN1Object_IsTime(self));

	buf = TASN1Object_Content(self);
	len = TASN1Object_ContentLen(self);

	if (TASN1Object_IsUTCTime(self)) {
		succeed = slim_asn1_convert_utctime((slim_char *)buf, len, out_time);
	} else {
		succeed = slim_asn1_convert_generalizedtime((slim_char *)buf, len, out_time);
	}

	return succeed;
}

SLIM_API slim_bool
TASN1Object_CheckBit(TASN1Object *self, slim_int in_bit)
{
	slim_int unused_bits, len;
	slim_int bytes, shift, bit, mask;
	slim_byte *buf;

	SLIM_ASSERT(TASN1Object_IsBitString(self));
	SLIM_ASSERT(in_bit >= 0);

	buf = TASN1Object_Content(self);
	len = TASN1Object_ContentLen(self);

	SLIM_ASSERT(len > 1);

	unused_bits = buf[0];
	SLIM_ASN1DEC_INCL(buf, len, 1);

	bytes = in_bit / 8;
	shift = SLIM_POSITIVE_MOD_P2(in_bit, 8);

	if (len * 8 - unused_bits <= 0)
		return slim_false;

	if (in_bit > len * 8 - unused_bits - 1)
		return slim_false;

	bit = buf[bytes];
	mask = 0x00000080 >> shift;

	if ((bit & mask) == 0)
		return slim_false;

	return slim_true;
}


/*----------------
	ASN.1 Stack
 ----------------*/

static void
TASN1StackFrame_SetInitialValue(TASN1StackFrame *self)
{
	self->fPrev = slim_nil;
	self->fParent = slim_nil;
	self->fState = SLIM_ASN1DEC_ST_DECODE;
	self->fFlag = SLIM_ASN1_FLAG_NONE;
	self->fSchema = slim_nil;
	self->fObject = slim_nil;
	self->fEntityOfs = -1;
	self->fHeaderLen = -1;
	self->fContentLen = -1;
	self->fCounter = -1;
	self->fElementSchemaID = -1;

	TASN1StackFrame_SetDebugTypeName(self, slim_nil);
	TASN1StackFrame_SetDebugElementName(self, slim_nil);
}

static void
TASN1Stack_MakeEmpty(TASN1Stack *self)
{
	TASN1StackFrame *cur, *prev;

	SLIM_ENTER(TASN1Stack_MakeEmpty);

	cur = self->fTop;
	while (cur != slim_nil) {
		prev = cur->fPrev;
		slim_memory_free(cur);
		cur = prev;
	}

	self->fTop = slim_nil;
	self->fDepth = 0;

#ifdef SLIM_CONFIG_ASN1_DEBUG
	self->fDebugPeakDepth = 0;
#endif /* SLIM_CONFIG_ASN1_DEBUG */
}

static void
TASN1Stack_Initialize(TASN1Stack *self)
{
	SLIM_ENTER(TASN1Stack_Initialize);

	self->fTop = slim_nil;
	self->fDepth = 0;

#ifdef SLIM_CONFIG_ASN1_DEBUG
	self->fDebugPeakDepth = 0;
#endif /* SLIM_CONFIG_ASN1_DEBUG */
}

static void
TASN1Stack_Finalize(TASN1Stack *self)
{
	SLIM_ENTER(TASN1Stack_Finalize);

	TASN1Stack_MakeEmpty(self);
}

static slim_int
TASN1Stack_Push(TASN1Stack *self, TASN1StackFrame *in_frame)
{
	TASN1StackFrame *frame;

	SLIM_ENTER(TASN1Stack_Push);

	SLIM_ASSERT(in_frame != slim_nil);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_ASN1);
	frame = slim_memory_alloc(sizeof(*frame));
	SLIM_FROM_POP();
	if (frame == slim_nil)
		return -1;

	*frame = *in_frame;
	frame->fPrev = self->fTop;

	self->fTop = frame;
	self->fDepth++;

#ifdef SLIM_CONFIG_ASN1_DEBUG
	if (self->fDebugPeakDepth < self->fDepth)
		self->fDebugPeakDepth++;
#endif /* SLIM_CONFIG_ASN1_DEBUG */

	return self->fDepth;
}

static slim_int
TASN1Stack_Pop(TASN1Stack *self, TASN1StackFrame *out_frame)
{
	TASN1StackFrame *frame;

	SLIM_ENTER(TASN1Stack_Pop);

	if (self->fTop == slim_nil) {
		SLIM_ASSERT(self->fDepth == 0);
		return -1;
	}

	frame = self->fTop;
	*out_frame = *frame;

	self->fTop = frame->fPrev;
	self->fDepth--;

	slim_memory_free(frame);

	return self->fDepth;
}

#define TASN1Stack_Top(self)				((self)->fTop)
#define TASN1Stack_Depth(self)				((self)->fDepth)


/*------------------
	ASN.1 Decoder
 ------------------*/

static slim_int
TASN1Decoder_SaveOIDInfo(TASN1Decoder *self, slim_int in_element_id, slim_int in_info_id)
{
	TASN1OIDInfoHolder *holder;

	holder = slim_memory_alloc(sizeof(*holder));
	if (holder == slim_nil)
		return SLIM_E_NOMEM;

	holder->fNext = self->fFirstHolder;
	holder->fElementID = in_element_id;
	holder->fOIDInfoID = in_info_id;
	self->fFirstHolder = holder;

	return SLIM_E_OK;
}

static TASN1OIDInfo *
TASN1Decoder_LoadOIDInfo(TASN1Decoder *self, slim_int in_element_id)
{
	TASN1OIDInfo *info;
	TASN1OIDInfoHolder *cur, *prev;

	cur = self->fFirstHolder;
	prev = slim_nil;
	while (cur != slim_nil) {
		if (cur->fElementID == in_element_id) {
			if (prev != slim_nil)
				prev->fNext = cur->fNext;
			else
				self->fFirstHolder = cur->fNext;
			info = ASN1OIDInfo_GetItem(cur->fOIDInfoID);
			slim_memory_free(cur);
			return info;
		}
		prev = cur;
		cur = cur->fNext;
	}

	return slim_nil;
}

static slim_int
TASN1Decoder_PushStructureElements(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int i, pos;
	TASN1Schema *schema, *element;
	TASN1StackFrame frame, *struct_frame;

	SLIM_ENTER(TASN1Decoder_PushStructureElements);

	schema = in_frame->fSchema;
	SLIM_ASSERT(TASN1Schema_IsStructure(schema));

	pos = TASN1Stack_Push(&self->fStack, in_frame);
	if (pos < 0)
		return SLIM_E_NOMEM;

	struct_frame = TASN1Stack_Top(&self->fStack);
	i = TASN1Schema_StructureElements(schema);
	element = schema + i;	/* last element */

	while (i-- > 0) {
		TASN1StackFrame_SetInitialValue(&frame);
		frame.fParent = struct_frame;
		frame.fFlag = TASN1Schema_ElementFlag(element);
		frame.fSchema = ASN1_GetSchemaByID(TASN1Schema_ElementSchemaID(element));
		if (frame.fSchema == slim_nil)
			return SLIM_E_GENERIC;
		if (struct_frame->fObject != slim_nil && 
			!SLIM_ASN1_BF_CHECK(struct_frame->fFlag, SLIM_ASN1_FLAG_END_OF_OBJECT)) {
			frame.fObject = 
				(TASN1Object *)((slim_byte *)struct_frame->fObject + TASN1Schema_ElementOffset(element));
		}
		frame.fElementSchemaID = ASN1_GetSchemaIDBySchema(element);

		TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(frame.fSchema));
		TASN1StackFrame_SetDebugElementName(&frame, TASN1Schema_DebugName(element));

		pos = TASN1Stack_Push(&self->fStack, &frame);
		if (pos < 0)
			return SLIM_E_NOMEM;
		element--;
	}

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_PushArrayElement(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int pos;
	TASN1Schema *schema, *element;
	TASN1StackFrame frame;

	SLIM_ENTER(TASN1Stack_PushArrayElement);

	schema = in_frame->fSchema;
	SLIM_ASSERT(TASN1Schema_IsArray(schema));

	pos = TASN1Stack_Push(&self->fStack, in_frame);
	if (pos < 0)
		return SLIM_E_NOMEM;

	element = schema + 1;

	TASN1StackFrame_SetInitialValue(&frame);
	frame.fParent = TASN1Stack_Top(&self->fStack);
	frame.fFlag = TASN1Schema_ElementFlag(element);
	frame.fSchema = ASN1_GetSchemaByID(TASN1Schema_ElementSchemaID(element));
	if (frame.fSchema == slim_nil)
		return SLIM_E_GENERIC;
	frame.fElementSchemaID = ASN1_GetSchemaIDBySchema(element);

	TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(frame.fSchema));

	pos = TASN1Stack_Push(&self->fStack, &frame);

	return (pos >= 0 ? SLIM_E_OK : SLIM_E_NOMEM);
}

static slim_int
TASN1Decoder_PushChoiceElement(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int pos, index;
	TASN1Schema *schema, *element;
	TASN1StackFrame frame;

	SLIM_ENTER(TASN1Decoder_PushChoiceElement);

	pos = TASN1Stack_Push(&self->fStack, in_frame);
	if (pos < 0)
		return SLIM_E_NOMEM;

	schema = in_frame->fSchema;
	index = in_frame->fCounter;
	element = schema + 1 + index;

	TASN1StackFrame_SetInitialValue(&frame);
	frame.fParent = TASN1Stack_Top(&self->fStack);
	frame.fFlag = (in_frame->fFlag | TASN1Schema_ElementFlag(element) | SLIM_ASN1_FLAG_CHOICE);
	frame.fSchema = ASN1_GetSchemaByID(TASN1Schema_ElementSchemaID(element));
	if (frame.fSchema == slim_nil)
		return SLIM_E_GENERIC;
	if (in_frame->fObject != slim_nil) {
		frame.fObject = 
			(TASN1Object *)((slim_byte *)in_frame->fObject + TASN1Schema_ElementOffset(element));
	}
	frame.fElementSchemaID = ASN1_GetSchemaIDBySchema(element);

	TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(frame.fSchema));
	TASN1StackFrame_SetDebugElementName(&frame, TASN1Schema_DebugName(element));

	pos = TASN1Stack_Push(&self->fStack, &frame);

	return (pos >= 0 ? SLIM_E_OK : SLIM_E_NOMEM);
}

static slim_int
TASN1Decoder_PushImplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int pos;
	TASN1StackFrame frame;

	SLIM_ENTER(TASN1Decoder_PushImplicit);

	pos = TASN1Stack_Push(&self->fStack, in_frame);
	if (pos < 0)
		return SLIM_E_NOMEM;

	frame = *in_frame;
	frame.fState = SLIM_ASN1DEC_ST_DECODE;
	frame.fFlag = SLIM_ASN1_FLAG_SKIP_TAG_CHECK;
	frame.fSchema = ASN1_GetSchemaByID(TASN1Schema_ImplicitSchemaID(frame.fSchema));
	if (frame.fSchema == slim_nil)
		return SLIM_E_GENERIC;

	TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(frame.fSchema));

	pos = TASN1Stack_Push(&self->fStack, &frame);

	return (pos >= 0 ? SLIM_E_OK : SLIM_E_NOMEM);
}

static slim_int
TASN1Decoder_PushExplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int pos;
	TASN1StackFrame frame;

	SLIM_ENTER(TASN1Decoder_PushExplicit);

	pos = TASN1Stack_Push(&self->fStack, in_frame);
	if (pos < 0)
		return SLIM_E_NOMEM;

	frame = *in_frame;
	frame.fState = SLIM_ASN1DEC_ST_DECODE;
	frame.fFlag = SLIM_ASN1_FLAG_NONE;
	frame.fSchema = ASN1_GetSchemaByID(TASN1Schema_ExplicitSchemaID(frame.fSchema));
	if (frame.fSchema == slim_nil)
		return SLIM_E_GENERIC;

	TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(frame.fSchema));

	pos = TASN1Stack_Push(&self->fStack, &frame);

	return (pos >= 0 ? SLIM_E_OK : SLIM_E_NOMEM);
}

static slim_bool
slim_asn1_is_invalid_primtv(TASN1Tag *in_tag, TASN1StackFrame *in_frame)
{
	SLIM_ASSERT(in_frame->fSchema != slim_nil);

	return (TASN1Tag_IsConstructed(in_tag) ||  
			TASN1Tag_CID(in_tag) != SLIM_ASN1TAG_CID_UNIV || 
			TASN1Tag_TID(in_tag) != TASN1Schema_TID(in_frame->fSchema));
}

static slim_bool
slim_asn1_is_invalid_struct(TASN1Tag *in_tag, TASN1StackFrame *in_frame)
{
	SLIM_ASSERT(in_frame->fSchema!= slim_nil);

	return (!TASN1Tag_IsConstructed(in_tag) || 
			TASN1Tag_CID(in_tag) != SLIM_ASN1TAG_CID_UNIV || 
			TASN1Tag_TID(in_tag) != TASN1Schema_TID(in_frame->fSchema));
}

static slim_bool
slim_asn1_is_invalid_ctxsp(TASN1Tag *in_tag, TASN1StackFrame *in_frame)
{
	SLIM_ASSERT(in_frame->fSchema != slim_nil);

	return (TASN1Tag_CID(in_tag) != SLIM_ASN1TAG_CID_CTXSP || 
			TASN1Tag_TID(in_tag) != TASN1Schema_TID(in_frame->fSchema));
}

static slim_bool
slim_asn1_return_false(TASN1Tag *in_tag, TASN1StackFrame *in_frame)
{
	return slim_false;
}

static void
TASN1Decoder_SetSelected(TASN1Decoder *self)
{
	TASN1Stack *stack;
	TASN1StackFrame *choice_frame;

	SLIM_ENTER(TASN1Decoder_SetSelected);

	stack = &self->fStack;

	choice_frame = TASN1Stack_Top(stack);
	SLIM_ASSERT(choice_frame != slim_nil);
	SLIM_ASSERT(choice_frame->fSchema != slim_nil);
	SLIM_ASSERT(TASN1Schema_IsChoice(choice_frame->fSchema));
	SLIM_ASN1_BF_SET(choice_frame->fFlag, SLIM_ASN1_FLAG_SELECTED, slim_true);
}

static void
TASN1Decoder_InitObject(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	TASN1Object *object;

	object = in_frame->fObject;

	if (object != slim_nil) {
		slim_memset(object, 0, sizeof(*object));
		TASN1Object_SetSchema(object, in_frame->fSchema);
	}
}

static slim_int
TASN1Decoder_BuildObject(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	TASN1Object *object;

	object = in_frame->fObject;

	if (object != slim_nil) {
		TASN1Object_SetEntity(object, self->fPtr + in_frame->fEntityOfs);
		TASN1Object_SetHeaderLen(object, in_frame->fHeaderLen);
		TASN1Object_SetContentLen(object, in_frame->fContentLen);
		TASN1Object_SetIndefiniteLength(object, SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE));
		if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_CHOICE))
			TASN1Object_SetChoiceIndex(object, in_frame->fCounter);
		TASN1Object_SetAvail(object, slim_true);
	}

	TASN1Decoder_DumpObject(self, in_frame);

	return SLIM_E_OK;
}

/* Ugh!: too complex... */
static slim_int
TASN1Decoder_DecodeX(TASN1Decoder *self, TASN1StackFrame *in_frame, slim_asn1_is_invalid_proc in_is_invalid_proc)
{
	slim_byte *ptr;
	slim_int len;
	TASN1Tag tag;
	slim_int header_len;
	slim_int content_len;
	slim_int flag;

	slim_bool indefinite_length = slim_false;

	SLIM_ENTER(TASN1Decoder_DecodeX);

	TASN1Decoder_InitObject(self, in_frame);

	ptr = self->fPtr + self->fOfs;

	if (in_frame->fParent != slim_nil && in_frame->fParent->fEntityOfs >= 0 && 
		!SLIM_ASN1_BF_CHECK(in_frame->fParent->fFlag, SLIM_ASN1_FLAG_INDEFINITE)) {
		len = in_frame->fParent->fEntityOfs 
			+ in_frame->fParent->fHeaderLen 
			+ in_frame->fParent->fContentLen 
			- self->fOfs;
	} else {
		len = self->fLen - self->fOfs;
	}

	flag = in_frame->fFlag;

	if (len < 0) {
		return SLIM_ASN1_E_LENGTH;
	} else if (len == 0) {
		/* end of element. 
			it is necessary to check FLAG_OPTIONAL or FLAG_DEFAULT in TASN1Decoder_PostProcess() */
		return SLIM_ASN1_E_NO_OBJECTS;
	}

	tag.fPackedData = 0;
	header_len = slim_asn1_decode_header(ptr, len, &tag, &content_len);
	if (header_len < 0)
		return header_len;

	SLIM_ASN1DEC_INCL(ptr, len, header_len);

	if (!SLIM_ASN1_BF_CHECK(flag, SLIM_ASN1_FLAG_SKIP_TAG_CHECK)) {
		if (in_is_invalid_proc != slim_nil && in_is_invalid_proc(&tag, in_frame))
			return SLIM_ASN1_E_TAG_UNMATCH;
	}

	if (content_len < 0) {
		/* indefinite-length */
		indefinite_length = slim_true;

		ptr = self->fPtr + self->fOfs + header_len;
		len = self->fLen - self->fOfs - header_len;

		if (TASN1Schema_IsPrimitive(in_frame->fSchema)) {
			/* find EOC */
			content_len = slim_asn1_find_eoc(ptr, len);
			if (content_len < 0)
				return SLIM_ASN1_E_NO_EOC;
		} else {
			/* length will be decided in CheckProgress() */
			content_len = 0;
		}
	}

	in_frame->fEntityOfs = self->fOfs;
	in_frame->fHeaderLen = header_len;
	in_frame->fContentLen = content_len;
	SLIM_ASN1_BF_SET(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE, indefinite_length);

	if (SLIM_ASN1_BF_CHECK(flag, SLIM_ASN1_FLAG_CHOICE))
		TASN1Decoder_SetSelected(self);

	if (TASN1Schema_IsImplicit(in_frame->fSchema) || TASN1Schema_IsExplicit(in_frame->fSchema))
		return SLIM_E_OK;

	return TASN1Decoder_BuildObject(self, in_frame);
}

static slim_int
TASN1Decoder_DecodePrimitive(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;
	TASN1OIDInfo *info;

	SLIM_ENTER(TASN1Decoder_DecodePrimitive);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_is_invalid_primtv);
	if (err != SLIM_E_OK)
		return err;

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;

	if (TASN1Schema_IsObjectIdentifier(in_frame->fSchema)) {
		info = ASN1OIDInfo_CaseFindSS(
				(slim_char *)(self->fPtr + in_frame->fEntityOfs + in_frame->fHeaderLen), in_frame->fContentLen);
		if (info != slim_nil && info->fSchemaID != SLIM_ASN1_UNKNOWN)
			err = TASN1Decoder_SaveOIDInfo(self, in_frame->fElementSchemaID, info->fBase.fID);
		if (err != SLIM_E_OK)
			return SLIM_E_NOMEM;
	}

	self->fOfs += in_frame->fHeaderLen + in_frame->fContentLen;
	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE))
		self->fOfs += 2;

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckPrimitive(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_CheckPrimitive);

	return SLIM_ASN1_E_NOT_IMPLEMENTED;
}

static slim_int
TASN1Decoder_DecodeStructure(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeStructure);

	/* Ugh!: currently, decoding an ordered structure is only supported */

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_is_invalid_struct);
	if (err != SLIM_E_OK)
		return err;

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_BREAK)) {
		SLIM_ASSERT(!SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE));	/* Ugh!: */
		self->fOfs += in_frame->fHeaderLen + in_frame->fContentLen;
	} else {
		if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE) || in_frame->fContentLen > 0) {
			err = TASN1Decoder_PushStructureElements(self, in_frame);
			if (err != SLIM_E_OK)
				return SLIM_E_NOMEM;
			TASN1Decoder_IncrDebugDepth(self);
		}
		self->fOfs += in_frame->fHeaderLen;
	}

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckStructure(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;
	TASN1Object *object;

	SLIM_ENTER(TASN1Decoder_CheckStructure);

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE)) {
		/* indefinite-length. check EOC and determine length */
		if (self->fLen - self->fOfs < 2) {
			err = SLIM_ASN1_E_LENGTH;
		} else if (self->fPtr[self->fOfs] ==  SLIM_ASN1TAG_EOC) {
			/* found EOC tag. check length field of EOC object */
			if (self->fPtr[self->fOfs + 1] == 0x00) {
				/* found EOC */
				if (in_frame->fObject != slim_nil) {
					object = in_frame->fObject;
					SLIM_ASSERT(TASN1Object_IsStructure(object));
					TASN1Object_SetContentLen(object, self->fOfs - (TASN1Object_Content(object) - self->fPtr));
				}
				self->fOfs += 2;
				err = SLIM_E_OK;
			} else {
				err = SLIM_ASN1_E_NO_EOC;
			}
		} else {
			err = SLIM_ASN1_E_NO_EOC;
		}
	} else {
		/* definite-length */
		if (self->fOfs == in_frame->fEntityOfs + in_frame->fHeaderLen + in_frame->fContentLen) {
			err = SLIM_E_OK;
		} else {
			err = SLIM_ASN1_E_LENGTH;
		}
	}

	TASN1Decoder_DecrDebugDepth(self);

	return err;
}

static slim_int
TASN1Decoder_DecodeArray(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeArray);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_is_invalid_struct);
	if (err != SLIM_E_OK)
		return err;

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;
	in_frame->fCounter = 0;

	self->fOfs += in_frame->fHeaderLen;
	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE)) {
		if (self->fLen - self->fOfs < 2) {
			return SLIM_ASN1_E_LENGTH;
		} else if (self->fPtr[self->fOfs] == SLIM_ASN1TAG_EOC) {
			/* found EOC tag. check length field of EOC object */
			if (self->fPtr[self->fOfs + 1] == 0x00) {
				/* found EOC */
				if (in_frame->fObject != slim_nil) {
					in_frame->fContentLen = 0;
					TASN1Object_SetContentLen(in_frame->fObject, 0);
				}
				self->fOfs += 2;
				return SLIM_E_OK;
			} else {
				return SLIM_ASN1_E_NO_EOC;
			}
		}
	}

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE) || in_frame->fContentLen > 0) {
		err = TASN1Decoder_PushArrayElement(self, in_frame);
		if (err != SLIM_E_OK)
			return err;
		TASN1Decoder_IncrDebugDepth(self);
	}

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckArray(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err, end_ofs;
	TASN1Object *object;

	SLIM_ENTER(TASN1Decoder_CheckArray);

	in_frame->fCounter++;

	object = in_frame->fObject;

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE)) {
		/* indefinite-length */
		if (self->fLen - self->fOfs < 2) {
			err = SLIM_ASN1_E_LENGTH;
			TASN1Decoder_DecrDebugDepth(self);
		} else if (self->fPtr[self->fOfs] == SLIM_ASN1TAG_EOC) {
			/* found EOC tag. check length field of EOC object */
			if (self->fPtr[self->fOfs + 1] == 0x00) {
				/* found EOC */
				if (object != slim_nil)
					TASN1Object_SetContentLen(object, self->fOfs - (in_frame->fEntityOfs + in_frame->fHeaderLen));
				self->fOfs += 2;
				err = SLIM_E_OK;
			} else {
				err = SLIM_ASN1_E_NO_EOC;
			}
			TASN1Decoder_DecrDebugDepth(self);
		} else {
			/* continue to decode */
			err = TASN1Decoder_PushArrayElement(self, in_frame);
		}
	} else {
		/* definite-length */
		end_ofs = in_frame->fEntityOfs + in_frame->fHeaderLen + in_frame->fContentLen;
		if (end_ofs > self->fOfs) {
			/* continue to decode */
			err = TASN1Decoder_PushArrayElement(self, in_frame);
		} else if (end_ofs < self->fOfs) {
			/* over-run */
			err = SLIM_ASN1_E_LENGTH;
		} else {
			err = SLIM_E_OK;
		}
		TASN1Decoder_DecrDebugDepth(self);
	}

	return err;
}

static slim_int
TASN1Decoder_DecodeChoice(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_DecodeArray);

	SLIM_ASSERT(TASN1Schema_IsChoice(in_frame->fSchema));

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;
	in_frame->fCounter = 0;

	return TASN1Decoder_PushChoiceElement(self, in_frame);
}

static slim_int
TASN1Decoder_CheckChoice(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_CheckChoice);

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_SELECTED))
		return SLIM_E_OK;

	in_frame->fCounter++;

	if (in_frame->fCounter >= TASN1Schema_ChoiceElements(in_frame->fSchema)) {
		/* return E_TAG_UNMATCH.
			it is necessary to check FLAG_OPTIONAL or FLAG_DEFAULT in TASN1Decoder_PostProcess() */
		return SLIM_ASN1_E_TAG_UNMATCH;
	}

	return TASN1Decoder_PushChoiceElement(self, in_frame);
}

static slim_int
TASN1Decoder_DecodeImplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeImplicit);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_is_invalid_ctxsp);
	if (err != SLIM_E_OK)
		return err;

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;

	return TASN1Decoder_PushImplicit(self, in_frame);
}

static slim_int
TASN1Decoder_CheckImplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_CheckImplicit);

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_DecodeExplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeExplicit);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_is_invalid_ctxsp);
	if (err != SLIM_E_OK)
		return err;

	in_frame->fState = SLIM_ASN1DEC_ST_CHECK;

	err = TASN1Decoder_PushExplicit(self, in_frame);
	if (err != SLIM_E_OK)
		return err;
	TASN1Decoder_IncrDebugDepth(self);

	self->fOfs += in_frame->fHeaderLen;

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckExplicit(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_CheckExplicit);

	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE)) {
		/* indefinite-length. check EOC and determine length */
		if (self->fLen - self->fOfs < 2) {
			err = SLIM_ASN1_E_LENGTH;
		} else if (self->fPtr[self->fOfs] ==  SLIM_ASN1TAG_EOC) {
			/* found EOC tag. check length field of EOC object */
			if (self->fPtr[self->fOfs + 1] == 0x00) {
				/* found EOC */
				self->fOfs += 2;
				err = SLIM_E_OK;
			} else {
				err = SLIM_ASN1_E_NO_EOC;
			}
		} else {
			err = SLIM_ASN1_E_NO_EOC;
		}
	} else {
		/* definite-length */
		if (self->fOfs == in_frame->fEntityOfs + in_frame->fHeaderLen + in_frame->fContentLen) {
			err = SLIM_E_OK;
		} else {
			err = SLIM_ASN1_E_LENGTH;
		}
	}

	TASN1Decoder_DecrDebugDepth(self);

	return err;
}

static slim_int
TASN1Decoder_DecodeAny(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeAny);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_return_false);
	if (err != SLIM_E_OK)
		return err;

	self->fOfs += in_frame->fHeaderLen + in_frame->fContentLen;
	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE))
		self->fOfs += 2;

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckAny(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_CheckAny);

	return SLIM_ASN1_E_NOT_IMPLEMENTED;
}

static slim_int
TASN1Decoder_DecodeUnknown(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_DecodeUnknown);

	err = TASN1Decoder_DecodeX(self, in_frame, slim_asn1_return_false);
	if (err != SLIM_E_OK)
		return err;

	self->fOfs += in_frame->fHeaderLen + in_frame->fContentLen;
	if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_INDEFINITE))
		self->fOfs += 2;

	return SLIM_E_OK;
}

static slim_int
TASN1Decoder_CheckUnknown(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	SLIM_ENTER(TASN1Decoder_CheckUnknown);

	return SLIM_ASN1_E_NOT_IMPLEMENTED;
}

static slim_int
TASN1Decoder_PreProcess(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int element_id;
	TASN1Schema *schema;
	TASN1OIDInfo *info;

	SLIM_ENTER(TASN1Decoder_PreProcess);

	schema = in_frame->fSchema;
	if (schema == slim_nil)
		return SLIM_E_GENERIC;

	if (TASN1Schema_IsAny(schema) && TASN1Schema_AnyDefinedBy(schema) >= 0) {
		SLIM_ASSERT(in_frame->fParent != slim_nil);
		element_id = TASN1Schema_AnyDefinedBy(schema);
		info = TASN1Decoder_LoadOIDInfo(self, element_id);
		if (info != slim_nil)
			schema = ASN1_GetSchemaByID(info->fSchemaID);
		else
			schema = ASN1_GetSchemaByID(SLIM_ASN1_UNKNOWN);
		in_frame->fFlag |= SLIM_ASN1_FLAG_END_OF_OBJECT;
		TASN1StackFrame_SetDebugTypeName(in_frame, TASN1Schema_DebugName(schema));
	}

	/* resolve aliases */
	while (schema != slim_nil && TASN1Schema_IsAlias(schema))
		schema = ASN1_GetSchemaByID(TASN1Schema_AliasSchemaID(schema));

	in_frame->fSchema = schema;

	return (schema != slim_nil ? SLIM_E_OK : SLIM_E_GENERIC);
}

static slim_int
TASN1Decoder_PostProcess(TASN1Decoder *self, TASN1StackFrame *in_frame, slim_int in_err)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_PostProcess);

	err = in_err;

	switch (in_err) {
	case SLIM_ASN1_E_TAG_UNMATCH:
		if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_CHOICE)) {
			err = SLIM_E_OK;
		}
		/* fall through */
	case SLIM_ASN1_E_NO_OBJECTS:
		if (SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_OPTIONAL) ||
			SLIM_ASN1_BF_CHECK(in_frame->fFlag, SLIM_ASN1_FLAG_DEFAULT)) {
			err = SLIM_E_OK;
		}
		break;
	default:
		break;
	}

	return err;
}

static slim_int
TASN1Decoder_OnDecode(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_OnDecode);

	err = TASN1Decoder_PreProcess(self, in_frame);
	if (err != SLIM_E_OK)
		return err;

	TASN1Decoder_BeginDebugDump(self, in_frame);

	switch (TASN1Schema_Type(in_frame->fSchema)) {
	case SLIM_ASN1_TYPE_PRIMITIVE:
		err = TASN1Decoder_DecodePrimitive(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_STRUCTURE:
		err = TASN1Decoder_DecodeStructure(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_ARRAY:
		err = TASN1Decoder_DecodeArray(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_CHOICE:
		err = TASN1Decoder_DecodeChoice(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_IMPLICIT:
		err = TASN1Decoder_DecodeImplicit(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_EXPLICIT:
		err = TASN1Decoder_DecodeExplicit(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_ANY:
		err = TASN1Decoder_DecodeAny(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_UNKNOWN:
		err = TASN1Decoder_DecodeUnknown(self, in_frame);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_ASN1_E_NOT_IMPLEMENTED;
		break;
	}

	TASN1Decoder_EndDebugDump(self, in_frame, err);

	return TASN1Decoder_PostProcess(self, in_frame, err);
}

static slim_int
TASN1Decoder_OnCheck(TASN1Decoder *self, TASN1StackFrame *in_frame)
{
	slim_int err;

	SLIM_ENTER(TASN1Decoder_OnCheck);

	switch (TASN1Schema_Type(in_frame->fSchema)) {
	case SLIM_ASN1_TYPE_PRIMITIVE:
		err = TASN1Decoder_CheckPrimitive(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_STRUCTURE:
		err = TASN1Decoder_CheckStructure(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_ARRAY:
		err = TASN1Decoder_CheckArray(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_CHOICE:
		err = TASN1Decoder_CheckChoice(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_IMPLICIT:
		err = TASN1Decoder_CheckImplicit(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_EXPLICIT:
		err = TASN1Decoder_CheckExplicit(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_ANY:
		err = TASN1Decoder_CheckAny(self, in_frame);
		break;
	case SLIM_ASN1_TYPE_UNKNOWN:
		err = TASN1Decoder_CheckUnknown(self, in_frame);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_ASN1_E_NOT_IMPLEMENTED;
		break;
	}

	return err;
}

void
TASN1Decoder_Initialize(TASN1Decoder *self)
{
	SLIM_ENTER(TASN1Decoder_Initialize);

	self->fFlag = SLIM_ASN1DEC_FLAG_NONE;

	TASN1Stack_Initialize(&self->fStack);

	self->fFirstHolder = slim_nil;
}

void
TASN1Decoder_Finalize(TASN1Decoder *self)
{
	TASN1OIDInfoHolder *holder;

	SLIM_ENTER(TASN1Decoder_Finalize);

	for (;;) {
		holder = self->fFirstHolder;
		if (holder == slim_nil)
			break;
		self->fFirstHolder = holder->fNext;
		slim_memory_free(holder);
	}

	TASN1Stack_Finalize(&self->fStack);
}

void
TASN1Decoder_SetFlag(TASN1Decoder *self, slim_int in_flag, slim_bool in_set)
{
	if (in_set)
		self->fFlag |= in_flag;
	else
		self->fFlag &= ~in_flag;
}

slim_int
TASN1Decoder_Decode(TASN1Decoder *self, slim_int in_schema_id, 
					slim_byte *in_buf, slim_int in_len, TASN1Object *out_object)
{
	slim_int err;
	TASN1Schema *schema;
	TASN1StackFrame frame;

	SLIM_ENTER(TASN1Decoder_Decode);

	schema = ASN1_GetSchemaByID(in_schema_id);

	if (schema == slim_nil || in_buf == slim_nil || in_len <= 0)
		return SLIM_E_GENERIC;

	self->fPtr = in_buf;
	self->fLen = in_len;
	self->fOfs = 0;

	TASN1StackFrame_SetInitialValue(&frame);
	frame.fSchema = schema;
	frame.fObject = out_object;

	TASN1Decoder_ResetDebugDepth(self);
	TASN1StackFrame_SetDebugTypeName(&frame, TASN1Schema_DebugName(schema));

	SLIM_ASN1_DP(("--- ASN.1 : Begin [%s] ---", frame.fDebugTypeName));

	for (;;) {
		switch (frame.fState) {
		case SLIM_ASN1DEC_ST_DECODE:
			err = TASN1Decoder_OnDecode(self, &frame);
			break;
		case SLIM_ASN1DEC_ST_CHECK:
			err = TASN1Decoder_OnCheck(self, &frame);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}

		if (err != SLIM_E_OK)
			break;

		if (TASN1Stack_Pop(&self->fStack, &frame) < 0)
			break;
	}

	if (err == SLIM_E_OK) {
		if (!SLIM_ASN1_BF_CHECK(self->fFlag, SLIM_ASN1DEC_FLAG_ITERATION))
			err = (self->fLen == self->fOfs ? SLIM_E_OK : SLIM_ASN1_E_LENGTH);
	}

	SLIM_ASN1_DP(("--- ASN.1 : End [%d] ---", err));

	return err;
}


/*-------------------
	ASN.1 Iterator
 -------------------*/

#define TASN1Schema_ArrayElement(self)	((self) + 1)

void
TASN1Iterator_Initialize(TASN1Iterator *self, void *in_object)
{
	TASN1Schema *element;

	SLIM_ASSERT(TASN1Object_IsArray(in_object));

	element = TASN1Schema_ArrayElement(TASN1Object_Schema(in_object));

	TASN1Decoder_Initialize(&self->fDecoder);
	TASN1Decoder_SetFlag(&self->fDecoder, SLIM_ASN1DEC_FLAG_ITERATION, slim_true);
	self->fSchemaID = TASN1Schema_ElementSchemaID(element);
	self->fBuf = TASN1Object_Content(in_object);
	self->fLen = TASN1Object_ContentLen(in_object);
}

slim_int
TASN1Iterator_Next(TASN1Iterator *self, void *out_object)
{
	slim_int err;

	if (self->fLen <= 0) {
		SLIM_ASSERT(self->fLen == 0);
		return SLIM_E_NOTFOUND;
	}

	err = TASN1Decoder_Decode(&self->fDecoder, self->fSchemaID, self->fBuf, self->fLen, out_object);
	if (err == SLIM_E_NOMEM) {
		return SLIM_E_NOMEM;
	} else if (err != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	self->fBuf += TASN1Object_EntityLen(out_object);
	self->fLen -= TASN1Object_EntityLen(out_object);

	return SLIM_E_OK;
}

void
TASN1Iterator_Finalize(TASN1Iterator *self)
{
	TASN1Decoder_Finalize(&self->fDecoder);
}


/*--------------------------
	Decode / New / Delete
 --------------------------*/

slim_int
ASN1_DecodeObject(slim_int in_schema_id, slim_byte *in_buf, slim_int in_len, void *out_object)
{
	slim_int err;
	TASN1Decoder decoder;

	TASN1Decoder_Initialize(&decoder);
	err = TASN1Decoder_Decode(&decoder, in_schema_id, in_buf, in_len, out_object);
	TASN1Decoder_Finalize(&decoder);

	return err;
}

void *
ASN1_NewObject(slim_int in_schema_id, slim_byte *in_buf, slim_int in_len, slim_int *out_err)
{
	slim_int err;
	TASN1Schema *schema;
	TASN1Object *object;

	err = SLIM_E_NOMEM;

	schema = ASN1_GetSchemaByID(in_schema_id);
	if (schema == slim_nil)
		return slim_nil;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_ASN1);
	object = slim_memory_alloc(TASN1Schema_ObjectSize(schema));
	SLIM_FROM_POP();
	if (object != slim_nil) {
		err = ASN1_DecodeObject(in_schema_id, in_buf, in_len, object);
		if (err != SLIM_E_OK) {
			slim_memory_free(object);
			object = slim_nil;
		}
	}

	if (out_err != slim_nil)
		*out_err = err;

	return object;
}

void
ASN1_DeleteObject(void *in_object)
{
	slim_memory_free(in_object);
}

#endif /* SLIM_CONFIG_USE_ASN1 */
