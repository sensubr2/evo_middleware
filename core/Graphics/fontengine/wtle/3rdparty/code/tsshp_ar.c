/*****************************************************************************
 *
 *  tsshp_ar.c - WTLE Shaping Interface -- Arabic
 *
 *  Copyright (C) 2004-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_ARABIC

#include "tsshaper.h"
#include "pvshaper.h"


/* Note: the following is a special case not covered in tsnormal.c which we
might want to do here: */
/* {  0x0649, 0x0654, 0x0626 }, */ /* special case: ALEF MAKSURA + HAMZA ABOVE to YEH WITH HAMZA ABOVE (per Kamal Mansour) */

/********************** BEGIN SCRIPT-GENERATED TABLES *************************/

/************************************************************
 * The following table was generated from:
 *    http://www.unicode.org/Public/UNIDATA/UnicodeData.txt
 * by the Python script:
 *    ArabicFarsiUrduPresentationForms.py
 * on:
 *    Wed 15 Feb 2006 @ 14:20:23
 ************************************************************/
typedef struct
{
    TsUInt16 basicForm;
    TsUInt16 isolatedForm;
    TsUInt16 initialForm;
    TsUInt16 medialForm;
    TsUInt16 finalForm;
} PresentationFormsTableEntry;
#define NUM_PRESENTATION_FORMS_SUPPORTED 76
static TS_CONST PresentationFormsTableEntry
arabicPresentationFormsTable[NUM_PRESENTATION_FORMS_SUPPORTED] = 
{
/*   basic   isol'd  init'l  medial  final  */
/*   ------  ------  ------  ------  ------ */
    {0x0621, 0xFE80, 0xFE80, 0xFE80, 0xFE80 }, /* ARABIC LETTER HAMZA */
    {0x0622, 0xFE81, 0xFE81, 0xFE82, 0xFE82 }, /* ARABIC LETTER ALEF WITH MADDA ABOVE */
    {0x0623, 0xFE83, 0xFE83, 0xFE84, 0xFE84 }, /* ARABIC LETTER ALEF WITH HAMZA ABOVE */
    {0x0624, 0xFE85, 0xFE85, 0xFE86, 0xFE86 }, /* ARABIC LETTER WAW WITH HAMZA ABOVE */
    {0x0625, 0xFE87, 0xFE87, 0xFE88, 0xFE88 }, /* ARABIC LETTER ALEF WITH HAMZA BELOW */
    {0x0626, 0xFE89, 0xFE8B, 0xFE8C, 0xFE8A }, /* ARABIC LETTER YEH WITH HAMZA ABOVE */
    {0x0627, 0xFE8D, 0xFE8D, 0xFE8E, 0xFE8E }, /* ARABIC LETTER ALEF */
    {0x0628, 0xFE8F, 0xFE91, 0xFE92, 0xFE90 }, /* ARABIC LETTER BEH */
    {0x0629, 0xFE93, 0xFE93, 0xFE94, 0xFE94 }, /* ARABIC LETTER TEH MARBUTA */
    {0x062A, 0xFE95, 0xFE97, 0xFE98, 0xFE96 }, /* ARABIC LETTER TEH */
    {0x062B, 0xFE99, 0xFE9B, 0xFE9C, 0xFE9A }, /* ARABIC LETTER THEH */
    {0x062C, 0xFE9D, 0xFE9F, 0xFEA0, 0xFE9E }, /* ARABIC LETTER JEEM */
    {0x062D, 0xFEA1, 0xFEA3, 0xFEA4, 0xFEA2 }, /* ARABIC LETTER HAH */
    {0x062E, 0xFEA5, 0xFEA7, 0xFEA8, 0xFEA6 }, /* ARABIC LETTER KHAH */
    {0x062F, 0xFEA9, 0xFEA9, 0xFEAA, 0xFEAA }, /* ARABIC LETTER DAL */
    {0x0630, 0xFEAB, 0xFEAB, 0xFEAC, 0xFEAC }, /* ARABIC LETTER THAL */
    {0x0631, 0xFEAD, 0xFEAD, 0xFEAE, 0xFEAE }, /* ARABIC LETTER REH */
    {0x0632, 0xFEAF, 0xFEAF, 0xFEB0, 0xFEB0 }, /* ARABIC LETTER ZAIN */
    {0x0633, 0xFEB1, 0xFEB3, 0xFEB4, 0xFEB2 }, /* ARABIC LETTER SEEN */
    {0x0634, 0xFEB5, 0xFEB7, 0xFEB8, 0xFEB6 }, /* ARABIC LETTER SHEEN */
    {0x0635, 0xFEB9, 0xFEBB, 0xFEBC, 0xFEBA }, /* ARABIC LETTER SAD */
    {0x0636, 0xFEBD, 0xFEBF, 0xFEC0, 0xFEBE }, /* ARABIC LETTER DAD */
    {0x0637, 0xFEC1, 0xFEC3, 0xFEC4, 0xFEC2 }, /* ARABIC LETTER TAH */
    {0x0638, 0xFEC5, 0xFEC7, 0xFEC8, 0xFEC6 }, /* ARABIC LETTER ZAH */
    {0x0639, 0xFEC9, 0xFECB, 0xFECC, 0xFECA }, /* ARABIC LETTER AIN */
    {0x063A, 0xFECD, 0xFECF, 0xFED0, 0xFECE }, /* ARABIC LETTER GHAIN */
    {0x0641, 0xFED1, 0xFED3, 0xFED4, 0xFED2 }, /* ARABIC LETTER FEH */
    {0x0642, 0xFED5, 0xFED7, 0xFED8, 0xFED6 }, /* ARABIC LETTER QAF */
    {0x0643, 0xFED9, 0xFEDB, 0xFEDC, 0xFEDA }, /* ARABIC LETTER KAF */
    {0x0644, 0xFEDD, 0xFEDF, 0xFEE0, 0xFEDE }, /* ARABIC LETTER LAM */
    {0x0645, 0xFEE1, 0xFEE3, 0xFEE4, 0xFEE2 }, /* ARABIC LETTER MEEM */
    {0x0646, 0xFEE5, 0xFEE7, 0xFEE8, 0xFEE6 }, /* ARABIC LETTER NOON */
    {0x0647, 0xFEE9, 0xFEEB, 0xFEEC, 0xFEEA }, /* ARABIC LETTER HEH */
    {0x0648, 0xFEED, 0xFEED, 0xFEEE, 0xFEEE }, /* ARABIC LETTER WAW */
    {0x0649, 0xFEEF, 0xFBE8, 0xFBE9, 0xFEF0 }, /* ARABIC LETTER ALEF MAKSURA */
    {0x064A, 0xFEF1, 0xFEF3, 0xFEF4, 0xFEF2 }, /* ARABIC LETTER YEH */
    {0x0671, 0xFB50, 0xFB50, 0xFB51, 0xFB51 }, /* ARABIC LETTER ALEF WASLA */
    {0x0677, 0xFBDD, 0xFBDD, 0xFBDD, 0xFBDD }, /* ARABIC LETTER U WITH HAMZA ABOVE */
    {0x0679, 0xFB66, 0xFB68, 0xFB69, 0xFB67 }, /* ARABIC LETTER TTEH */
    {0x067A, 0xFB5E, 0xFB60, 0xFB61, 0xFB5F }, /* ARABIC LETTER TTEHEH */
    {0x067B, 0xFB52, 0xFB54, 0xFB55, 0xFB53 }, /* ARABIC LETTER BEEH */
    {0x067E, 0xFB56, 0xFB58, 0xFB59, 0xFB57 }, /* ARABIC LETTER PEH */
    {0x067F, 0xFB62, 0xFB64, 0xFB65, 0xFB63 }, /* ARABIC LETTER TEHEH */
    {0x0680, 0xFB5A, 0xFB5C, 0xFB5D, 0xFB5B }, /* ARABIC LETTER BEHEH */
    {0x0683, 0xFB76, 0xFB78, 0xFB79, 0xFB77 }, /* ARABIC LETTER NYEH */
    {0x0684, 0xFB72, 0xFB74, 0xFB75, 0xFB73 }, /* ARABIC LETTER DYEH */
    {0x0686, 0xFB7A, 0xFB7C, 0xFB7D, 0xFB7B }, /* ARABIC LETTER TCHEH */
    {0x0687, 0xFB7E, 0xFB80, 0xFB81, 0xFB7F }, /* ARABIC LETTER TCHEHEH */
    {0x0688, 0xFB88, 0xFB88, 0xFB89, 0xFB89 }, /* ARABIC LETTER DDAL */
    {0x068C, 0xFB84, 0xFB84, 0xFB85, 0xFB85 }, /* ARABIC LETTER DAHAL */
    {0x068D, 0xFB82, 0xFB82, 0xFB83, 0xFB83 }, /* ARABIC LETTER DDAHAL */
    {0x068E, 0xFB86, 0xFB86, 0xFB87, 0xFB87 }, /* ARABIC LETTER DUL */
    {0x0691, 0xFB8C, 0xFB8C, 0xFB8D, 0xFB8D }, /* ARABIC LETTER RREH */
    {0x0698, 0xFB8A, 0xFB8A, 0xFB8B, 0xFB8B }, /* ARABIC LETTER JEH */
    {0x06A4, 0xFB6A, 0xFB6C, 0xFB6D, 0xFB6B }, /* ARABIC LETTER VEH */
    {0x06A6, 0xFB6E, 0xFB70, 0xFB71, 0xFB6F }, /* ARABIC LETTER PEHEH */
    {0x06A9, 0xFB8E, 0xFB90, 0xFB91, 0xFB8F }, /* ARABIC LETTER KEHEH */
    {0x06AD, 0xFBD3, 0xFBD5, 0xFBD6, 0xFBD4 }, /* ARABIC LETTER NG */
    {0x06AF, 0xFB92, 0xFB94, 0xFB95, 0xFB93 }, /* ARABIC LETTER GAF */
    {0x06B1, 0xFB9A, 0xFB9C, 0xFB9D, 0xFB9B }, /* ARABIC LETTER NGOEH */
    {0x06B3, 0xFB96, 0xFB98, 0xFB99, 0xFB97 }, /* ARABIC LETTER GUEH */
    {0x06BA, 0xFB9E, 0xFB9E, 0xFB9F, 0xFB9F }, /* ARABIC LETTER NOON GHUNNA */
    {0x06BB, 0xFBA0, 0xFBA2, 0xFBA3, 0xFBA1 }, /* ARABIC LETTER RNOON */
    {0x06BE, 0xFBAA, 0xFBAC, 0xFBAD, 0xFBAB }, /* ARABIC LETTER HEH DOACHASHMEE */
    {0x06C0, 0xFBA4, 0xFBA4, 0xFBA5, 0xFBA5 }, /* ARABIC LETTER HEH WITH YEH ABOVE */
    {0x06C1, 0xFBA6, 0xFBA8, 0xFBA9, 0xFBA7 }, /* ARABIC LETTER HEH GOAL */
    {0x06C5, 0xFBE0, 0xFBE0, 0xFBE1, 0xFBE1 }, /* ARABIC LETTER KIRGHIZ OE */
    {0x06C6, 0xFBD9, 0xFBD9, 0xFBDA, 0xFBDA }, /* ARABIC LETTER OE */
    {0x06C7, 0xFBD7, 0xFBD7, 0xFBD8, 0xFBD8 }, /* ARABIC LETTER U */
    {0x06C8, 0xFBDB, 0xFBDB, 0xFBDC, 0xFBDC }, /* ARABIC LETTER YU */
    {0x06C9, 0xFBE2, 0xFBE2, 0xFBE3, 0xFBE3 }, /* ARABIC LETTER KIRGHIZ YU */
    {0x06CB, 0xFBDE, 0xFBDE, 0xFBDF, 0xFBDF }, /* ARABIC LETTER VE */
    {0x06CC, 0xFBFC, 0xFBFE, 0xFBFF, 0xFBFD }, /* ARABIC LETTER FARSI YEH */
    {0x06D0, 0xFBE4, 0xFBE6, 0xFBE7, 0xFBE5 }, /* ARABIC LETTER E */
    {0x06D2, 0xFBAE, 0xFBAE, 0xFBAF, 0xFBAF }, /* ARABIC LETTER YEH BARREE */
    {0x06D3, 0xFBB0, 0xFBB0, 0xFBB1, 0xFBB1 }, /* ARABIC LETTER YEH BARREE WITH HAMZA ABOVE */
};

/*********************** END SCRIPT-GENERATED TABLES **************************/

/*
    Sort order based on post by Eric Mader to the Unicode Bidi mailing list:
    hamza < combining alef < madda < sukun < shadda < vowel marks < qur'anic marks

    The same sort order, but using OpenType diacritics classes:
    DIAC8 < DIAC6 < DIAC7 < DIAC3 < DIAC1+DIAC2 < DIAC4+DIAC5
    
    OpenType Arabic diacritics classes from:
    http://www.microsoft.com/typography/otfntdev/arabicot/other.htm

    Mapping of OT class to general class thanks to Kamal Mansour:
    
    Sort   General  OT    Class
    Order  Class    Class Description
    -----  -----    ----  ----------------------------
      5    vowels   DIAC1 Arabic above diacritics [includes Sukun]
      5    vowels   DIAC2 Arabic below diacritics
      4    shadda   DIAC3 Arabic seat shadda
      6    Qrn mk   DIAC4 Arabic Qur'anic marks above
      6    Qrn mk   DIAC5 Arabic Qur'anic marks below
      2    cm alef  DIAC6 Arabic superscript alef
      3    madda    DIAC7 Arabic madda
      1    hamza    DIAC8 Arabic hamza
      
*/
typedef struct ArabicDiacriticsSortOrderEntry_
{
    TsUInt16 diacriticCharacter;
    TsUInt8  diacriticSortOrder;
} ArabicDiacriticsSortOrderEntry;

#define ARABIC_DIACRITICS_ENTRIES 46

/* Note: "0x06DE - ARABIC START OF RUB EL HIZB" is NOT a diacritic mark */

static TS_CONST ArabicDiacriticsSortOrderEntry
arabicDiacriticsSortOrderTable[ARABIC_DIACRITICS_ENTRIES] =
{
    { 0x0610, 6 }, /* DIAC4 - ARABIC SIGN SALLALLAHOU ALAYHE WASSALLAM */
    { 0x0611, 6 }, /* DIAC4 - ARABIC SIGN ALAYHE ASSALLAM */
    { 0x0612, 6 }, /* DIAC4 - ARABIC SIGN RAHMATULLAH ALAYHE */
    { 0x0613, 6 }, /* DIAC4 - ARABIC SIGN RADI ALLAHOU ANHU */
    { 0x0614, 6 }, /* DIAC4 - ARABIC SIGN TAKHALLUS */
    { 0x0615, 6 }, /* DIAC4 - ARABIC SMALL HIGH TAH */
    { 0x064B, 5 }, /* DIAC1 - ARABIC FATHATAN */
    { 0x064C, 5 }, /* DIAC1 - ARABIC DAMMATAN */
    { 0x064D, 5 }, /* DIAC2 - ARABIC KASRATAN */
    { 0x064E, 5 }, /* DIAC1 - ARABIC FATHA */
    { 0x064F, 5 }, /* DIAC1 - ARABIC DAMMA */
    { 0x0650, 5 }, /* DIAC2 - ARABIC KASRA */
    { 0x0651, 4 }, /* DIAC3 - ARABIC SHADDA */
    { 0x0652, 5 }, /* DIAC1 - ARABIC SUKUN */
    { 0x0653, 3 }, /* DIAC7 - ARABIC MADDAH ABOVE */
    { 0x0654, 1 }, /* DIAC8 - ARABIC HAMZA ABOVE */
    { 0x0655, 1 }, /* DIAC8 - ARABIC HAMZA BELOW */
    { 0x0656, 5 }, /* DIAC2 - ARABIC SUBSCRIPT ALEF */
    { 0x0657, 5 }, /* DIAC1 - ARABIC INVERTED DAMMA */
    { 0x0658, 5 }, /* DIAC1 - ARABIC MARK NOON GHUNNA */
    { 0x0659, 6 }, /* DIAC4 - ARABIC ZWARAKAY */                          /* Unicode 4.1 */
    { 0x065A, 5 }, /* DIAC1 - ARABIC VOWEL SIGN SMALL V ABOVE*/           /* Unicode 4.1 */
    { 0x065B, 5 }, /* DIAC1 - ARABIC VOWEL SIGN INVERTED SMALL V ABOVE */ /* Unicode 4.1 */
    { 0x065C, 5 }, /* DIAC2 - ARABIC VOWEL SIGN DOT BELOW */              /* Unicode 4.1 */
    { 0x065D, 5 }, /* DIAC1 - ARABIC REVERSED DAMMA */                    /* Unicode 4.1 */
    { 0x065E, 5 }, /* DIAC1 - ARABIC FATHA WITH TWO DOTS */               /* Unicode 4.1 */
    { 0x0670, 2 }, /* DIAC6 - ARABIC LETTER SUPERSCRIPT ALEF */
    { 0x06D6, 6 }, /* DIAC4 - ARABIC SMALL HIGH LIGATURE SAD WITH LAM WITH ALEF MAKSURA */
    { 0x06D7, 6 }, /* DIAC4 - ARABIC SMALL HIGH LIGATURE QAF WITH LAM WITH ALEF MAKSURA */
    { 0x06D8, 6 }, /* DIAC4 - ARABIC SMALL HIGH MEEM INITIAL FORM */
    { 0x06D9, 6 }, /* DIAC4 - ARABIC SMALL HIGH LAM ALEF */
    { 0x06DA, 6 }, /* DIAC4 - ARABIC SMALL HIGH JEEM */
    { 0x06DB, 6 }, /* DIAC4 - ARABIC SMALL HIGH THREE DOTS */
    { 0x06DC, 6 }, /* DIAC4 - ARABIC SMALL HIGH SEEN */
    { 0x06DF, 6 }, /* DIAC4 - ARABIC SMALL HIGH ROUNDED ZERO */
    { 0x06E0, 6 }, /* DIAC4 - ARABIC SMALL HIGH UPRIGHT RECTANGULAR ZERO */
    { 0x06E1, 5 }, /* DIAC1 - ARABIC SMALL HIGH DOTLESS HEAD OF KHAH */
    { 0x06E2, 6 }, /* DIAC4 - ARABIC SMALL HIGH MEEM ISOLATED FORM */
    { 0x06E3, 6 }, /* DIAC5 - ARABIC SMALL LOW SEEN */
    { 0x06E4, 6 }, /* DIAC4 - ARABIC SMALL HIGH MADDA */
    { 0x06E7, 6 }, /* DIAC4 - ARABIC SMALL HIGH YEH */
    { 0x06E8, 6 }, /* DIAC4 - ARABIC SMALL HIGH NOON */
    { 0x06EA, 6 }, /* DIAC5 - ARABIC EMPTY CENTRE LOW STOP */
    { 0x06EB, 6 }, /* DIAC4 - ARABIC EMPTY CENTRE HIGH STOP */
    { 0x06EC, 6 }, /* DIAC4 - ARABIC ROUNDED HIGH STOP WITH FILLED CENTRE */
    { 0x06ED, 6 }, /* DIAC5 - ARABIC SMALL LOW MEEM */
};


/*******************************************************************************
 * The following two tables (arabicStateTable and arabicStateActionTable) are
 * based on Kamal Mansour's paper:
 *    "A Finite-State Approach for the Analysis of Arabic Text".
 *
 * The rows in these tables correspond to the three states in Kamal's
 * state diagram.  The columns in these tables correspond to Kamal's
 * "character classes", which in turn correspond to our "joining types".
 *
 * Note that there are two mores "joining types" in our code than there are
 * "character classes" in Kamal's paper.
 *
 * C0-C3 = Kamal's "character classes"
 * T0-T5 = Our "joining types"
 *
 * Note also that since Kamal's algorithm assumes there is a terminating space
 * [or equivalent] in the "word", and since WTLE "words" presently end in
 * letters, I have added three states to encode the information that the current
 * character is final while still retaining the state knowledge of the previous
 * character and keeping the structure of the state machine otherwise the same.
 * -- CJC
 *
 * Kamal's  Joining
 * "Class"  Type  Enum                  Description
 * -------  ----  --------------------  ----------------------------------
 * C3       T0    TS_JT_NON_JOINING     Does not have a joining form
 * (N/A)    T1    TS_JT_JOIN_CAUSING    ZWJ and tatweel (kashida)
 * C2       T2    TS_JT_DUAL_JOINING    Joins on either side
 * (N/A)    T3    TS_JT_LEFT_JOINING    Joins to the following character
 * C1       T4    TS_JT_RIGHT_JOINING   Joins to the preceeding character
 * C0       T5    TS_JT_TRANSPARENT     Has no effect on joining
 *
 * Kamal's  WTLE
 * State    State     Description
 * -----    -------   -----------
 *  S1      State_0   previous character was *not* left-joining
 *  S2      State_1   previous character was initial & left-joining
 *  S3      State_2   previous character was medial & left-joining
 * (N/A)    State_3   prev. char not L-joining, curr. character is final
 * (N/A)    State_4   prev. char. init. L-joining, curr. character is final
 * (N/A)    State_5   prev. char. medi. L-joining, curr. character is final
 *
 * Note: States 3..5 = States 0..2 + 3 by design,
 *       if you change this, then change FINAL_CHAR_STATE_OFFSET!
 *
 ******************************************************************************/
#define FINAL_CHAR_STATE_OFFSET 3

/* The contents of arabicStateTable[][] are "next states". */
static TS_CONST TsUInt8 arabicStateTable[6][6] =
{
    /* Note that this table matches Kamal's
      (though there are extra columns which are effectively NOP's) */

    /* C3 xx C2 xx C1 C0 <- Kamal's "class"        */
    /* T0 T1 T2 T3 T4 T5 <- Our "joining type"     */
    {   0, 1, 1, 0, 0, 0 }, /* State 0 = Kamal's S1 */
    {   0, 2, 2, 0, 0, 1 }, /* State 1 = Kamal's S2 */
    {   0, 2, 2, 0, 0, 2 }, /* State 2 = Kamal's S3 */
    {   0, 0, 0, 0, 0, 0 }, /* State 3 [not in Kamal's paper] */
    {   0, 0, 0, 0, 0, 0 }, /* State 4 [not in Kamal's paper] */
    {   0, 0, 0, 0, 0, 0 }, /* State 5 [not in Kamal's paper] */
};

/*******************************************************************************
 * The contents of arabicStateActionTable[][] are "actions":
 *    Action-0: output current character as is
 *    Action-1: output isolated form
 *    Action-2: output initial form
 *    Action-3: output medial form
 *    Action-4: change previous to final and output current as is
 *    Action-5: change previous to isolated and output current as is
 *    Action-6: output current character as final [not in Kamal's paper]
 *
 * See also the state information described above arabicStateTable[].
 *
 ******************************************************************************/
static TS_CONST TsUInt8 arabicStateActionTable[6][6] =
{
    /* Note that column T4 is different from Kamal's C1 column in his paper, */
    /* but is described in an email from Kamal to Phil & Rich on 15 Oct 2003. */

    /* C3 xx C2 xx C1 C0 <- Kamal's "class"        */
    /* T0 T1 T2 T3 T4 T5 <- Our "joining type"     */
    {   0, 0, 2, 0, 1, 0 }, /* State 0 = Kamal's S1 */
    {   5, 0, 3, 0, 6, 0 }, /* State 1 = Kamal's S2 */
    {   4, 0, 3, 0, 6, 0 }, /* State 2 = Kamal's S3 */
    {   0, 0, 1, 0, 1, 0 }, /* State 3 [not in Kamal's paper] */
    {   5, 0, 6, 0, 6, 5 }, /* State 4 [not in Kamal's paper] */
    {   4, 0, 6, 0, 6, 4 }, /* State 5 [not in Kamal's paper] */
};


static TsUInt32
getPresentationForm(TsUInt32 basicForm, TsContextPosition context)
{
    TsUInt32 presentationForm;
    TsInt32 lower, middle, upper;

    presentationForm = basicForm;

    /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
    lower = - 1;
    upper = NUM_PRESENTATION_FORMS_SUPPORTED;
    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);
        if(arabicPresentationFormsTable[middle].basicForm < basicForm)
            lower = middle;
        else
            upper = middle;
    }
    if((upper < NUM_PRESENTATION_FORMS_SUPPORTED) && (arabicPresentationFormsTable[upper].basicForm == basicForm))
    {
        /* if we got here, we found a match... */
        switch(context)
        {
            case TS_ISOLATED: presentationForm = arabicPresentationFormsTable[upper].isolatedForm; break;
            case TS_INITIAL:  presentationForm = arabicPresentationFormsTable[upper].initialForm;  break;
            case TS_MEDIAL:   presentationForm = arabicPresentationFormsTable[upper].medialForm;   break;
            case TS_FINAL:    presentationForm = arabicPresentationFormsTable[upper].finalForm;    break;
            default:                                                                               break;
        }
    }
    return presentationForm;
}


static TsUInt32
getLamAlefForm(TsUInt32 alef, TsContextPosition context)
{
    TsUInt32 ligature;

    switch (alef)
    {
    case 0x0622: /* ARABIC LETTER ALEF WITH MADDA ABOVE */
        ligature = ((context == TS_FINAL) || (context == TS_MEDIAL)) ? 0xfef6 : 0xfef5; /* lam with alef with madda above (final:isolated) */
        break;

    case 0x0623: /* ARABIC LETTER ALEF WITH HAMZA ABOVE */
        ligature = ((context == TS_FINAL) || (context == TS_MEDIAL)) ? 0xfef8 : 0xfef7; /* lam with alef with hamza above (final:isolated) */
        break;

    case 0x0625: /* ARABIC LETTER ALEF WITH HAMZA BELOW */
        ligature = ((context == TS_FINAL) || (context == TS_MEDIAL)) ? 0xfefa : 0xfef9; /* lam with alef with hamza below (final:isolated) */
        break;

    case 0x0627: /* ARABIC LETTER ALEF */
    case 0x0671: /* ARABIC LETTER ALEF WASLA */
    case 0x0672: /* ARABIC LETTER ALEF WITH WAVY HAMZA ABOVE */
    case 0x0673: /* ARABIC LETTER ALEF WITH WAVY HAMZA BELOW */
    case 0x0675: /* ARABIC LETTER HIGH HAMZA ALEF */
        ligature = ((context == TS_FINAL) || (context == TS_MEDIAL)) ? 0xfefc : 0xfefb; /* lam with alef (final:isolated) */
        break;

    default:
        ligature = ((context == TS_FINAL) || (context == TS_MEDIAL)) ? 0xfefc : 0xfefb; /* lam with alef (final:isolated) */
        break;
    }
    return ligature;
}


static TsBool
isLam(TsUInt32 character)
{
    switch(character)
    {
    case 0x0644: /* ARABIC LETTER LAM */
        return TRUE;
    default:
        return FALSE;
    }
}


static TsBool
isAlef(TsUInt32 character)
{
    switch(character)
    {
    case 0x0622: /* ARABIC LETTER ALEF WITH MADDA ABOVE */
    case 0x0623: /* ARABIC LETTER ALEF WITH HAMZA ABOVE */
    case 0x0625: /* ARABIC LETTER ALEF WITH HAMZA BELOW */
    case 0x0627: /* ARABIC LETTER ALEF */
    case 0x0671: /* ARABIC LETTER ALEF WASLA */
    case 0x0672: /* ARABIC LETTER ALEF WITH WAVY HAMZA ABOVE */
    case 0x0673: /* ARABIC LETTER ALEF WITH WAVY HAMZA BELOW */
    case 0x0675: /* ARABIC LETTER HIGH HAMZA ALEF */
        return TRUE;
    default:
        return FALSE;
    }
}


static TsUInt8
getArabicDiacriticSortOrder(TsUInt32 inputChar)
{
    TsUInt8 diacriticSortOrder;
    TsUInt16 diacriticCharacter;
    TsInt32 lower, middle, upper;
    
    diacriticSortOrder = 0;
    if(inputChar < 0xFFFF)
    {
        diacriticCharacter = (TsUInt16)inputChar;
        /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
        lower = - 1;
        upper = ARABIC_DIACRITICS_ENTRIES;
        while(lower+1 != upper)
        {
            middle = TS_INT32_DIV2(lower + upper);
            if(arabicDiacriticsSortOrderTable[middle].diacriticCharacter < diacriticCharacter)
                lower = middle;
            else
                upper = middle;
        }
        if((upper < ARABIC_DIACRITICS_ENTRIES) && (arabicDiacriticsSortOrderTable[upper].diacriticCharacter == diacriticCharacter))
        {
            diacriticSortOrder = arabicDiacriticsSortOrderTable[upper].diacriticSortOrder;
        }

    }
    return diacriticSortOrder;
}


static void
sortRunOfArabicDiacritics(TS_CONST TsShaperText *shaperText, TsInt32 runStartIndex, TsInt32 runEndIndex, TsInt32 idxInc)
{
    TsInt32 i, j;
    TsUInt8 sortOrder1, sortOrder2;
    

    for(i=runEndIndex; i != runStartIndex; i -= idxInc)
    {
        for (j=runStartIndex; j != i; j += idxInc)
        {
            sortOrder1 = getArabicDiacriticSortOrder(shaperText->textInfoArray[j].character);
            sortOrder2 = getArabicDiacriticSortOrder(shaperText->textInfoArray[j + idxInc].character);
            if (sortOrder1 > sortOrder2)
            {
                TsShaperText_swapCharacters(shaperText, j, (j+idxInc));
            }
        }
    }
}

static void
reorderArabicDiacritics(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement)
{
    TsInt32 index;
    TsInt32 runStartIndex, runEndIndex;
    
    index = startIndex;
    while (index != (endIndex + indexIncrement))
    {
        if(getArabicDiacriticSortOrder(shaperText->textInfoArray[index].character) != 0)
        {
            runStartIndex = index;
            /* find end of run of diacritics */
            while((index != (endIndex + indexIncrement)) && (getArabicDiacriticSortOrder(shaperText->textInfoArray[index].character) != 0))
            {
                index += indexIncrement;
            }
            index -= indexIncrement;
            runEndIndex = index;
            sortRunOfArabicDiacritics(shaperText, runStartIndex, runEndIndex, indexIncrement);
        }
        index += indexIncrement;
    }
}


TsResult
TsShaper_shapeArabic(TsShaperText *shaperText,
#ifndef TS_NO_OPENTYPE
                     TS_CONST TsOtLayout *openTypeTables,
#endif
    TsInt32 start, TsInt32 end, TsShaperFont *shaperFont, TsBool bidiDisabled, TsInt32 *totalArrayGrowth)
{
    TsUInt8 state, action;
    TsInt32 index, glyphDescIndex;
    TsJoiningType joinType;
    TsLength arrayGrowth, originalEnd;
    TsInt32 startIndex, endIndex, indexIncrement;
    TsInt32 prevNonMarkIndex;
    TsBool fontHasGSUB;
    TsUInt8 bidiLevel;
    TsResult result;

    /*lint -e1776 Info -- Converting a string literal to void * is not const safe */
    TS_ASSERT(end >= start);
    /*lint +e1776 */

    state = 0;
    *totalArrayGrowth = 0;

    fontHasGSUB = FALSE;
#ifndef TS_NO_OPENTYPE
    /* if bidi is disabled, OpenType ligatures substitutions will not work correctly, so disable OpenType for Arabic */
    if (bidiDisabled)
        openTypeTables = NULL;
    
    if((openTypeTables != NULL) && (TsOtLayout_hasGSUB(openTypeTables)))
        fontHasGSUB = TRUE;
#else
    TS_UNUSED_PARAMETER(bidiDisabled);
#endif
    
    /* If the run starts with a ZWJ, the ZWJ may have the previous run's bidi
       level, so check the next character's bidi level (or the last character's,
       whichever comes first) */
    if(shaperText->textInfoArray[start].character != TS_CHAR_ZWJ)
        bidiLevel = shaperText->textInfoArray[start].bidiLevel;
    else
        bidiLevel = shaperText->textInfoArray[MIN(start+1,end)].bidiLevel;

    /* determine direction based on level, even = LTR, odd = RTL */
    if(TS_IS_ODD(bidiLevel))
    {
        /* odd means RTL so we go in logical order */
        startIndex = start;
        endIndex = end;
        indexIncrement = 1;
    } else
    {
        /* even means forced LTR so we go in reverse order */
        startIndex = end;
        endIndex = start;
        indexIncrement = -1;
    }

    originalEnd = end;
    prevNonMarkIndex = startIndex;
    
    /* Note: We don't need to change directions (via indexIncrement) for reorderArabicDiacritics(),
             though it could be run in the other direction, should we ever need that: */
    reorderArabicDiacritics(shaperText, start, end, 1);
    
    for (index = startIndex; index != (endIndex + indexIncrement); index += indexIncrement)
    {
        joinType = TsUnicode_getJoiningType(shaperText->textInfoArray[index].character);

        /* Note: see notes above arabicStateTable[] regarding the addition of
                 three "final character" states to the state table which
                 correspond directly to the original three states */
        if (index == endIndex)
        {
            state += FINAL_CHAR_STATE_OFFSET;
        }

        if (state > 5)
            return TS_ERR; /* array bound out of range */

        action = arabicStateActionTable[state][joinType];
        state = arabicStateTable[state][joinType];

        /* we fill in the presentation forms glyphs - these will be overwritten if OT layout is present */

        /* starting assumptions to simplify cases: */
        shaperText->textInfoArray[index].context = TS_ISOLATED;
        glyphDescIndex = index;

        switch(action)
        {
        case 0: /* output current character as is */
            break;

        case 1: /* output isolated form */
            break;

        case 2: /* output initial form */
            shaperText->textInfoArray[glyphDescIndex].context = TS_INITIAL;
            break;

        case 3: /* output medial form */
            shaperText->textInfoArray[glyphDescIndex].context = TS_MEDIAL;
            break;

        case 4: /* change previous to final and output current as is */
            glyphDescIndex = prevNonMarkIndex;
            shaperText->textInfoArray[glyphDescIndex].context = TS_FINAL;
            break;

        case 5: /* change previous to separate and output current as is */
            glyphDescIndex = prevNonMarkIndex;
            shaperText->textInfoArray[glyphDescIndex].context = TS_ISOLATED;
            break;

        case 6: /* output current character as final */
            shaperText->textInfoArray[glyphDescIndex].context = TS_FINAL;
            break;

        default: /* output current character as is */
            break;
        }

        /* perform lam-alef ligature substitution if this font does not have OpenType GSUB tables */
        /* Note: OpenType fonts like "Akhbar for Pashto" will perform the
                 ligation themselves and will show a missing character glyph if
                 you try to substitute a Presentation Forms B lam-alef ligature. */
        if((!fontHasGSUB) && isAlef(shaperText->textInfoArray[index].character))
        {
            glyphDescIndex = prevNonMarkIndex;

            if(isLam(shaperText->textInfoArray[glyphDescIndex].character))
            {
                /* look up the character for this LAM-ALEF */
                /* replace the original LAM character with the LAM-ALEF character: */
                shaperText->textInfoArray[glyphDescIndex].character = getLamAlefForm(shaperText->textInfoArray[index].character, shaperText->textInfoArray[glyphDescIndex].context);
                /* replace the original ALEF glyph with a NOP: */
                shaperText->textInfoArray[index].character = TsUnicode_NOP;
                
                /* make this ligature into one grapheme cluster */
                shaperText->textInfoArray[glyphDescIndex].boundaryFlags &= ~TS_GRAPHEME_END;
                shaperText->textInfoArray[index].boundaryFlags &= ~TS_GRAPHEME_START;
                if(glyphDescIndex + indexIncrement != index)
                {
                    TsInt32 ligIndex;
                    for(ligIndex = (glyphDescIndex + indexIncrement); ligIndex != index; ligIndex += indexIncrement)
                    {
                        shaperText->textInfoArray[ligIndex].boundaryFlags &= ~(TS_GRAPHEME_START|TS_GRAPHEME_END);
                    }
                }
            }
        }

        if(!TsUnicode_isNonSpacing(shaperText->textInfoArray[index].character))
        {
            prevNonMarkIndex = index;
        }
    }
    if (!fontHasGSUB)
    {
        for (index = startIndex; index != (endIndex + indexIncrement); index += indexIncrement)
        {
            shaperText->textInfoArray[index].character = getPresentationForm(shaperText->textInfoArray[index].character, shaperText->textInfoArray[index].context);
        }
    }

    result = TsShaperFont_mapChars(shaperFont, shaperText, start, end, FALSE, &arrayGrowth);
    TS_CHECK_RESULT(result);
    end += arrayGrowth;

#ifndef TS_NO_OPENTYPE
    if (openTypeTables != NULL)
    {
        index = end;
        while ((shaperText->textInfoArray[index].character == TS_CHAR_SPACE) && (index >  start))
            index --;

        /* shape the non-space text */
        arrayGrowth = 0;
        result = TsShaper_doOpenTypeProcessing(shaperText, start, index, openTypeTables, shaperFont, &arrayGrowth);
        TS_CHECK_RESULT(result);
        index += arrayGrowth;
        end += arrayGrowth;

        /* shape any trailing spaces separately to take advantage of OpenType glyph caching */
        if(index < end)
        {
            arrayGrowth = 0;
            result = TsShaper_doOpenTypeProcessing(shaperText, index + 1, end, openTypeTables, shaperFont, &arrayGrowth);
            TS_CHECK_RESULT(result);
            end += arrayGrowth;
        }
    }
#endif
    *totalArrayGrowth = (end - originalEnd);
    return result;
}

#endif /* TS_NO_ARABIC */

