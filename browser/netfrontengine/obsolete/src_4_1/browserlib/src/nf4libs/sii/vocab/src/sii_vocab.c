/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/vocab.h>
#include <sii/clib.h> /* just for sii_ac_tolower() */

/*
  The following functions are instead of generic functions.
  Because it is difficult to take full compatibility between the generic functions and vocab.py written by Python.
*/

#define SII_FNV1A32HASH_OFFSET_BASIS 0x811c9dc5
#define SII_FNV1A32HASH_PRIME 0x01000193
#define SII_FNV1A32HASH_OPERATION(hash, c) ((((hash) ^ sii_reint_cast(sii_word, c)) * SII_FNV1A32HASH_PRIME) & 0x7fffffff)
    /* Note that a hash value is limited to the range of positive 32bits integer. */

static sii_int
sii_ac_ss_hash_x(sii_char *in_s, sii_int in_chars)
{
    sii_char *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++;
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash & 0x7fffffff);
}

static sii_int
sii_ac_ss_ihash_x(sii_char *in_s, sii_int in_chars)
{
    sii_char *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++; SII_ASSERT(c < 128);
        c = sii_ac_tolower(c);
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash & 0x7fffffff);
}

static sii_bool
sii_ac_ss_streq_ss_x(sii_char *in_s, sii_char *in_t, sii_int in_chars)
{
    while (in_chars-- > 0) {
        if (*in_s++ != *in_t++) {
            return sii_false;
        }
    }
    return sii_true;
}

static sii_bool
sii_ac_ss_istreq_ss_x(sii_char *in_s, sii_char *in_t, sii_int in_chars)
{
    while (in_chars-- > 0) {
        if (sii_ac_tolower(*in_s++) != sii_ac_tolower(*in_t++)) {
            return sii_false;
        }
    }
    return sii_true;
}

static sii_int
sii_uc_ss_hash_x(sii_wchar *in_s, sii_int in_chars)
{
    sii_wchar *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++;
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash & 0x7fffffff);
}

static sii_int
sii_uc_ss_ihash_x(sii_wchar *in_s, sii_int in_chars)
{
    /* Note that there is a limit that the case-insensitive is effective only in the range of ASCII. */

    sii_wchar *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++;
        if (c < 128) {
            c = sii_ac_tolower(c);
        }
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash & 0x7fffffff);
}

static sii_bool
sii_uc_ss_streq_ss_x(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars)
{
    while (in_chars-- > 0) {
        if (*in_s++ != *in_t++) {
            return sii_false;
        }
    }
    return sii_true;
}

static sii_bool
sii_uc_ss_istreq_ss_x(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars)
{
    /* Note that there is a limit that the case-insensitive is effective only in the range of ASCII. */

    sii_int sc, tc;

    while (in_chars-- > 0) {
        sc = *in_s++;
        if (sc < 128) {
            sc = sii_ac_tolower(sc);
        }
        tc = *in_t++;
        if (tc < 128) {
            tc = sii_ac_tolower(tc);
        }
        if (sc != tc) {
            return sii_false;
        }
    }
    return sii_true;
}


/*
    The following functions are for sii_char string.
*/

FVocabEntry *
FVocabulary_FindSS(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_ac_ss_ihash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_ac_ss_istreq_ss_x(sii_reint_cast(sii_char *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}

/* This is a special function to perform case-sensitve search in the table
 * which holds entries with case-insensitive hash codes. */
FVocabEntry *
FVocabulary_FindSS_CaseX(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_ac_ss_ihash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_ac_ss_streq_ss_x(sii_reint_cast(sii_char *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}

FVocabEntry *
FVocabulary_CaseFindSS(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_ac_ss_hash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_ac_ss_streq_ss_x(sii_reint_cast(sii_char *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}


/*
    The following functions are for sii_wchar string.
*/

FVocabEntry *
FVocabularyW_FindSS(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_uc_ss_ihash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_uc_ss_istreq_ss_x(sii_reint_cast(sii_wchar *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}

/* This is a special function to perform case-sensitve search in the table
 * which holds entries with case-insensitive hash codes. */
FVocabEntry *
FVocabularyW_FindSS_CaseX(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_uc_ss_ihash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_uc_ss_streq_ss_x(sii_reint_cast(sii_wchar *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}

FVocabEntry *
FVocabularyW_CaseFindSS(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen)
{
    sii_int full_hash, next;
    FVocabEntry *entry;
    SII_ROM FVocabOffLen *offlen;

    full_hash = sii_uc_ss_hash_x(in_s, in_slen);
    next = self->fHashTable[SII_POSITIVE_MOD(full_hash, self->fTableSize)];
    while (next != -1) {
        entry = sii_reint_cast(FVocabEntry *, SII_PTR_BYTEINCR(self->fEntryTable, next * self->fItemSize));
        offlen = &self->fOffLenTable[next];
        if (full_hash == entry->fHashCode && in_slen == offlen->len) {
            if (sii_uc_ss_streq_ss_x(sii_reint_cast(sii_wchar *, self->fNameStore) + offlen->off, in_s, in_slen))
                return entry;
        }
        next = entry->fHashNext;
    }
    return sii_nil;
}
