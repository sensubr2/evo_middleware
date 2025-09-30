/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef ATM_TEST_DPE_PROFILE_DEFINITIONS_H
#define ATM_TEST_DPE_PROFILE_DEFINITIONS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "atm_test_input_tpm.h"
#include "atm_test_input_pam.h"
#include "atm_test_input_ca_data.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*CA attributes: 1-9    */
/*HE attributes: 10-19*/
/*none: 100-> up         */


/* Attribute definition tables schema */
/*	data_source, data_type,	attribute_id, verifier_id, start_location, length, default_number */

/*CA only*/
static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_RecordList1[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   2, ATM_TEST_INPUT_CA_REGION_BITS, 24, 1,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,	  3, ATM_TEST_INPUT_CA_REGION_BITS, 25, 7,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  4, ATM_TEST_INPUT_CA_REGION_BITS, 16, 16, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  5, ATM_TEST_INPUT_CA_SERVICE_ID,   0, 0,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0,  0} /* Last Row */
};

/*CA & HE*/
static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_RecordList2[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   2, ATM_TEST_INPUT_CA_REGION_BITS, 24, 1,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,	  3, ATM_TEST_INPUT_CA_REGION_BITS, 25, 7,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  4, ATM_TEST_INPUT_CA_REGION_BITS, 16, 16, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  5, ATM_TEST_INPUT_CA_SERVICE_ID,   0, 0,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_8,   10, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_16,  11, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_32,  12, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_BOOL,    13, 0, 0, 0, 1},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0,  0} /* Last Row */
};

static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_RecordList3[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   2, ATM_TEST_INPUT_CA_REGION_BITS, 24, 1,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,	  3, ATM_TEST_INPUT_CA_REGION_BITS, 25, 7,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  4, ATM_TEST_INPUT_CA_REGION_BITS, 16, 16, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_16,  5, ATM_TEST_INPUT_CA_SERVICE_ID,   0, 0,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_8,   10, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_16,  11, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_32,  12, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_BOOL,    13, 0, 0, 0, 1},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0,  0} /* Last Row */
};

/* For Corrupted ADT Test - Attributes 1, 12 are corrupted */
static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_CorruptedRecordListFail[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_8,   10, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_16,  11, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, 0x37						   ,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8,  0}, /* Corrupted Data Type */
	{ATM_TEST_INPUT_DATA_SOURCE_HE, 0x11						   ,  12, 0, 0, 0, 0}, /* Corrupted Data Type */
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_BOOL,    13, 0, 0, 0, 1},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0,  0} /* Last Row */
};

/* For Corrupted ADT Test - ADT is OK */
static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_CorruptedRecordListOk[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8,  0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_8,   10, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_16,  11, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_32,  12, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_BOOL,    13, 0, 0, 0, 1},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0,  0} /* Last Row */
};


/* HE Only for RNC's profile bit-offset reports */
static ATM_TEST_INPUT_ADT_RECORD ATM_TEST_ADT_RecordList4[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_8,   10, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_16,  11, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_INT_32,  12, 0, 0, 0, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_HE, ATM_TEST_INPUT_DATA_TYPE_BOOL,    13, 0, 0, 0, 1},
};


/* Target profiles tables schema */
/*	profile_id, expression, bit_offset */
/* a - attribute, b - bool, c - uint8_t(char), s - uint16_t(short), l - uint32_t(long) */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_RecordList[] = {
	/*ca only (region bits)*/
	{  1, "a1 c245 = a2 c1 = && a3 c1 = && a4 s62849 = &&", 0xff},
	/*ca only + attribute which does not exist - and*/
	{  2, "a1 c245 = a2 c1 = && a3 c1 = && a100 s62849 = &&", 0xff}, 
	/*ca only + attribute which does not exist - or*/
	{  3, "a1 c245 = a100 c1 = ||", 0xff}, 
	/*ca only, complex expressions*/
	{  4, "a1 c19 = a2 c0 = && a3 c7 = && a4 s4871 = &&", 0xff},
	{  5, "a1 c250 < a1 c245 >= && a3 a1 != && a1 c50 > &&", 0xff},
	{  6, "a1 c0 = b0 ! ||", 0xff},
	/*ca only - service id*/
	{  7, "a5 s1100 =", 0xff},
	{  8, "a5 s1020 >", 0xff},
	{  9, "a5 s1200 <", 0xff},
	{  10, "a5 s1064 >= a5 s1127 <= && a5 s1050 != &&", 0xff},
	/*ca + he - and*/
	{  11, "a1 c245 = a10 c2 = && a11 s4 = && a12 l6 = &&", 0xff}, 
	/*ca + he - or, simple*/
	{  12, "a1 c245 = a10 c2 = ||", 0xff}, 
	/*ca + he - and, includes HE bool (13)*/
	{  13, "a1 c245 = a10 c2 = && a11 s4 = && a12 l6 = && a13 b0 = &&", 0xff},
	/*ca: region bits & service id - or, simple*/
	{  14, "a1 c245 = a5 s1100 = ||", 0xff},
	/*ca: region bits & service id - and, simple*/
	{  15, "a1 c245 = a5 s1100 = &&", 0xff}, 
	{  16, "a13 b1 =", 0xff}, //HE attribute which is in ADT but not in PAM, should use default
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/*with HE attributes*/
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_RecordList1[] = {
	{  10, "a1 c245 = a2 c1 = && a3 c1 = && a4 s62849 = &&", 0xff},   
	{  11, "a1 c245  = a10 c2 = && a11 s4 = && a12 l6 = &&", 0xff},   
	{  12, "a1 c250 < a1 c245 >= && a3 a1 != && a1 c50 > &&", 0xff},
	{  13, "a1 c0 = b0 ! ||", 0xff},
	{  14, "a5 s1100 =", 0xff},
	{  15, "a5 s1020 >", 0xff},
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};


/* For Corrupted TPT Test - TPT Rule 1 is CorruptedFail */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_CorruptedRecordListFail[] = {
	{  1, "a10 g2 ="},   /* Corrupted data format 'g' */
	{  5, "a11 s4 ="},   
	{  9, "a12 l6 ="},   
	{  10, "a1 c245 ="},   
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* For Corrupted TPT Test - TPT is OK */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_CorruptedRecordListOk[] = {
	{  1, "a10 c2 ="},   
	{  5, "a11 s4 ="},   
	{  9, "a12 l6 ="},   
	{  10, "a1 c245 ="},   
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* For Corrupted TPT Test - TPT is OK Rules 1,10 are false*/
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_CorruptedRecordListOk1[] = {
	{  1, "a10 c3 ="},   
	{  5, "a11 s4 ="},   
	{  9, "a12 l6 ="},   
	{  10, "a1 c246 ="},   
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* HE attributes only for RNC's bit offset profile callback test */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_RecordList2[] = {
	{  1, "a10 c2 =", 0xff},   /* true, invalid */
	{  2, "a10 c2 =", 0x1},    /* true, valid */
	{  3, "a10 c3 =", 0xff},   /* false, invalid */
	{  4, "a10 c3 =", 0x2},    /* false, valid */
	{  5, "a11 s4 =", 0xff},   /* true, invalid */
	{  6, "a11 s4 =", 0x3},    /* true, valid */
	{  7, "a11 s5 =", 0xff},   /* false, invalid */
	{  8, "a11 s5 =", 0x4},    /* false, valid */
	{  9, "a12 l6 =", 0xff},   /* true, invalid */
	{ 10, "a12 l6 =", 0x5},    /* true, valid */
	{ 11, "a12 l7 =", 0xff},   /* false, invalid */
	{ 12, "a12 l7 =", 0x6},    /* false, valid */
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* HE attributes only for RNC's bit offset profile callback test */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_DEF_RecordList3[] = {
	{  1, "a10 c2 =", 0xff},   /* true, invalid */
	{  2, "a10 c3 =", 0x7},    /* false, valid */
	{  3, "a10 c2 =", 0xff},   /* true, invalid */
	{  4, "a10 c3 =", 0x2},    /* false, valid */
	{  5, "a11 s4 =", 0xff},   /* true, invalid */
	{  6, "a11 s4 =", 0x3},    /* true, valid */
	{  7, "a11 s5 =", 0xff},   /* false, invalid */
	{  8, "a11 s5 =", 0x4},    /* false, valid */
	{  9, "a12 l6 =", 0xff},   /* true, invalid */
	{ 10, "a12 l6 =", 0x5},    /* true, valid */
	{ 11, "a12 l7 =", 0xff},   /* false, invalid */
	{ 12, "a12 l7 =", 0x6},    /* false, valid */
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* Multi-TPTs Test Part 1 */
/* a - attribute, b - bool, c - uint8_t(char), s - uint16_t(short), l - uint32_t(long) */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_Part1_DEF_RecordList[] = {
	/*ca only (region bits)*/
	{  1, "a1 c245 = a2 c1 = && a3 c1 = && a4 s62849 = &&"},
	/*ca only + attribute which does not exist - and*/
	{  2, "a1 c245 = a2 c1 = && a3 c1 = && a100 s62849 = &&"}, 
	/*ca only + attribute which does not exist - or*/
	{  3, "a1 c245 = a100 c1 = ||"}, 
	/*ca only, complex expressions*/
	{  4, "a1 c19 = a2 c0 = && a3 c7 = && a4 s4871 = &&"},
	{  5, "a1 c250 < a1 c245 >= && a3 a1 != && a1 c50 > &&"},
	/*ca only - service id*/
	{  7, "a5 s1100 ="},
	{  8, "a5 s1020 >"},
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* Multi-TPTs Test Part 2 */
/* a - attribute, b - bool, c - uint8_t(char), s - uint16_t(short), l - uint32_t(long) */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_Part2_DEF_RecordList[] = {
	/*ca only, complex expressions*/
	{  6, "a1 c0 = b0 ! ||"},
	/*ca only - service id*/
	{  9, "a5 s1200 <"},
	{  10, "a5 s1064 >= a5 s1127 <= && a5 s1050 != &&"},
	/*ca + he - and*/
	{  11, "a1 c245 = a10 c2 = && a11 s4 = && a12 l6 = &&"}, 
	/*ca + he - or, simple*/
	{  12, "a1 c245 = a10 c2 = ||"}, 
	/*ca + he - and, includes HE bool (13)*/
	{  13, "a1 c245 = a10 c2 = && a11 s4 = && a12 l6 = && a13 b0 = &&"},
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* Multi-TPTs Test Part 3 */
/* a - attribute, b - bool, c - uint8_t(char), s - uint16_t(short), l - uint32_t(long) */
static ATM_TEST_INPUT_TPT_RECORD ATM_TEST_TPT_Part3_DEF_RecordList[] = {
	/*ca: region bits & service id - or, simple*/
	{  14, "a1 c245 = a5 s1100 = ||"},
	/*ca: region bits & service id - and, simple*/
	{  15, "a1 c245 = a5 s1100 = &&"}, 
	{  16, "a13 b1 ="}, //HE attribute which is in ADT but not in PAM, should use default
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* CA DATA */
static ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD	ATM_TEST_CA_SERVICE_IDS_DEF_data[] = {
	{0, 	ATM_TEST_INPUT_CA_DATA_PATTERN_ID_2},
	{1000,  ATM_TEST_INPUT_CA_DATA_PATTERN_ID_1},
	{0,		ATM_TEST_INPUT_CA_DATA_PATTERN_ILLEGAL}
};

static ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	ATM_TEST_CA_REGION_BITS_DEF_data_1[] = {
/* start_location,	length, val*/
	{16,			8,		245},
	{24,			1,		1},
	{25,			7,		1},
	{0,				0,		0}	
};	

static ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	ATM_TEST_CA_REGION_BITS_DEF_data_2[] = {
/* start_location,	length, val*/
	{16,			8,		19},
	{24,			1,		0},
	{25,			7,		7},
	{0,				0,		0}	
};	

/* Profile Attribute Message */
static ATM_TEST_INPUT_PAM_RECORD ATM_TEST_PAM_data1[] = {
	{10, 0x2},			/*uint8*/				
	{11, 0x4},			/*uint16*/				
	{12, 0x6},			/*uint32*/
    {13, 0x0},			/*bool*/
	{ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}	/* Last Row */
};

/*todo*/
static ATM_TEST_INPUT_PAM_RECORD ATM_TEST_PAM_data2[] = {
	{10, 0x2},			/*uint8*/				
	{11, 0x4},			/*uint16*/				
	{12, 0x6},			/*uint32*/
	{ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}	/* Last Row */
};

/*Empty Profile Attribute Message */
static ATM_TEST_INPUT_PAM_RECORD ATM_TEST_PAM_empty[] = {
	{ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}	/* Last Row */
};


/* Quota management table.
	bool	 extendedQuotaFlag;
    uint8_t  quotaId;
    uint16_t maxAssets;
    uint16_t maxCampaigns;

    The campaign used is BaseCampaign_6, this contains 4 assets. A manifest
    containing 5 instances of BaseCampaign_6 is created.  Each of the 5 campaigns
    in this manifest unique campiagn id and has a quotaId that matches one of the
    quota ids in ATM_TEST_QMT_Table1 (the table below).
*/
static ATM_TEST_INPUT_QMT_RECORD ATM_TEST_QMT_Table1[] =
{
/*  extendedQuotaFlag, quotaId, maxAssets, maxCampaigns */
    {              1U,      1U,       10U,           2U},
    {              1U,      2U,        4U,           2U},
    {              1U,      3U,    0xFFFF,       0xFFFF},
    {              0U,      4U,    0xFFFF,       0xFFFF},
    {              1U,      5U,    0xFFFF,       0xFFFF},
    {0U,ATM_TEST_INPUT_DATA_TYPE_ILLEGAL,0U,0U},          /* Table end marker. */
};


static ATM_TEST_INPUT_QMT_RECORD ATM_TEST_QMT_Table2[] =
{
/*  extendedQuotaFlag, quotaId, maxAssets, maxCampaigns */
    {              0U,      1U,       10U,          2U},
    {              0U,      2U,       4U,           2U},
    {              1U,      3U,    0xFFFF,       0xFFFF},
    {              0U,      4U,    0xFFFF,       0xFFFF},
    {              1U,      5U,    0xFFFF,       0xFFFF},
    {0U,ATM_TEST_INPUT_DATA_TYPE_ILLEGAL,0U,0U},          /* Table end marker. */
};


static ATM_TEST_INPUT_QMT_RECORD ATM_TEST_QMT_Table_no_data[] =
{
/*  extendedQuotaFlag, quotaId, maxAssets, maxCampaigns */
    {0U,ATM_TEST_INPUT_DATA_TYPE_ILLEGAL,0U,0U},          /* Table end marker. */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* ATM_TEST_DPE_PROFILE_DEFINITIONS_H */

