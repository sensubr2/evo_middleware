/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: Extraction functions
*  File Name           : EnqUtils.c
*  Author              : Ian Parsons
*  Originated          : 24 Mar 96
*
*  Description         : Functions to extract data from sections.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   ramaraom  $$Date:   Apr 02 2007 17:17:24  $
*
******************************************************************************/

/* Standard includes */
#include <ctype.h>

/* ANSI includes */
#include <time.h>
#include <string.h>

/* general includes */
#include "type.h"
#include "ucos.h"

#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apirtc.h"

#ifdef STBS
#include "extime.h"
#endif

/* intermodule includes */
#include "enqutils.h"
#include "rtc.h"
#include "core_cfg.h"
#include "dvb.h"
#include "type.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"

#define ASCII_ZERO                    ('0')
#define SECONDS_IN_MINUTE       (60)
#define MINUTES_IN_HOUR         (60)
#define SECONDS_IN_HOUR         (SECONDS_IN_MINUTE * MINUTES_IN_HOUR)

#define IsOdd(oDD_nUMBER) ((((UBYTE)oDD_nUMBER & 0x01) == 0x01))

const UBYTE BIT_VALUES[] = {128, 64, 32, 16, 8, 4, 2, 1};
const UBYTE BIT_MASK[]   = {0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE};

currency_struct iso_4217_currency_codes[183] = {
/*     AFGHANISTAN     ,     Afghani                                      */     {"AFN",971},
/*     ALBANIA     ,     Lek                                               */     {"ALL",8},
/*     ALGERIA     ,     Algerian Dinar                                      */     {"DZD",12},
/*     ANGOLA     ,     Kwanza                                             */     {"AOA",973},
/*     ARGENTINA     ,     Argentine Peso                                     */     {"ARS",32},
/*     ARMENIA     ,     Armenian Dram                                      */     {"AMD",51},
/*     ARUBA     ,     Aruban Guilder                                           */     {"AWG",533},
/*     AUSTRALIA     ,     Australian Dollar                                */     {"AUD",36},
/*     AZERBAIJAN     ,     Azerbaijanian Manat                             */     {"AZN",944},
/*     BAHAMAS     ,     Bahamian Dollar                                     */     {"BSD",44},
/*     BAHRAIN     ,     Bahraini Dinar                                    */     {"BHD",48},
/*     BANGLADESH     ,     Taka                                        */     {"BDT",50},
/*     BARBADOS     ,     Barbados Dollar                               */     {"BBD",52},
/*     BELARUS     ,     Belarussian Ruble                                 */     {"BYR",974},
/*     BELIZE     ,     Belize Dollar                                     */     {"BZD",84},
/*     BERMUDA     ,     Bermudian Dollar                              */     {"BMD",60},
/*     BHUTAN     ,     Ngultrum                                        */     {"BTN",64},
/*     BOLIVIA     ,     Boliviano                                       */     {"BOB",68},
/*                ,     Mvdol                                             */     {"BOV",984},
/*     BOSNIA AND HERZEGOVINA     ,     Convertible Marks              */     {"BAM",977},
/*     BOTSWANA     ,     Pula                                           */     {"BWP",72},
/*     BRAZIL     ,     Brazilian Real                                    */     {"BRL",986},
/*     BRUNEI DARUSSALAM     ,     Brunei Dollar                         */     {"BND",96},
/*     BULGARIA     ,     Bulgarian Lev                                  */     {"BGN",975},
/*     BURUNDI     ,     Burundi Franc                                    */     {"BIF",108},
/*     CAMBODIA     ,     Riel                                           */     {"KHR",116},
/*     CANADA     ,     Canadian Dollar                                   */     {"CAD",124},
/*     CAPE VERDE     ,     Cape Verde Escudo                            */     {"CVE",132},
/*     CAYMAN ISLANDS     ,     Cayman Islands Dollar                     */     {"KYD",136},
/*     CENTRAL AFRICAN REPUBLIC,         CFA Franc BEAC               */     {"XAF",950},
/*   Financial Community of Africa, CFA Franc BEAC             */ {"XOF",952},
/*     CHILE     ,     Chilean Peso                                      */     {"CLP",152},
/*          ,     Unidades de fomento                                    */     {"CLF",990},
/*     CHINA     ,     Yuan Renminbi                                       */     {"CNY",156},
/*     COLOMBIA     ,     Colombian Peso                                    */     {"COP",170},
/*          ,     Unidad de Valor Real                                    */     {"COU",970},
/*     COMOROS     ,     Comoro Franc                                      */     {"KMF",174},
/*     CONGO, THE DEMOCRATIC REPUBLIC OF                           */     {"CDF",976},
/*     COSTA RICA     ,     Costa Rican Colon                            */     {"CRC",188},
/*     CROATIA     ,     Croatian Kuna                                    */     {"HRK",191},
/*     CUBA     ,     Cuban Peso                                        */     {"CUP",192},
/*     CYPRUS     ,     Cyprus Pound                                    */     {"CYP",196},
/*     CZECH REPUBLIC     ,     Czech Koruna                            */     {"CZK",203},
/*     DENMARK     ,     Danish Krone                                  */     {"DKK",208},
/*     DJIBOUTI     ,     Djibouti Franc                                */     {"DJF",262},
/*     DOMINICAN REPUBLIC     ,     Dominican Peso                          */     {"DOP",214},
/*     EGYPT     ,     Egyptian Pound                                     */     {"EGP",818},
/*     EL SALVADOR     ,     El Salvador Colon                            */     {"SVC",222},
/*     ERITREA     ,     Nakfa                                               */     {"ERN",232},
/*     ESTONIA     ,     Kroon                                           */     {"EEK",233},
/*     ETHIOPIA     ,     Ethiopian Birr                                  */     {"ETB",230},
/* EUROPEAN UNION, Euro                                      */ {"EUR",978},
/*     FALKLAND ISLANDS,        Falkland Islands Pound                */     {"FKP",238},
/*     FIJI     ,     Fiji Dollar                                        */     {"FJD",242},
/*     Change Franc Pacifique     ,     CFP Franc                        */     {"XPF",953},
/*     GAMBIA     ,     Dalasi                                          */     {"GMD",270},
/*     GEORGIA     ,     Lari                                               */     {"GEL",981},
/*     GHANA     ,     Ghana Cedi                                        */     {"GHS",936},
/*     GIBRALTAR     ,     Gibraltar Pound                              */     {"GIP",292},
/*     GUATEMALA     ,     Quetzal                                         */     {"GTQ",320},
/*     GUINEA     ,     Guinea Franc                                      */     {"GNF",324},
/*     GUINEA-BISSAU     ,     Guinea-Bissau Peso                         */     {"GWP",624},
/*     GUYANA     ,     Guyana Dollar                                    */     {"GYD",328},
/*     HAITI     ,     Gourde                                              */     {"HTG",332},
/*     HONDURAS     ,     Lempira                                          */     {"HNL",340},
/*     HONG KONG     ,     Hong Kong Dollar                            */     {"HKD",344},
/*     HUNGARY     ,     Forint                                          */     {"HUF",348},
/*     ICELAND     ,     Iceland Krona                                    */     {"ISK",352},
/*     INDIA     ,     Indian Rupee                                     */     {"INR",356},
/*     INDONESIA     ,     Rupiah                                       */     {"IDR",360},
/*     INTERNATIONAL MONETARY FUND (I.M.F)     ,     SDR                  */     {"XDR",960},
/*     IRAN, ISLAMIC REPUBLIC OF     ,     Iranian Rial                */     {"IRR",364},
/*     IRAQ     ,     Iraqi Dinar                                        */     {"IQD",368},
/*     ISRAEL     ,     New Israeli Sheqel                              */     {"ILS",376},
/*     JAMAICA     ,     Jamaican Dollar                                   */     {"JMD",388},
/*     JAPAN     ,     Yen                                                */     {"JPY",392},
/*     JORDAN     ,     Jordanian Dinar                                   */     {"JOD",400},
/*     KAZAKHSTAN     ,     Tenge                                        */     {"KZT",398},
/*     KENYA     ,     Kenyan Shilling                                    */     {"KES",404},
/*     KOREA, NORTH (DPRK)     ,     North Korean Won                     */     {"KPW",408},
/*     KOREA, REPUBLIC OF     ,     Won                                   */     {"KRW",410},
/*     KUWAIT     ,     Kuwaiti Dinar                                    */     {"KWD",414},
/*     KYRGYZSTAN     ,     Som                                          */     {"KGS",417},
/*     LAO PEOPLE'S DEMOCRATIC REPUBLIC     ,     Kip                     */     {"LAK",418},
/*     LATVIA     ,     Latvian Lats                                    */     {"LVL",428},
/*     LEBANON     ,     Lebanese Pound                                    */     {"LBP",422},
/*          ,     Loti                                                 */     {"LSL",426},
/*     LIBERIA     ,     Liberian Dollar                                   */     {"LRD",430},
/*     LIBYAN ARAB JAMAHIRIYA     ,     Libyan Dinar                     */     {"LYD",434},
/*     LITHUANIA     ,     Lithuanian Litas                            */     {"LTL",440},
/*     MACAO     ,     Pataca                                             */     {"MOP",446},
/*     MACEDONIA, (FYROM)     ,     Denar                                 */     {"MKD",807},
/*     MADAGASCAR     ,     Malagasy Ariary                              */     {"MGA",969},
/*     MALAWI     ,     Kwacha                                          */     {"MWK",454},
/*     MALAYSIA     ,     Malaysian Ringgit                                 */     {"MYR",458},
/*     MALDIVES     ,     Rufiyaa                                        */     {"MVR",462},
/*     MALTA     ,     Maltese Lira                                     */     {"MTL",470},
/*     MAURITANIA     ,     Ouguiya                                       */     {"MRO",478},
/*     MAURITIUS     ,     Mauritius Rupee                              */     {"MUR",480},
/*     MEXICO     ,     Mexican Peso                                    */     {"MXN",484},
/*     Mexican Unidad de Inversion (UDI)                           */     {"MXV",979},
/*     MOLDOVA, REPUBLIC OF     ,     Moldovan Leu                      */     {"MDL",498},
/*     MONGOLIA     ,     Tugrik                                        */     {"MNT",496},
/*     MOROCCO     ,     Moroccan Dirham                                   */     {"MAD",504},
/*     MOZAMBIQUE     ,     Metical                                       */     {"MZN",943},
/*     MYANMAR     ,     Kyat                                             */     {"MMK",104},
/*     Namibia Dollar                                                */     {"NAD",516},
/*     NEPAL     ,     Nepalese Rupee                                     */     {"NPR",524},
/*     NETHERLANDS ANTILLES,
                Netherlands Antillian Guilder                  */     {"ANG",532},
/*     NEW ZEALAND     ,     New Zealand Dollar                           */     {"NZD",554},
/*     NICARAGUA     ,     Cordoba Oro                                    */     {"NIO",558},
/*     NIGERIA     ,     Naira                                             */     {"NGN",566},
/*     NORWAY     ,     Norwegian Krone                                   */     {"NOK",578},
/*     OMAN     ,     Rial Omani                                        */     {"OMR",512},
/*     Organisation of Eastern Caribbean States,
                      East Caribbean Dollar                     */     {"XCD",951},
/*     PAKISTAN     ,     Pakistan Rupee                                  */     {"PKR",586},
/*     PANAMA     ,     Balboa                                          */     {"PAB",590},
/*     PAPUA NEW GUINEA     ,     Kina                                  */     {"PGK",598},
/*     PARAGUAY     ,     Guarani                                        */     {"PYG",600},
/*     PERU     ,     Nuevo Sol                                        */     {"PEN",604},
/*     PHILIPPINES     ,     Philippine Peso                              */     {"PHP",608},
/*     POLAND     ,     Zloty                                             */     {"PLN",985},
/*     QATAR     ,     Qatari Rial                                        */     {"QAR",634},
/*     ROMANIA     ,     New Leu                                           */     {"RON",946},
/*     RUSSIAN FEDERATION     ,     Russian Ruble                        */     {"RUB",643},
/*     RWANDA     ,     Rwanda Franc                                      */     {"RWF",646},
/*     SAINT HELENA     ,     Saint Helena Pound                        */     {"SHP",654},
/*     SAMOA     ,     Tala                                               */     {"WST",882},
/*     SAO TOME AND PRINCIPE     ,     Dobra                             */     {"STD",678},
/*     SAUDI ARABIA     ,     Saudi Riyal                                 */     {"SAR",682},
/*     SERBIA     ,     Serbian Dinar                                     */     {"RSD",941},
/*     SEYCHELLES     ,     Seychelles Rupee                            */     {"SCR",690},
/*     SIERRA LEONE     ,     Leone                                      */     {"SLL",694},
/*     SINGAPORE     ,     Singapore Dollar                            */     {"SGD",702},
/*     SLOVAKIA     ,     Slovak Koruna                                  */     {"SKK",703},
/*     SOLOMON ISLANDS     ,     Solomon Islands Dollar                  */     {"SBD",90},
/*     SOMALIA     ,     Somali Shilling                                   */     {"SOS",706},
/*     SOUTH AFRICA     ,     Rand                                     */     {"ZAR",710},
/*     SRI LANKA     ,     Sri Lanka Rupee                              */     {"LKR",144},
/*     SUDAN     ,     Sudanese Pound                                     */     {"SDG",938},
/*     SURINAME     ,     Surinam Dollar                                  */     {"SRD",968},
/*     SWAZILAND     ,     Lilangeni                                    */     {"SZL",748},
/*     SWEDEN     ,     Swedish Krona                                    */     {"SEK",752},
/*     SWITZERLAND     ,     Swiss Franc                                    */     {"CHF",756},
/*          ,     WIR Franc                                           */     {"CHW",948},
/*          ,     WIR Euro                                               */     {"CHE",947},
/*     SYRIAN ARAB REPUBLIC     ,     Syrian Pound                      */     {"SYP",760},
/*     TAIWAN, PROVINCE OF CHINA,     New Taiwan Dollar                */     {"TWD",901},
/*     TAJIKISTAN     ,     Somoni                                     */     {"TJS",972},
/*     TANZANIA, UNITED REPUBLIC OF,
                            Tanzanian Shilling                 */     {"TZS",834},
/*     THAILAND     ,     Baht                                           */     {"THB",764},
/*     TONGA     ,     Pa'anga                                             */     {"TOP",776},
/*     TRINIDAD AND TOBAGO,
                   Trinidad and Tobago Dollar                  */     {"TTD",780},
/*     TUNISIA     ,     Tunisian Dinar                                    */     {"TND",788},
/*     TURKEY     ,     New Turkish Lira                                 */     {"TRY",949},
/*     TURKMENISTAN     ,     Manat                                     */     {"TMM",795},
/*     UGANDA     ,     Uganda Shilling                                   */     {"UGX",800},
/*     UKRAINE     ,     Hryvnia                                          */     {"UAH",980},
/*     UNITED ARAB EMIRATES     ,     UAE Dirham                         */     {"AED",784},
/*     UNITED KINGDOM     ,     Pound Sterling                            */     {"GBP",826},
/*     UNITED STATES     ,     US Dollar                                 */     {"USD",840},
/*          ,     (Same day)                                             */     {"USS",998},
/*          ,     (Next day)                                             */     {"USN",997},
/*     URUGUAY     ,     Peso Uruguayo                                    */     {"UYU",858},
/*          Uruguay Peso en Unidades Indexadas                        */     {"UYI",940},
/*     UZBEKISTAN     ,     Uzbekistan Sum                                 */     {"UZS",860},
/*     VANUATU     ,     Vatu                                             */     {"VUV",548},
/*     VENEZUELA     ,     Bolivar Fuerte                                 */     {"VEF",937},
/*     VIET NAM     ,     Dong                                             */     {"VND",704},
/*     WESTERN SAHARA     ,     Moroccan Dirham                           */     {"MAD",504},
/*     YEMEN     ,     Yemeni Rial                                        */     {"YER",886},
/*     ZAMBIA     ,     Kwacha                                          */     {"ZMK",894},
/*     ZIMBABWE     ,     Zimbabwe Dollar                                 */     {"ZWD",716},
/*     Gold                                                         */     {"XAU",959},
/*     Bond Markets Units European Composite Unit (EURCO)        */     {"XBA",955},
/*     European Monetary Unit (E.M.U.-6)                         */     {"XBB",956},
/*     European Unit of Account 9(E.U.A.-9)                    */     {"XBC",957},
/*     European Unit of Account 17(E.U.A.-17)                    */     {"XBD",958},
/*     Palladium                                                 */     {"XPD",964},
/*     Platinum                                                  */     {"XPT",962},
/*     Silver                                                    */     {"XAG",961},
/*     Codes  reserved for testing purposes                    */     {"XTS",963},
/*     The codes assigned for transactions where no
   currency is involved are:                                */     {"XXX",999}};

/*******************************************************************************
 *
 *  Function Name : GetCurrencyCodeAlphaFromNumeric
 *  Description   :     Retrieves alphabetic currency code from numeric code
 *
 *  Parameters    :     USHORT numeric_code, UBYTE* alphabetic_code
 *  Changes       : alphabetic_code
 *  Returns       : None
 *
 ******************************************************************************/
void GetCurrencyCodeAlphaFromNumeric(USHORT numeric_code, UBYTE* alphabetic_code)
{
   USHORT currency_count;
   for (currency_count = 0; currency_count < 183; ++currency_count)
   {
      if (iso_4217_currency_codes[currency_count].currency_numeric_code == numeric_code)
      {
         alphabetic_code[0] = iso_4217_currency_codes[currency_count].currency_alphabetic_code[0];
         alphabetic_code[1] = iso_4217_currency_codes[currency_count].currency_alphabetic_code[1];
         alphabetic_code[2] = iso_4217_currency_codes[currency_count].currency_alphabetic_code[2];
      }
   }
}

/*******************************************************************************
 *
 *  Function Name : RetrieveByteFromSection
 *  Description   :     Retrieves a Byte from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : UBYTE The UBYTE required
 *
 ******************************************************************************/
UBYTE RetrieveByteFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
     UBYTE outval;

     outval = inbytes[(bits_processed[0] >> BITS_TO_BYTES)];
    bits_processed[0] += BITS_IN_BYTE;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveThreeNibblesFromSection
 *  Description   :     Retrieves Three Nibbles from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The three nibbles required
 *
 ******************************************************************************/
USHORT RetrieveThreeNibblesFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
     USHORT outval;
     USHORT bits_used, byte_offset;
     USHORT tot_bits, bit_shift, bits;
     UBYTE mask1= 0 ,mask2 = 0;

     byte_offset = (USHORT)(bits_processed[0] >> BITS_TO_BYTES);
     bits_used = (USHORT)(bits_processed[0] & BITBYTE_MASK);
     tot_bits = (USHORT)(bits_used + BITS_IN_THREE_NIBBLES);
     bit_shift = (USHORT)(BITS_IN_SHORT - tot_bits);
     for (bits = bits_used; bits < BITS_IN_BYTE;  bits++)
     {
          mask1 |= BIT_VALUES[bits];
     }
     for (bits = BITS_IN_BYTE; bits < tot_bits;  bits++)
     {
          mask2 |= BIT_VALUES[bits - BITS_IN_BYTE];
     }
     outval = (USHORT)((((inbytes[byte_offset] & mask1 ) * BYTE_OFFSET)
                    + (inbytes[byte_offset + 1] & mask2)) >> bit_shift);
    bits_processed[0] += BITS_IN_THREE_NIBBLES;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveShortFromSection
 *  Description   :     Retrieves Short from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Short required
 *
 ******************************************************************************/
USHORT RetrieveShortFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
     USHORT outval;

     outval = (USHORT)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * BYTE_OFFSET)
                     + inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1]);
    bits_processed[0] += BITS_IN_SHORT;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveThreeBytesFromSection
 *  Description   :     Retrieves Three Bytes from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The three bytes required
 *
 ******************************************************************************/
ULONG RetrieveThreeBytesFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
     ULONG outval;

     outval = (ULONG)((inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 0] * SHORT_OFFSET)
                    + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] * BYTE_OFFSET)
                    + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2]));
     bits_processed[0] += BITS_IN_THREE_BYTES;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveLongFromSection
 *  Description   :     Retrieves a Long from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Long required
 *
 ******************************************************************************/
ULONG RetrieveLongFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
     ULONG outval;

     outval = (ULONG)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * LONG_OFFSET)
               + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] * SHORT_OFFSET)
               + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2] * BYTE_OFFSET)
               + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 3]));
    bits_processed[0] += BITS_IN_LONG;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveByteBitsFromSection
 *  Description   :     Retrieves a part of a byte from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *                         UBYTE  Number of bits to be returned
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The bits in the byte required
 *
 ******************************************************************************/
UBYTE RetrieveByteBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted)
{
     UBYTE outval = 0;
     USHORT bits_used, byte_offset;
     USHORT tot_bits, bit_shift, bits;
     UBYTE mask1= 0 ,mask2 = 0;
     USHORT toutval = 0;

     byte_offset = (USHORT)(bits_processed[0] >> BITS_TO_BYTES);
     bits_used =  (USHORT)(bits_processed[0] & BITBYTE_MASK);
     if ((bits_wanted == BITS_IN_BYTE) && (bits_used == 0))
     {
          outval = inbytes[byte_offset];
     }
     else
     {
          tot_bits = (USHORT)(bits_used + bits_wanted);
          if (tot_bits > BITS_IN_BYTE)
          {
               bit_shift = (USHORT)(BITS_IN_SHORT - tot_bits);
               for (bits = bits_used; bits < BITS_IN_BYTE; bits++)
                 {
                   mask1 |= BIT_VALUES[bits];
               }
               for (bits = BITS_IN_BYTE; bits < tot_bits; bits++)
                 {
                   mask2 |= BIT_VALUES[bits - BITS_IN_BYTE];
               }
               toutval = (USHORT)((inbytes[byte_offset] & mask1) * BYTE_OFFSET)
                              + (inbytes[byte_offset + 1] & mask2);
               outval = (UBYTE)(( toutval >> bit_shift) & BYTE_MASK);
          }
          else
          {
               bit_shift = (USHORT)(BITS_IN_BYTE - tot_bits);
               for (bits = bits_used; bits < tot_bits;  bits++)
                 {
                   mask1 |= BIT_VALUES[bits];
               }
               outval = (UBYTE)(inbytes[byte_offset] & mask1);
               outval = (UBYTE)(outval >> bit_shift);
          }
     }
    bits_processed[0] += bits_wanted;
     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveShortBitsFromSection
 *  Description   :     Retrieves a part of a long from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *                         UBYTE  Number of bits to be returned
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The bits in the short required
 *
 ******************************************************************************/
USHORT RetrieveShortBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted)
{
/*
     USHORT outval = 0;
     USHORT byte_offset, bits_used;
     USHORT tot_bits, bit_shift, bits;
     UBYTE mask1= 0 ,mask2 = 0, mask3 = 0;
     ULONG toutval = 0;

     byte_offset = (USHORT)(bits_processed[0] >> BITS_TO_BYTES);
     bits_used =  (USHORT)(bits_processed[0] & BITBYTE_MASK);
     if ((bits_wanted == BITS_IN_SHORT) && (bits_used == 0))
     {
//
          outval = (USHORT)(inbytes[byte_offset] * BYTE_OFFSET )+ inbytes[byte_offset + 1 ];
     }
     else
     {
          tot_bits = (USHORT)(bits_used + bits_wanted);
          if ((bits_used + bits_wanted) > 16)
          {
//               printf("\nNot done yet 3 bytes %x  %x %x ",inbytes[0], byte_offset, bits_used);
               outval = 0;
          }
          else
          {
               bit_shift = (USHORT)(BITS_IN_SHORT - tot_bits);
               for (bits = bits_used; bits < BITS_IN_BYTE;  bits++)
               {
                    mask1 |= BIT_VALUES[bits];
               }
               if (tot_bits >= BITS_IN_SHORT)
               {
                    mask2 = BYTE_MASK;
               }
               else
               {
                    for (bits = BITS_IN_BYTE; bits < tot_bits;  bits++)
                      {
                        mask2 |= BIT_VALUES[bits - BITS_IN_BYTE];
                    }
               }
               for (bits = BITS_IN_SHORT; bits < tot_bits;  bits++)
               {
                    mask3 |= BIT_VALUES[bits - BITS_IN_SHORT];
               }
               toutval = (((inbytes[byte_offset] & mask1) *  SHORT_OFFSET)
                              + ((inbytes[byte_offset + 1] & mask2) * BYTE_OFFSET)
                              + (inbytes[byte_offset + 2] & mask3));
               outval = (USHORT)(toutval >> bit_shift);
          }
     }
    bits_processed[0] += bits_wanted ;
     return (outval);
*/
     USHORT bit_shift = 0, bits = 0;
     USHORT bits_used = 0 ;
     USHORT outval = 0;
     USHORT byte_offset=0;
     UBYTE mask1= 0 ,mask2 = 0;
     USHORT tot_bits;



     byte_offset = ( bits_processed[0] >> 3 );
     bits_used =  ( bits_processed[0] & 7 );

     if ((bits_wanted == 16) && (bits_used == 0))
     {
          outval = (inbytes[byte_offset] * 256 )+ inbytes[byte_offset + 1 ];

     }
     else
     {
          if ((bits_used + bits_wanted) > 16)
          {
/*               printf("\nNot done yet 3 bytes %x  %x %x ",inbytes[0], byte_offset, bits_used); */
               outval = 0;
          }
          else
          {
               tot_bits = bits_used + bits_wanted;
               bit_shift = 16 - tot_bits;
/* set up upper byte mask          */
               for (bits = bits_used; bits < 8;  bits++)
                 {
                   mask1 |= BIT_VALUES[bits];
               }
/* set up lower byte mask               */
               for (bits = 8; bits < tot_bits;  bits++)
                 {
                   mask2 |= BIT_VALUES[bits - 8];
               }
               outval = ((inbytes[byte_offset] & mask1 ) * 256) + (inbytes[byte_offset + 1] & mask2);
               outval = (outval >> bit_shift);
          }
     }

    bits_processed[0] += bits_wanted ;

  return outval;

}


/*******************************************************************************
 *
 *  Function Name : RetrieveLongBitsFromSection
 *  Description   :     Retrieves a part of a long from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *                         UBYTE  Number of bits to be returned
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : ULONG The bits in the byte required
 *
 ******************************************************************************/
ULONG RetrieveLongBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted)
{
     ULONG outval = 0;
     USHORT bits_used, byte_offset;
     USHORT tot_bits, bit_shift, bits;
     UBYTE mask1 = 0, mask2 = 0, mask3 = 0, mask4 = 0;
     ULONG toutval = 0;

     byte_offset = (USHORT)(bits_processed[0] >> BITS_TO_BYTES);
     bits_used = (USHORT)(bits_processed[0] & BITBYTE_MASK);
     if ((bits_wanted == BITS_IN_LONG) && (bits_used == 0))
     {
          outval = (ULONG)((inbytes[byte_offset] *  LONG_OFFSET)
                    + (inbytes[byte_offset + 1] * SHORT_OFFSET)
                    + (inbytes[byte_offset + 2] * BYTE_OFFSET)
                    + (inbytes[byte_offset + 3]));
     }
     else
     {
          tot_bits = (USHORT)(bits_used + bits_wanted);
          if (tot_bits > BITS_IN_LONG)
          {
/* not supported in this version */
               outval = 0;
          }
          else
          {
               bit_shift = (USHORT)(BITS_IN_LONG - tot_bits);
               for (bits = bits_used; bits < BITS_IN_BYTE;  bits++)
                 {
                   mask1 |= BIT_VALUES[bits];
               }
               if (tot_bits > BITS_IN_SHORT)
               {
                    mask2 = BYTE_MASK;
               }
               else
               {
                    for (bits = BITS_IN_BYTE; bits < tot_bits;  bits++)
                      {
                        mask2 |= BIT_VALUES[bits - BITS_IN_BYTE];
                    }
               }
               if (tot_bits > BITS_IN_THREE_BYTES)
               {
                    mask3 = BYTE_MASK;
               }
               else
               {
                    for (bits = BITS_IN_SHORT; bits < tot_bits;  bits++)
                      {
                        mask3 |= BIT_VALUES[bits - BITS_IN_SHORT];
                    }
               }
               {
                    for (bits = BITS_IN_THREE_BYTES; bits < tot_bits;  bits++)
                      {
                        mask4 |= BIT_VALUES[bits - BITS_IN_THREE_BYTES];
                    }
               }
               toutval = (((inbytes[byte_offset] & mask1) *  LONG_OFFSET)
                              + ((inbytes[byte_offset + 1] & mask2) *  SHORT_OFFSET)
                              + ((inbytes[byte_offset + 2] & mask3) * BYTE_OFFSET)
                              + (inbytes[byte_offset + 3] & mask4));
               outval = (toutval >> bit_shift);
          }
     }
    bits_processed[0] += bits_wanted ;
     return (outval);
}

/*******************************************************************************
 *
 *  Function Name : CalcCopyLength
 *  Description   : Gives the min of length & size
 *
 *  Parameters    :     UBYTE length
 *                         UBYTE max_size
 *  Changes       :     None
 *  Returns       :     UBYTE
 *
 ******************************************************************************/
UBYTE CalcCopyLength(UBYTE length, UBYTE max_size)
{
    UBYTE copy_size;

    if (max_size > length)
    {
        copy_size = length;
    }
    else
    {
        copy_size = max_size;
    }
    return (copy_size);
}


/*******************************************************************************
 *
 *  Function Name : BcdToBinary
 *  Description   : Convert 32-bit BCD format to Binary
 *
 *  Parameters    :     ULONG bcd
 *  Changes       : None
 *  Returns       :     ULONG binary number
 *
 ******************************************************************************/
ULONG BcdToBinary(ULONG bcd)
{
    int i;
    ULONG ret, mult;

    ret = 0;
    mult = 1;
    for (i = 0; i < BITS_IN_BYTE; i++)
    {
        ret += ((bcd & BCD_MASK) * mult);

        bcd >>= BCD_SHIFT;
        mult *= DEC_MULT;
    }
    return (ret);
}

/*******************************************************************************
 *
 *  Function Name : BinaryToIso639
 *  Description   : Convert Binary to ISO639
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void BinaryToIso639(ULONG lang, ISO639 *language)
{
    language->lang[2] = (UBYTE)(lang & BYTE_MASK);
    lang >>= BYTE_SHIFT;
    language->lang[1] = (UBYTE)(lang & BYTE_MASK);
    lang >>= BYTE_SHIFT;
    language->lang[0] = (UBYTE)(lang & BYTE_MASK);
}

/*******************************************************************************
 *
 *  Function Name : Iso639ToBinary
 *  Description   : Convert Binary to ISO639
 *
 *  Parameters    : IN language : ISO639 language
 *                  OUT req_lang: binary language
 *
 ******************************************************************************/
void Iso639ToBinary(ISO639 language , ULONG *req_lang)
{
    *req_lang = ( ( language.lang[0] * (ULONG)SHORT_OFFSET ) +
                       ( language.lang[1] * (ULONG)BYTE_OFFSET ) +
                       ( language.lang[2] ) );
}

/*******************************************************************************
 *
 *  Function Name : LanguageMatch
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN LanguageMatch(ULONG lang, ISO639 *language)
{
    BOOLEAN status = TRUE;

    if (language->lang[2] != (UBYTE)(lang & BYTE_MASK))
    {
        status = FALSE;
    }
    lang >>= BYTE_SHIFT;
    if (language->lang[1] != (UBYTE)(lang & BYTE_MASK))
    {
        status = FALSE;
    }
    lang >>= BYTE_SHIFT;
    if (language->lang[0] != (UBYTE)(lang & BYTE_MASK))
    {
        status = FALSE;
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : CountryMatch
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN CountryMatch(ULONG country, COUNTRY_CODE *country_c)
{
    BOOLEAN status = TRUE;

    if (country_c->country[2] != (UBYTE)(country & BYTE_MASK))
    {
        status = FALSE;
    }
    country >>= BYTE_SHIFT;
    if (country_c->country[1] != (UBYTE)(country & BYTE_MASK))
    {
        status = FALSE;
    }
    country >>= BYTE_SHIFT;
    if (country_c->country[0] != (UBYTE)(country & BYTE_MASK))
    {
        status = FALSE;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : BcdTimeToBinary
 *  Description   : Convert 24-bit BCD Time format to Binary second's count
 *
 *  Parameters    : ULONG bcd 24 bits representing time in BCD format
 *  Changes       : None
 *  Returns       : ULONG 32 bit time in binary format
 *
 ******************************************************************************/
ULONG BcdTimeToBinary(ULONG bcd)
{
    ULONG binary_time;

    binary_time = (bcd & BCD_MASK);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_SEC);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_HOURS);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_HOURS);
    return (binary_time);
}

/*******************************************************************************
 *
 *  Function Name : BinaryToBcdTime
 *  Description   : This function copnverts from a time stamp (seconds since
 *                : midnight) to a BCD version of this. for example 39900
 *                : [actual time 11:05:00] = returns 0x110500.
 *
 *  Parameters    : ULONG time
 *                : UBYTE *p_outfile
 *  Changes       : p_outfile
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT BinaryToBcdTime(ULONG time_info, UBYTE *p_outfile)
{
    USHORT i = 0;

     p_outfile[i] = (UBYTE)(((time_info/BCD_HOURS) / 10) << BITS_IN_BCD);
     p_outfile[i++] |= (UBYTE)((time_info/BCD_HOURS) % 10);
     p_outfile[i] = (UBYTE)((((time_info%BCD_HOURS)/BCD_MIN) / 10) << BITS_IN_BCD);
     p_outfile[i++] |= (UBYTE)(((time_info%BCD_HOURS)/BCD_MIN) % 10);
     p_outfile[i] = (UBYTE)(((time_info%BCD_MIN) / 10) << BITS_IN_BCD);
     p_outfile[i++] |= (UBYTE)((time_info%BCD_MIN) % 10) ;

     return(i);

}
 /*******************************************************************************
 *
 *  Function Name : CopyDvbStringToBuffer
 *  Description   : Copy a DVB string to a given buffer with appropriate end
 *                  termination.
 *                  NOTE: -Truncation may occur.
 *                        -Unicode and single byte NULL terminated strings handled.
 *
 *  Parameters      dvb_string            - Ptr to DVB string to be processed
 *                  app_string         - Ptr to APP buffer
 *                  dvb_length      - Length of DVB string
 *                  max_app_length  - Length of APP buffer
 *  Changes       :
 *  Returns       : Number of bytes copied into APP buffer (if 0 then ERROR)
 *
 ******************************************************************************/
USHORT CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length)
{
    USHORT copy_size = 0;
    
    if(dvb_length > 0)
    {
        if(dvb_string[0] == DVB_UNICODE_PRE)
        {
          /******************Unicode String********************************************/
    
            copy_size = CopyDvbUnicodeString(app_string, dvb_string, dvb_length, max_app_length);
        }
        else
        {
            /******************Non Unicode String ****************************************/    
            copy_size = CopyDvbNonUnicodeStringWithPrefix(app_string, dvb_string, dvb_length, max_app_length);
        }
    }
    else if(max_app_length > 0)
    {
        app_string[0] = STRING_TERMINATOR;
    }    
    return copy_size;
}
 /*******************************************************************************
 *
 *  Function Name : CopyDvbStringToBufferWithoutPrefix
 *  Description   : Copy a DVB string to a given buffer with appropriate end
 *                  termination and without core_config_params.prefix_for_dvb_text.
 *                  NOTE: -Truncation may occur.
 *                        -Unicode and single byte NULL terminated strings handled.
 *
 *  Parameters      dvb_string      - Ptr to DVB string to be processed
 *                  app_string      - Ptr to APP buffer
 *                  dvb_length      - Length of DVB string
 *                  max_app_length  - Length of APP buffer
 *  Changes       :
 *  Returns       : Number of bytes copied into APP buffer (if 0 then ERROR)
 *
 ******************************************************************************/
USHORT CopyDvbStringToBufferWithoutPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length)
{
    USHORT copy_size = 0;
    
    if(dvb_length > 0)
    {
        if(dvb_string[0] == DVB_UNICODE_PRE)
        {
          /******************Unicode String********************************************/
    
            copy_size = CopyDvbUnicodeString(app_string, dvb_string, dvb_length, max_app_length);
        }
        else
        {
            /******************Non Unicode String ****************************************/    
            copy_size = CopyDvbNonUnicodeStringWithoutPrefix(app_string, dvb_string, dvb_length, max_app_length);
        }
    }
    else if(max_app_length > 0)
    {
        app_string[0] = STRING_TERMINATOR;
    }    
    return copy_size;
}
/*******************************************************************************
 *
 *  Function Name : CopyDvbUnicodeString
 *  Description   : Copy a DVB unicode string to a given buffer with appropriate end
 *                  termination 
 *                  NOTE: -Truncation may occur.
 *                       
 *
 *  Parameters      dvb_string      - Ptr to DVB string to be processed
 *                  app_string      - Ptr to APP buffer
 *                  dvb_length      - Length of DVB string
 *                  max_app_length  - Length of APP buffer
 *  Changes       :
 *  Returns       : Number of bytes copied into APP buffer (if 0 then ERROR)
 *
 ******************************************************************************/
USHORT CopyDvbUnicodeString(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length)
{
    USHORT copy_size = 0;

    if(max_app_length >= MIN_UNICODE_BUFFER_LENGTH)
    {
        /*If buffer large enough to take whole DVB string and the double termination*/
        if(max_app_length > (dvb_length + UNICODE_TERMINATOR_LENGTH))
        {
            copy_size = dvb_length + UNICODE_TERMINATOR_LENGTH;
        }
        else /*Truncate the DVB string*/
        {
            copy_size = max_app_length;

            /*If copy_size even then make odd*/
            /* unicode string len (EVEN) + string id len (ODD) = total string len (ODD)*/
            if((copy_size % TWO_BYTES_PER_WORD) == 0)
            {
                copy_size--;
            }
        }
        memcpy(&app_string[0], &dvb_string[0], (copy_size - UNICODE_TERMINATOR_LENGTH));
        app_string[copy_size - 1] = STRING_TERMINATOR;
        app_string[copy_size - 2] = STRING_TERMINATOR;
    }
    return copy_size;
}
/*******************************************************************************
 *
 *  Function Name : CopyDvbNonUnicodeStringWithPrefix
 *  Description   : Copy a DVB non-unicode string to a given buffer with appropriate end
 *                  termination 
 *                  NOTE: -Truncation may occur.
 *                       
 *
 *  Parameters      dvb_string      - Ptr to DVB string to be processed
 *                  app_string      - Ptr to APP buffer
 *                  dvb_length      - Length of DVB string
 *                  max_app_length  - Length of APP buffer
 *  Changes       :
 *  Returns       : Number of bytes copied into APP buffer (if 0 then ERROR)
 *
 ******************************************************************************/
USHORT CopyDvbNonUnicodeStringWithPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length)
{
    USHORT copy_size = 0;
    
    if(max_app_length >= MIN_STANDARD_BUFFER_LENGTH)
    {
        /*If buffer large enough to take whole DVB string and the single termination*/
        if(max_app_length > (dvb_length + STANDARD_TERMINATOR_LENGTH))
        {
            copy_size = dvb_length + STANDARD_TERMINATOR_LENGTH;
        }
        else /*Truncate the DVB string*/
        {
            copy_size = max_app_length;
        }
        /* The following check is to ensure that the the prefix value is insertted only once into the string
        and the prefix is being inserted into the string as OCN does not transmit the prefix */
        if((core_config_params.prefix_for_dvb_text != DVB_TEXT_PREFIX_DEFAULT) && (dvb_string[0] > HIGHEST_DVB_PREFIX))
        {
            app_string[0] = (UBYTE)core_config_params.prefix_for_dvb_text;
            if((copy_size + 1) >= max_app_length)
            {
                copy_size--;
                memcpy(&app_string[1], &dvb_string[0], (copy_size - STANDARD_TERMINATOR_LENGTH));
            }
            else
            {
                memcpy(&app_string[1], &dvb_string[0], (copy_size - STANDARD_TERMINATOR_LENGTH));
                copy_size++;
            }
        }
        else
        {
            memcpy(&app_string[0], &dvb_string[0], (copy_size - STANDARD_TERMINATOR_LENGTH));
        }
        app_string[copy_size - STANDARD_TERMINATOR_LENGTH] = STRING_TERMINATOR;
    }   
    return copy_size;
}
/*******************************************************************************
 *
 *  Function Name : CopyDvbNonUnicodeStringWithoutPrefix
 *  Description   : Copy a DVB non-unicode string to a given buffer with appropriate end
 *                  termination and without core_config_params.prefix_for_dvb_text
 *                  NOTE: -Truncation may occur.
 *                       
 *
 *  Parameters      dvb_string      - Ptr to DVB string to be processed
 *                  app_string      - Ptr to APP buffer
 *                  dvb_length      - Length of DVB string
 *                  max_app_length  - Length of APP buffer
 *  Changes       :
 *  Returns       : Number of bytes copied into APP buffer (if 0 then ERROR)
 *
 ******************************************************************************/
USHORT CopyDvbNonUnicodeStringWithoutPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length)
{
    USHORT copy_size = 0;
    
    if(max_app_length >= MIN_STANDARD_BUFFER_LENGTH)
    {
        /*If buffer large enough to take whole DVB string and the single termination*/
        if(max_app_length > (dvb_length + STANDARD_TERMINATOR_LENGTH))
        {
            copy_size = dvb_length + STANDARD_TERMINATOR_LENGTH;
        }
        else /*Truncate the DVB string*/
        {
            copy_size = max_app_length;
        }       
        memcpy(&app_string[0], &dvb_string[0], (copy_size - STANDARD_TERMINATOR_LENGTH));
        app_string[copy_size - STANDARD_TERMINATOR_LENGTH] = STRING_TERMINATOR;
    }   
    return copy_size;
}
/*******************************************************************************
 *
 *  Function Name : GetSubTableIdExtensionsFromSection
 *  Description   : This function retrieves the table_id, table_id_extensions
 *                : and table_id_extensions_mask from a section.
 *
 *  Parameters    : UBYTE *section
 *                : UBYTE *table_id
 *                : TID_EXTENSIONS *params
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void GetSubTableIdExtensionsFromSection(UBYTE *section, UBYTE *table_id, TID_EXTENSIONS *params)
{
    *table_id = section[TABLE_ID_OFFSET];
    params->table_id_extension_1 = (section[TABLE_ID_EXTENSION_1_OFFSET] * BYTE_OFFSET) + section[TABLE_ID_EXTENSION_1_OFFSET + 1];
    params->table_id_extension_2 = (section[TABLE_ID_EXTENSION_2_OFFSET] * BYTE_OFFSET) + section[TABLE_ID_EXTENSION_2_OFFSET + 1];
    params->table_id_extension_3 = (section[TABLE_ID_EXTENSION_3_OFFSET] * BYTE_OFFSET) + section[TABLE_ID_EXTENSION_3_OFFSET + 1];
    params->sub_table_id_mask = EXTENSIONS_123;
}

/*******************************************************************************
 *
 *  Function Name : AsciiToByte
 *  Description   : Converts a two-byte ASCII string into a decimal byte
 *                : eg '2','5' | '1','2' would give *data=25 and *data=12
 *  Parameters    : ptr - a pointer to the two-byte ASCII string to be converted
 *                : data - a pointer to the first byte
 *  Returns       : void
 *
 *****************************************************************************/
UBYTE AsciiToByte(UBYTE *ascii_string, UBYTE *data)
{
    UBYTE len_converted = 0;

    /* initialise data */
    *data = 0;

    /* if is a digit */
    if (((ascii_string[0] >= '0') && (ascii_string[0] <= '9') )== TRUE)
    {
        /* add to the top nibble */
       *data += ((ascii_string[0] - ASCII_ZERO) * 10);
       len_converted++;
    }

    /* if is a digit */
    if (((ascii_string[1] >= '0') && (ascii_string[1] <= '9')) == TRUE)
    {
        /* add to the bottom nibble */
        *data += (ascii_string[1] - ASCII_ZERO);
        len_converted++;
    }

    return (len_converted);
}

/*****************************************************************************
 *
 *  Function Name : AsciiPackNumber
 *  Description   : Converts an n-byte ASCII string of numbers into a
 *                  (n-2)/2+1 :) hex byte array. Trailing odd nibbles are
 *                  untouched !.
 *                  "25" would give *data=[0x25]
 *                  and "12345" world give *data=[0x12,0x34,0x5X]
 *                  X - original contents.
 *
 *  Parameters    :
 *       ascii_string   - a pointer to an ASCII string
 *       data           - a pointer to the dest hex byte
 *       length         - number of characters in the string
 *
 *  Returns       :
 *       number of chars actually converted from the string this is shorter
 *       than length if it meets non-numeric chars including '/0' of course.
 *
 *  NOTE:   : We are not checking the string for sanity (i.e. len as passed)
 *
 *****************************************************************************/
UBYTE AsciiPackNumber (UBYTE *ascii_string, UBYTE *data, UBYTE length)
{
   UBYTE idx=0;
   UBYTE ch;

   while (idx < length)
   {
      ch = ascii_string[idx];
      if (((ch >= '0') && (ch <= '9')) == TRUE)
      {
         if (IsOdd(idx))
         {
            /* Lo Nibble */
            *data &= 0xf0;
            *data |= (ch - ASCII_ZERO);
            /* move to next entry */
            data++;
         }
         else
         {
            /* Hi Nibble */
            *data &= 0x0f;
            *data |= (ch - ASCII_ZERO) * 0x10;
         }
      }
      else
      {
         /* Quit and return short count */
         break;
      }
      /* Next character */
      idx++;
   }

   return (idx);
}

/******************************************************************************
 *
 *  Function Name : ConvertToMutc
 *  Description   : converts an ASCII time string into mutc
 *                : eg time string is '1','5','3','0' for 15:30
 *  Parameters    : time_ptr - a pointer to the time string
 *  Returns       : the mutc represented  - set to 0 if (time_ptr == NULL)
 *
 *****************************************************************************/
ULONG ConvertToMutc(UBYTE *time_ptr)
{
    ULONG mutc = 0;
    UBYTE hours = 0;
    UBYTE minutes = 0;
    ULONG long_hours = 0;
    ULONG long_minutes = 0;

    if (time_ptr != NULL)
    {
        /* time_ptr points to the following string: "h, h, m, m" */
        /* the digits are encoded in ASCII */

        AsciiToByte(&time_ptr[0], &hours);
        AsciiToByte(&time_ptr[2], &minutes);
        long_hours = hours;
        long_minutes = minutes;
        mutc = ( (long_hours) * SECONDS_IN_HOUR) + ( (long_minutes) * SECONDS_IN_MINUTE);
    }

    return (mutc);
}

/******************************************************************************
 *
 *  Function Name : ConvertToMjd
 *  Description   : converts an ASCII date string into mjd
 *                : eg date string is '2','5','1','2' for 50807 mjd (in 1997)
 *  Parameters    : date_ptr - a pointer to the date string
 *  Returns       : the mjd represented - set to 0 if date_ptr == NULL
 *
 *****************************************************************************/
USHORT ConvertToMjd(UBYTE *date_ptr)
{
    USHORT mjd = 0;
    struct tm ansi_time_date;
    UBYTE month;
    UBYTE day;

    if (date_ptr != NULL)
    {
        /* date_ptr points to the following string: "m, m, d, d" */
        /* the digits are encoded in ASCII */

        AsciiToByte(&date_ptr[0], &month);
        AsciiToByte(&date_ptr[2], &day);

        /* get the current time and date in order to find out the year, as this is */
        /* not part of the message posted by the HDI event, but is needed to in order */
        /* to calculate the mjd */
        /* There would be a problem getting the year in this manner if the Caller */
        /* ID event from HDI was posted a fraction of a second before midnight on */
        /* New Year's Eve.  If the time rolled over to just gone midnight on 1st Jan */
        /* his would give the impression of the event to the API having been posted */
        /* on New Year's Eve a year in the future. However, it is felt to be so */
        /* unlikely to happen, that no precautions have been taken */
        RTCGetAnsiTimeDate(&ansi_time_date);

        /* YMDToMjd requires month in the range 0..11 */
        YMDToMjd (&mjd, ansi_time_date.tm_year, month - 1, day);
    }

    return (mjd);
}


/******************************************************************************
 *
 * Function Name : DvbStringLength
 * Description   : Returns the number of bytes required to store a a NULL
 *                 terminated string, excluding the NULL terminator.
 *
 * Parameters    : In: string    The string in question
 *                        Out: length    Its length
 * Returns       : OK
 *
 ******************************************************************************/
STATUS DvbStringLength(const UBYTE *string, USHORT *length)
{
    USHORT i = 0;

    switch (*string)
    {
    case DVB_UNICODE_PRE:
        {
            ++i;  /* Get past the DVB prefix */
            while (string[i] != 0x00 || string[i+1] != 0x00)
            {
                i+=2;
            }
            *length = i; /* excluding the NULL */
        }
        break;
    /* See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf
       Please refer to the page number 73,character code table specified in table A.4. */
    case DVB_8859_EXT_PRE:
        {
            i+=3;
            while ( string[i] != 0x00)
            {
                ++i;
            }
            *length = i; /* excluding the NULL */
        }
        break;

    default: /* Default should be a normal ANSI string */
    case DVB_CYRILLIC_PRE:
    case DVB_ARABIC_PRE:
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case NDS_REVERSED_HEBREW:
    case DVB_LATIN5_PRE:
        {
            while ( string[i] != 0x00)
            {
                ++i;
            }
            *length = i; /* excluding the NULL */
        }
        break;
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveCountryCodeFromSection
 *  Description   :     Retrieves country code from the section, converts into UpperCase and then
 *                          returns the value
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                    USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : ULONG Country Code value
 *
 ******************************************************************************/
ULONG RetrieveCountryCodeFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
    ULONG outval;
    COUNTRY_CODE country_code;

    /* According to ISO_3166-1 standard the Country Code should be in Upper case
     * So convert the the Country code form the sections to UpperCase
     */
    country_code.country[0] = (UBYTE)toupper(inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 0] );
    country_code.country[1] = (UBYTE)toupper(inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] );
    country_code.country[2] = (UBYTE)toupper(inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2]);

    outval = (ULONG)((country_code.country[0] * SHORT_OFFSET)
                    + (country_code.country[1]  * BYTE_OFFSET)
                    + (country_code.country[2] ));

    bits_processed[0] += BITS_IN_THREE_BYTES;

    return (outval);
}

/*1120227:In VOD Asset playback,Subtitles are not displayed as per the subtitle language set in the EPG.*/
/*******************************************************************************
 *
 *  Function Name : Iso639ToLower
 *  Description   : Convert  ISO639 to lower case
 *
 *  Parameters    : IN/OUT plang : ISO639 language
 *                  
 *
 ******************************************************************************/
void Iso639ToLower(ISO639 *plang)
{ 
    UBYTE uIndex = 0 ; 

    for (uIndex = 0 ; uIndex < ISO639_LANG_DATA_LEN ; uIndex ++ )
    { 
        plang->lang[uIndex] = tolower (plang->lang[uIndex]) ;        
    }
}

/*******************************************************************************
 *
 *  Function Name : BinaryToLower
 *  Description   : Converts the binary language to lower case binary language
 *
 *  Parameters    : IN/OUT lang :  language
 *                  
 *
 ******************************************************************************/
void BinaryToLower (ULONG *lang) 
{
    ISO639 isolang  ={{0,0,0}};

    BinaryToIso639(*lang, &isolang);
    Iso639ToLower(&isolang);
    Iso639ToBinary(isolang, lang); 
}



