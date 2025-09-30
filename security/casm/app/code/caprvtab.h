/******************************************************************************
	CaPrvTab.H - typedefs & #defines for private tables

*******************************************************************************/
#ifndef _PRIVATE_H
#define _PRIVATE_H


#define CLIENT_MULTI_PRICING

#define MAX_PRIVATE_DESCRIPTOR_SIZE                     (185)
#define MAX_SPEND_LIMIT_STR                             (30)
#define MAX_EVENT_NAME                                  (62)
#define MAX_PRICE_SYMBOL                                (4)
#define MAX_PRICE_STR                                   (10)

#define PT_APPLICATION_VERSION_NUMBER                   (0x0001)
#define PT_REGULAR                                      (0)
#define PT_URGENT                                       (1)
#define PT_NO_PRIORITY                                  (100) /*  when in queue, indicates that slot is empty */

#define LOT_DESCRIPTOR_TAG                              (0x80)
#define FECM_DESCRIPTOR_TAG                             (0x81)

#define CURRENCY_DESCRIPTOR_TAG                         (0x82)

#define PROMO_EIT_POINTER_DESCRIPTOR_TAG                (0x83)
#define PROMO_EIT_PAYLOAD_DESCRIPTOR_TAG                (0x84)
#define PROMO_NVOD_TIME_SHIFTED_PAYLOAD_DESCRIPTOR_TAG  (0x86)
#define CURRENCY_FORMAT_DESCRIPTOR_TAG                  (0x87)
#define PRICING_DESCRIPTOR_TAG                          (0x88)
#define TABLE_VERSION_NUMBER_DESCRIPTOR_TAG             (0x85)

#define LOT_TABLE_ID                                    (0x90)
#define CURRENCY_TABLE_ID                               (0x91)
#define PROMO_TABLE_ID                                  (0x92)
#define MULTI_PRICING_TABLE_ID                          (0x93)
#define FIRST_FECM_TABLE_ID                             (0xb0)
#define EIT_PF_TABLE_ID                                 (0x4E)
#define PT_ID_NO_TABLE                                  (0xff)
#define TABLE_VERSION_NUMBER_DESCRIPTOR_SIZE            (1)

#define SIZEOF_LOT_DESCRIPTOR                           (4)

#define CURRENCY_SYMBOL_SIZE                            (4)

#ifdef CLIENT_MULTI_PRICING
#define MAX_SYMBOL_CHARS                                (4)
#define MAX_TOKENS_IN_PRICE_DESCRIPTOR                  (24)
#define SIZEOF_CURRENCY_FORMAT_DESCRIPTOR               (8 + (2*MAX_SYMBOL_CHARS)) /* excludes tag and length */
#define SIZEOF_TOKEN_AND_VALUE                          (5) /* size of these elements in price descriptor in bytes */
#define SIZEOF_PRICE_DESCRIPTOR                         (SIZEOF_TOKEN_AND_VALUE * MAX_TOKENS_IN_PRICE_DESCRIPTOR) /* excludes tag and length */
#endif

/*  definitions for promo_flags in PROMO_EIT_POINTER_DESCRIPTOR */
#define PROMO_EIT_PAYLOAD_DESCRIPTOR_EXISTS             (0x8)
#define PROMO_NVOD_TIME_SHIFTED_EVENT                   (0x2)
#define PROMO_NVOD_REFERENCE_EVENT                      (0x1)

#define SIZEOF_PROMO_EIT_POINTER_DESCRIPTOR               (14)
#define SIZEOF_PROMO_EIT_PAYLOAD_DESCRIPTOR               (5 + MAX_EVENT_NAME)
#define SIZEOF_PROMO_NVOD_TIME_SHIFTED_PAYLOAD_DESCRIPTOR (14)

typedef struct
{
    UBYTE   user_byte_1;
    UBYTE   user_byte_2;
    UBYTE   user_byte_3;
    UBYTE   user_byte_4;
    UBYTE   user_byte_mask;
}INNER_DESC;

typedef struct _PT_TABLE_INFO
{
	UBYTE                  table_id;
	USHORT                 table_id_extension_1;
	USHORT                 table_id_extension_2;
	USHORT                 table_id_extension_3;
    TABLE_ID_COMBINATIONS   sub_table_id_mask;
} PT_TABLE_INFO;

typedef struct _PL_PDT_EVENT
{
    PT_TABLE_INFO *table;
}PL_PDT_EVENT;

#ifdef WINDOWS_SIMULATION
typedef enum
#else /*  add packed definition */
typedef packed enum
#endif
{
	LOT,
	FECM,
	SHARED_FECM,
	CHANNEL_LOGO_LIST,
	CHANNEL_LOGO_BITMAPS,
	CURRENCY,
	TIME_OFFSET,
	PROMO,
	MULTI_PRICING,
	PT_TYPE_LAST = MULTI_PRICING,
	PT_NO_TABLE = 0xff
} PT_TYPE;


/* *********************      LIST OF TABLES       ********************* */

typedef struct _LOT_DESCRIPTOR
{
    USHORT transponder_id; /*  not_used, set to 0xffff */
	UBYTE  private_table_id;
	UBYTE  current_version;
} LOT_DESCRIPTOR;

/* for LOT, structure of table is as follows:

table_id:               LOT_TABLE_ID
table_id_extension_1    APPLICATION_PRIVATE_TABLE_VERSION_NUMBER (set at compile time)
table_id_extension_2    PT_NOT_USED
table_id_extension_3    PT_NOT_USED

OUTER DESCRIPTORS
descriptor_tag          TABLE_VERSION_NUMBER_DESCRIPTOR_TAG
descriptor_size         TABLE_VERSION_NUMBER_DESCRIPTOR_SIZE
descriptor              Lot version number

PAYLOAD
user_byte_1             PRIVATE_TABLE_TYPE
user_byte_2             PRIVATE_TABLE_TYPE
user_byte_3             PT_NOT_USED (CASID for FECMs)
user_byte_4             PT_NOT_USED (CASID for FECMs)

INNER DESCRIPTORS
descriptor_tag          LOT_DESCRIPTOR_TAG
descriptor_size         SIZEOF_LOT_DESCRIPTOR
descriptor              LOT_DESCRIPTOR;

*/

/* *********************      FECMS       ********************* */


/* for FECM, structure of table is as follows:

table_id:               as defined in LOT in payload in appropriate descriptor
table_id_extension_1    event id
table_id_extension_2    service id
table_id_extension_3    original network id

OUTER DESCRIPTORS
** not used ??? **

PAYLOAD
user_byte_1             PT_NOT_USED
user_byte_2             PT_NOT_USED
user_byte_3             PT_NOT_USED
user_byte_4             PT_NOT_USED

INNER DESCRIPTORS
descriptor_tag          FECM_DESCRIPTOR_TAG
descriptor_size         ????? (FECM_DESCRIPTOR_SIZE)
descriptor              ????? (FECM_DESCRIPTOR)

*/

/* *********************    SHARED FECMS       ********************* */


/* for SHARED FECMs, structure of table is as follows:

table_id:               as defined in LOT in payload in appropriate descriptor
table_id_extension_1    fecm id
table_id_extension_2    PT_NOT_USED
table_id_extension_3    PT_NOT_USED
sub_table_type;         ?????

OUTER DESCRIPTORS
** not used ??? **

PAYLOAD
user_byte_1             PT_NOT_USED
user_byte_2             PT_NOT_USED
user_byte_3             PT_NOT_USED
user_byte_4             PT_NOT_USED

INNER DESCRIPTORS
descriptor_tag          FECM_DESCRIPTOR_TAG
descriptor_size         ????? (FECM_DESCRIPTOR_SIZE)
descriptor              ????? (FECM_DESCRIPTOR)

*/

/* *********************    MULTIPLE CURRENCY       ********************* */


#ifdef CLIENT_MULTI_PRICING
/*
  Multiple Pricing Conversion

General Description:
--------------------

    The appropriate Multi pricing table is found by filtering on table_id_extension_1, this must
    match the card's currency_id. This table then contains two descriptors, the currency format descriptor
    and the price descriptor. These two descriptors enable the token value from the (f)ecm to be converted
    into a real price.

	Here's a description of the improved flexibility:
    Let's make some assumptions for the sake of clarity:
    1 Assume that movies are the "baseline" if you like, that has equivalent value in multiple countries.
    2 There are two currencies: Mexican and Colombian Pesos
    3 Mexicans love boxing, but hate football. Jorge Alvarez vs Prince Naseem Hamed (in my dreams).
    4 Colombians love football, but hate boxing. Colombia vs Argentina
    5 For clarity, I will show what happens if 1 Mexican Peso = 2 Colombian Peso.

    With the current system, set up for 1 token = 1 Mex. Peso; 1 token = 2 Col. Peso....

Scenario 1: Movies
	We sell movies for 100 tokens, so the price is
	100 Pesos in Mexico
	200 Pesos in Colombia

Scenario 2: Boxing:
	The Mexicans are mad on boxing, so we can charge them a fortune: 1000 tokens.
	1000 Pesos in Mexico,	excellent - loads of money!
	2000 Pesos in Colombia	Oh dear - no one bought it.

Scenario 3: Football
	The Colombians are mad on football & are prepared to pay 1000 tokes:
	1000 Pesos in Mexico	Oh dear - another flop
	2000 Pesos in Colombia	Great.

So you can see the basic problem.

Now if ECMs & FECMs had infinite payload, this problem could be circumvented by using lots of
blackouts (although the card would probably run out of processing time). However, that is not the case.

SO what we've done is this.....
	Tokens are no longer a direct "value" indicator, but rather a tag value (however, the guidance is
    that the "general" value of tokens should remain sensible - more on that later).

With the new system, we could set up the following matrix

Token	Mexico	Colombia
100	    100	    200
1000	1000	500
1001	500	    1000

So then the result of the same exercise above would be that the boxing and football can be charged at
differentially lower prices if the viewer is in a market that would not pay the higher price.

The LOT has been removed. Originally, it provided an indirection mechanism so that the table_ids
did not have to be hard-coded. However, this would only ever have been any use for the
FECM table when used for Simulcrypt. As there is no prospect of that whatever for the Ikonic software,
there is no real need for the LOT any more. The last element was to fix the table_ids for the FECM table,
which has been done (always on 0xB0).

EPG_Params table is defunkt - no problem with re-using the table_id.

The currency strings were only modified because a possible need was recognized for the use of character set
selection bytes. This led to the 4 bytes transmitted being too small, so rather than increasing that,
the size was made variable. However, it is reasonable to place a constraint on the length of each
(e.g. 5 bytes).

Price descriptors are also in the outer descriptors loop in the multiple pricing table.

The FECM should always contain a legal token value. However, it is possible that the transmission does
not have correct integrity and then the question becomes: what to do about it? The preferred answer
was that if there is no entry for the token in the table, you can not make any assumption about what
it should have been, so don't try to sell it.

The final piece of the jigsaw is the self-limit that can be set in currency terms in the IRD,
but is actually stored as tokens in the card. This implies token <-> currency conversion of arbitrary amounts
which is outside the scope of the table of token & values transmitted. Hence the need for the nominal
conversion factor. This is the one and only place that the nominal conversion  factor is used in the IRD.
All event pricing follows this path:

	Read currency_id from the card
	Acquire MPT subtable for this currency_id
	Get (F)ECM for the event
	Get token price
	Look up value for that token price in the price_descriptors
	Format according to the formatting descriptor for the currency
	Display it!

Details on the Conversion from Tokens To Price
----------------------------------------------

It is required that token values be converted into local currency display format
for presentation to the subscriber during purchase and account status displays.

Conversion Function
Selling prices are presented to the consumer by looking up the value in tokens (t) returned from the
smart card in the price_conversion descriptor table. This lists arbitrary token values against true token
values. Provided a match is found this gives a true value in tokens (T) which is converted to a price.

Card Tokens (t) = Token from smart card (0 to 65535)
Tokens (T) = value from smart card after being converted using price_conversion descriptor

Conversion factor (F) = a positive real number to convert from tokens to
smallest currency units (i.e. cents, pennies, etc.)

Decimal Position (D) = a number of decimal places to be displayed. (e.g. 0, 1, 2 or 3)

The calculation of the parameters to be placed in the currency_descriptor is now given:
exponent (E) = - int ( ln ( 65535 / F ) / ln ( 2 ) )
mantissa (M) = int ( F / 2 ^ E )

The on screen display seen by the subscriber is calculated in the STB as shown:
V = int ( ( T * M * 2 ^ E * 2 + 1 ) / 2 )
and displayed with D digits following the decimal_char.

Tables and descriptors
----------------------

table_id:               MULTI_PRICING_TABLE_ID
table_id_extension_1    Currency_id (from the smart card)
table_id_extension_2    PT_NOT_USED
table_id_extension_3    PT_NOT_USED

OUTER DESCRIPTORS
descriptor_tag          CURRENCY_FORMAT_DESCRIPTOR_TAG
descriptor_size         SIZEOF_CURRENCY_FORMAT_DESCRIPTOR
descriptor              CURRENCY_FORMAT_DESCRIPTOR

descriptor_tag          PRICE_DESCRIPTOR_TAG
descriptor_size         SIZEOF_PRICE_DESCRIPTOR
descriptor              PRICE_DESCRIPTOR


Currency Format Descriptor

Syntax	            No. of bits
currency_format_descriptor{
	descriptor_tag	        8	(0x87)
	descriptor_length	    8
    left_symbol_length      8
    for (i=0; i<N; i++ {        i<=4
      left_symbol_char      8
    }
    for (j=0; j<N; j++ {        j<=4
      right_symbol_char     8
    }
	thousands_char	        8
	decimal_char	        8
	decimal_places          8
	exponent	            8
	mantissa	            16
}

Syntax	            No. of bits
price_descriptor{
	descriptor_tag	        8	(0x88)
	descriptor_length	    8
    for (i=0; i<N; i++ {        N<=24
	token       	        8
	value       	        8
    }
}

Semantics:
exponent: This 8 bit field defines the value of the exponent (to base 2) of the conversion factor.
mantissa: This 16 bit field defines the mantissa value of the conversion factor.
          currency_adjusted_value = value * mantissa * 2^ exponent

decimal_places this defines the position to put the decimal point from the r.h. side.

decimal_char: This 8-bit field defines the character to be used to display the decimal place.
The value 0x00 shall be used to signal that no decimal character shall be displayed.
(Used when decimal_places is 0).

thousands_char: This 8-bit field defines the character to be used to display the thousands
separator, event 3 digits before the decimal point. The value 0x00 shall be used to signal
that no thousands character shall be displayed.

left_symbol_char: This field 5 chars max defines the characters to be displayed to the left
of the numeric part of the value.

right_symbol_char: This field 5 chars max defines the characters to be displayed to the right
of the numeric part of the value.

token - match the price in units from the (f)ecm to one of these to get the real price in units

value - the real price in units for the particular event
*/

/* These structures do not map exactly to the private table structure,
   hence SIZEOF_CURR... is different to the size of this structure
 */

typedef struct _CURRENCY_FORMAT_DESCRIPTOR
{
        USHORT mantissa;
        BYTE exponent;
        BYTE decimal_places;
        UBYTE thousands_char;
        UBYTE decimal_char;
        UBYTE pre_symbol[MAX_SYMBOL_CHARS + 1]; /* allow one extra char for the null terminator */
        UBYTE post_symbol[MAX_SYMBOL_CHARS + 1];
} CURRENCY_FORMAT_DESCRIPTOR;

typedef struct _PRICE_DESCRIPTOR
{
        UBYTE num_tokens;
        USHORT token[MAX_TOKENS_IN_PRICE_DESCRIPTOR];     /* value from (f)ecm */
        ULONG value[MAX_TOKENS_IN_PRICE_DESCRIPTOR];     /* actual value */
} PRICE_DESCRIPTOR;
#endif /* CLIENT_MULTI_PRICING */


#if !defined(CLIENT_MULTI_PRICING) || defined (DATA_GEN) /* old method */

/* for MULTIPLE CURRENCYs, structure of table is as follows:

table_id:               CURRENCY_TABLE_ID
table_id_extension_1    APPLICATION_PRIVATE_TABLE_VERSION_NUMBER (set at compile time)
table_id_extension_2    PT_NOT_USED
table_id_extension_3    PT_NOT_USED

OUTER DESCRIPTORS
descriptor_tag          TABLE_VERSION_NUMBER_DESCRIPTOR_TAG
descriptor_size         TABLE_VERSION_NUMBER_DESCRIPTOR_SIZE
descriptor              Currency version number

PAYLOAD
user_byte_1             CURRENCY_TYPE
user_byte_2             CURRENCY_TYPE
user_byte_3             PT_NOT_USED
user_byte_4             PT_NOT_USED

INNER DESCRIPTORS
descriptor_tag          CURRENCY_DESCRIPTOR_TAG
descriptor_size         SIZEOF_CURRENCY_DESCRIPTOR
descriptor              CURRENCY_DESCRIPTOR

*/

typedef struct _CURRENCY_DESCRIPTOR
{
	USHORT	conversion_factor;
	UBYTE  symbol[CURRENCY_SYMBOL_SIZE];
	BYTE   exponent;
} CURRENCY_DESCRIPTOR;

#define SIZEOF_CURRENCY_DESCRIPTOR 7
#endif /* !CLIENT_MULTI_PRICING  or data gen which needs to generate both tables */

/* *********************    PROMO       ********************* */

/* for PROMOs, structure of table is as follows:

table_id:               PROMO_TABLE_ID
table_id_extension_1    APPLICATION_PRIVATE_TABLE_VERSION_NUMBER (set at compile time)
table_id_extension_2    PROMO_ID
table_id_extension_3    PT_NOT_USED

OUTER DESCRIPTORS
*** not used ***

PAYLOAD
user_byte_1             PT_NOT_USED
user_byte_2             PT_NOT_USED
user_byte_3             PT_NOT_USED
user_byte_4             PT_NOT_USED

INNER DESCRIPTORS
descriptor_tag          PROMO_EIT_POINTER_DESCRIPTOR_TAG
descriptor_size         SIZEOF_EIT_POINTER_DESCRIPTOR
descriptor              PROMO_EIT_POINTER_DESCRIPTOR

(optional, if flag PROMO_EIT_PAYLOAD_DESCRIPTOR_EXISTS is set)
descriptor_tag          PROMO_EIT_PAYLOAD_DESCRIPTOR_TAG
descriptor_size         SIZEOF_EIT_PAYLOAD_DESCRIPTOR
descriptor              PROMO_EIT_PAYLOAD_DESCRIPTOR

(optional, if flags PROMO_EIT_PAYLOAD_DESCRIPTOR_EXISTS & PROMO_NVOD_REFERENCE_EVENT are set)
descriptor_tag          PROMO_NVOD_TIME_SHIFTED_PAYLOAD_DESCRIPTOR_TAG
descriptor_size         SIZEOF_PROMO_NVOD_TIME_SHIFTED_PAYLOAD_DESCRIPTOR
descriptor              PROMO_NVOD_TIME_SHIFTED_PAYLOAD_DESCRIPTOR
*/

#define PT_WORD_NOT_USED    (0xffff)
#define PT_BYTE_NOT_USED    (0xff)

#endif  /* _PRIVATE_H */

