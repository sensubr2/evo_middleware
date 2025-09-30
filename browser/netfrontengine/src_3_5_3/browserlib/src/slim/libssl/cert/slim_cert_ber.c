/*
	slim_cert_ber.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/***************
	Constants
 ***************/

#define SLIM_DER_NULL				SLIM_BER_TAG_TYPE_NULL, 0x00

/*======================
	Object Identifier
 ======================*/
/* OIDs designed by RSA */
#define SLIM_BER_OID_RSADSI			42, 134, 72, 134, 247, 13
#define SLIM_BER_OID_PKCS			SLIM_BER_OID_RSADSI, 1

#define SLIM_BER_OID_PKCS1			SLIM_BER_OID_PKCS, 1
#define SLIM_BER_OID_PKCS9			SLIM_BER_OID_PKCS, 9

#define SLIM_BER_OID_PKCS1_RSA		SLIM_BER_OID_PKCS1, 1
#define SLIM_BER_OID_PKCS1_MD2RSA	SLIM_BER_OID_PKCS1, 2
#define SLIM_BER_OID_PKCS1_MD5RSA	SLIM_BER_OID_PKCS1, 4
#define SLIM_BER_OID_PKCS1_SHA1RSA	SLIM_BER_OID_PKCS1, 5
#define SLIM_BER_OID_PKCS1_SHA256RSA	SLIM_BER_OID_PKCS1, 11

#define SLIM_BER_OID_RSADSI_DA		SLIM_BER_OID_RSADSI, 2		/* digest algorithm */
#define SLIM_BER_OID_RSADSI_DA_MD2	SLIM_BER_OID_RSADSI_DA, 2
#define SLIM_BER_OID_RSADSI_DA_MD5	SLIM_BER_OID_RSADSI_DA, 5

#define SLIM_BER_OID_SECSIG			43, 14, 3					/* secsig */
#define SLIM_BER_OID_SECSIG_DA		SLIM_BER_OID_SECSIG, 2		/* digest algorithm */

/*
   NIST Algorithm
   ::= {joint-iso-itu-t(2) country(16) us(840) organization(1) gov(101) csor(3) nistAlgorithm(4)}
*/
#define SLIM_BER_OID_NISTALGORITHM	96, 134, 72, 1, 101, 3, 4
#define SLIM_BER_OID_HASHALGS		SLIM_BER_OID_NISTALGORITHM, 2
#define SLIM_BER_OID_SHA256			SLIM_BER_OID_HASHALGS, 1

/* PKIX specific OIDs */
#define SLIM_BER_OID_PKIX			43, 6, 1, 5, 5, 7
#define SLIM_BER_OID_QT				SLIM_BER_OID_PKIX, 2	/* policy qualifier type */
#define SLIM_BER_OID_KP				SLIM_BER_OID_PKIX, 3	/* key purpose */

/* attribute tyupe */
#define SLIM_BER_OID_AT				85, 4

/* certificate and CRL extension */
#define SLIM_BER_OID_CE				85, 29



/* name attributes */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_CN[]	 = {SLIM_BER_OID_AT, 3};	/* common name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_C[]	 = {SLIM_BER_OID_AT, 6};	/* country name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_L[]	 = {SLIM_BER_OID_AT, 7};	/* locality name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_S[]	 = {SLIM_BER_OID_AT, 8};	/* state or province name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ST[]	 = {SLIM_BER_OID_AT, 9};	/* street address */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_O[]	 = {SLIM_BER_OID_AT, 10};	/* organization name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_OU[]	 = {SLIM_BER_OID_AT, 11};	/* organization unit name */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_EMAIL[] = {SLIM_BER_OID_PKCS9, 1};	/* e-mail address */

/* algorithm identifiers */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoRSA[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_PKCS1_RSA, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoMD2[] = {
	SLIM_BER_TAG_TYPE_OID, 8, SLIM_BER_OID_RSADSI_DA_MD2, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoMD5[] = {
	SLIM_BER_TAG_TYPE_OID, 8, SLIM_BER_OID_RSADSI_DA_MD5, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoSHA1[] = {
	SLIM_BER_TAG_TYPE_OID, 5, SLIM_BER_OID_SECSIG_DA, 26, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoSHA256[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_SHA256, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoMD2RSA[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_PKCS1_MD2RSA, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoMD5RSA[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_PKCS1_MD5RSA, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoSHA1RSA[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_PKCS1_SHA1RSA, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoSHA256RSA[] = {
	SLIM_BER_TAG_TYPE_OID, 9, SLIM_BER_OID_PKCS1_SHA256RSA, SLIM_DER_NULL
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROIDAlgoSHA1RSASign[] = {
	SLIM_BER_TAG_TYPE_OID, 5, SLIM_BER_OID_SECSIG_DA, 29, SLIM_DER_NULL
};


/*
	Standard Extensions

	The following extensions have not been implemented yet.
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnAuthKeyID[]		 = {SLIM_BER_OID_CE, 35};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnSubjKeyID[]		 = {SLIM_BER_OID_CE, 14};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnPrKeyUsagePeriod[]	 = {SLIM_BER_OID_CE, 16};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnPolicyMappings[]	 = {SLIM_BER_OID_CE, 33};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnIssuerAltName[]	 = {SLIM_BER_OID_CE, 18};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnSubjDirAttr[]		 = {SLIM_BER_OID_CE, 9};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnNameConstraints[]	 = {SLIM_BER_OID_CE, 30};
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnPolicyConstraints[] = {SLIM_BER_OID_CE, 36};
*/
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnKeyUsage[]			= {SLIM_BER_OID_CE, 15};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnCertPolicies[]		= {SLIM_BER_OID_CE, 32};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnBasicConstraints[] = {SLIM_BER_OID_CE, 19};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnExtKeyUsage[]		= {SLIM_BER_OID_CE, 37};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnCRLDistPoints[]	= {SLIM_BER_OID_CE, 31};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnSubjAltName[]		= {SLIM_BER_OID_CE, 17};


/*
	Private Internet Extensions

	The following extensions have not been implemented yet.
		#define SLIM_BER_OID_PE		SLIM_BER_OID_PKIX, 1
		SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnAuthInfoAccess[] = {SLIM_BER_OID_PE, 1};
*/

/*
	Netscape certificate extension(OID:2.16.840.1.113730.1)

	 2		- ISO/ITU-T jointly assigned OIDs
	 16		- Joint assignments by country
	 840	- USA
	 1		- US company arc
	 113730 - Netscape Communications Corp.
	 1		- Netscape certificate extension
*/
#define SLIM_BER_OID_NSCE  96, 134, 72, 1, 134, 248, 66, 1
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_ExtnNetscapeCertType[] = {SLIM_BER_OID_NSCE, 1};

/*
	Key Purpose

	{id-kp 1}	TLS Web server authentication
					Key usage bits that may be consistent: digitalSignature, keyEncipherment or keyAgreement
	{id-kp 2}	TLS Web client authentication
					Key usage bits that may be consistent: digitalSignature and/or keyAgreement
	{id-kp 3}	Signing of downloadable executable code
					Key usage bits that may be consistent: digitalSignature
	{id-kp 4}	E-mail protection
					Key usage bits that may be consistent: 
						digitalSignature, nonRepudiation, and/or (keyEncipherment or keyAgreement)
	{id-kp 8}	Binding the hash of an object to a time from an agreed-upon time source. 
					Key usage bits that may be consistent: digitalSignature, nonRepudiation
	{id-kp 9}	OCSP signing
					Key usage bits that may be consistent: cRLSign
*/
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPServerAuth[]		 = {SLIM_BER_OID_KP, 1};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPClientAuth[]		 = {SLIM_BER_OID_KP, 2};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPCodeSigning[]	 = {SLIM_BER_OID_KP, 3};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPEmailProtection[] = {SLIM_BER_OID_KP, 4};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPTimeStamping[]	 = {SLIM_BER_OID_KP, 8};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_KPOCSPSigning[]	 = {SLIM_BER_OID_KP, 9};


/* Policy Qualifier Types */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_QTCPS[] = {SLIM_BER_OID_QT, 1};
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BEROID_QTUNotice[] = {SLIM_BER_OID_QT, 2};


/*---------------------------------
	Definition of Macro-function
 ---------------------------------*/
#define TBER_IsCharPrintable(c)	(((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z') || \
								 ((c) == ' ') ||  ((c) == '*') ||  \
								 ((c) >= '+' && (c) <= ':') || \
								 ((c) >= '&' && (c) <= ')') || \
								 ((c) == '=') || ((c) == '?') || ((c) == '-'))
/* '*' is not PrintableString(ASN.1). But other browser handles this as PrintableString. */

/* Goto next BER-encoded data */
#define TBER_GotoNext(ber, len, offset) \
{ \
	if ((offset) > (len)) \
		return SLIM_BER_E_DECODE; \
	(ber) += (offset); \
	(len) -= (offset); \
}


#define TBER_IsSameOID(ber, len, oid)	((len) == sizeof(oid) && !slim_memcmp((ber), (void *)(oid), (len)))

/* Key Usage ON value */
SLIM_PRIVATE SLIM_ROM slim_int cSlim_BERKeyUsage[] = {
	SLIM_CERT_KU_DIGITAL_SIGNATURE,
	SLIM_CERT_KU_NON_REPUDIATION,
	SLIM_CERT_KU_KEY_ENCIPHERMENT,
	SLIM_CERT_KU_DATA_ENCIPHERMENT,
	SLIM_CERT_KU_KEY_AGREEMENT,
	SLIM_CERT_KU_KEY_CERT_SIGN,
	SLIM_CERT_KU_CRL_SIGN,
	SLIM_CERT_KU_ENCIPHER_ONLY,
	SLIM_CERT_KU_DECIPHER_ONLY
};

/*-------------------------------
	Definition of Local Funcion
  -------------------------------*/
#define SLIM_ASN1_IN_LEAP_YEAR(y)	( ( ((y) % 4 != 0) || ( ((y) % 100 == 0) && ((y) % 400 != 0) ) ) ? 0 : 1 )
#define SLIM_ASN1_LEAP_OFS(y, m)	( (m) == 1 ? SLIM_ASN1_IN_LEAP_YEAR(y) : 0 )


static void
slim_asn1_adjust_utctime(slim_time *inout_time, slim_int in_offset)
{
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
	SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ASN1UTC_MDay[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

	slim_date date;
	slim_int len;
	slim_bool sub;
	slim_int h = 0, m = 0;

	SLIM_BOOL_UNINITIALIZE(sub);

	SLIM_ENTER(slim_asn1_convert_utctime);

	if (in_len < 11 || in_len > 17)
		return slim_false;

	/* "YY" */
	date.year = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.year < 0 || date.year > 99)
		return slim_false;
	date.year += (date.year < 50 ? 2000 : 1900);

	/* "MM" */
	date.mon = slim_ss_atoi(in_str, 2, &in_str, &len) - 1;	/* January = 0, ... */
	if (len != 0 || date.mon < 0 || date.mon > 11)
		return slim_false;

	/* "DD" */
	date.mday = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.mday < 1 || 
		date.mday > (cSlim_ASN1UTC_MDay[date.mon] + SLIM_ASN1_LEAP_OFS(date.year, date.mon)))
		return slim_false;

	/* "hh" */
	date.hour = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.hour < 0 || date.hour > 23)
		return slim_false;

	/* "mm" */
	date.min = slim_ss_atoi(in_str, 2, &in_str, &len);
	if (len != 0 || date.min < 0 || date.min > 59)
		return slim_false;

	/* "ss" */
	if (in_len == 12 || in_len == 13 || in_len == 17) {
		date.sec = slim_ss_atoi(in_str, 2, &in_str, &len);
		if (len != 0 || date.sec < 0 || date.sec > 59)
			return slim_false;
	} else {
		date.sec = 0;
	}

	date.msec = 0;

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
		break;
	default:
		return slim_false;
	}

	slim_time_utctime(&date, out_time);	/* GMT */

	if (h != 0 || m != 0) {
		slim_int offset;

		offset = h * SLIM_TIME_MSECS_PER_HOUR + m * SLIM_TIME_MSECS_PER_MIN;
		SLIM_ASSERT(offset > 0);
		if (sub)
			offset = -offset;

		slim_asn1_adjust_utctime(out_time, offset);
	}

	return slim_true;
}


/*===============================
	Primitive Type BER-Decoder
 ===============================*/
static slim_int
TBER_DecodeTag(slim_byte *in_ber, slim_int in_len, slim_int *out_tag)
{
	if (in_len < 1)
		return SLIM_BER_E_DECODE;

	if (out_tag != slim_nil)
		*out_tag = (*in_ber & SLIM_BER_TAG_TYPE_MASK);

	return 1;
}

static slim_int
TBER_DecodeHeader(slim_byte *in_ber, slim_int in_len, slim_int *out_tag, slim_int *out_len)
{
	slim_int tag_len;
	slim_int len_len;

	tag_len = TBER_DecodeTag(in_ber, in_len, out_tag);
	if (tag_len < 0)
		return tag_len;

	SLIM_ASSERT(tag_len > 0);

	TBER_GotoNext(in_ber, in_len, tag_len);

	len_len = TBER_DecodeLength(in_ber, in_len, out_len);
	if (len_len < 0)
		return len_len;

	SLIM_ASSERT(len_len > 0);

	return (tag_len + len_len);
}

#define TBER_GetLen(ber, len, len_octs, content_len) \
{ \
	(len_octs) = TBER_DecodeLength((ber), (len) ,&(content_len)); \
	if ((len_octs) < 0) \
		return SLIM_BER_E_DECODE; \
	TBER_GotoNext((ber), (len), (len_octs)); \
}

#define TBER_CheckTag_GetLen(ber, len, tag, header_len, content_len) \
{ \
	slim_int _tag; \
	(header_len) = TBER_DecodeHeader((ber), (len), &(_tag), &(content_len)); \
	if ((header_len) < 0 || (_tag) != (tag)) \
		return SLIM_BER_E_DECODE; \
	TBER_GotoNext((ber), (len), (header_len)); \
}

#define TBER_GetTag_GetLen(ber, len, tag, header_len, content_len) \
{ \
	(header_len) = TBER_DecodeHeader((ber), (len), &(tag), &(content_len)); \
	if ((header_len) < 0) \
		return SLIM_BER_E_DECODE; \
	TBER_GotoNext((ber), (len), (header_len)); \
}

/* BOOLEAN */
static slim_int
TBER_DecodeBoolean(slim_byte *in_ber, slim_int in_len, slim_bool *out_bool)
{
	slim_int header_len, len, i;

	*out_bool = slim_false;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_BOOLEAN, header_len, len);
	for (i = 0; i < len; ++i) {
		if (in_ber[i] != 0x00) {
			*out_bool = slim_true;
			break;
		}
	}
	return (header_len + len);
}


/* INTEGER
	Caution!! This function DOES NOT copy the INTEGER's contents.
*/
static slim_int
TBER_DecodeInt(slim_byte *in_ber, slim_int in_len, slim_byte **out_integer, slim_int *out_intlen, slim_bool *out_sign)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_INTEGER, header_len, len);

	if (*in_ber & 0x80) { /* negative integer */
		*out_sign = slim_false;
	} else {	/* positive integer */
		*out_sign = slim_true;
	}

	if (len <= 0)
		return SLIM_BER_E_DECODE;

	*out_integer = in_ber;
	*out_intlen = len;
	return (header_len + len);
}


/* BIT STRING
	We assume that 1-byte has 8 bits.
	CAUTION!! This function DOES NOT copy BIT STRING's contents
*/
static slim_int
TBER_DecodeBitStr(slim_byte *in_ber, slim_int in_len, slim_byte **out_bit_str, slim_int *out_bits)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_BITSTR, header_len, len);
	*out_bits = (len - 1) * 8 - *in_ber++;		/* first-octet represents the number of non-used bits */
	*out_bit_str = in_ber;
	return (header_len + len);
}


/* OCTET STRING */
static slim_int
TBER_DecodeOctStr(slim_byte *in_ber, slim_int in_len, slim_byte **out_oct_str, slim_int *out_octs)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_OCTSTR, header_len, len);
	*out_oct_str = in_ber;
	*out_octs = len;
	return (header_len + len);
}


#if 0
/* OBJECT IDENTIFIER */
static slim_int
TBER_DecodeOID(slim_byte *in_ber, slim_int in_len, slim_int *out_oid)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_OID, header_len, len);
	*out_oid = TBER_GetOID(in_ber, len);
	return (header_len + len);
}
#endif


/* UTC TIME */
static slim_int
TBER_DecodeUTC(slim_byte *in_ber, slim_int in_len, slim_time *out_time)
{
	slim_int header_len, len;

	out_time->day  = 0;
	out_time->msec = 0;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_UTCTIME, header_len, len);

	if (!slim_asn1_convert_utctime((slim_char *)in_ber, len, out_time))
		return SLIM_BER_E_DECODE;

	return (header_len + len);
}


/* IA5 STRING */
static slim_int
TBER_DecodeIA5Str(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_IA5STR, header_len, len);
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/* T.61 STRING */
static slim_int
TBER_DecodeT61Str(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_T61STR, header_len, len);
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/* PRINTABLE STRING
	This function judges whether charactor is printable.

		Printable Charactors
			A, B, C, ..., Z
			a, b, c, ..., z
			0, 1, 2, ..., 9
			(space) ' ( ) + , - . / : = ?

	The Charactor '&' is NOT printable. 
	But we should support this charactor as "printable charactor".
*/
static slim_int
TBER_DecodePrintableStr(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int i;
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_PRNTSTR, header_len, len);

	for (i = 0; i < len; ++i) {
		if (TBER_IsCharPrintable(in_ber[i]) != slim_true) {
			/* This string in NOT printable. */
			return SLIM_BER_E_DECODE;
		}
	}
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/* BMP STRING 
	not implemented
*/
static slim_int
TBER_DecodeBMPStr(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_BMPSTR, header_len, len);
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/* UTF8 STRING 
	not implemented
*/
static slim_int
TBER_DecodeUTF8Str(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_UTF8STR, header_len, len);
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/* UNIVERSAL STRING 
	not implemented
*/
static slim_int
TBER_DecodeUnivStr(slim_byte *in_ber, slim_int in_len, slim_byte **out_str, slim_int *out_len)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_UNIVSTR, header_len, len);
	*out_str = in_ber;
	*out_len = len;
	return (header_len + len);
}


/*===============================
	Primitive Type DER-Encoder
 ===============================*/
slim_int
TDER_EncodeLenOcts(slim_int in_len, slim_byte *out_der)
{
	slim_byte octs;

	if (in_len < (1<<7))
		octs = 0;
	else if (in_len < (1<<8))
		octs = 1;
	else if (in_len < (1<<16))
		octs = 2;
	else if (in_len < (1<<24))
		octs = 3;
	else if (in_len <= 0x0fffffff)
		octs = 4;
	else
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		if (octs == 0)
			*out_der++ = (slim_byte)(in_len & 0xff);
		else {
			*out_der++ = (slim_byte)(0x80 | octs);
			switch (octs) {
			case 4:
				*out_der++ = (slim_byte)((in_len >> 24) & 0xff);
			case 3:
				*out_der++ = (slim_byte)((in_len >> 16) & 0xff);
			case 2:
				*out_der++ = (slim_byte)((in_len >>	 8) & 0xff);
			case 1:
				*out_der++ = (slim_byte)((in_len	  ) & 0xff);
			}
		}
	}

	return 1 + octs;
}


/* BOOLEAN
static slim_int
TDER_EncodeBoolean(slim_bool in_bool, slim_byte *out_der)
{
	if (out_der) {
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_BOOLEAN;
		*out_der++ = 0x01;
		*out_der++ = (slim_byte)(in_bool == slim_false ? 0x00 : 0xff);
	}
	return 3;
}
*/


/* INTEGER
	Caution!! This function DOES NOT copy the INTEGER's contents.
*/
slim_int
TDER_EncodeInt(slim_bool in_sign, slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int len_octs, content_len;

	if (( in_sign && (in_data[0] & 0x80) != 0) ||
		(!in_sign && (in_data[0] & 0x80) == 0)	  )
		content_len = in_len + 1;
	else
		content_len = in_len;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_INTEGER;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;
		if (content_len == in_len)
			slim_memcpy(out_der, in_data, in_len);
		else {
			*out_der++ = (slim_byte)(in_sign ? 0x00 : 0xff);
			slim_memcpy(out_der, in_data, in_len);
		}
	}

	return 1 + len_octs + content_len;
}


/* BIT STRING
	We assume that 1-byte has 8 bits.
	CAUTION!! This function DOES NOT copy BIT STRING's contents
*/
slim_int
TDER_EncodeBitStr(slim_byte *in_data, slim_int in_bits, slim_byte *out_der)
{
	slim_int len;
	slim_int len_octs;

	len = (in_bits + 8) / 8;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_BITSTR;

	len_octs = TDER_EncodeLenOcts(len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;
		*out_der++ = (slim_byte)((in_bits % 8) == 0 ? 0 : 8 - (in_bits % 8));
		slim_memcpy(out_der, in_data, len-1);
	}

	return 1 + len_octs + len;
}


/* OCTET STRING */
static slim_int
TDER_EncodeOctStr(slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int len_octs;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_OCTSTR;

	len_octs = TDER_EncodeLenOcts(in_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		slim_memcpy(out_der + len_octs, in_data, in_len);

	return 1 + len_octs + in_len;
}


#if 0
/* OBJECT IDENTIFIER */
static slim_int
TDER_EncodeOID(slim_int in_oid, slim_byte *out_der)
{
	return 0;
}
#endif


/* UTC TIME
	in_time is GMT, not local.

static slim_int
TDER_EncodeUTC(slim_time *in_time, slim_byte *out_der)
{
	if (out_der) {
		slim_date date;
		slim_time_utcdate(in_time, &date);

		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_UTCTIME;
		*out_der++ = (slim_byte)13;
		SLIM_ASSERT(date.year > 1970);	SLIM_ASSERT(date.year < 2070);
		date.year = (date.year > 2000 ? date.year - 2000 : date.year - 1900);
		date.mon++;
		*out_der++ = (slim_byte)((date.year / 10) + '0');
		*out_der++ = (slim_byte)((date.year % 10) + '0');
		*out_der++ = (slim_byte)((date.mon	/ 10) + '0');
		*out_der++ = (slim_byte)((date.mon	% 10) + '0');
		*out_der++ = (slim_byte)((date.hour / 10) + '0');
		*out_der++ = (slim_byte)((date.hour % 10) + '0');
		*out_der++ = (slim_byte)((date.min	/ 10) + '0');
		*out_der++ = (slim_byte)((date.min	% 10) + '0');
		*out_der++ = (slim_byte)((date.sec	/ 10) + '0');
		*out_der++ = (slim_byte)((date.sec	% 10) + '0');
		*out_der++ = (slim_byte)((date.msec	 / 10) + '0');
		*out_der++ = (slim_byte)((date.msec	 % 10) + '0');
		*out_der++ = 'Z';
	}

	return 15;
}
*/


/* IA5 STRING */
static slim_int
TDER_EncodeIA5Str(slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int len_octs;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_IA5STR;

	len_octs = TDER_EncodeLenOcts(in_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		slim_memcpy(out_der + len_octs, in_data, in_len);

	return 1 + len_octs + in_len;
}


/* T.61 STRING
static slim_int
TDER_EncodeT61Str(slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int len_octs;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_T61STR;

	len_octs = TDER_EncodeLenOcts(in_len, out_der);
	if (len_octs < 0)
		return -1;

	if (out_der)
		slim_memcpy(out_der + len_octs, in_data, in_len);

	return 1 + len_octs + in_len;
}
*/


/* PRINTABLE STRING
	This function judges whether charactor is printable.

		Printable Charactors
			A, B, C, ..., Z
			a, b, c, ..., z
			0, 1, 2, ..., 9
			(space) ' ( ) + , - . / : = ?

	The Charactor '&' is NOT printable. 
	But we should support this charactor as "printable charactor".
*/
static slim_int
TDER_EncodePrintableStr(slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int i, len_octs;

	for (i = 0; i < in_len; ++i) {
		if (TBER_IsCharPrintable(in_data[i]) != slim_true) {
			/* This string in NOT printable. */
			return SLIM_BER_E_ENCODE;
		}
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_PRNTSTR;

	len_octs = TDER_EncodeLenOcts(in_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		slim_memcpy(out_der + len_octs, in_data, in_len);

	return 1 + len_octs + in_len;
}


/*=================================
	Constructed Type DER-Decoder
 =================================*/
#define TBER_CheckLen(len, valid_len) \
{ \
	if ((len) != (valid_len)) \
		return SLIM_BER_E_DECODE; \
}

#define TBER_CheckIntSign(sign, valid_sign) \
{ \
	if ((sign) != (valid_sign)) \
		return SLIM_BER_E_DECODE; \
}


/*================================
	Structured Type BER-Decoder
 ================================*/

/*
	RSAPublicKey ::= SEQUENCE {
		modulus			INTEGER,	-- n
		publicExponent	INTEGER		-- e
	}
*/
slim_int
TBER_DecodeRSAInt(slim_byte *in_ber, slim_int in_len, TRSAInt *out_rsa_int)
{
	slim_int len;
	slim_bool sign;

	len = TBER_DecodeInt(in_ber, in_len, &out_rsa_int->fPtr, &out_rsa_int->fLen, &sign);
	if (len < 0)
		return len;

	TBER_CheckIntSign(sign, slim_true);

	while (*out_rsa_int->fPtr == 0x00) {
		out_rsa_int->fPtr++;
		out_rsa_int->fLen--;
	}
	if (out_rsa_int->fLen <= 0)
		return SLIM_BER_E_DECODE;

	return len;
}


slim_int
TBER_DecodeRSAPublicKey(slim_byte *in_ber, slim_int in_len, TRSAPublicKey *out_public)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	if ((len = TBER_DecodeRSAInt(in_ber, length, &out_public->fModulus)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);
	if ((len = TBER_DecodeRSAInt(in_ber, length, &out_public->fExponent)) < 0)
		return len;
	TBER_CheckLen(len, length);

	return total_len;
}


/* AttributeType ::= OBJECT IDENTIFIER */
static slim_int
TBER_DecodeNameAttr(slim_byte *in_ber, slim_int in_len, TCertName *out_name)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_OID, header_len, len);

	out_name->fAttrPtr = in_ber;
	out_name->fAttrLen = len;

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_CN))		
		out_name->fAttr = SLIM_BER_OID_DN_COMMON_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_C))
		out_name->fAttr = SLIM_BER_OID_DN_COUNTRY_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_L))
		out_name->fAttr = SLIM_BER_OID_DN_LOCALITY_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_S))
		out_name->fAttr = SLIM_BER_OID_DN_STATE_OR_PROVINCE_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ST))
		out_name->fAttr = SLIM_BER_OID_DN_STREET_ADDRESS;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_O))
		out_name->fAttr = SLIM_BER_OID_DN_ORGANIZATION_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_OU))
		out_name->fAttr = SLIM_BER_OID_DN_ORGANIZATION_UNIT_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_EMAIL))
		out_name->fAttr = SLIM_BER_OID_DN_EMAIL_ADDRESS;
	else {
		out_name->fAttr = SLIM_BER_OID_DN_UNKNOWN;
	}

	return (header_len + len);
}


static slim_int
TBER_DecodeNameValue(slim_byte *in_ber, slim_int in_len, TCertName *out_name)
{
	switch (*in_ber & SLIM_BER_TAG_TYPE_MASK) {
	case SLIM_BER_TAG_TYPE_PRNTSTR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_PRNTSTR;
		return TBER_DecodePrintableStr(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	case SLIM_BER_TAG_TYPE_IA5STR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_IA5STR;
		return TBER_DecodeIA5Str(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	case SLIM_BER_TAG_TYPE_T61STR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_T61STR;
		return TBER_DecodeT61Str(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	case SLIM_BER_TAG_TYPE_BMPSTR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_BMPSTR;
		return TBER_DecodeBMPStr(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	case SLIM_BER_TAG_TYPE_UTF8STR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_UTF8STR;
		return TBER_DecodeUTF8Str(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	case SLIM_BER_TAG_TYPE_UNIVSTR:
		out_name->fStrType = SLIM_BER_TAG_TYPE_UNIVSTR;
		return TBER_DecodeUnivStr(in_ber, in_len, &out_name->fStr, &out_name->fStrLen);
	default:
		return SLIM_BER_E_NOT_IMPLEMENTED;
	}
}	


/*
	AttributeTypeAndValue ::= SEQUENCE {
		type	AttributeType,
		valuse	AttributeValue
	}
*/
slim_int
TBER_DecodeNameAttrVal(slim_byte *in_ber, slim_int in_len, TCertName *out_name)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/*== Decode Attribute ==*/
	/* AttributeType(X.501)->keyword(RFC1779) */
	if ((len = TBER_DecodeNameAttr(in_ber, length, out_name)) < 0)
		return len;

	TBER_GotoNext(in_ber, length, len);

	/*== Decode Value ==*/
	/* AttributeValue(X.509)->string(RFC1779) */
	if ((len = TBER_DecodeNameValue(in_ber, length, out_name)) < 0)
		return len;

	TBER_CheckLen(length, len);
	return total_len;
}


/* RelativeDistinguishedName ::= SET OF AttributeTypeAndValue */
static slim_int
TBER_DecodeRDN(slim_byte *in_ber, slim_int in_len, TCertName *out_name)
{
	slim_int header_len, length, len, total;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SET, header_len, length);
	total = header_len + length;

	while (length > 0) {
		len = TBER_DecodeNameAttrVal(in_ber, length, out_name);
		if (len < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
	}

	return total;
}


/*
	version [0] EXPLICIT Version DEFAULT v1
	Version ::= INTEGER {v1(0), v2(1), v3(2)}
*/
static slim_int
TBER_DecodeVersion(slim_byte *in_ber, slim_int in_len, slim_int *out_version)
{
	slim_int tag, vlen;
	slim_int len_octs, length, len;
	slim_byte *version;

	tag = *in_ber;
	if ((tag & SLIM_BER_TAG_CLASS_MASK) == SLIM_BER_TAG_CLASS_CTXSP && 
		(tag & SLIM_BER_TAG_TYPE_MASK) == (SLIM_BER_TAG_CONSTRUCTED | 0x00)) {
		slim_bool sign;

		TBER_GotoNext(in_ber, in_len, 1);
		TBER_GetLen(in_ber, in_len, len_octs, length);
		if ((len = TBER_DecodeInt(in_ber, length, &version, &vlen, &sign)) < 0)
			return len;
		TBER_CheckLen(len, length);
		TBER_CheckIntSign(sign, slim_true);
		*out_version = *version + 1;
		return (1 + len_octs + length);
	} else {
		*out_version = 1;
		return 0;
	}
}


/* CertificateSerialNumber ::= INTEGER */
static slim_int
TBER_DecodeSerNo(slim_byte *in_ber, slim_int in_len, TCertSerNo *out_ser_no)
{
	slim_bool sign;
	slim_int len;
	
	len = TBER_DecodeInt(in_ber, in_len, &out_ser_no->fData, &out_ser_no->fLen, &sign);
	/* allow negative serial number */
	return len;
}


/*
	AlgorithmIdentifier ::= SEQUENCE {
		algorithm	OBJECT IDENTIFIER,
		parameters	ANY DEFINED BY algorithm OPTIONAL
	}
*/
static slim_int
TBER_DecodeSignAlgo(slim_byte *in_ber, slim_int in_len, slim_int *out_algo)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, len);

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoMD2RSA))
		*out_algo = SLIM_BER_OID_ALGO_MD2_WITH_RSA;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoMD5RSA))
		*out_algo = SLIM_BER_OID_ALGO_MD5_WITH_RSA;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoSHA1RSA))
		*out_algo = SLIM_BER_OID_ALGO_SHA1_WITH_RSA;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoSHA256RSA))
		*out_algo = SLIM_BER_OID_ALGO_SHA256_WITH_RSA;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoSHA1RSASign))
		*out_algo = SLIM_BER_OID_ALGO_SHA1_WITH_RSA_SIGN;
	else {
		/* unknown */
		*out_algo = SLIM_BER_OID_ALGO_UNKNOWN;
	}

	/* we do not decode parametes field */
	return (header_len + len);
}


/* DistinguishedNanme 
	Name ::= CHOICE {RDNSequence}
	RDNSequence ::= SEQUENCE OF RelativeDistinguishedName
*/
static slim_int
TBER_DecodeDN(slim_byte *in_ber, slim_int in_len, TCertDN *out_name)
{
	slim_int header_len, length, len, total_len;
	TCertName name;
	
	out_name->fData = in_ber;
	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	out_name->fLen = total_len = header_len + length;

	/* only check, not store */
	while (length > 0) {
		len = TBER_DecodeRDN(in_ber, length, &name);
		if (len < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
	}

	return (length == 0 ? total_len : SLIM_BER_E_DECODE);
}


/*
	Validity ::= SEQUENCE {
		notBefore	Time,
		notAfter	Time
	}

	Time ::= CHOICE {
		utcTime		UTCTime,
		generalTime	GeneralizedTime
	}
*/
static slim_int
TBER_DecodeValidity(slim_byte *in_ber, slim_int in_len, slim_time *out_start, slim_time *out_end)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* Start */
	if ((len = TBER_DecodeUTC(in_ber, length, out_start)) < 0)
		return SLIM_BER_E_DECODE;
	TBER_GotoNext(in_ber, length, len);

	/* End */
	if ((len = TBER_DecodeUTC(in_ber, length, out_end)) < 0)
		return SLIM_BER_E_DECODE;

	return (length == len ? total_len : SLIM_BER_E_DECODE);
}


/*
	AlgorithmIdentifier ::= SEQUENCE {
		algorithm	OBJECT IDENTIFIER,
		parameters	ANY DEFINED BY algorithm OPTIONAL
	}
*/
static slim_int
TBER_DecodePublicKeyAlgo(slim_byte *in_ber, slim_int in_len, slim_int *out_algo)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, len);

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoRSA))
		*out_algo = SLIM_BER_OID_ALGO_RSA;
	else {
		/* unknown */
		*out_algo = SLIM_BER_OID_ALGO_UNKNOWN;
	}

	/* we do not decode parametes field */
	return (header_len + len);
}

/*
	SubjectPublicKeyInfo ::= SEQUENCE {
		algorithm			AlgorithmIdentifier,
		subjectPublicKey	BIT STRING
	}
*/
static slim_int
TBER_DecodePublicKeyInfo(slim_byte *in_ber, slim_int in_len, TRSAPublicKey *out_pub_key)
{
	slim_byte *pblc_key;
	slim_int sign_algo, pblc_bits;
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* Sign Algorithm */
	if ((len = TBER_DecodePublicKeyAlgo(in_ber, length, &sign_algo)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Public Key */
	if ((len = TBER_DecodeBitStr(in_ber, length, &pblc_key, &pblc_bits)) < 0)
		return len;
	TBER_CheckLen(len, length);

	switch (sign_algo) {
	case SLIM_BER_OID_ALGO_RSA:
		len = TBER_DecodeRSAPublicKey(pblc_key, length, out_pub_key);
		if (len < 0)
			return len;
		break;
	default:
		/* when unsupported signature algorithm is used, decoding process is continued. 
			SLIM_CERT_E_SIGN_ALGO is returned from TCert_Verify() */
		SLIM_ASSERT_MSG(slim_false, "unsupported signature algorithm");
		break;
	}

	return total_len;
}


/*=================
	V3 Extension
 =================*/

/*
	UniqueIdentifier ::= BIT STRING
	This field only exits in v2 or v3 certificate.
*/
static slim_int
TBER_DecodeUID(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int  len_octs, len;

	/* BIT STRING must be encoded with primitive in DER. */
	SLIM_ASSERT((*in_ber & SLIM_BER_TAG_CONSTRUCTED) == 0);

	TBER_GotoNext(in_ber, in_len, 1);
	TBER_GetLen(in_ber, in_len, len_octs, len);

	/* return total length, only */
	return (1 + len_octs + len);
}


/*-------------------------
	Certificate Policies
 -------------------------*/
/*
	PolicyQualifierId ::= OBJECT IDENTIFIER ( id-qt-cps | id-qt-unotice )

	id-qt			OBJECT IDENTIFIER ::= {id-pkix 2}
	id-qt-cps		OBJECT IDENTIFIER ::= {id-qt 1}
	id-qt-unotice	OBJECT IDENTIFIER ::= {id-qt 2}
*/
static slim_int
TBER_DecodePolicyQID(slim_byte *in_ber, slim_int in_len, slim_int *out_qid)
{
	slim_int header_len, len;
	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_OID, header_len, len);

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_QTCPS))
		*out_qid = SLIM_BER_QID_CPS;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_QTUNotice))
		*out_qid = SLIM_BER_QID_UNOTICE;
	else {
		*out_qid = SLIM_BER_QID_UNKNOWN;
	}

	return (header_len + len);
}


/*
	DisplayText ::= CHOICE {
		visibleString	VisibleString	(SIZE (1..200)),
		bmpString		BMPString		(SIZE (1..200)),
		utf8String		UTF8String		(SIZE (1..200))
	}
*/
static slim_int
TBER_DecodeDisplayText(slim_byte *in_ber, slim_int in_len, slim_byte **out_data, slim_int *out_len)
{
	slim_int tag, tag_len, len_octs, len;

	tag_len = TBER_DecodeTag(in_ber, in_len, &tag);
	if (tag_len < 0)
		return SLIM_BER_E_DECODE;

	in_ber += tag_len;
	in_len -= tag_len;

	switch (tag) {
	case SLIM_BER_TAG_TYPE_IA5STR:
	case SLIM_BER_TAG_TYPE_VSBLSTR:
		TBER_GetLen(in_ber, in_len, len_octs, len);
		*out_data = in_ber;
		*out_len = len;
		return (tag_len + len_octs + len);
	default:
		/* not implemented
			SLIM_BER_TAG_TYPE_BMPSTR, SLIM_BER_TAG_TYPE_UTF8STR */
		*out_len = 0;
		return SLIM_BER_E_DECODE;
	}
}


static slim_int
TBER_DecodeNoticeNumbers(slim_byte *in_ber, slim_int in_len)
{
	slim_int header_len, length, len, total_len;
	slim_byte *integer;
	slim_int int_len;

	slim_bool sign;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	while (length > 0) {
		if ((len = TBER_DecodeInt(in_ber, length, &integer, &int_len, &sign)) < 0)
			return len;
		TBER_CheckIntSign(sign, slim_true);
		TBER_GotoNext(in_ber, length, len);
	}
	return (length == 0 ? total_len : SLIM_BER_E_DECODE);
}


/*
	NoticeReference ::= SEQUENCE {
		organization	DisplayText,
		noticeNumbers	SEQUENCE OF INTEGER
	}
*/
static slim_int
TBER_DecodeNoticeRef(slim_byte *in_ber, slim_int in_len, TCertPolicyQualifier *out_qualifier)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* organization */
	len = TBER_DecodeDisplayText(in_ber, length, &out_qualifier->u.UNotice.fOrg, &out_qualifier->u.UNotice.fOrgLen);
	if (len < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* noticeNumbers */
	if ((len = TBER_DecodeNoticeNumbers(in_ber, length)) < 0)
		return len;
	return (length == len ? total_len : SLIM_BER_E_DECODE);
}


/*
	UserNotice ::= SEQUENCE {
		noticeRef		NoticeReference OPTIONAL,
		explicitText	DisplayText OPTIONAL
	}
*/
static slim_int
TBER_DecodeUNotice(slim_byte *in_ber, slim_int in_len, TCertPolicyQualifier *out_qualifier)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	if (length == 0)
		return SLIM_BER_E_OK;
	if ((*in_ber & SLIM_BER_TAG_TYPE_MASK) == SLIM_BER_TAG_TYPE_SEQUENCE) {
		/* noticeRef */
		if ((len = TBER_DecodeNoticeRef(in_ber, length, out_qualifier)) < 0)
			return len;
		if (length == len)
			return total_len;
		TBER_GotoNext(in_ber, length, len);
	}

	/* explicitText */
	len = TBER_DecodeDisplayText(in_ber, length, &out_qualifier->u.UNotice.fText, &out_qualifier->u.UNotice.fTextLen);
	if (len < 0)
		return len;
	return (length == len ? total_len : SLIM_BER_E_DECODE);
}


/*
	PolicyQualifierInfo :: = SEQUENCE {
		policyQualifierId	PolicyQualifierId,
		qualifier			ANY DEFINED BY policyQualifierId
	}
	-- policyQualifierIds for Internet policy qualifiers
*/
static slim_int
TBER_DecodePolicyQInfo(slim_byte *in_ber, slim_int in_len, TCertPolicyQualifier *out_qualifier)
{
	slim_int qid;
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* policyQualifierId */
	if ((len = TBER_DecodePolicyQID(in_ber, length, &qid)) < 0)
		return len;
	out_qualifier->fType = qid;
	TBER_GotoNext(in_ber, length, len);

	/* qualifier
		Qualifier ::= CHOICE {
			cPSuri		CPSuri,
			userNotice	UserNotice
		}
	*/
	switch (qid) {
	case SLIM_BER_QID_CPS:
		/* CPSuri ::= IA5String */
		len = TBER_DecodeIA5Str(in_ber, length, &out_qualifier->u.CPSURI.fURI, &out_qualifier->u.CPSURI.fLen);
		break;
	case SLIM_BER_QID_UNOTICE:
		if ((len = TBER_DecodeUNotice(in_ber, length, out_qualifier)) < 0)
			return len;
		break;
	default:
		break;
	}
	TBER_CheckLen(length, len);
	return total_len;
}


/* policyQualifiers	SEQUENCE SIZE (1..MAX) OF PolicyQualifierInfo OPTIONAL */
static slim_int
TBER_DecodePolicyQualifiers(slim_byte *in_ber, slim_int in_len, TCertPolicy *in_policy)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	while (length > 0 && in_policy->fQualifierNum < SLIM_CERT_POLICY_QUALIFIER_MAX) {
		len = TBER_DecodePolicyQInfo(in_ber, length, &in_policy->fQualifier[in_policy->fQualifierNum]);
		if (len < 0)
			return len;
		in_policy->fQualifierNum++;
		TBER_GotoNext(in_ber, length, len);
	}

	return total_len;
}


/*
	PoliciyInformation ::= SEQUENCE {
		policiyIdentifier	CertPolicyId,
		policyQualifiers	SEQUENCE SIZE (1..MAX) OF PolicyQualifierInfo OPTIONAL
	}

	CertPolicyId ::= OBJECT IDENTIFIER
*/
static slim_int
TBER_DecodePolicyInfo(slim_byte *in_ber, slim_int in_len, TCertPolicy *out_policy)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* policyIdentifier */
	TBER_CheckTag_GetLen(in_ber, length, SLIM_BER_TAG_TYPE_OID, header_len, len);
	out_policy->fID = in_ber;
	out_policy->fIDLen = len;

	if (length == len)
		return total_len;

	TBER_GotoNext(in_ber, length, len);

	/* policyQualifiers */
	len = TBER_DecodePolicyQualifiers(in_ber, length, out_policy);
	TBER_CheckLen(length, len);
	return total_len;
}


/* certificatePolicies ::= SEQUENCE SIZE (1..MAX) OF PoliciyInformation */
static slim_int
TBER_DecodeCertPolicies(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	while (length > 0 && out_cert->fPolicyNum < SLIM_CERT_POLICY_MAX) {
		len = TBER_DecodePolicyInfo(in_ber, length, &out_cert->fPolicy[out_cert->fPolicyNum]);
		if (len < 0)
			return len;
		out_cert->fPolicyNum++;
		TBER_GotoNext(in_ber, length, len);
	}

	return total_len;
}


/*--------------
	Key Usage
 --------------*/
/*
	KeyUsage ::= BIT STRING { 
		digitalSignature (0), 
		nonRepudiation (1), 
		keyEncipherment (2), 
		dataEncipherment (3), 
		keyAgreement (4), 
		keyCertSign (5), 
		cRLSign (6), 
		encipherOnly (7), 
		decipherOnly (8) } 
*/
static slim_int
TBER_DecodeKeyUsage(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int i, bits;
	slim_int len;
	slim_byte *bit_str;
	slim_word bit;
	slim_word usage;

	out_cert->fKeyUsage = 0;
	len = TBER_DecodeBitStr(in_ber, in_len, &bit_str, &bits);
	if (len < 0)
		return SLIM_BER_E_DECODE;
	if (bits > 9) {
		SLIM_TRACE();
		bits = 9;
	}

	if (bits <= 8)
		usage = *bit_str << 8;
	else
		usage = SLIM_PEEK_16_BE_UA(bit_str);
	bit = 0x8000;
	for (i = 0; i < bits; ++i) {
		if (usage & bit) {
			out_cert->fKeyUsage |= cSlim_BERKeyUsage[i];
		}
		bit >>= 1;
	}
	return SLIM_BER_E_OK;
}


/*-----------------------
	Extended Key Usage
 -----------------------*/
/*
	Decode Extended Key Usage
*/
static slim_int
TBER_DecodeExtKeyUsage(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int header_len, length, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);

	while (length > 0) {
		TBER_CheckTag_GetLen(in_ber, length, SLIM_BER_TAG_TYPE_OID, header_len, len);
		if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPServerAuth)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_SRVR_AUTH;
		}
		else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPClientAuth)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_CLNT_AUTH;
		}
		else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPCodeSigning)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_CODE_SIGNING;
		}
		else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPEmailProtection)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_EMAIL_PROTECTION;
		}
		else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPTimeStamping)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_TIME_STAMPING;
		}
		else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_KPOCSPSigning)) {
			out_cert->fExtKeyUsage |= SLIM_CERT_EKU_OCSP_SIGING;
		}
		else {
			/* unknown */
			;
		}
		TBER_GotoNext(in_ber, length, len);
	}
	return (length == 0 ? SLIM_BER_E_OK : SLIM_BER_E_DECODE);
}


/*----------------------
	Basic Constraints
 ----------------------*/
/*
	BasicConstraints ::= SEQUENCE { 
		cA BOOLEAN DEFAULT FALSE, 
		pathLenConstraint INTEGER (0..MAX) OPTIONAL
	} 
*/
static slim_int
TBER_DecodeBasicConstraints(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int int_len;
	slim_bool is_ca;
	slim_byte *int_data;
	slim_int header_len, length, len, total_len;

	SLIM_INT_UNINITIALIZE(len);

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	if (length == 0 || (len = TBER_DecodeBoolean(in_ber, length, &is_ca)) < 0)
		is_ca = slim_false;

	out_cert->fIsCA = (is_ca ? SLIM_CERT_BC_CA : SLIM_CERT_BC_NOT_CA);

	if (!is_ca) {
		out_cert->fPathDepth = -1;
	} else {
		slim_bool sign;

		if (length == len) {
			return total_len;
		}

		TBER_GotoNext(in_ber, length, len);

		if ((len = TBER_DecodeInt(in_ber, length, &int_data, &int_len, &sign)) < 0)
			return SLIM_BER_E_DECODE;
		TBER_CheckIntSign(sign, slim_true);

		if (int_len < 1 || int_len > 2) {
			out_cert->fPathDepth = -1;
		} else {	/* max 2^16-1 */
			out_cert->fPathDepth = 0;
			while (int_len--) {
				out_cert->fPathDepth <<= 8;
				out_cert->fPathDepth = *int_data++;
			}
		}
	}
	return total_len;
}


/*----------------------------
	CRL Distribution Points
 ----------------------------*/
/* GeneralNames ::= SEQUENCE SIZE (1..MAX) OF GeneralName
	not implemented, yet
*/
static slim_int
TBER_DecodeGNs(slim_byte *in_ber, slim_int in_len, slim_byte **out_ptr, slim_int *out_len)
{
	slim_int header_len, length, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	*out_ptr = in_ber;
	*out_len = length;

	return total_len;
}


/*
	DistributionPointName ::= CHOICE {
		fullName					[0]	GeneralNames,
		nameRelativeToCRLIssuer		[1]	RelativeDistinguichedName
	}
*/
static slim_int
TBER_DecodeDistPointName(slim_byte *in_ber, slim_int in_len, TCertCRLDistPoint *out_crl_dp)
{
	slim_int tag;
	slim_int header_len, length, len;

	TBER_GetTag_GetLen(in_ber, in_len, tag, header_len, length);

	if (!(tag & SLIM_BER_TAG_CONSTRUCTED) || 
		(tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
		return SLIM_BER_E_DECODE;

	switch (tag & SLIM_BER_TAG_ID_MASK) {
	case 0:
		out_crl_dp->fNameType = SLIM_CERT_CRLDP_NAME_TYPE_GN;
		if ((len = TBER_DecodeGN(in_ber, length, &out_crl_dp->fPointName.uGN)) < 0)	/* Ugh!: not GeneralNames */
			return len;
		TBER_CheckLen(length, len);
		break;
	case 1:
		out_crl_dp->fNameType = SLIM_CERT_CRLDP_NAME_TYPE_DN;
		if ((len = TBER_DecodeDN(in_ber, length, &out_crl_dp->fPointName.uDN)) < 0)
			return len;
		TBER_CheckLen(length, len);
		break;
	default:
		return SLIM_BER_E_DECODE;
	}
	return (header_len + length);
}


/*
	ReasonFlags ::= BIT STRING {
		unused					(0),
		keyCompromise			(1),
		cACompromise			(2),
		affiliationChanged		(3),
		superseded				(4),
		cessationOfOperation	(5),
		certificateHold			(6)
	}
*/
static slim_int
TBER_DecodeReasonFlags(slim_byte *in_ber, slim_int in_len, slim_int *out_flags)
{
	slim_byte *bit_str;
	slim_int i, bit, flags, len, bits;

	if ((len = TBER_DecodeBitStr(in_ber, in_len, &bit_str, &bits)) < 0)
		return SLIM_BER_E_DECODE;

	bit = 1;
	for (i = 0, flags = 0; i < bits; ++i) {
		if ((*bit_str << i) & 0x80)
			flags |= bit;
		bit <<= 1;
	}
	*out_flags = flags;
	return len;
}


/*
	DistributionPoint ::= SEQUENCE {
		distributionPoint	[0]	DistributionPointName OPTIONAL,
		reasons				[1]	ReasonFlags OPTIONAL,
		cRLIssuer			[2]	GeneralNames OPTIONAL
	}
*/
static slim_int
TBER_DecodeDistPoint(slim_byte *in_ber, slim_int in_len, TCertCRLDistPoint *out_crl_dp)
{
	slim_int tag;
	slim_int header_len, len, len2, length, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	if (length == 0)
		return total_len;

	TBER_GetTag_GetLen(in_ber, length, tag, header_len, len);
	if ((tag & SLIM_BER_TAG_ID_MASK) == 0) {
		if (!(tag & SLIM_BER_TAG_CONSTRUCTED) || 
			(tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
			return SLIM_BER_E_DECODE;
		len2 = TBER_DecodeDistPointName(in_ber, len, out_crl_dp);
		if (len2 != len)
			return SLIM_BER_E_DECODE;
		TBER_GotoNext(in_ber, length, len);
		if (length == 0)
			goto end;
		TBER_GetTag_GetLen(in_ber, length, tag, header_len, len);
	}
	if ((tag & SLIM_BER_TAG_ID_MASK) == 1) {
		if (!(tag & SLIM_BER_TAG_CONSTRUCTED) || 
			(tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
			return SLIM_BER_E_DECODE;
		len2 = TBER_DecodeReasonFlags(in_ber, len, &out_crl_dp->fReasonFlags);
		if (len2 != len)
			return SLIM_BER_E_DECODE;
		TBER_GotoNext(in_ber, length, len);
		if (length == 0)
			goto end;
		TBER_GetTag_GetLen(in_ber, length, tag, header_len, len);
	}
	/* GeneralNames ? GeneralName ?
		if (id == 2) {
			TBER_DecodeGNs();
			if (len < 0) return len;
	}
	*/

end:
	return total_len;
}


/* cRLDistributionPoints ::= SEQUENCE SIZE (1..MAX) OF DistributionPoint */
static slim_int
TBER_DecodeCRLDistPoints(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	while (length > 0 && out_cert->fCRLDPNum < SLIM_CERT_CRLDP_MAX) {
		len = TBER_DecodeDistPoint(in_ber, length, &out_cert->fCRLDistPoint[out_cert->fCRLDPNum]);
		if (len < 0)
			return len;
		out_cert->fCRLDPNum++;
		TBER_GotoNext(in_ber, length, len);
	}

	return total_len;
}


/* SubjectAltName ::= GeneralNames */
static slim_int
TBER_DecodeSubjAltName(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	return TBER_DecodeGNs(in_ber, in_len, &out_cert->fSubjAltName.fPtr, &out_cert->fSubjAltName.fLen);
}

/*------------------------------
	Netscape Certificate Type
 ------------------------------*/
/*
	NetscapeCertType ::= BIT STRING {
		SSL Client certificate (0),
		SSL Server certificate (1),
		S/MIME certificate (2),
		Object-signing certificate (3),
		Reserved for future use (4),
		SSL CA certificate (5),
		S/MIME CA certificate (6),
		Object-signing CA certificate (7) }
 */
static slim_int
TBER_DecodeNetscapeCertType(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int i, bits;
	slim_int len;
	slim_byte *bit_str;
	slim_word bit_to_test, bit_to_set;
	slim_word cert_type;

	out_cert->fNetscapeCertType = 0;
	len = TBER_DecodeBitStr(in_ber, in_len, &bit_str, &bits);
	if (len < 0)
		return SLIM_BER_E_DECODE;
	if (bits > 8) {
		SLIM_TRACE();
		bits = 8;
	}

	cert_type = *bit_str;
	bit_to_test = 0x80;
	bit_to_set = 0x01;
	for (i = 0; i < bits; ++i) {
		if (cert_type & bit_to_test) {
			out_cert->fNetscapeCertType |= bit_to_set;
		}
		bit_to_test >>= 1;
		bit_to_set <<= 1;
	}
	return SLIM_BER_E_OK;
}

/*---------------
	Extensions
 ---------------*/
/*
	Extension ::= SEQUENCE {
		extnID		OBJECT IDENTIFIER,
		critical	BOOLEAN DEFAULT FALSE,
		extnValue	OCTET STRING
	}
*/
static slim_int
TBER_DecodeExtnID(slim_byte *in_ber, slim_int in_len, slim_int *out_id)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_OID, header_len, len);

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnKeyUsage))
		*out_id = SLIM_BER_EXTN_KEY_USAGE;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnCertPolicies))
		*out_id = SLIM_BER_EXTN_CERT_POLICIES;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnBasicConstraints))
		*out_id = SLIM_BER_EXTN_BASIC_CONSTRAINTS;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnExtKeyUsage))
		*out_id = SLIM_BER_EXTN_EXT_KEY_USAGE;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnCRLDistPoints))
		*out_id = SLIM_BER_EXTN_CRL_DIST_POINTS;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnSubjAltName))
		*out_id = SLIM_BER_EXTN_SUBJ_ALT_NAME;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROID_ExtnNetscapeCertType))
		*out_id = SLIM_BER_EXTN_NETSCAPE_CERT_TYPE;
	else {
		*out_id = SLIM_BER_EXTN_UNKNOWN;
	}

	return header_len + len;
}

static slim_int
TBER_DecodeCritical(slim_byte *in_ber, slim_int in_len, slim_bool *out_critical)
{
	slim_int len;

	len = TBER_DecodeBoolean(in_ber, in_len, out_critical);
	if (len < 0) {
		*out_critical = slim_false;	/* DEFAULT FALSE */
		return 0;
	}

	return len;
}

static slim_int
TBER_DecodeExtension(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int extn_id;
	slim_bool critical;
	slim_byte *oct_str;
	slim_int octs;

	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* extnID */
	if ((len = TBER_DecodeExtnID(in_ber, length, &extn_id)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* critical */
	len = TBER_DecodeCritical(in_ber, length, &critical);
	TBER_GotoNext(in_ber, length, len);

	/* extnValue */
	if ((len = TBER_DecodeOctStr(in_ber, length, &oct_str, &octs)) < 0)
		return len;
	TBER_CheckLen(length, len);

	switch (extn_id) {
	case SLIM_BER_EXTN_KEY_USAGE:
		len = TBER_DecodeKeyUsage(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_CERT_POLICIES:
		len = TBER_DecodeCertPolicies(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_BASIC_CONSTRAINTS:
		len = TBER_DecodeBasicConstraints(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_EXT_KEY_USAGE:
		len = TBER_DecodeExtKeyUsage(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_CRL_DIST_POINTS:
		len = TBER_DecodeCRLDistPoints(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_SUBJ_ALT_NAME:
		len = TBER_DecodeSubjAltName(oct_str, length, out_cert);
		break;
	case SLIM_BER_EXTN_NETSCAPE_CERT_TYPE:
		len = TBER_DecodeNetscapeCertType(oct_str, length, out_cert);
		break;
	default:	/* SLIM_BER_EXTN_UNKNOWN */
		if (critical)
			out_cert->fFlag |= SLIM_CERT_FLAG_UNSUPPORTED_CRITICAL_EXTENSIONS;
		break;
	}
	return total_len;
}


/*
	Extensions ::= SEQUENCE SIZE (1..MAX) OF  Extension
*/
static slim_int
TBER_DecodeExtensions(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int tag, header_len, length, len, total_len;

	TBER_GetTag_GetLen(in_ber, in_len, tag, header_len, length);
	total_len = header_len + length;

	out_cert->fExtensionsPtr = in_ber;
	out_cert->fExtensionsLen = length;

	TBER_CheckTag_GetLen(in_ber, length, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, len);
	TBER_CheckLen(length, len);

	while (length > 0) {
		if ((len = TBER_DecodeExtension(in_ber, length, out_cert)) < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
	}
	return (length == 0 ? total_len : SLIM_BER_E_DECODE);
}


/*
	TBSCertificate ::= SEQUENCE {
		version					[0]	EXPLICIT Version DEFAULT v1,
		serialNumber				CertificateSerialNumber,
		signature					AlgorithmIdentifier,
		issuer						Name,
		validity					Validity,
		subject						Name,
		subjectPublicKeyInfo		SubjectPublicKeyInfo,
		issuerUniqueID			[1]	IMPLICIT UniqueIdentifier OPTIONAL,
									-- If present, version shall be v2 or v3
		subjectUniqueID			[2]	IMPLICIT UniqueIdentifier OPTIONAL,
									-- If present, version shall be v2 or v3
		extensions				[3]	EXPLICIT Extensions OPTIONAL
									-- If present, version shall be v3
	}
*/
static slim_int
TBER_DecodeTBSCert(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len =	header_len + length;

	/* version [0] EXPLICIT Version DEFAULT v1 */
	if((len = TBER_DecodeVersion(in_ber, length, &out_cert->fVersion)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Serial number */
	if ((len = TBER_DecodeSerNo(in_ber, length, &out_cert->fSerNo)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Sign algorithm */
	if ((len = TBER_DecodeSignAlgo(in_ber, length, &out_cert->fSignAlgo)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Issuer DN */
	if ((len = TBER_DecodeDN(in_ber, length, &out_cert->fIssuer)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Varidity */
	if ((len = TBER_DecodeValidity(in_ber, length, &out_cert->fValidityStart, &out_cert->fValidityEnd)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Subject DN */
	if ((len = TBER_DecodeDN(in_ber, length, &out_cert->fSubject)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	/* Public key information */
	if ((len = TBER_DecodePublicKeyInfo(in_ber, length, &out_cert->fPublicKey)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);

	if (length == 0)
		goto end;

	SLIM_ASSERT(out_cert->fVersion == 2 || out_cert->fVersion == 3);

	if ((*in_ber & SLIM_BER_TAG_CLASS_MASK) == SLIM_BER_TAG_CLASS_CTXSP &&
		(*in_ber & SLIM_BER_TAG_TYPE_MASK) == 0x01) {
		/* 
			issuerUniqueIdentifier [1] IMPLICIT UniqueIdentifier OPTIONAL
			UniqueIdentifier ::= BIT STRING
		*/
		if (out_cert->fVersion != 2 && out_cert->fVersion != 3)
			return SLIM_BER_E_DECODE;
		if ((len = TBER_DecodeUID(in_ber, length, out_cert)) < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
		if (length == 0)
			goto end;
	}

	if ((*in_ber & SLIM_BER_TAG_CLASS_MASK) == SLIM_BER_TAG_CLASS_CTXSP &&
		(*in_ber & SLIM_BER_TAG_TYPE_MASK) == 0x02) {
		/*
			subjectUniqueIdentifier [2] IMPLICIT UniqueIdentifier OPTIONAL
			UniqueIdentifier ::= BIT STRING
		*/
		if (out_cert->fVersion != 2 && out_cert->fVersion != 3)
			return SLIM_BER_E_DECODE;
		if ((len = TBER_DecodeUID(in_ber, length, out_cert)) < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
		if (length == 0)
			goto end;
	}

	SLIM_ASSERT(out_cert->fVersion == 3);

	if ((*in_ber & SLIM_BER_TAG_CLASS_MASK) == SLIM_BER_TAG_CLASS_CTXSP &&
		(*in_ber & SLIM_BER_TAG_TYPE_MASK) == (0x03 | SLIM_BER_TAG_CONSTRUCTED)) {
		/* 
			extensions [3] EXPLICIT Extensions OPTIONAL
			Extensions ::= SEQUENCE SIZE (1..MAX) OF  Extension
		*/
		/* DecodeExtensions never fail to return total length of Extenstions field */
		if (out_cert->fVersion != 3)
			return SLIM_BER_E_DECODE;
		if ((len = TBER_DecodeExtensions(in_ber, length, out_cert)) < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
	}

end:
	return (length == 0 ? total_len : SLIM_BER_E_DECODE);
}




/*--------------------------------
	Definition of API Functions
 --------------------------------*/
/*
	Get BER-encoded content-length -- BER -> X.209@ITU-T, Layman.ps@RSA.Lab
*/
#define SLIM_BER_LEN_SHIFT						8
#define SLIM_BER_IS_INDEFINITE_LENGTH(octet)	((octet) == 0x80)
#define SLIM_BER_IS_LONG_FORM(octet)			((octet) & 0x80)
#define SLIM_BER_LEN_OCTETS(octet)				((octet) & 0x7f)

slim_int
TBER_DecodeLength(slim_byte *in_octet, slim_int in_len, slim_int *out_len)
{
	slim_int len;
	slim_int len_octets;
	slim_int count_octet;

	SLIM_ENTER(slim_asn1_decode_length);

	SLIM_ASSERT(in_octet != slim_nil);

	if (out_len != slim_nil)
		*out_len = 0;

	if (in_len < 1)
		return SLIM_BER_E_DECODE;

	if (SLIM_BER_IS_INDEFINITE_LENGTH(in_octet[0])) {
		/* not supported... */
		return SLIM_BER_E_DECODE;
	} else if (SLIM_BER_IS_LONG_FORM(in_octet[0])) {
		/* it's long form */
		count_octet = SLIM_BER_LEN_OCTETS(in_octet[0]);
		len_octets = count_octet + 1;
		++in_octet;

		SLIM_ASSERT(count_octet > 0);

		if (len_octets > in_len)
			return SLIM_BER_E_DECODE;

		if (count_octet > sizeof(slim_int))
			return SLIM_BER_E_DECODE;

		/* read length-octets */
		len = *in_octet++;
		while (--count_octet > 0)
			len = (len << SLIM_BER_LEN_SHIFT) + *in_octet++;

		if (len < 0)
			return SLIM_BER_E_DECODE;
	} else {
		/* it's short form */
		len = in_octet[0];
		len_octets = 1;
	}

	if (out_len != slim_nil)
		*out_len = len;

	if (len_octets + len > in_len)
		return SLIM_BER_E_DECODE;

	return len_octets;
}


/*
	Decode RSA Private Key -- PKCS#1
*/
slim_int
TBER_DecodeRSAPrivateKey(slim_byte *in_ber, slim_int in_len, TRSAPrivateKey *out_private)
{
	slim_int i;
	slim_int vlen;
	slim_byte *base_ptr;
	slim_int base_len;
	slim_byte *version;
	slim_int header_len, length, len;
	TRSAInt *rsa_int;

	slim_bool sign;

	base_ptr = in_ber;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	base_len = header_len + length;

	/* Version */
	if ((len = TBER_DecodeInt(in_ber, length, &version, &vlen, &sign)) < 0)
		return len;
	TBER_CheckIntSign(sign, slim_true);
	TBER_GotoNext(in_ber, length, len);

	/* RSA Integer */
	rsa_int = &out_private->fModulus;
	for (i = 0; i < 8; ++i) {
		if ((len = TBER_DecodeRSAInt(in_ber, length, rsa_int)) < 0)
			return len;
		TBER_GotoNext(in_ber, length, len);
		++rsa_int;
	}

	if (length == 0) {
		out_private->fBase.fFlag |= SLIM_CRYPT_RSAKEY_FLAG_DER;
		out_private->fBase.fPtr = base_ptr;
		out_private->fBase.fLen = base_len;
		return SLIM_BER_E_OK;
	}
	else
		return SLIM_BER_E_DECODE;
}


/*
	Certificate ::= SEQUENCE {
		tbsCertificate		TBSCertificate,
		signatureAlgorithm	AlgorithmIdentifier,
		signatureValue		BIT STRING
	}

	This decoder can decode v1, v2 and v3 X.509 format certificate.
	This decoder stop to decode and return an error value when failing to decode.
*/
slim_int
TBER_DecodeCert(slim_byte *in_ber, slim_int in_len, TCert *out_cert)
{
	slim_int sign_algo, sign_bits;
	slim_int header_len, length, len;

	out_cert->fPtr = in_ber;
	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	out_cert->fLen = header_len + length;

	/* tbsCertificate
		This field contains information associated with the subject of the certificate 
		and the CA who is issued it.
	*/
	if ((len = TBER_DecodeTBSCert(in_ber, length, out_cert)) < 0)
		return len;
	out_cert->fInfo = in_ber;
	out_cert->fInfoLen = len;
	TBER_GotoNext(in_ber, length, len);

	/* signatureAlgorithm
		This field MUST contain the same algorithm identifier 
		as the signature field in the sequence tbsCertificate.
	*/
	if ((len = TBER_DecodeSignAlgo(in_ber, length, &sign_algo)) < 0)
		return len;
	if (sign_algo != out_cert->fSignAlgo)
		return SLIM_BER_E_DECODE;
	TBER_GotoNext(in_ber, length, len);

	/* signatureValue
		This field contains a digital signature computed upon the ASN.1 DER encoded tbsCertificate.
	*/
	if ((len = TBER_DecodeBitStr(in_ber, length, &out_cert->fSign, &sign_bits)) < 0)
		return len;
	out_cert->fSignLen = sign_bits / 8;

	return (len == length ? SLIM_BER_E_OK : SLIM_BER_E_DECODE);
}


/*
	RevokedCertificate ::= SEQUENCE {
		userCertificate		CertificateSerialNumber,
		revocationDate		Time,
		crlEntryExtensions	Extensions OPTIONAL -- if present, shall be v2
	}
*/
slim_int
TBER_DecodeRevokedCert(slim_byte *in_der, slim_int in_len, TCRL *in_crl, TCertSerNo *out_ser_no, slim_time *out_time)
{
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_der, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* userCertificate */
	if ((len = TBER_DecodeSerNo(in_der, length, out_ser_no)) < 0)
		return len;

	TBER_GotoNext(in_der, length, len);

	/* revocationDate */
	if ((len = TBER_DecodeUTC(in_der, length, out_time)) < 0)
		return len;

	/* We ignore extensions */
	return total_len;
}


/*
	RevokedCertificates ::= SEQUENCE OF RevokedCertificate
*/
static slim_int
TBER_DecodeRevokedCerts(slim_byte *in_der, slim_int in_len, TCRL *out_crl)
{
	slim_time time;
	TCertSerNo ser_no;
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_der, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	out_crl->fRevokedList = in_der;
	out_crl->fRevokedListLen = length;

	while (length > 0) {
		if ((len = TBER_DecodeRevokedCert(in_der, length, out_crl, &ser_no, &time)) < 0)
			return len;
		TBER_GotoNext(in_der, length, len);
	}
	return (length != 0 ? SLIM_BER_E_DECODE : total_len);
}


/*
	TBSCertList ::= SEQUENCE {
		version					Version OPTIONAL, -- if present, shall be v2
		signature				AlgorithmIdentifier,
		thisUpdate				Time,
		nextUpdate				Time OPTIONAL,
		revokedCertificates		RevokedCertificates OPTIONAL,
		crlExtensions			[0] EXPLICIT Extensions OPTIONAL -- if present, shall be v2
	}
*/
static slim_int
TBER_DecodeTBSCertList(slim_byte *in_der, slim_int in_len, TCRL *out_crl)
{
	slim_byte *version_ptr;
	slim_int version_len;
	slim_bool version_sign;
	slim_int header_len, length, len, total_len;

	TBER_CheckTag_GetLen(in_der, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	/* version */
	len = TBER_DecodeInt(in_der, length, &version_ptr, &version_len, &version_sign);
	if (len < 0)
		out_crl->fVersion = 1;
	else if (version_len == 1 && version_sign && *version_ptr == 1) {
		out_crl->fVersion = 2;
		TBER_GotoNext(in_der, length, len);
	}
	else
		return len;

	/* signature */
	if ((len = TBER_DecodeSignAlgo(in_der, length, &out_crl->fSignAlgo)) < 0)
		return len;
	TBER_GotoNext(in_der, length, len);

	/* issuer */
	if ((len = TBER_DecodeDN(in_der, length, &out_crl->fIssuer)) < 0)
		return len;
	TBER_GotoNext(in_der, length, len);

	/* thisUpdate */
	if ((len = TBER_DecodeUTC(in_der, length, &out_crl->fThisUpdate)) < 0)
		return len;
	TBER_GotoNext(in_der, length, len);
	if (length == 0)
		goto end;

	/* nextUpdate, this is optional field */
	if ((*in_der & SLIM_BER_TAG_TYPE_MASK) == SLIM_BER_TAG_TYPE_UTCTIME) {
		if ((len = TBER_DecodeUTC(in_der, length, &out_crl->fNextUpdate)) < 0)
			return len;
		TBER_GotoNext(in_der, length, len);
		if (length == 0)
			goto end;
	}

	/* revokedCertificates, this is optional field */
	if ((len = TBER_DecodeRevokedCerts(in_der, length, out_crl)) < 0)
		return len;
	TBER_GotoNext(in_der, length, len);

	/* crlExtensions */
	if (out_crl->fVersion == 2 && length > 0 &&
		(*in_der & SLIM_BER_TAG_CLASS_MASK) == SLIM_BER_TAG_CLASS_CTXSP &&
		(*in_der & SLIM_BER_TAG_TYPE_MASK) == (0x00 | SLIM_BER_TAG_CONSTRUCTED)) {
		slim_int ext_len;

		len = TBER_DecodeLength(in_der + 1, length, &ext_len);
		if (len < 0)
			return len;
		TBER_GotoNext(in_der, length, 1 + len + ext_len);	/* skip */
	}

end:
	return (length == 0 ? total_len : SLIM_BER_E_DECODE);
}


/*
	CertificateList ::= SEQUENCE {
		tbsCertList			TBSCertList,
		signatureAlgorithm	AlgorithmIdentifier,
		signatureValue		BIT STRING
	}

	This decoder can decode CRL(v1, v2) format.
	In v2, no extensions are decoded.
*/
slim_int
TBER_DecodeCRL(slim_byte *in_der, slim_int in_len, TCRL *out_crl)
{
	slim_int sign_algo, sign_bits;
	slim_int header_len, length, len;

	out_crl->fPtr = in_der;
	out_crl->fNextUpdate.day  = -1;
	out_crl->fNextUpdate.msec = -1;
	out_crl->fRevokedList = slim_nil;
	out_crl->fRevokedListLen = 0;

	TBER_CheckTag_GetLen(in_der, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	out_crl->fLen = header_len + length;

	/* tbsCertList
		This field contains a sequence of information for revoked certificates.
	*/
	if ((len = TBER_DecodeTBSCertList(in_der, length, out_crl)) < 0)
		return len;
	out_crl->fTBSCertList = in_der;
	out_crl->fTBSCertListLen = len;
	TBER_GotoNext(in_der, length, len);

	/* signatureAlgorithm
		This field MUST contain the same algorithm identifier 
		as the signature field in the sequence tbsCertList.
	*/
	if ((len = TBER_DecodeSignAlgo(in_der, length, &sign_algo)) < 0)
		return len;
	if (sign_algo != out_crl->fSignAlgo)
		return SLIM_BER_E_DECODE;
	TBER_GotoNext(in_der, length, len);

	/* signatureValue
		This field contains a digital signature computed upon the ASN.1 DER encoded tbsCertificate.
	*/
	if ((len = TBER_DecodeBitStr(in_der, length, &out_crl->fSign, &sign_bits)) < 0)
		return len;
	out_crl->fSignLen = sign_bits / 8;
	return (len == length ? SLIM_BER_E_OK : SLIM_BER_E_DECODE);
}


/*
	GeneralName ::= CHOICE {
		otherName					[0]	OtherName,
		rfc822Name					[1]	IA5String,
		dNSName						[2]	IA5String,
		x400Address					[3]	ORAddress,
		directoryName				[4]	Name,
		ediPartyName				[5]	EDIPartyName,
		uniformResourceIdentifier	[6]	IA5String,
		iPAddress					[7]	OCTET STRING,
		registeredID				[8]	OBJECT IDENTIFIER
	}
*/
slim_int
TBER_DecodeGN(slim_byte *in_ber, slim_int in_len, TCertGN *out_gn)
{
	slim_int tag;
	slim_int header_len, length, total_len;

	TBER_GetTag_GetLen(in_ber, in_len, tag, header_len, length);
	total_len = header_len + length;

#if 0
	/* Ugh!
		it is difficult to implement in current framework for BER decoder
	*/
	{
		TCertDN dn;
		slim_int len;

		switch (tag & SLIM_BER_TAG_ID_MASK) {
		case SLIM_BER_GN_TYPE_OTHER_NAME:
		case SLIM_BER_GN_TYPE_X400_ADDR:
		case SLIM_BER_GN_TYPE_EDIPARTY_NAME:
		case SLIM_BER_GN_TYPE_REG_ID:
			/* not implemented */
		case SLIM_BER_GN_TYPE_URI:	/* Ugh!: not IA5String */
			if ((tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
				return SLIM_BER_E_DECODE;
			break;
		case SLIM_BER_GN_TYPE_RFC882_NAME:
		case SLIM_BER_GN_TYPE_DNS_NAME:
			if ((tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
				return SLIM_BER_E_DECODE;
			if ((len = TBER_DecodeIA5Str(in_ber, &in_ber, &length)) < 0)
				return len;
			break;
		case SLIM_BER_GN_TYPE_DIR_NAME:
			if (!(tag & SLIM_BER_TAG_CONSTRUCTED) || 
				(tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
			return SLIM_BER_E_DECODE;
			if ((len = TBER_DecodeDN(in_ber, &dn)) < 0)
				return len;
			in_ber = dn.fData;
			length = dn.fLen;
			break;
		case SLIM_BER_GN_TYPE_IP:
			if ((tag & SLIM_BER_TAG_CLASS_MASK) != SLIM_BER_TAG_CLASS_CTXSP)
				return SLIM_BER_E_DECODE;
			if ((len = TBER_DecodeOctStr(in_ber, &in_ber, &length)) < 0)
				return len;
			break;
		default:
			/* unkown choice id */
			break;
		}
	}
#endif

	out_gn->fType = (tag & SLIM_BER_TAG_ID_MASK);
	out_gn->fLen = length;
	out_gn->fData = in_ber;
	return total_len;
}


/*
	AlgorithmIdentifier ::= SEQUENCE {
		algorithm	OBJECT IDENTIFIER,
		parameters	ANY DEFINED BY algorithm OPTIONAL
	}
*/
static slim_int
TBER_DecodeDigestAlgo(slim_byte *in_ber, slim_int in_len, slim_int *out_algo)
{
	slim_int header_len, len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, len);

	if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoMD2))
		*out_algo = SLIM_BER_OID_ALGO_MD2;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoMD5))
		*out_algo = SLIM_BER_OID_ALGO_MD5;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoSHA1))
		*out_algo = SLIM_BER_OID_ALGO_SHA1;
	else if (TBER_IsSameOID(in_ber, len, cSlim_BEROIDAlgoSHA256))
		*out_algo = SLIM_BER_OID_ALGO_SHA256;
	else {
		/* unknown */
		*out_algo = SLIM_BER_OID_ALGO_UNKNOWN;
	}

	/* we do not decode parametes field */
	return (header_len + len);
}

/*
	DigestInfo ::= SEQUENCE {
		digestAlgorithm	AlgorithmIdentifier,
		digest			OCTET STRING
	}
*/
slim_int
TBER_DecodeDigestInfo(slim_byte *in_ber, slim_int in_len, slim_int *out_algo, slim_byte **out_digest, slim_int *out_digest_len)
{
	slim_int len, length, header_len, total_len;

	TBER_CheckTag_GetLen(in_ber, in_len, SLIM_BER_TAG_TYPE_SEQUENCE, header_len, length);
	total_len = header_len + length;

	if ((len = TBER_DecodeDigestAlgo(in_ber, length, out_algo)) < 0)
		return len;
	TBER_GotoNext(in_ber, length, len);
	if ((len = TBER_DecodeOctStr(in_ber, length, out_digest, out_digest_len)) < 0)
		return len;
	TBER_CheckLen(length, len);
	return total_len;
}


/*== BER Encoder ==*/
/* RSA PrivateKey */
slim_int
TDER_EncodeRSAPrivateKey(TRSAPrivateKey *in_private, slim_byte *out_der)
{
	slim_int i;
	slim_byte version = 0;
	slim_int content_len, len, len_octs;

	TRSAInt *rsa_int;

	/* content length */
	content_len = TDER_EncodeInt(slim_true, &version, 1, slim_nil);
	if (content_len < 0)
		return SLIM_BER_E_ENCODE;

	rsa_int = &in_private->fModulus;
	for (i = 0; i < 8; ++i) {
		len = TDER_EncodeInt(slim_true, rsa_int->fPtr, rsa_int->fLen, slim_nil);
		if (len < 0)
			return SLIM_BER_E_ENCODE;
		content_len += len;
		rsa_int++;
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;

		/* version */
		out_der += TDER_EncodeInt(slim_true, &version, 1, out_der);

		rsa_int = &in_private->fModulus;
		for (i = 0; i < 8; ++i) {
			out_der += TDER_EncodeInt(slim_true, rsa_int->fPtr, rsa_int->fLen, out_der);
			rsa_int++;
		}
	}

	return 1 + len_octs + content_len;
}


/* RSA PublicKey */
slim_int
TDER_EncodeRSAPublicKey(TRSAPublicKey *in_public, slim_byte *out_der)
{
	slim_int i;
	slim_int content_len = 0, len, len_octs;

	TRSAInt *rsa_int;

	rsa_int = &in_public->fModulus;
	for (i = 0; i < 2; ++i) {
		len = TDER_EncodeInt(slim_true, rsa_int->fPtr, rsa_int->fLen, slim_nil);
		if (len < 0)
			return SLIM_BER_E_ENCODE;
		content_len += len;
		rsa_int++;
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;

		rsa_int = &in_public->fModulus;
		for (i = 0; i < 2; ++i) {
			out_der += TDER_EncodeInt(slim_true, rsa_int->fPtr, rsa_int->fLen, out_der);
			rsa_int++;
		}
	}

	return 1 + len_octs + content_len;
}


/* sign algo */
slim_int
TDER_EncodeSignAlgo(slim_int in_algo, slim_byte *out_der)
{
	slim_byte *ptr = slim_nil;
	slim_int content_len, len_octs;

	switch (in_algo) {
	case SLIM_BER_OID_ALGO_RSA:
		ptr = (slim_byte *)cSlim_BEROIDAlgoRSA;
		content_len = sizeof(cSlim_BEROIDAlgoRSA);
		break;
	case SLIM_BER_OID_ALGO_MD2:
		ptr = (slim_byte *)cSlim_BEROIDAlgoMD2;
		content_len = sizeof(cSlim_BEROIDAlgoMD2);
		break;
	case SLIM_BER_OID_ALGO_MD5:
		ptr = (slim_byte *)cSlim_BEROIDAlgoMD5;
		content_len = sizeof(cSlim_BEROIDAlgoMD5);
		break;
	case SLIM_BER_OID_ALGO_SHA1:
		ptr = (slim_byte *)cSlim_BEROIDAlgoSHA1;
		content_len = sizeof(cSlim_BEROIDAlgoSHA1);
		break;
	case SLIM_BER_OID_ALGO_SHA256:
		ptr = (slim_byte *)cSlim_BEROIDAlgoSHA256;
		content_len = sizeof(cSlim_BEROIDAlgoSHA256);
		break;
	case SLIM_BER_OID_ALGO_MD2_WITH_RSA:
		ptr = (slim_byte *)cSlim_BEROIDAlgoMD2RSA;
		content_len = sizeof(cSlim_BEROIDAlgoMD2RSA);
		break;
	case SLIM_BER_OID_ALGO_MD5_WITH_RSA:
		ptr = (slim_byte *)cSlim_BEROIDAlgoMD5RSA;
		content_len = sizeof(cSlim_BEROIDAlgoMD5RSA);
		break;
	case SLIM_BER_OID_ALGO_SHA1_WITH_RSA:
		ptr = (slim_byte *)cSlim_BEROIDAlgoSHA1RSA;
		content_len = sizeof(cSlim_BEROIDAlgoSHA1RSA);
		break;
	case SLIM_BER_OID_ALGO_SHA256_WITH_RSA:
		ptr = (slim_byte *)cSlim_BEROIDAlgoSHA256RSA;
		content_len = sizeof(cSlim_BEROIDAlgoSHA256RSA);
		break;
	case SLIM_BER_OID_ALGO_SHA1_WITH_RSA_SIGN:
		ptr = (slim_byte *)cSlim_BEROIDAlgoSHA1RSASign;
		content_len = sizeof(cSlim_BEROIDAlgoSHA1RSASign);
		break;
	default:
		return SLIM_BER_E_ENCODE;
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		slim_memcpy(out_der + len_octs, ptr, content_len);

	return 1 + len_octs + content_len;
}


/* RSA PKInfo */
slim_int
TDER_EncodeRSAPublicKeyInfo(slim_int in_algo, TRSAPublicKey *in_public, slim_byte *out_der)
{
	slim_int content_len, tmp_len, len, len_octs;

	content_len = TDER_EncodeSignAlgo(in_algo, slim_nil);
	if (content_len < 0)
		return SLIM_BER_E_ENCODE;
	tmp_len = TDER_EncodeRSAPublicKey(in_public, slim_nil);
	if (tmp_len < 0)
		return SLIM_BER_E_ENCODE;
	len = TDER_EncodeBitStr(slim_nil, tmp_len*8, slim_nil);
	if (len < 0)
		return SLIM_BER_E_ENCODE;
	content_len += len;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		slim_byte *tmp;

		out_der += len_octs;

		out_der += TDER_EncodeSignAlgo(in_algo, out_der);
		tmp = slim_memory_alloc(tmp_len);
		if (tmp == slim_nil)
			return SLIM_BER_E_ENCODE;
		TDER_EncodeRSAPublicKey(in_public, tmp);
		TDER_EncodeBitStr(tmp, tmp_len*8, out_der);
		slim_memory_free(tmp);
	}

	return 1 + len_octs + content_len;
}


/* attribute type */
static slim_int
TDER_EncodeAttrType(slim_int in_type, slim_byte *out_der)
{
	slim_byte *oid;
	slim_int len, len_octs;

	switch (in_type) {
	case SLIM_BER_OID_DN_COMMON_NAME:
		oid = (slim_byte *)cSlim_BEROID_CN;
		len = sizeof(cSlim_BEROID_CN);		break;
	case SLIM_BER_OID_DN_COUNTRY_NAME:
		oid = (slim_byte *)cSlim_BEROID_C;
		len = sizeof(cSlim_BEROID_C);		break;
	case SLIM_BER_OID_DN_LOCALITY_NAME:
		oid = (slim_byte *)cSlim_BEROID_L;	
		len = sizeof(cSlim_BEROID_L);		break;
	case SLIM_BER_OID_DN_STATE_OR_PROVINCE_NAME:
		oid = (slim_byte *)cSlim_BEROID_S;	
		len = sizeof(cSlim_BEROID_S);		break;
	case SLIM_BER_OID_DN_STREET_ADDRESS:
		oid = (slim_byte *)cSlim_BEROID_ST;
		len = sizeof(cSlim_BEROID_ST);		break;
	case SLIM_BER_OID_DN_ORGANIZATION_NAME:
		oid = (slim_byte *)cSlim_BEROID_O;
		len = sizeof(cSlim_BEROID_O);		break;
	case SLIM_BER_OID_DN_ORGANIZATION_UNIT_NAME:
		oid = (slim_byte *)cSlim_BEROID_OU;
		len = sizeof(cSlim_BEROID_OU);		break;
	case SLIM_BER_OID_DN_EMAIL_ADDRESS:
		oid = (slim_byte *)cSlim_BEROID_EMAIL;
		len = sizeof(cSlim_BEROID_EMAIL);	break;
	default:
		return SLIM_BER_E_ENCODE;
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_TYPE_OID;

	len_octs = TDER_EncodeLenOcts(len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		slim_memcpy(out_der + len_octs, oid, len);

	return 1 + len_octs + len;
}


/*
	AttributeTypeAndValue ::= SEQUENCE {
		type	AttributeType,
		valuse	AttributeValue
	}
*/
static slim_int
TDER_EncodeCharStr(slim_int in_type, slim_byte *in_str, slim_int in_len, slim_byte *out_der)
{
	slim_int len;

	switch (in_type) {
	case SLIM_BER_TAG_TYPE_PRNTSTR:
		len = TDER_EncodePrintableStr(in_str, in_len, out_der);
		break;
	case SLIM_BER_TAG_TYPE_IA5STR:
		len = TDER_EncodeIA5Str(in_str, in_len, out_der);
		break;
	case SLIM_BER_TAG_TYPE_UTF8STR:
	case SLIM_BER_TAG_TYPE_T61STR:
	case SLIM_BER_TAG_TYPE_VSBLSTR:
	case SLIM_BER_TAG_TYPE_UNIVSTR:
	case SLIM_BER_TAG_TYPE_BMPSTR:
	default:
		len = SLIM_BER_E_ENCODE;
		break;
	}

	return len;
}


static slim_int
TDER_EncodeAttrValue(TCertName *in_name, slim_byte *out_der)
{
	slim_int len;

	switch (in_name->fAttr) {
	case SLIM_BER_OID_DN_EMAIL_ADDRESS:
		if (in_name->fStrType == SLIM_BER_TAG_TYPE_IA5STR) {
			len = TDER_EncodeIA5Str(in_name->fStr, in_name->fStrLen, out_der);
		} else {
			len = SLIM_BER_E_ENCODE;
		}
		break;
	default:
		len = TDER_EncodeCharStr(in_name->fStrType, in_name->fStr, in_name->fStrLen, out_der);
		break;
	}

	return len;
}


static slim_int
TDER_EncodeAttrTypeValue(TCertName *in_name, slim_byte *out_der)
{
	slim_int content_len, len, len_octs;

	content_len = TDER_EncodeAttrType(in_name->fAttr, slim_nil);
	if (content_len < 0)
		return SLIM_BER_E_ENCODE;

	len = TDER_EncodeAttrValue(in_name, slim_nil);
	if (len < 0)
		return SLIM_BER_E_ENCODE;

	content_len += len;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;
		out_der += TDER_EncodeAttrType(in_name->fAttr, out_der);
		TDER_EncodeAttrValue(in_name, out_der);
	}

	return 1 + len_octs + content_len;
}


/* relative name */
static slim_int
TDER_EncodeRelName(TCertName *in_name, slim_byte *out_der)
{
	slim_int content_len, len_octs;

	content_len = TDER_EncodeAttrTypeValue(in_name, slim_nil);
	if (content_len < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SET;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der)
		TDER_EncodeAttrTypeValue(in_name, out_der + len_octs);

	return 1 + len_octs + content_len;
}


/* name */
slim_int
TDER_EncodeName(TCertName *in_names, slim_int in_num, slim_byte *out_der)
{
	slim_int content_len, i, len, len_octs;

	content_len = 0;

	for (i = 0; i < in_num; ++i) {
		len = TDER_EncodeRelName(&in_names[i], slim_nil);
		if (len < 0)
			return SLIM_BER_E_ENCODE;
		content_len += len;
	}

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;
		for (i = 0; i < in_num; ++i) {
			out_der += TDER_EncodeRelName(&in_names[i], out_der);
		}
	}

	return 1 + len_octs + content_len;
}


slim_int
TDER_EncodeDigestInfo(slim_int in_algo, slim_byte *in_data, slim_int in_len, slim_byte *out_der)
{
	slim_int content_len, len, len_octs;

	content_len = TDER_EncodeSignAlgo(in_algo, slim_nil);
	if (content_len < 0)
		return SLIM_BER_E_ENCODE;
	len = TDER_EncodeOctStr(in_data, in_len, slim_nil);
	if (len < 0)
		return SLIM_BER_E_ENCODE;
	content_len += len;

	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	len_octs = TDER_EncodeLenOcts(content_len, out_der);
	if (len_octs < 0)
		return SLIM_BER_E_ENCODE;

	if (out_der) {
		out_der += len_octs;
		out_der += TDER_EncodeSignAlgo(in_algo, out_der);
		TDER_EncodeOctStr(in_data, in_len, out_der);
	}

	return 1 + len_octs + content_len;
}

#endif /* SLIM_CONFIG_USE_SSL */
