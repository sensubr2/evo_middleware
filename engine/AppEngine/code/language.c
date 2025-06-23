/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Language Module                                     *
*  File Name           :  Language.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Language                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 13 2007 18:26:14  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"

#include "apitype.h"
#include "apigui.h"
#include "apiofs.h"     /* #include'd for brow_lib.h */
#include "brow_lib.h"
#include "language.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    EPGE_LANGUAGE_DBG(params) 
#else
    #define EPGE_DBG(params)
#endif

const USHORT g_usSupportedLanguages[NUM_OSD_LANGUAGES_SUPPORTED] = {
    LANGUAGE_eng
};

ISO639 current_osd_lang;

typedef struct iso639_language_descriptor
{
    const UBYTE *const ubLanguageName;
    const ISO639 iso639;
} ISO639_LANGUAGE_DESCRIPTOR;

static const ISO639_LANGUAGE_DESCRIPTOR ISO639_Languages[NUM_AUDIO_LANGUAGES_SUPPORTED] = {
    { (UBYTE*)"Afar",                   {{'a', 'a', 'r'}} },      /* LANGUAGE_aar */
    { (UBYTE*)"Abkhazian",              {{'a', 'b', 'k'}} },      /* LANGUAGE_abk */
    { (UBYTE*)"Achinese",               {{'a', 'c', 'e'}} },      /* LANGUAGE_ace */
    { (UBYTE*)"Acoli",                  {{'a', 'c', 'h'}} },      /* LANGUAGE_ach */
    { (UBYTE*)"Adangme",                {{'a', 'd', 'a'}} },      /* LANGUAGE_ada */
    { (UBYTE*)"Afro-Asiatic (Other)",   {{'a', 'f', 'a'}} },      /* LANGUAGE_afa */
    { (UBYTE*)"Afrihili",               {{'a', 'f', 'h'}} },      /* LANGUAGE_afh */
    { (UBYTE*)"Afrikaans",              {{'a', 'f', 'r'}} },      /* LANGUAGE_afr */
    { (UBYTE*)"Akan",                   {{'a', 'k', 'a'}} },      /* LANGUAGE_aka */
    { (UBYTE*)"Akkadian",               {{'a', 'k', 'k'}} },      /* LANGUAGE_akk */
    { (UBYTE*)"Albanian",               {{'a', 'l', 'b'}} },      /* LANGUAGE_alb */
    { (UBYTE*)"Aleut",                  {{'a', 'l', 'e'}} },      /* LANGUAGE_ale */
    { (UBYTE*)"Algonquian languages",   {{'a', 'l', 'g'}} },      /* LANGUAGE_alg */
    { (UBYTE*)"Amharic",                {{'a', 'm', 'h'}} },      /* LANGUAGE_amh */
    { (UBYTE*)"English, Old (ca.450-1100)",             {{'a', 'n', 'g'}} },      /* LANGUAGE_ang */
    { (UBYTE*)"Apache languages",       {{'a', 'p', 'a'}} },      /* LANGUAGE_apa */
    { (UBYTE*)"Arabic",                 {{'a', 'r', 'a'}} },      /* LANGUAGE_ara */
    { (UBYTE*)"Aramaic",    {{'a', 'r', 'c'}} },      /* LANGUAGE_arc */
    { (UBYTE*)"Armenian",   {{'a', 'r', 'm'}} },      /* LANGUAGE_arm */
    { (UBYTE*)"Araucanian", {{'a', 'r', 'n'}} },      /* LANGUAGE_arn */
    { (UBYTE*)"Arapaho",    {{'a', 'r', 'p'}} },      /* LANGUAGE_arp */
    { (UBYTE*)"Artificial (Other)", {{'a', 'r', 't'}} },      /* LANGUAGE_art */
    { (UBYTE*)"Arawak", {{'a', 'r', 'w'}} },      /* LANGUAGE_arw */
    { (UBYTE*)"Assamese",  {{'a', 's', 'm'}} },      /* LANGUAGE_asm */
    { (UBYTE*)"Athapascan languages",   {{'a', 't', 'h'}} },      /* LANGUAGE_ath */
    { (UBYTE*)"Australian languages",   {{'a', 'u', 's'}} },      /* LANGUAGE_aus */
    { (UBYTE*)"Avaric", {{'a', 'v', 'a'}} },      /* LANGUAGE_ava */
    { (UBYTE*)"Avestan",    {{'a', 'v', 'e'}} },      /* LANGUAGE_ave */
    { (UBYTE*)"Awadhi", {{'a', 'w', 'a'}} },      /* LANGUAGE_awa */
    { (UBYTE*)"Aymara", {{'a', 'y', 'm'}} },      /* LANGUAGE_aym */
    { (UBYTE*)"Azerbaijani",    {{'a', 'z', 'e'}} },      /* LANGUAGE_aze */
    { (UBYTE*)"Banda",  {{'b', 'a', 'd'}} },      /* LANGUAGE_bad */
    { (UBYTE*)"Bamileke languages", {{'b', 'a', 'i'}} },      /* LANGUAGE_bai */
    { (UBYTE*)"Bashkir",    {{'b', 'a', 'k'}} },      /* LANGUAGE_bak */
    { (UBYTE*)"Baluchi",    {{'b', 'a', 'l'}} },      /* LANGUAGE_bal */
    { (UBYTE*)"Bambara",    {{'b', 'a', 'm'}} },      /* LANGUAGE_bam */
    { (UBYTE*)"Balinese",   {{'b', 'a', 'n'}} },      /* LANGUAGE_ban */
    { (UBYTE*)"Basque", {{'b', 'a', 'q'}} },      /* LANGUAGE_baq */
    { (UBYTE*)"Basa",   {{'b', 'a', 's'}} },      /* LANGUAGE_bas */
    { (UBYTE*)"Baltic (Other)", {{'b', 'a', 't'}} },      /* LANGUAGE_bat */
    { (UBYTE*)"Beja",   {{'b', 'e', 'j'}} },      /* LANGUAGE_bej */
    { (UBYTE*)"Belarusian", {{'b', 'e', 'l'}} },      /* LANGUAGE_bel */
    { (UBYTE*)"Bemba",  {{'b', 'e', 'm'}} },      /* LANGUAGE_bem */
    { (UBYTE*)"Bengali",    {{'b', 'e', 'n'}} },      /* LANGUAGE_ben */
    { (UBYTE*)"Berber (Other)", {{'b', 'e', 'r'}} },      /* LANGUAGE_ber */
    { (UBYTE*)"Bhojpuri",   {{'b', 'h', 'o'}} },      /* LANGUAGE_bho */
    { (UBYTE*)"Bihari", {{'b', 'i', 'h'}} },      /* LANGUAGE_bih */
    { (UBYTE*)"Bikol",  {{'b', 'i', 'k'}} },      /* LANGUAGE_bik */
    { (UBYTE*)"Bini",   {{'b', 'i', 'n'}} },      /* LANGUAGE_bin */
    { (UBYTE*)"Bislama",    {{'b', 'i', 's'}} },      /* LANGUAGE_bis */
    { (UBYTE*)"Siksika",    {{'b', 'l', 'a'}} },      /* LANGUAGE_bla */
    { (UBYTE*)"Bantu",  {{'b', 'n', 't'}} },      /* LANGUAGE_bnt */
    { (UBYTE*)"Braj",   {{'b', 'r', 'a'}} },      /* LANGUAGE_bra */
    { (UBYTE*)"Breton", {{'b', 'r', 'e'}} },      /* LANGUAGE_bre */
    { (UBYTE*)"Batak (Indonesia)",  {{'b', 't', 'k'}} },      /* LANGUAGE_btk */
    { (UBYTE*)"Buriat", {{'b', 'u', 'a'}} },      /* LANGUAGE_bua */
    { (UBYTE*)"Buginese",   {{'b', 'u', 'g'}} },      /* LANGUAGE_bug */
    { (UBYTE*)"Bulgarian",  {{'b', 'u', 'l'}} },      /* LANGUAGE_bul */
    { (UBYTE*)"Burmese",    {{'b', 'u', 'r'}} },      /* LANGUAGE_bur */
    { (UBYTE*)"Caddo",  {{'c', 'a', 'd'}} },      /* LANGUAGE_cad */
    { (UBYTE*)"Central American Indian (Other)",    {{'c', 'a', 'i'}} },      /* LANGUAGE_cai */
    { (UBYTE*)"Carib",  {{'c', 'a', 'r'}} },      /* LANGUAGE_car */
    { (UBYTE*)"Catalan",    {{'c', 'a', 't'}} },      /* LANGUAGE_cat */
    { (UBYTE*)"Caucasian (Other)",  {{'c', 'a', 'u'}} },      /* LANGUAGE_cau */
    { (UBYTE*)"Cebuano",    {{'c', 'e', 'b'}} },      /* LANGUAGE_ceb */
    { (UBYTE*)"Celtic (Other)", {{'c', 'e', 'l'}} },      /* LANGUAGE_cel */
    { (UBYTE*)"Chamorro",   {{'c', 'h', 'a'}} },      /* LANGUAGE_cha */
    { (UBYTE*)"Chibcha",    {{'c', 'h', 'b'}} },      /* LANGUAGE_chb */
    { (UBYTE*)"Chechen",    {{'c', 'h', 'e'}} },      /* LANGUAGE_che */
    { (UBYTE*)"Chagatai",   {{'c', 'h', 'g'}} },      /* LANGUAGE_chg */
    { (UBYTE*)"Chinese",    {{'c', 'h', 'i'}} },      /* LANGUAGE_chi */
    { (UBYTE*)"Chuukese",   {{'c', 'h', 'k'}} },      /* LANGUAGE_chk */
    { (UBYTE*)"Mari",   {{'c', 'h', 'm'}} },      /* LANGUAGE_chm */
    { (UBYTE*)"Chinook jargon", {{'c', 'h', 'n'}} },      /* LANGUAGE_chn */
    { (UBYTE*)"Choctaw",    {{'c', 'h', 'o'}} },      /* LANGUAGE_cho */
    { (UBYTE*)"Chipewyan",  {{'c', 'h', 'p'}} },      /* LANGUAGE_chp */
    { (UBYTE*)"Cherokee",   {{'c', 'h', 'r'}} },      /* LANGUAGE_chr */
    { (UBYTE*)"Church Slavic",  {{'c', 'h', 'u'}} },      /* LANGUAGE_chu */
    { (UBYTE*)"Chuvash",    {{'c', 'h', 'v'}} },      /* LANGUAGE_chv */
    { (UBYTE*)"Cheyenne",   {{'c', 'h', 'y'}} },      /* LANGUAGE_chy */
    { (UBYTE*)"Chamic languages",   {{'c', 'm', 'c'}} },      /* LANGUAGE_cmc */
    { (UBYTE*)"Coptic", {{'c', 'o', 'p'}} },      /* LANGUAGE_cop */
    { (UBYTE*)"Cornish",    {{'c', 'o', 'r'}} },      /* LANGUAGE_cor */
    { (UBYTE*)"Corsican",   {{'c', 'o', 's'}} },      /* LANGUAGE_cos */
    { (UBYTE*)"Creoles and pidgins, English-based", {{'c', 'p', 'e'}} },      /* LANGUAGE_cpe */
    { (UBYTE*)"Creoles and pidgins, French-based",  {{'c', 'p', 'f'}} },      /* LANGUAGE_cpf */
    { (UBYTE*)"Creoles and pidgins, Portuguese-based",  {{'c', 'p', 'p'}} },      /* LANGUAGE_cpp */
    { (UBYTE*)"Cree",   {{'c', 'r', 'e'}} },      /* LANGUAGE_cre */
    { (UBYTE*)"Creoles and pidgins (Other)",    {{'c', 'r', 'p'}} },      /* LANGUAGE_crp */
    { (UBYTE*)"Cushitic (Other)",   {{'c', 'u', 's'}} },      /* LANGUAGE_cus */
    { (UBYTE*)"Czech",  {{'c', 'z', 'e'}} },      /* LANGUAGE_cze */
    { (UBYTE*)"Dakota", {{'d', 'a', 'k'}} },      /* LANGUAGE_dak */
    { (UBYTE*)"Danish", {{'d', 'a', 'n'}} },      /* LANGUAGE_dan */
    { (UBYTE*)"Dayak",  {{'d', 'a', 'y'}} },      /* LANGUAGE_day */
    { (UBYTE*)"Delaware",   {{'d', 'e', 'l'}} },      /* LANGUAGE_del */
    { (UBYTE*)"Slave",  {{'d', 'e', 'n'}} },      /* LANGUAGE_den */
    { (UBYTE*)"Dogrib", {{'d', 'g', 'r'}} },      /* LANGUAGE_dgr */
    { (UBYTE*)"Dinka",  {{'d', 'i', 'n'}} },      /* LANGUAGE_din */
    { (UBYTE*)"Divehi", {{'d', 'i', 'v'}} },      /* LANGUAGE_div */
    { (UBYTE*)"Dogri",  {{'d', 'o', 'i'}} },      /* LANGUAGE_doi */
    { (UBYTE*)"Dravidian (Other)",  {{'d', 'r', 'a'}} },      /* LANGUAGE_dra */
    { (UBYTE*)"Duala",  {{'d', 'u', 'a'}} },      /* LANGUAGE_dua */
    { (UBYTE*)"Dutch, Middle (ca.1050-1350)",   {{'d', 'u', 'm'}} },      /* LANGUAGE_dum */
    { (UBYTE*)"Dutch",  {{'d', 'u', 't'}} },      /* LANGUAGE_dut */
    { (UBYTE*)"Dyula",  {{'d', 'y', 'u'}} },      /* LANGUAGE_dyu */
    { (UBYTE*)"Dzongkha",   {{'d', 'z', 'o'}} },      /* LANGUAGE_dzo */
    { (UBYTE*)"Efik",   {{'e', 'f', 'i'}} },      /* LANGUAGE_efi */
    { (UBYTE*)"Egyptian (Ancient)", {{'e', 'g', 'y'}} },      /* LANGUAGE_egy */
    { (UBYTE*)"Ekajuk", {{'e', 'k', 'a'}} },      /* LANGUAGE_eka */
    { (UBYTE*)"Elamite",    {{'e', 'l', 'x'}} },      /* LANGUAGE_elx */
    { (UBYTE*)"English",    {{'e', 'n', 'g'}} },      /* LANGUAGE_eng */
    { (UBYTE*)"English, Middle (1100-1500)",    {{'e', 'n', 'm'}} },      /* LANGUAGE_enm */
    { (UBYTE*)"Esperanto",  {{'e', 'p', 'o'}} },      /* LANGUAGE_epo */
    { (UBYTE*)"Estonian",   {{'e', 's', 't'}} },      /* LANGUAGE_est */
    { (UBYTE*)"Ewe",    {{'e', 'w', 'e'}} },      /* LANGUAGE_ewe */
    { (UBYTE*)"Ewondo", {{'e', 'w', 'o'}} },      /* LANGUAGE_ewo */
    { (UBYTE*)"Fang",   {{'f', 'a', 'n'}} },      /* LANGUAGE_fan */
    { (UBYTE*)"Faroese",    {{'f', 'a', 'o'}} },      /* LANGUAGE_fao */
    { (UBYTE*)"Fanti",  {{'f', 'a', 't'}} },      /* LANGUAGE_fat */
    { (UBYTE*)"Fijian", {{'f', 'i', 'j'}} },      /* LANGUAGE_fij */
    { (UBYTE*)"Finnish",    {{'f', 'i', 'n'}} },      /* LANGUAGE_fin */
    { (UBYTE*)"Finno-Ugrian (Other)",   {{'f', 'i', 'u'}} },      /* LANGUAGE_fiu */
    { (UBYTE*)"Fon",    {{'f', 'o', 'n'}} },      /* LANGUAGE_fon */
    { (UBYTE*)"French", {{'f', 'r', 'e'}} },      /* LANGUAGE_fre */
    { (UBYTE*)"French, Middle (ca.1400-1600)", {{'f', 'r', 'm'}} },      /* LANGUAGE_frm */
    { (UBYTE*)"French, Old (842-ca.1400)",  {{'f', 'r', 'o'}} },      /* LANGUAGE_fro */
    { (UBYTE*)"Frisian",    {{'f', 'r', 'y'}} },      /* LANGUAGE_fry */
    { (UBYTE*)"Fulah",  {{'f', 'u', 'l'}} },      /* LANGUAGE_ful */
    { (UBYTE*)"Friulian",   {{'f', 'u', 'r'}} },      /* LANGUAGE_fur */
    { (UBYTE*)"Ga", {{'g', 'a', 'a'}} },      /* LANGUAGE_gaa */
    { (UBYTE*)"Gaelic (Scots)", {{'g', 'a', 'e'}} },      /* LANGUAGE_gae */
    { (UBYTE*)"Gayo",   {{'g', 'a', 'y'}} },      /* LANGUAGE_gay */
    { (UBYTE*)"Gbaya",  {{'g', 'b', 'a'}} },      /* LANGUAGE_gba */
    { (UBYTE*)"Germanic (Other)",   {{'g', 'e', 'm'}} },      /* LANGUAGE_gem */
    { (UBYTE*)"Georgian",   {{'g', 'e', 'o'}} },      /* LANGUAGE_geo */
    { (UBYTE*)"German", {{'g', 'e', 'r'}} },      /* LANGUAGE_ger */
    { (UBYTE*)"Geez",   {{'g', 'e', 'z'}} },      /* LANGUAGE_gez */
    { (UBYTE*)"Gilbertese", {{'g', 'i', 'l'}} },      /* LANGUAGE_gil */
    { (UBYTE*)"Gallegan",   {{'g', 'l', 'g'}} },      /* LANGUAGE_glg */
    { (UBYTE*)"German, Middle High (ca.1050-1500)", {{'g', 'm', 'h'}} },      /* LANGUAGE_gmh */
    { (UBYTE*)"German, Old High (ca.750-1050)", {{'g', 'o', 'h'}} },      /* LANGUAGE_goh */
    { (UBYTE*)"Gondi",  {{'g', 'o', 'n'}} },      /* LANGUAGE_gon */
    { (UBYTE*)"Gorontalo",  {{'g', 'o', 'r'}} },      /* LANGUAGE_gor */
    { (UBYTE*)"Gothic", {{'g', 'o', 't'}} },      /* LANGUAGE_got */
    { (UBYTE*)"Grebo",  {{'g', 'r', 'b'}} },      /* LANGUAGE_grb */
    { (UBYTE*)"Greek, Ancient (to 1453)",   {{'g', 'r', 'c'}} },      /* LANGUAGE_grc */
    { (UBYTE*)"Greek, Modern (1453- )", {{'g', 'r', 'e'}} },      /* LANGUAGE_gre */
    { (UBYTE*)"Guarani",    {{'g', 'r', 'n'}} },      /* LANGUAGE_grn */
    { (UBYTE*)"Gujarati",   {{'g', 'u', 'j'}} },      /* LANGUAGE_guj */
    { (UBYTE*)"Gwich'in",   {{'g', 'w', 'i'}} },      /* LANGUAGE_gwi */
    { (UBYTE*)"Haida",  {{'h', 'a', 'i'}} },      /* LANGUAGE_hai */
    { (UBYTE*)"Hausa",  {{'h', 'a', 'u'}} },      /* LANGUAGE_hau */
    { (UBYTE*)"Hawaiian",   {{'h', 'a', 'w'}} },      /* LANGUAGE_haw */
    { (UBYTE*)"Hebrew", {{'h', 'e', 'b'}} },      /* LANGUAGE_heb */
    { (UBYTE*)"Herero", {{'h', 'e', 'r'}} },      /* LANGUAGE_her */
    { (UBYTE*)"Hiligaynon", {{'h', 'i', 'l'}} },      /* LANGUAGE_hil */
    { (UBYTE*)"Himachali",  {{'h', 'i', 'm'}} },      /* LANGUAGE_him */
    { (UBYTE*)"Hindi",  {{'h', 'i', 'n'}} },      /* LANGUAGE_hin */
    { (UBYTE*)"Hittite",    {{'h', 'i', 't'}} },      /* LANGUAGE_hit */
    { (UBYTE*)"Hmong",  {{'h', 'm', 'n'}} },      /* LANGUAGE_hmn */
    { (UBYTE*)"Hiri Motu",  {{'h', 'm', 'o'}} },      /* LANGUAGE_hmo */
    { (UBYTE*)"Hungarian",  {{'h', 'u', 'n'}} },      /* LANGUAGE_hun */
    { (UBYTE*)"Hupa",   {{'h', 'u', 'p'}} },      /* LANGUAGE_hup */
    { (UBYTE*)"Iban",   {{'i', 'b', 'a'}} },      /* LANGUAGE_iba */
    { (UBYTE*)"Igbo",   {{'i', 'b', 'o'}} },      /* LANGUAGE_ibo */
    { (UBYTE*)"Icelandic",  {{'i', 'c', 'e'}} },      /* LANGUAGE_ice */
    { (UBYTE*)"Ijo",    {{'i', 'j', 'o'}} },      /* LANGUAGE_ijo */
    { (UBYTE*)"Inuktitut",  {{'i', 'k', 'u'}} },      /* LANGUAGE_iku */
    { (UBYTE*)"Interlingue",    {{'i', 'l', 'e'}} },      /* LANGUAGE_ile */
    { (UBYTE*)"Iloko",  {{'i', 'l', 'o'}} },      /* LANGUAGE_ilo */
    { (UBYTE*)"Interlingua",    {{'i', 'n', 'a'}} },      /* LANGUAGE_ina */
    { (UBYTE*)"Indic (Other)",  {{'i', 'n', 'c'}} },      /* LANGUAGE_inc */
    { (UBYTE*)"Indonesian", {{'i', 'n', 'd'}} },      /* LANGUAGE_ind */
    { (UBYTE*)"Indo-European (Other)",  {{'i', 'n', 'e'}} },      /* LANGUAGE_ine */
    { (UBYTE*)"Inupiaq",    {{'i', 'p', 'k'}} },      /* LANGUAGE_ipk */
    { (UBYTE*)"Iranian (Other)",    {{'i', 'r', 'a'}} },      /* LANGUAGE_ira */
    { (UBYTE*)"Irish",  {{'i', 'r', 'i'}} },      /* LANGUAGE_iri */
    { (UBYTE*)"Iroquoian languages",    {{'i', 'r', 'o'}} },      /* LANGUAGE_iro */
    { (UBYTE*)"Italian",    {{'i', 't', 'a'}} },      /* LANGUAGE_ita */
    { (UBYTE*)"Javanese",   {{'j', 'a', 'v'}} },      /* LANGUAGE_jav */
    { (UBYTE*)"Japanese",   {{'j', 'p', 'n'}} },      /* LANGUAGE_jpn */
    { (UBYTE*)"Judeo-Persian",  {{'j', 'p', 'r'}} },      /* LANGUAGE_jpr */
    { (UBYTE*)"Judeo-Arabic",   {{'j', 'r', 'b'}} },      /* LANGUAGE_jrb */
    { (UBYTE*)"Kara-Kalpak",    {{'k', 'a', 'a'}} },      /* LANGUAGE_kaa */
    { (UBYTE*)"Kabyle", {{'k', 'a', 'b'}} },      /* LANGUAGE_kab */
    { (UBYTE*)"Kachin", {{'k', 'a', 'c'}} },      /* LANGUAGE_kac */
    { (UBYTE*)"Kalaallisut",    {{'k', 'a', 'l'}} },      /* LANGUAGE_kal */
    { (UBYTE*)"Kamba",  {{'k', 'a', 'm'}} },      /* LANGUAGE_kam */
    { (UBYTE*)"Kannada",    {{'k', 'a', 'n'}} },      /* LANGUAGE_kan */
    { (UBYTE*)"Karen",  {{'k', 'a', 'r'}} },      /* LANGUAGE_kar */
    { (UBYTE*)"Kashmiri",   {{'k', 'a', 's'}} },      /* LANGUAGE_kas */
    { (UBYTE*)"Kanuri", {{'k', 'a', 'u'}} },      /* LANGUAGE_kau */
    { (UBYTE*)"Kawi",   {{'k', 'a', 'w'}} },      /* LANGUAGE_kaw */
    { (UBYTE*)"Kazakh", {{'k', 'a', 'z'}} },      /* LANGUAGE_kaz */
    { (UBYTE*)"Khasi",  {{'k', 'h', 'a'}} },      /* LANGUAGE_kha */
    { (UBYTE*)"Khoisan (Other)",    {{'k', 'h', 'i'}} },      /* LANGUAGE_khi */
    { (UBYTE*)"Khmer",  {{'k', 'h', 'm'}} },      /* LANGUAGE_khm */
    { (UBYTE*)"Khotanese",  {{'k', 'h', 'o'}} },      /* LANGUAGE_kho */
    { (UBYTE*)"Kikuyu", {{'k', 'i', 'k'}} },      /* LANGUAGE_kik */
    { (UBYTE*)"Kinyarwanda",    {{'k', 'i', 'n'}} },      /* LANGUAGE_kin */
    { (UBYTE*)"Kirghiz",    {{'k', 'i', 'r'}} },      /* LANGUAGE_kir */
    { (UBYTE*)"Klingon",    {{'k', 'l', 'i'}} },      /* LANGUAGE_kli */
    { (UBYTE*)"Kimbundu",   {{'k', 'm', 'b'}} },      /* LANGUAGE_kmb */
    { (UBYTE*)"Konkani",    {{'k', 'o', 'k'}} },      /* LANGUAGE_kok */
    { (UBYTE*)"Komi",   {{'k', 'o', 'm'}} },      /* LANGUAGE_kom */
    { (UBYTE*)"Kongo",  {{'k', 'o', 'n'}} },      /* LANGUAGE_kon */
    { (UBYTE*)"Korean", {{'k', 'o', 'r'}} },      /* LANGUAGE_kor */
    { (UBYTE*)"Kosraean",   {{'k', 'o', 's'}} },      /* LANGUAGE_kos */
    { (UBYTE*)"Kpelle", {{'k', 'p', 'e'}} },      /* LANGUAGE_kpe */
    { (UBYTE*)"Kru",    {{'k', 'r', 'o'}} },      /* LANGUAGE_kro */
    { (UBYTE*)"Kurukh", {{'k', 'r', 'u'}} },      /* LANGUAGE_kru */
    { (UBYTE*)"Kuanyama",   {{'k', 'u', 'a'}} },      /* LANGUAGE_kua */
    { (UBYTE*)"Kumyk",  {{'k', 'u', 'm'}} },      /* LANGUAGE_kum */
    { (UBYTE*)"Kurdish",    {{'k', 'u', 'r'}} },      /* LANGUAGE_kur */
    { (UBYTE*)"Kutenai",    {{'k', 'u', 't'}} },      /* LANGUAGE_kut */
    { (UBYTE*)"Ladino", {{'l', 'a', 'd'}} },      /* LANGUAGE_lad */
    { (UBYTE*)"Lahnda", {{'l', 'a', 'h'}} },      /* LANGUAGE_lah */
    { (UBYTE*)"Lamba",  {{'l', 'a', 'm'}} },      /* LANGUAGE_lam */
    { (UBYTE*)"Lao",    {{'l', 'a', 'o'}} },      /* LANGUAGE_lao */
    { (UBYTE*)"Latin",  {{'l', 'a', 't'}} },      /* LANGUAGE_lat */
    { (UBYTE*)"Latvian",    {{'l', 'a', 'v'}} },      /* LANGUAGE_lav */
    { (UBYTE*)"lezghian",   {{'l', 'e', 'z'}} },      /* LANGUAGE_lez */
    { (UBYTE*)"Lingala",    {{'l', 'i', 'n'}} },      /* LANGUAGE_lin */
    { (UBYTE*)"Lithuanian", {{'l', 'i', 't'}} },      /* LANGUAGE_lit */
    { (UBYTE*)"Mongo",  {{'l', 'o', 'l'}} },      /* LANGUAGE_lol */
    { (UBYTE*)"Lozi",   {{'l', 'o', 'z'}} },      /* LANGUAGE_loz */
    { (UBYTE*)"Letzeburgesch",  {{'l', 't', 'z'}} },      /* LANGUAGE_ltz */
    { (UBYTE*)"Luba-Lulua", {{'l', 'u', 'a'}} },      /* LANGUAGE_lua */
    { (UBYTE*)"Luba-Katanga",   {{'l', 'u', 'b'}} },      /* LANGUAGE_lub */
    { (UBYTE*)"Ganda",  {{'l', 'u', 'g'}} },      /* LANGUAGE_lug */
    { (UBYTE*)"Luiseno",    {{'l', 'u', 'i'}} },      /* LANGUAGE_lui */
    { (UBYTE*)"Lunda",  {{'l', 'u', 'n'}} },      /* LANGUAGE_lun */
    { (UBYTE*)"Luo (Kenya and Tanzania)",   {{'l', 'u', 'o'}} },      /* LANGUAGE_luo */
    { (UBYTE*)"Lushai", {{'l', 'u', 's'}} },      /* LANGUAGE_lus */
    { (UBYTE*)"Macedonian", {{'m', 'a', 'c'}} },      /* LANGUAGE_mac */
    { (UBYTE*)"Madurese",   {{'m', 'a', 'd'}} },      /* LANGUAGE_mad */
    { (UBYTE*)"Magahi", {{'m', 'a', 'g'}} },      /* LANGUAGE_mag */
    { (UBYTE*)"Marshall",   {{'m', 'a', 'h'}} },      /* LANGUAGE_mah */
    { (UBYTE*)"Maithili",   {{'m', 'a', 'i'}} },      /* LANGUAGE_mai */
    { (UBYTE*)"Makasar",    {{'m', 'a', 'k'}} },      /* LANGUAGE_mak */
    { (UBYTE*)"Malayalam",  {{'m', 'a', 'l'}} },      /* LANGUAGE_mal */
    { (UBYTE*)"Mandingo",   {{'m', 'a', 'n'}} },      /* LANGUAGE_man */
    { (UBYTE*)"Maori",  {{'m', 'a', 'o'}} },      /* LANGUAGE_mao */
    { (UBYTE*)"Austronesian (Other)",   {{'m', 'a', 'p'}} },      /* LANGUAGE_map */
    { (UBYTE*)"Marathi",    {{'m', 'a', 'r'}} },      /* LANGUAGE_mar */
    { (UBYTE*)"Masai",  {{'m', 'a', 's'}} },      /* LANGUAGE_mas */
    { (UBYTE*)"Manx",   {{'m', 'a', 'x'}} },      /* LANGUAGE_max */
    { (UBYTE*)"Malay",  {{'m', 'a', 'y'}} },      /* LANGUAGE_may */
    { (UBYTE*)"Mandar", {{'m', 'd', 'r'}} },      /* LANGUAGE_mdr */
    { (UBYTE*)"Mende",  {{'m', 'e', 'n'}} },      /* LANGUAGE_men */
    { (UBYTE*)"Irish, Middle (900-1200)",   {{'m', 'g', 'a'}} },      /* LANGUAGE_mga */
    { (UBYTE*)"Micmac", {{'m', 'i', 'c'}} },      /* LANGUAGE_mic */
    { (UBYTE*)"Minangkabau",    {{'m', 'i', 'n'}} },      /* LANGUAGE_min */
    { (UBYTE*)"Miscellaneous languages",    {{'m', 'i', 's'}} },      /* LANGUAGE_mis */
    { (UBYTE*)"Mon-Khmer (Other)",  {{'m', 'k', 'h'}} },      /* LANGUAGE_mkh */
    { (UBYTE*)"Malagasy",   {{'m', 'l', 'g'}} },      /* LANGUAGE_mlg */
    { (UBYTE*)"Maltese",    {{'m', 'l', 't'}} },      /* LANGUAGE_mlt */
    { (UBYTE*)"Manipuri",   {{'m', 'n', 'i'}} },      /* LANGUAGE_mni */
    { (UBYTE*)"Manobo languages",   {{'m', 'n', 'o'}} },      /* LANGUAGE_mno */
    { (UBYTE*)"Mohawk", {{'m', 'o', 'h'}} },      /* LANGUAGE_moh */
    { (UBYTE*)"Moldavian",  {{'m', 'o', 'l'}} },      /* LANGUAGE_mol */
    { (UBYTE*)"Mongolian",  {{'m', 'o', 'n'}} },      /* LANGUAGE_mon */
    { (UBYTE*)"Mossi",  {{'m', 'o', 's'}} },      /* LANGUAGE_mos */
    { (UBYTE*)"Multiple languages", {{'m', 'u', 'l'}} },      /* LANGUAGE_mul */
    { (UBYTE*)"Munda languages",    {{'m', 'u', 'n'}} },      /* LANGUAGE_mun */
    { (UBYTE*)"Creek",  {{'m', 'u', 's'}} },      /* LANGUAGE_mus */
    { (UBYTE*)"Marwari",    {{'m', 'w', 'r'}} },      /* LANGUAGE_mwr */
    { (UBYTE*)"Mayan languages",    {{'m', 'y', 'n'}} },      /* LANGUAGE_myn */
    { (UBYTE*)"Aztec",  {{'n', 'a', 'h'}} },      /* LANGUAGE_nah */
    { (UBYTE*)"North American Indian (Other)",  {{'n', 'a', 'i'}} },      /* LANGUAGE_nai */
    { (UBYTE*)"Nauru",  {{'n', 'a', 'u'}} },      /* LANGUAGE_nau */
    { (UBYTE*)"Navajo", {{'n', 'a', 'v'}} },      /* LANGUAGE_nav */
    { (UBYTE*)"Ndebele, South", {{'n', 'b', 'l'}} },      /* LANGUAGE_nbl */
    { (UBYTE*)"Ndebele, North", {{'n', 'd', 'e'}} },      /* LANGUAGE_nde */
    { (UBYTE*)"Ndonga", {{'n', 'd', 'o'}} },      /* LANGUAGE_ndo */
    { (UBYTE*)"Nepali", {{'n', 'e', 'p'}} },      /* LANGUAGE_nep */
    { (UBYTE*)"Newari", {{'n', 'e', 'w'}} },      /* LANGUAGE_new */
    { (UBYTE*)"Nias",   {{'n', 'i', 'a'}} },      /* LANGUAGE_nia */
    { (UBYTE*)"Niger-Kordofanian (Other)",  {{'n', 'i', 'c'}} },      /* LANGUAGE_nic */
    { (UBYTE*)"Niuean", {{'n', 'i', 'u'}} },      /* LANGUAGE_niu */
    { (UBYTE*)"Norse, Old", {{'n', 'o', 'n'}} },      /* LANGUAGE_non */
    { (UBYTE*)"Norwegian",  {{'n', 'o', 'r'}} },      /* LANGUAGE_nor */
    { (UBYTE*)"Sotho, Northern",    {{'n', 's', 'o'}} },      /* LANGUAGE_nso */
    { (UBYTE*)"Nubian languages",   {{'n', 'u', 'b'}} },      /* LANGUAGE_nub */
    { (UBYTE*)"Nyanja", {{'n', 'y', 'a'}} },      /* LANGUAGE_nya */
    { (UBYTE*)"Nyamwezi",   {{'n', 'y', 'm'}} },      /* LANGUAGE_nym */
    { (UBYTE*)"Nyankole",   {{'n', 'y', 'n'}} },      /* LANGUAGE_nyn */
    { (UBYTE*)"Nyoro",  {{'n', 'y', 'o'}} },      /* LANGUAGE_nyo */
    { (UBYTE*)"Nzima",  {{'n', 'z', 'i'}} },      /* LANGUAGE_nzi */
    { (UBYTE*)"Occitan (post 1500)",    {{'o', 'c', 'i'}} },      /* LANGUAGE_oci */
    { (UBYTE*)"Ojibwa", {{'o', 'j', 'i'}} },      /* LANGUAGE_oji */
    { (UBYTE*)"Oriya",  {{'o', 'r', 'i'}} },      /* LANGUAGE_ori */
    { (UBYTE*)"Oromo",  {{'o', 'r', 'm'}} },      /* LANGUAGE_orm */
    { (UBYTE*)"Osage",  {{'o', 's', 'a'}} },      /* LANGUAGE_osa */
    { (UBYTE*)"Ossetic",    {{'o', 's', 's'}} },      /* LANGUAGE_oss */
    { (UBYTE*)"Turkish, Ottoman (1500-1928)",   {{'o', 't', 'a'}} },      /* LANGUAGE_ota */
    { (UBYTE*)"Otomian languages",  {{'o', 't', 'o'}} },      /* LANGUAGE_oto */
    { (UBYTE*)"Papuan (Other)", {{'p', 'a', 'a'}} },      /* LANGUAGE_paa */
    { (UBYTE*)"Pangasinan", {{'p', 'a', 'g'}} },      /* LANGUAGE_pag */
    { (UBYTE*)"Pahlavi",    {{'p', 'a', 'l'}} },      /* LANGUAGE_pal */
    { (UBYTE*)"Pampanga",   {{'p', 'a', 'm'}} },      /* LANGUAGE_pam */
    { (UBYTE*)"Panjabi",    {{'p', 'a', 'n'}} },      /* LANGUAGE_pan */
    { (UBYTE*)"Papiamento", {{'p', 'a', 'p'}} },      /* LANGUAGE_pap */
    { (UBYTE*)"Palauan",    {{'p', 'a', 'u'}} },      /* LANGUAGE_pau */
    { (UBYTE*)"Persian, Old (ca. 600-400 B.C.)",    {{'p', 'e', 'o'}} },      /* LANGUAGE_peo */
    { (UBYTE*)"Persian",    {{'p', 'e', 'r'}} },      /* LANGUAGE_per */
    { (UBYTE*)"Philippine (Other)", {{'p', 'h', 'i'}} },      /* LANGUAGE_phi */
    { (UBYTE*)"Phoenician", {{'p', 'h', 'n'}} },      /* LANGUAGE_phn */
    { (UBYTE*)"Pali",   {{'p', 'l', 'i'}} },      /* LANGUAGE_pli */
    { (UBYTE*)"Polish", {{'p', 'o', 'l'}} },      /* LANGUAGE_pol */
    { (UBYTE*)"Pohnpeian",  {{'p', 'o', 'n'}} },      /* LANGUAGE_pon */
    { (UBYTE*)"Portuguese", {{'p', 'o', 'r'}} },      /* LANGUAGE_por */
    { (UBYTE*)"Prakrit languages",  {{'p', 'r', 'a'}} },      /* LANGUAGE_pra */
    { (UBYTE*)"Provencal, Old (to 1500)",   {{'p', 'r', 'o'}} },      /* LANGUAGE_pro */
    { (UBYTE*)"Pushto", {{'p', 'u', 's'}} },      /* LANGUAGE_pus */
    { (UBYTE*)"Quechua",    {{'q', 'u', 'e'}} },      /* LANGUAGE_que */
    { (UBYTE*)"Rajasthani", {{'r', 'a', 'j'}} },      /* LANGUAGE_raj */
    { (UBYTE*)"Rapanui",    {{'r', 'a', 'p'}} },      /* LANGUAGE_rap */
    { (UBYTE*)"Rarotongan", {{'r', 'a', 'r'}} },      /* LANGUAGE_rar */
    { (UBYTE*)"Romance (Other)",    {{'r', 'o', 'a'}} },      /* LANGUAGE_roa */
    { (UBYTE*)"Raeto-Romance",  {{'r', 'o', 'h'}} },      /* LANGUAGE_roh */
    { (UBYTE*)"Romany", {{'r', 'o', 'm'}} },      /* LANGUAGE_rom */
    { (UBYTE*)"Romanian",   {{'r', 'u', 'm'}} },      /* LANGUAGE_rum */
    { (UBYTE*)"Rundi",  {{'r', 'u', 'n'}} },      /* LANGUAGE_run */
    { (UBYTE*)"Russian",    {{'r', 'u', 's'}} },      /* LANGUAGE_rus */
    { (UBYTE*)"Sandawe",    {{'s', 'a', 'd'}} },      /* LANGUAGE_sad */
    { (UBYTE*)"Sango",  {{'s', 'a', 'g'}} },      /* LANGUAGE_sag */
    { (UBYTE*)"Yakut",  {{'s', 'a', 'h'}} },      /* LANGUAGE_sah */
    { (UBYTE*)"South American Indian (Other)",  {{'s', 'a', 'i'}} },      /* LANGUAGE_sai */
    { (UBYTE*)"Salishan languages", {{'s', 'a', 'l'}} },      /* LANGUAGE_sal */
    { (UBYTE*)"Samaritan Aramaic",  {{'s', 'a', 'm'}} },      /* LANGUAGE_sam */
    { (UBYTE*)"Sanskrit",   {{'s', 'a', 'n'}} },      /* LANGUAGE_san */
    { (UBYTE*)"Sasak",  {{'s', 'a', 's'}} },      /* LANGUAGE_sas */
    { (UBYTE*)"Santali",    {{'s', 'a', 't'}} },      /* LANGUAGE_sat */
    { (UBYTE*)"Serbian",    {{'s', 'c', 'c'}} },      /* LANGUAGE_scc */
    { (UBYTE*)"Scots",  {{'s', 'c', 'o'}} },      /* LANGUAGE_sco */
    { (UBYTE*)"Croatian",   {{'s', 'c', 'r'}} },      /* LANGUAGE_scr */
    { (UBYTE*)"Selkup", {{'s', 'e', 'l'}} },      /* LANGUAGE_sel */
    { (UBYTE*)"Semitic (Other)",    {{'s', 'e', 'm'}} },      /* LANGUAGE_sem */
    { (UBYTE*)"Irish, Old (to 900)",    {{'s', 'g', 'a'}} },      /* LANGUAGE_sga */
    { (UBYTE*)"Shan",   {{'s', 'h', 'n'}} },      /* LANGUAGE_shn */
    { (UBYTE*)"Sidamo", {{'s', 'i', 'd'}} },      /* LANGUAGE_sid */
    { (UBYTE*)"Sinhalese",  {{'s', 'i', 'n'}} },      /* LANGUAGE_sin */
    { (UBYTE*)"Siouan languages",   {{'s', 'i', 'o'}} },      /* LANGUAGE_sio */
    { (UBYTE*)"Sino-Tibetan (Other)",   {{'s', 'i', 't'}} },      /* LANGUAGE_sit */
    { (UBYTE*)"Slavic (Other)", {{'s', 'l', 'a'}} },      /* LANGUAGE_sla */
    { (UBYTE*)"Slovak", {{'s', 'l', 'o'}} },      /* LANGUAGE_slo */
    { (UBYTE*)"Slovenian",  {{'s', 'l', 'v'}} },      /* LANGUAGE_slv */
    { (UBYTE*)"Sami languages", {{'s', 'm', 'i'}} },      /* LANGUAGE_smi */
    { (UBYTE*)"Samoan", {{'s', 'm', 'o'}} },      /* LANGUAGE_smo */
    { (UBYTE*)"Shona",  {{'s', 'n', 'a'}} },      /* LANGUAGE_sna */
    { (UBYTE*)"Sindhi", {{'s', 'n', 'd'}} },      /* LANGUAGE_snd */
    { (UBYTE*)"Soninke",    {{'s', 'n', 'k'}} },      /* LANGUAGE_snk */
    { (UBYTE*)"Sogdian",    {{'s', 'o', 'g'}} },      /* LANGUAGE_sog */
    { (UBYTE*)"Somali", {{'s', 'o', 'm'}} },      /* LANGUAGE_som */
    { (UBYTE*)"Songhai",    {{'s', 'o', 'n'}} },      /* LANGUAGE_son */
    { (UBYTE*)"Sotho, Southern",    {{'s', 'o', 't'}} },      /* LANGUAGE_sot */
    { (UBYTE*)"Spanish",    {{'s', 'p', 'a'}} },      /* LANGUAGE_spa */
    { (UBYTE*)"Sardinian",  {{'s', 'r', 'd'}} },      /* LANGUAGE_srd */
    { (UBYTE*)"Serer",  {{'s', 'r', 'r'}} },      /* LANGUAGE_srr */
    { (UBYTE*)"Nilo-Saharan (Other)",   {{'s', 's', 'a'}} },      /* LANGUAGE_ssa */
    { (UBYTE*)"Swazi",  {{'s', 's', 'w'}} },      /* LANGUAGE_ssw */
    { (UBYTE*)"Sukuma", {{'s', 'u', 'k'}} },      /* LANGUAGE_suk */
    { (UBYTE*)"Sundanese",  {{'s', 'u', 'n'}} },      /* LANGUAGE_sun */
    { (UBYTE*)"Susu",   {{'s', 'u', 's'}} },      /* LANGUAGE_sus */
    { (UBYTE*)"Sumerian",   {{'s', 'u', 'x'}} },      /* LANGUAGE_sux */
    { (UBYTE*)"Swahili",    {{'s', 'w', 'a'}} },      /* LANGUAGE_swa */
    { (UBYTE*)"Swedish",    {{'s', 'w', 'e'}} },      /* LANGUAGE_swe */
    { (UBYTE*)"Syriac", {{'s', 'y', 'r'}} },      /* LANGUAGE_syr */
    { (UBYTE*)"Tahitian",   {{'t', 'a', 'h'}} },      /* LANGUAGE_tah */
    { (UBYTE*)"Tai (Other)",    {{'t', 'a', 'i'}} },      /* LANGUAGE_tai */
    { (UBYTE*)"Tamil",  {{'t', 'a', 'm'}} },      /* LANGUAGE_tam */
    { (UBYTE*)"Tatar",  {{'t', 'a', 't'}} },      /* LANGUAGE_tat */
    { (UBYTE*)"Telugu", {{'t', 'e', 'l'}} },      /* LANGUAGE_tel */
    { (UBYTE*)"Timne",  {{'t', 'e', 'm'}} },      /* LANGUAGE_tem */
    { (UBYTE*)"Tereno", {{'t', 'e', 'r'}} },      /* LANGUAGE_ter */
    { (UBYTE*)"Tetum",  {{'t', 'e', 't'}} },      /* LANGUAGE_tet */
    { (UBYTE*)"Tajik",  {{'t', 'g', 'k'}} },      /* LANGUAGE_tgk */
    { (UBYTE*)"Tagalog",    {{'t', 'g', 'l'}} },      /* LANGUAGE_tgl */
    { (UBYTE*)"Thai",   {{'t', 'h', 'a'}} },      /* LANGUAGE_tha */
    { (UBYTE*)"Tibetan",    {{'t', 'i', 'b'}} },      /* LANGUAGE_tib */
    { (UBYTE*)"Tigre",  {{'t', 'i', 'g'}} },      /* LANGUAGE_tig */
    { (UBYTE*)"Tigrinya",   {{'t', 'i', 'r'}} },      /* LANGUAGE_tir */
    { (UBYTE*)"Tiv",    {{'t', 'i', 'v'}} },      /* LANGUAGE_tiv */
    { (UBYTE*)"Tokelau",    {{'t', 'k', 'l'}} },      /* LANGUAGE_tkl */
    { (UBYTE*)"Tlingit",    {{'t', 'l', 'i'}} },      /* LANGUAGE_tli */
    { (UBYTE*)"Tamashek",   {{'t', 'm', 'h'}} },      /* LANGUAGE_tmh */
    { (UBYTE*)"Tonga (Nyasa)",  {{'t', 'o', 'g'}} },      /* LANGUAGE_tog */
    { (UBYTE*)"Tonga (Tonga Islands)",  {{'t', 'o', 'n'}} },      /* LANGUAGE_ton */
    { (UBYTE*)"Tok Pisin",  {{'t', 'p', 'i'}} },      /* LANGUAGE_tpi */
    { (UBYTE*)"Tsimshian",  {{'t', 's', 'i'}} },      /* LANGUAGE_tsi */
    { (UBYTE*)"Tswana", {{'t', 's', 'n'}} },      /* LANGUAGE_tsn */
    { (UBYTE*)"Tsonga", {{'t', 's', 'o'}} },      /* LANGUAGE_tso */
    { (UBYTE*)"Turkmen",    {{'t', 'u', 'k'}} },      /* LANGUAGE_tuk */
    { (UBYTE*)"Tumbuka",    {{'t', 'u', 'm'}} },      /* LANGUAGE_tum */
    { (UBYTE*)"Turkish",    {{'t', 'u', 'r'}} },      /* LANGUAGE_tur */
    { (UBYTE*)"Altaic (Other)", {{'t', 'u', 't'}} },      /* LANGUAGE_tut */
    { (UBYTE*)"Tuvalu", {{'t', 'v', 'l'}} },      /* LANGUAGE_tvl */
    { (UBYTE*)"Twi",    {{'t', 'w', 'i'}} },      /* LANGUAGE_twi */
    { (UBYTE*)"Tuvinian",   {{'t', 'y', 'v'}} },      /* LANGUAGE_tyv */
    { (UBYTE*)"Ugaritic",   {{'u', 'g', 'a'}} },      /* LANGUAGE_uga */
    { (UBYTE*)"Uighur", {{'u', 'i', 'g'}} },      /* LANGUAGE_uig */
    { (UBYTE*)"Ukrainian",  {{'u', 'k', 'r'}} },      /* LANGUAGE_ukr */
    { (UBYTE*)"Umbundu",    {{'u', 'm', 'b'}} },      /* LANGUAGE_umb */
    { (UBYTE*)"Undetermined",   {{'u', 'n', 'd'}} },      /* LANGUAGE_und */
    { (UBYTE*)"Urdu",   {{'u', 'r', 'd'}} },      /* LANGUAGE_urd */
    { (UBYTE*)"Uzbek",  {{'u', 'z', 'b'}} },      /* LANGUAGE_uzb */
    { (UBYTE*)"Vai",    {{'v', 'a', 'i'}} },      /* LANGUAGE_vai */
    { (UBYTE*)"Venda",  {{'v', 'e', 'n'}} },      /* LANGUAGE_ven */
    { (UBYTE*)"Vietnamese", {{'v', 'i', 'e'}} },      /* LANGUAGE_vie */
    { (UBYTE*)"Volapuk",    {{'v', 'o', 'l'}} },      /* LANGUAGE_vol */
    { (UBYTE*)"Votic",  {{'v', 'o', 't'}} },      /* LANGUAGE_vot */
    { (UBYTE*)"Wakashan languages", {{'w', 'a', 'k'}} },      /* LANGUAGE_wak */
    { (UBYTE*)"Walamo", {{'w', 'a', 'l'}} },      /* LANGUAGE_wal */
    { (UBYTE*)"Waray",  {{'w', 'a', 'r'}} },      /* LANGUAGE_war */
    { (UBYTE*)"Washo",  {{'w', 'a', 's'}} },      /* LANGUAGE_was */
    { (UBYTE*)"Welsh",  {{'w', 'e', 'l'}} },      /* LANGUAGE_wel */
    { (UBYTE*)"Sorbian languages",  {{'w', 'e', 'n'}} },      /* LANGUAGE_wen */
    { (UBYTE*)"Wolof",  {{'w', 'o', 'l'}} },      /* LANGUAGE_wol */
    { (UBYTE*)"Xhosa",  {{'x', 'h', 'o'}} },      /* LANGUAGE_xho */
    { (UBYTE*)"Yao",    {{'y', 'a', 'o'}} },      /* LANGUAGE_yao */
    { (UBYTE*)"Yap",    {{'y', 'a', 'p'}} },      /* LANGUAGE_yap */
    { (UBYTE*)"Yiddish",    {{'y', 'i', 'd'}} },      /* LANGUAGE_yid */
    { (UBYTE*)"Yoruba", {{'y', 'o', 'r'}} },      /* LANGUAGE_yor */
    { (UBYTE*)"Yupik languages",    {{'y', 'p', 'k'}} },      /* LANGUAGE_ypk */
    { (UBYTE*)"Zapotec",    {{'z', 'a', 'p'}} },      /* LANGUAGE_zap */
    { (UBYTE*)"Zenaga", {{'z', 'e', 'n'}} },      /* LANGUAGE_zen */
    { (UBYTE*)"Zhuang", {{'z', 'h', 'a'}} },      /* LANGUAGE_zha */
    { (UBYTE*)"Zande",  {{'z', 'n', 'd'}} },      /* LANGUAGE_znd */
    { (UBYTE*)"Zulu",   {{'z', 'u', 'l'}} },      /* LANGUAGE_zul */
    { (UBYTE*)"Zuni",   {{'z', 'u', 'n'}} }       /* LANGUAGE_zun */
};

const UBYTE *const text_english[] = {
    (UBYTE*)"",                                         /* TXT_NULL */
    (UBYTE*)"Service Selection",                        /* TXT_GUIDE_TITLE */
    (UBYTE*)"Manual Tune Control",                      /* TXT_TITLE_TUNERCONTROL */
    (UBYTE*)"Press 'SELECT' to modify setting",         /* TXT_HELP_TUNERCONTROL */
    (UBYTE*)"Frequency",                                /* TXT_PROMPT_TUNE_FREQ */
    (UBYTE*)"Polarisation",                             /* TXT_PROMPT_TUNE_POLARISATION */
    (UBYTE*)"Symbol Rate",                              /* TXT_PROMPT_TUNE_SYMBOLRATE */
    (UBYTE*)"FEC Inner Code Rate",                      /* TXT_PROMPT_TUNE_INNER_FECRATE */
    (UBYTE*)"Tuner Status:",                            /* TXT_PROMPT_TUNE_TUNERSTATUS */
    (UBYTE*)"Signal Level:",                            /* TXT_PROMPT_TUNE_SIGNALLEVEL */
    (UBYTE*)"Horizontal",                               /* TXT_VALUE_TUNE_HORIZONTAL */
    (UBYTE*)"Vertical",                                 /* TXT_VALUE_TUNE_VERTICAL */
    (UBYTE*)"1/2",                                      /* TXT_VALUE_TUNE_FEC_1_2 */
    (UBYTE*)"2/3",                                      /* TXT_VALUE_TUNE_FEC_2_3 */
    (UBYTE*)"3/4",                                      /* TXT_VALUE_TUNE_FEC_3_5 */
    (UBYTE*)"5/6",                                      /* TXT_VALUE_TUNE_FEC_5_6 */
    (UBYTE*)"7/8",                                      /* TXT_VALUE_TUNE_FEC_7_8 */
    (UBYTE*)"None",                                     /* TXT_VALUE_TUNE_FEC_NONE */
    (UBYTE*)"Modulation",                               /* TXT_PROMPT_TUNE_MODULATION */
    (UBYTE*)"BPSK",                                     /* TXT_VALUE_TUNE_BPSK */
    (UBYTE*)"QPSK",                                     /* TXT_VALUE_TUNE_QPSK */
    (UBYTE*)"Enter value",                              /* TXT_HELP_ENTERVALUE */
    (UBYTE*)"Use LEFT/RIGHT",                           /* TXT_HELP_USELEFTRIGHT */
    (UBYTE*)"Press 'BACK' to go back",                  /* TXT_HELP_PRESSBACKTORETURN */
    (UBYTE*)"N/A",                                      /* TXT_VALUE_NA */
    (UBYTE*)"Starting Up",                              /* TXT_VALUE_SERVICE_STARTINGUP */
    (UBYTE*)"Awaiting Lock",                            /* TXT_VALUE_SERVICE_AWAITINGLOCK        */
    (UBYTE*)"No Signal Lock",                           /* TXT_VALUE_SERVICE_NOSIGNALLOCK        */
    (UBYTE*)"No Service Selected",                      /* TXT_VALUE_SERVICE_NOSERVSEL           */
    (UBYTE*)"Awaiting Info.",                           /* TXT_VALUE_SERVICE_AWAITINGINFO        */
    (UBYTE*)"Service Unavailable",                      /* TXT_VALUE_SERVICE_SERVUNAVAIL         */
    (UBYTE*)"Running",                                  /* TXT_VALUE_SERVICE_RUNNING             */
    (UBYTE*)"LNB LO Frequency",                         /* TXT_PROMPT_TUNE_LOFREQ */
    (UBYTE*)"IF Spectrum",                              /* TXT_PROMPT_TUNE_IFSPECTRUM */
    (UBYTE*)"Invert",                                   /* TXT_VALUE_TUNE_INVERT */
    (UBYTE*)"Normal",                                   /* TXT_VALUE_TUNE_NORMAL */
    (UBYTE*)"**Previous Page**",                        /* TXT_PROMPT_PREVPAGE */
    (UBYTE*)"**Next Page**",                            /* TXT_PROMPT_NEXTPAGE */
    (UBYTE*)"Use left/right for page up/down",          /* TXT_HELP_SERVICEGUIDE */
    (UBYTE*)"Press TV button, or back to return",       /* TXT_MESSAGE_ERROR_RETURN */
    (UBYTE*)"Welcome to the NDS HTML iADK",             /* TXT_SIM_HTML_WELCOME_TEXT */
    (UBYTE*)"Press INFO(+) to load %s",                 /* TXT_BRSIM_INFO_TEXT_FORMAT */
#ifdef _WINDOWS
    (UBYTE*)"or use 'Open URL' in the IRD Menu",       /* TXT_BRSIM_LOAD_TEXT */
#else
    (UBYTE*)"MOSAIC=Tuner Control, GUIDE=Service Selection",/* TXT_BRSIM_LOAD_TEXT */
#endif
    (UBYTE*)"Press TV to show this screen",             /* TXT_BRSIM_TV_TEXT */
    (UBYTE*)"Change OSD Lang (LEFT/RIGHT)",             /* TXT_BRSIM_CHANGE_OSD_LANG */
    (UBYTE*)"QAM 16",                                   /* TXT_VALUE_TUNE_QAM16 */
    (UBYTE*)"QAM 32",                                   /* TXT_VALUE_TUNE_QAM32 */
    (UBYTE*)"QAM 64",                                   /* TXT_VALUE_TUNE_QAM64 */
    (UBYTE*)"QAM 128",                                  /* TXT_VALUE_TUNE_QAM128 */
    (UBYTE*)"QAM 256",                                  /* TXT_VALUE_TUNE_QAM256 */
    (UBYTE*)"STB Setup",                                /* TXT_TITLE_RCVSETUP */
    (UBYTE*)"Press 'SELECT' to modify setting",         /* TXT_HELP_RCVSETUP */
    (UBYTE*)"TV SCART format",                          /* TXT_PROMPT_RCVSETUP_TVSCART */
    (UBYTE*)"Video SCART format",                       /* TXT_PROMPT_RCVSETUP_VIDEOSCART */
    (UBYTE*)"Composite and RGB",                        /* TXT_VALUE_RCVSETUP_V_COMPOSITE_AND_RGB */
    (UBYTE*)"Composite Only",                           /* TXT_VALUE_RCVSETUP_V_COMPOSITE_ONLY */
    (UBYTE*)"Composite and Y/C",                        /* TXT_VALUE_RCVSETUP_V_COMPOSITE_AND_Y_C */
    (UBYTE*)"Y/C",                                      /* TXT_VALUE_RCVSETUP_V_Y_C */
    (UBYTE*)"Proxy IP Address (or 000.000.000.000)",    /* TXT_PROMPT_RCVSETUP_PROXYIP */
    (UBYTE*)"Proxy IP Port",                            /* TXT_PROMPT_RCVSETUP_PROXY_PORT */
    (UBYTE*)"Proxy Secure IP Port",                     /* TXT_PROMPT_RCVSETUP_PROXY_SECPORT */
    (UBYTE*)"Server IP Address (or 000.000.000.000)",   /* TXT_PROMPT_RCVSETUP_SERVERIP */
    (UBYTE*)"Server IP Port",                           /* TXT_PROMPT_RCVSETUP_SERVER_PORT */
    (UBYTE*)"Default Line Standard",                    /* TXT_PROMPT_RCVSETUP_DEFLINESTD */
    (UBYTE*)"625 line",                                 /* TXT_VALUE_RCVSETUP_DLS_625_LINE */
    (UBYTE*)"525 line",                                 /* TXT_VALUE_RCVSETUP_DLS_625_LINE */
    (UBYTE*)"service ID ",                              /* TXT_SERVICE_ID */
    (UBYTE*)"Welcome to the NDS Core iADK",             /* TXT_SIM_JAVA_WELCOME_TEXT */
    (UBYTE*)"Bouquet ID	   (Dec)",                      /* TXT_PROMPT_RCVSETUP_BOUQUET */
    (UBYTE*)"Bouquet ID	   (Hex)",                      /* TXT_PROMPT_RCVSETUP_BOUQUET_HEX */
    (UBYTE*)"HTML Engine %s",                           /* TXT_BROWSER_VERSION_FORMAT */
    (UBYTE*)"Java Engine %s",                           /* TXT_JVM_VERSION_FORMAT */
    (UBYTE*)"iEngine %s",                               /* TXT_IENGINE_VERSION_FORMAT */
    (UBYTE*)"Service listing (restart required)",       /* TXT_PROMPT_SERVICE_LISTING */
    (UBYTE*)"BAT",                                      /* TXT_PROMPT_SERVICE_LISTING_BAT */
    (UBYTE*)"NIT",                                      /* TXT_PROMPT_SERVICE_LISTING_NIT */
};

static const UBYTE *const error_english[] = {
    /* Errors start from here... */
    (UBYTE*)"An unknown error has occurred.",           /* ERROR_UNKNOWN */
    (UBYTE*)"No memory left.",                          /* ERROR_NO_MEMORY_LEFT */
    (UBYTE*)"JavaScript error.",                        /* ERROR_JAVASCRIPT */
    (UBYTE*)"File not found.",                          /* ERROR_FILE_NOT_FOUND */
    (UBYTE*)"File open error",                          /* ERROR_FILE_OPEN_ERROR */
    (UBYTE*)"HTML tag error",                           /* ERROR_HTML_TAG_ERROR */
};



/*****************************************************************************
*
* Function Name :   GetErrorText
* Description   :   Return a text string corresponding the supplied error ID
*
* Parameters    :   text_id: a number corresponding to one of the defined strings
* Changes       :
* Returns       :   A constant pointer to a constant string
*
*****************************************************************************/
const UBYTE * 
    BootJavaGetErrorText(USHORT text_id)
    {
        const UBYTE *ret_val = NULL;
    
        if (text_id > MAX_BROWSER_ERROR)
        {
            EPGE_DBG(("BootJavaGetErrorText: Unknown id is passed to get the error text - text_id = [%d]", text_id));
            text_id = ERROR_UNKNOWN;
        }
    
        if(text_id < (sizeof(error_english)/sizeof(*error_english)))
        {
            if (memcmp(&current_osd_lang, &ISO639_Languages[LANGUAGE_eng].iso639, sizeof(ISO639))==0)
            {
                /* English */
                EPGE_DBG(("BootJavaGetErrorText: Current language is ENGLISH - return the error text in English"));
                ret_val = error_english[text_id];
            }
            else
            {
                /* (and default to English ) */
                EPGE_DBG(("BootJavaGetErrorText: Current language is NOT ENGLISH - return the error text in English (default)"));
                ret_val = error_english[text_id];
            }
        }

        return(ret_val);
    }


STATUS 
    SetDefaultLanguageTable(void)
    {
        USHORT sizeof_text_english;
        STATUS status;
    
        sizeof_text_english = sizeof(text_english)/sizeof(text_english[0]);

        EPGE_DBG(("SetDefaultLanguageTable: APISetLanguageTable: INPUT: text_english = [%p] sizeof_text_english = [%d]", text_english, sizeof_text_english));

        status = APISetLanguageTable(text_english, &ISO639_Languages[LANGUAGE_eng].iso639, sizeof_text_english);
        
        memcpy(&current_osd_lang, &ISO639_Languages[LANGUAGE_eng].iso639, sizeof(ISO639));
        EPGE_DBG(("SetDefaultLanguageTable: Language Table is set with core - status = [%d]", status));
        
        return(status);
    }
