/*****************************************************************************
 *
 *  tstag.c - TsTag type method implementations.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tstag.h"
#include "tsresult.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsChar *
TsTag_toString(TsTag tag, TsChar *s)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(s);

    s[0] = (TsChar)((tag & 0xFF000000) >> 24);
    s[1] = (TsChar)((tag & 0x00FF0000) >> 16);
    s[2] = (TsChar)((tag & 0x0000FF00) >>  8);
    s[3] = (TsChar)((tag & 0x000000FF));
    s[4] = '\0';
    return(s);
}

/*
    All tags are 4-byte character strings composed of a limited set of
    ASCII characters in the 0x20-0x7E range. If a tag consists of three
    or less valid ASCII characters, the letters are followed by the requisite
    number of spaces (0x20), each consisting of a single byte.
*/
TsTag
TsTag_fromString(TS_CONST TsChar *s)
{
    TsUInt32 a, b, c, d;
    TsSize l;

    /* This suppresses many Lint warning #613 messages */
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    l = (s != 0) ? TS_STRLEN(s) : 0;
    a = ((0 < l) && (0x20 <= s[0]) && (s[0] <= 0x7e)) ? s[0] : ' ';
    b = ((1 < l) && (0x20 <= s[1]) && (s[1] <= 0x7e)) ? s[1] : ' ';
    c = ((2 < l) && (0x20 <= s[2]) && (s[2] <= 0x7e)) ? s[2] : ' ';
    d = ((3 < l) && (0x20 <= s[3]) && (s[3] <= 0x7e)) ? s[3] : ' ';
    return(TsMakeTag(a, b, c, d));
}

TsChar *
TsTag_langToBCP47(TsTag tag)
{
    switch(tag)
    {
        case TsTag_ABA:return "abq";        /* Abaza */
        case TsTag_ABK:return "ab";         /* Abkhazian */
        case TsTag_ADY:return "ady";        /* Adyghe */
        case TsTag_AFK:return "af";         /* Afrikaans */
        case TsTag_AFR:return "aa";         /* Afar */
        case TsTag_AGW:return "ahg";        /* Qimant (Western Agaw) */
        case TsTag_ALS:return "gsw";        /* Alsatian */
        case TsTag_ALT:return "alt";        /* Altai */
        case TsTag_AMH:return "am";         /* Amharic */
        case TsTag_ARA:return"ar";          /* Arabic */
        case TsTag_ARI:return "aiw";        /* Aari */
        case TsTag_ARK:return "rki";        /* Arakanese */
        case TsTag_ASM:return "as";         /* Assamese */
        case TsTag_ATH:return "ath";        /* Athapaskan */
        case TsTag_AVR:return "av";         /* Avar */
        case TsTag_AWA:return "awa";        /* Awadhi */
        case TsTag_AYM:return "ay";         /* Aymara */
        case TsTag_AZE:return "az";         /* Azeri */
        case TsTag_BAD:return "bfq";        /* Badaga */
        case TsTag_BAG:return "bfy";        /* Baghelkhandi */
        case TsTag_BAL:return "krc";        /* Balkar */
        case TsTag_BAU:return "bci";        /* Baule */
        case TsTag_BBR:return "ber";        /* Berber */
        case TsTag_BCH:return "bcq";        /* Bench */
        case TsTag_BCR:return "crk";        /* Bible Cree */
        case TsTag_BEL:return "be";         /* Belarussian */
        case TsTag_BEM:return "bem";        /* Bemba */
        case TsTag_BEN:return "bn";         /* Bengali */
        case TsTag_BGR:return "bg";         /* Bulgarian */
        case TsTag_BHI:return "bhb";        /* Bhili */
        case TsTag_BHO:return "bho";        /* Bhojpuri */
        case TsTag_BIK:return "bik";        /* Bikol */
        case TsTag_BIL:return "bil";        /* Bilen */
        case TsTag_BKF:return "bla";        /* Blackfoot */
        case TsTag_BLI:return "bal";        /* Balochi */
        case TsTag_BLN:return "ble";        /* Balante */
        case TsTag_BLT:return "bft";        /* Balti */
        case TsTag_BMB:return "bm";         /* Bambara */
        case TsTag_BML:return "bai";        /* Bamileke */
        case TsTag_BOS:return "bs";         /* Bosnian */
        case TsTag_BRE:return "br";         /* Breton */
        case TsTag_BRH:return "brh";        /* Brahui */
        case TsTag_BRI:return "bra";        /* Braj Bhasha */
        case TsTag_BRM:return "my";         /* Burmese */
        case TsTag_BSH:return "ba";         /* Bashkir */
        case TsTag_BTI:return "btb";        /* Beti (Code Expired)*/
        case TsTag_CAT:return "ca";         /* Catalan */
        case TsTag_CEB:return "ceb";        /* Cebuano */
        case TsTag_CHE:return "ce";         /* Chechen */
        case TsTag_CHG:return "sgw";        /* Chaha Gurage */
        case TsTag_CHH:return "hne";        /* Chattisgarhi */
        case TsTag_CHI:return "ny";         /* Chichewa */
        case TsTag_CHK:return "ckt";        /* Chukchi */
        case TsTag_CHP:return "chp";        /* Chipewyan */
        case TsTag_CHR:return "chr";        /* Cherokee */
        case TsTag_CHU:return "cv";         /* Chuvash */
        case TsTag_CMR:return "swb";        /* Comorian */
        case TsTag_COP:return "cop";        /* Coptic */
        case TsTag_COS:return "co";         /* Corsican */
        case TsTag_CRE:return "cr";         /* Cree */
        case TsTag_CRR:return "crx";        /* Carrier */
        case TsTag_CRT:return "crh";        /* Crimean Tatar */
        case TsTag_CSL:return "cu";         /* Church Slavonic */
        case TsTag_CSY:return "cs";         /* Czech */
        case TsTag_DAN:return "da";         /* Danish */
        case TsTag_DAR:return "dar";        /* Dargwa */
        case TsTag_DCR:return "cwd";        /* Woods Cree */
        case TsTag_DEU:return "de";         /* German (Standard) */
        case TsTag_DGR:return "doi";        /* Dogri */
        case TsTag_DHV:return "dv";         /* Dhivehi */
        case TsTag_DJR:return "dje";        /* Djerma */
        case TsTag_DNG:return "ada";        /* Dangme */
        case TsTag_DNK:return "din";        /* Dinka */
        case TsTag_DRI:return "prs";        /* Dari */
        case TsTag_DUN:return "dng";        /* Dungan */
        case TsTag_DZN:return "dz";         /* Dzongkha */
        case TsTag_EBI:return "igb";        /* Ebira */
        case TsTag_ECR:return "crl";        /* Eastern Cree */
        case TsTag_EDO:return "bin";        /* Edo */
        case TsTag_EFI:return "efi";        /* Efik */
        case TsTag_ELL:return "el";         /* Greek */
        case TsTag_ENG:return "en";         /* English */
        case TsTag_ERZ:return "myv";        /* Erzya */
        case TsTag_ESP:return "es";         /* Spanish */
        case TsTag_ETI:return "et";         /* Estonian */
        case TsTag_EUQ:return "eu";         /* Basque */
        case TsTag_EVK:return "evn";        /* Evenki */
        case TsTag_EVN:return "eve";        /* Even */
        case TsTag_EWE:return "ee";         /* Ewe */
        case TsTag_FAN:return "acf";        /* French Antillean (Saint Lucian Creole) */
        case TsTag_FAR:return "fa";         /* Farsi */
        case TsTag_FIN:return "fi";         /* Finnish */
        case TsTag_FJI:return "fj";         /* Fijian */
        case TsTag_FLE:return "vls";        /* Flemish(Vlaams) */
        case TsTag_FNE:return "enf";        /* Forest Nenets */
        case TsTag_FON:return "fon";        /* Fon */
        case TsTag_FOS:return "fo";         /* Faroese */
        case TsTag_FRA:return "fr";         /* French (Standard) */
        case TsTag_FRI:return "fy";         /* Frisian (Western) */
        case TsTag_FRL:return "fur";        /* Friulian */
        case TsTag_FTA:return "fuf";        /* Futa */
        case TsTag_FUL:return "ful";        /* Fulani */
        case TsTag_GAD:return "gaa";        /* Ga */
        case TsTag_GAE:return "gd";         /* Gaelic */
        case TsTag_GAG:return "gag";        /* Gagauz */
        case TsTag_GAL:return "gl";         /* Galician */
        case TsTag_GAR:return "ar-Syrc" ;   /* Garshuni */
        case TsTag_GAW:return "gbm";        /* Garhwali */
        case TsTag_GEZ:return "gez";        /* Ge'ez */
        case TsTag_GIL:return "niv";        /* Gilyak */
        case TsTag_GMZ:return "guk";        /* Gumuz */
        case TsTag_GON:return "gon";        /* Gondi */
        case TsTag_GRN:return "kl";         /* Greenlandic */
        case TsTag_GRO:return "grt";        /* Garo */
        case TsTag_GUA:return "gn";         /* Guarani */
        case TsTag_GUJ:return "gu";         /* Gujarati */
        case TsTag_HAI:return "ht";         /* Haitian */
        case TsTag_HAL:return "cfm";        /* Halam */
        case TsTag_HAR:return "hoj";        /* Harauti */
        case TsTag_HAU:return "ha";         /* Hausa */
        case TsTag_HAW:return "haw";        /* Hawaiian */
        case TsTag_HBN:return "amf";        /* Hamer-Banna */
        case TsTag_HIL:return "hil";        /* Hiligaynon */
        case TsTag_HIN:return "hi";         /* Hindi */
        case TsTag_HMA:return "mrj";        /* High Mari (Western) */
        case TsTag_HND:return "hnd";        /* Hindko */
        case TsTag_HO :return "hoc";        /* Ho */
        case TsTag_HRI:return "har";        /* Harari */
        case TsTag_HRV:return "hr";         /* Croatian */
        case TsTag_HUN:return "hu";         /* Hungarian */
        case TsTag_HYE:return "hy";         /* Armenian */
        case TsTag_IBO:return "ig";         /* Igbo */
        case TsTag_IJO:return "ijo";        /* Ijo */
        case TsTag_ILO:return "ilo";        /* Ilokano */
        case TsTag_IND:return "id";         /* Indonesian */
        case TsTag_ING:return "inh";        /* Ingush */
        case TsTag_INU:return "iu";         /* Inuktitut */
        case TsTag_IRI:return "ga";         /* Irish */
        case TsTag_IRT:return "mga";        /* Irish Traditional */
        case TsTag_ISL:return "is";         /* Icelandic */
        case TsTag_ISM:return "smn";        /* Inari Sami */
        case TsTag_ITA:return "it";         /* Italian */
        case TsTag_IWR:return "he";         /* Hebrew */
        case TsTag_JAV:return "jv";         /* Javanese */
        case TsTag_JII:return "yi";         /* Yiddish */
        case TsTag_JAN:return "ja";         /* Japanese */
        case TsTag_JUD:return "lad";        /* Judaeo (Judezmo) */
        case TsTag_JUL:return "dyu";        /* Jula */
        case TsTag_KAB:return "kbd";        /* Kabardian */
        case TsTag_KAC:return "kfr";        /* Kachchi */
        case TsTag_KAL:return "kln";        /* Kalenjin */
        case TsTag_KAN:return "kn";         /* Kannada */
        case TsTag_KAR:return "krc";        /* Karachay */
        case TsTag_KAT:return "ka";         /* Georgian */
        case TsTag_KAZ:return "kk";         /* Kazakh */
        case TsTag_KEB:return "ktb";        /* Kebena */
        case TsTag_KGE:return "kat";        /* Khutsuri Georgian */
        case TsTag_KHA:return "kjh";        /* Khakas */
        case TsTag_KHK:return "kca";        /* Khanty-Kazim */
        case TsTag_KHM:return "km";         /* Khmer */
        case TsTag_KHS:return "kca";        /* Khanty-Shurishkar */
        case TsTag_KHV:return "kca";        /* Khanty-Vakhi */
        case TsTag_KHW:return "khw";        /* Khowar */
        case TsTag_KIK:return "ki";         /* Kikuyu */
        case TsTag_KIR:return "ky";         /* Kirghiz */
        case TsTag_KIS:return "kqs";        /* Kisi (Northern)*/
        case TsTag_KKN:return "kex";        /* Kokni (konni?) */
        case TsTag_KLM:return "xal";        /* Kalmyk */
        case TsTag_KMB:return "kam";        /* Kamba (Kenya) */
        case TsTag_KMN:return "kfy";        /* Kumaoni */
        case TsTag_KMO:return "kmw";        /* Komo (Democratic Republic of Congo)*/
        case TsTag_KMS:return "kxc";        /* Komso */
        case TsTag_KNR:return "kr";         /* Kanuri */
        case TsTag_KOD:return "kfa";        /* Kodagu */
        case TsTag_KOH:return "okm";        /* Korean Old Hangul */
        case TsTag_KOK:return "kok";        /* Konkani */
        case TsTag_KON:return "kg";         /* Kikongo */
        case TsTag_KOP:return "koi";        /* Komi-Permyak */
        case TsTag_KOR:return "ko";         /* Korean */
        case TsTag_KOZ:return "kpv";        /* Komi-Zyrian */
        case TsTag_KPL:return "kpe";        /* Kpelle */
        case TsTag_KRI:return "kri";        /* Krio */
        case TsTag_KRK:return "kaa";        /* Karakalpak */
        case TsTag_KRL:return "krl";        /* Karelian */
        case TsTag_KRM:return "kdr";        /* Karaim */
        case TsTag_KRN:return "kar";        /* Karen */
        case TsTag_KRT:return "kqy";        /* Koorete */
        case TsTag_KSH:return "ks";         /* Kashmiri */
        case TsTag_KSI:return "kha";        /* Khasi */
        case TsTag_KSM:return "sjd";        /* Kildin Sami */
        case TsTag_KUI:return "kvd";        /* Kui (Indonesia) */
        case TsTag_KUL:return "kfx";        /* Kulvi */
        case TsTag_KUM:return "kum";        /* Kumyk */
        case TsTag_KUR:return "ku";         /* Kurdish */
        case TsTag_KUU:return "kru";        /* Kurukh */
        case TsTag_KUY:return "kdt";        /* Kuy */
        case TsTag_KYK:return "kpy";        /* Koryak */
        case TsTag_LAD:return "lld";        /* Ladin */
        case TsTag_LAH:return "bfu";        /* Lahuli */
        case TsTag_LAK:return "lbe";        /* Lak */
        case TsTag_LAM:return "lmn";        /* Lambani */
        case TsTag_LAO:return "lo";         /* Lao */
        case TsTag_LAT:return "la";         /* Latin */
        case TsTag_LAZ:return "lzz";        /* Laz */
        case TsTag_LCR:return "crm";        /* L-Cree (Moose) */
        case TsTag_LDK:return "lbj";        /* Ladakhi */
        case TsTag_LEZ:return "lez";        /* Lezgi */
        case TsTag_LIN:return "ln";         /* Lingala */
        case TsTag_LMA:return "mhr";        /* Low Mari (Meadow Mari) */
        case TsTag_LMB:return "lif";        /* Limbu */
        case TsTag_LMW:return "ngl";        /* Lomwe */
        case TsTag_LSB:return "dsb";        /* Lower Sorbian */
        case TsTag_LSM:return "smj";        /* Lule Sami */
        case TsTag_LTH:return "lt";         /* Lithuanian */
        case TsTag_LTZ:return "lb";         /* Luxembourgish */
        case TsTag_LUB:return "lua";        /* Luba */
        case TsTag_LUG:return "lg";         /* Luganda */
        case TsTag_LUH:return "luy";        /* Luhya */
        case TsTag_LUO:return "luo";        /* Luo */
        case TsTag_LVI:return "lv";         /* Latvian */
        case TsTag_MAJ:return "mpe";        /* Majang */
        case TsTag_MAK:return "vmw";        /* Makua (Central)*/
        case TsTag_MAL:return "mal";        /* Malayalam Traditional */
        case TsTag_MAN:return "mns";        /* Mansi */
        case TsTag_MAP:return "arn";        /* Mapudungun */
        case TsTag_MAR:return "mr";         /* Marathi */
        case TsTag_MAW:return "mwr";        /* Marwari */
        case TsTag_MBN:return "kmb";        /* Mbundu */
        case TsTag_MCH:return "mnc";        /* Manchu */
        case TsTag_MCR:return "crm";        /* Moose Cree */
        case TsTag_MDE:return "men";        /* Mende */
        case TsTag_MEN:return "mym";        /* Me'en */
        case TsTag_MIZ:return "lus";        /* Mizo */
        case TsTag_MKD:return "mk";         /* Macedonian */
        case TsTag_MLE:return "mdy";        /* Male */
        case TsTag_MLG:return "mg";         /* Malagasy */
        case TsTag_MLN:return "emk";        /* Malinke */
        case TsTag_MLR:return "ml";         /* Malayalam Reformed */
        case TsTag_MLY:return "ms";         /* Malay */
        case TsTag_MND:return "mnk";        /* Mandinka */
        case TsTag_MNG:return "mn";         /* Mongolian */
        case TsTag_MNI:return "mni";        /* Manipuri */
        case TsTag_MNK:return "emk";        /* Maninka */
        case TsTag_MNX:return "gv";         /* Manx Gaelic */
        case TsTag_MOH:return "moh";        /* Mohawk */
        case TsTag_MOK:return "mdf";        /* Moksha */
        case TsTag_MOL:return "mo";         /* Moldavian */
        case TsTag_MON:return "mnw";        /* Mon */
        case TsTag_MOR:return "ary";        /* Moroccan Arabic */
        case TsTag_MRI:return "mi";         /* Maori */
        case TsTag_MTH:return "mai";        /* Maithili */
        case TsTag_MTS:return "mt";         /* Maltese */
        case TsTag_MUN:return "unr";        /* Mundari */
        case TsTag_NAG:return "nag";        /* Nagamese */
        case TsTag_NAN:return "gld";        /* Nanai */
        case TsTag_NAS:return "nsk";        /* Naskapi */
        case TsTag_NCR:return "csw";        /* N-Cree(Swampy Cree) */
        case TsTag_NDB:return "nd";         /* Northern Ndebele */
        case TsTag_NDG:return "ng";         /* Ndonga */
        case TsTag_NEP:return "ne";         /* Nepali */
        case TsTag_NEW:return "new";        /* Newari */
        case TsTag_NHC:return "csw" ;       /* Norway House Cree */
        case TsTag_NIS:return "yso";        /* Nisi */
        case TsTag_NIU:return "niu";        /* Niuean */
        case TsTag_NKL:return "nyn";        /* Nkole */
        case TsTag_NKO:return "nqo";        /* N'Ko */
        case TsTag_NLD:return "nl";         /* Dutch */
        case TsTag_NOG:return "nog";        /* Nogai */
        case TsTag_NOR:return "no";         /* Norwegian */
        case TsTag_NSM:return "se";         /* Northern Sami */
        case TsTag_NTA:return "nod";        /* Northern Tai */
        case TsTag_NTO:return "eo";         /* Esperanto */
        case TsTag_NYN:return "nn";         /* Norwegian Nynorsk */
        case TsTag_OCI:return "oc";         /* Occitan */
        case TsTag_OCR:return "ojs";        /* Oji-Cree */
        case TsTag_OJB:return "oj";         /* Ojibway */
        case TsTag_ORI:return "or";         /* Oriya */
        case TsTag_ORO:return "om";         /* Oromo */
        case TsTag_OSS:return "os";         /* Ossetian */
        case TsTag_PAA:return "sam";        /* Palestinian (Samaritan) Aramaic */
        case TsTag_PAL:return "pi";         /* Pali */
        case TsTag_PAN:return "pa";         /* Punjabi */
        case TsTag_PAP:return "plp";        /* Palpa */
        case TsTag_PAS:return "ps";         /* Pashto */
        case TsTag_PGR:return "grc";        /* Ancient (Polytonic) Greek */
        case TsTag_PIL:return "fil";        /* Pilipino */
        case TsTag_PLG:return "pce";        /* Palaung (Ruching) */
        case TsTag_PLK:return "pl";         /* Polish */
        case TsTag_PRO:return "oc";         /* Provencal (Occitan) */
        case TsTag_PTG:return "pt";         /* Portuguese */
        case TsTag_QIN:return "cnh";        /* Hakha Chin */
        case TsTag_RAJ:return "raj";        /* Rajasthani */
        case TsTag_RCR:return "atj";        /* R-Cree (Atikamekw) */
        case TsTag_RBU:return "bxr";        /* Russian Buryat */
        case TsTag_RIA:return "ria";        /* Riang */
        case TsTag_RMS:return "rm";         /* Rhaeto-Romance (Romansh) */
        case TsTag_ROM:return "ro";         /* Romanian */
        case TsTag_ROY:return "rom";        /* Romany */
        case TsTag_RSY:return "rue";        /* Rusyn */
        case TsTag_RUA:return "rw";         /* Ruanda (Kinyarwanda) */
        case TsTag_RUS:return "ru";         /* Russian */
        case TsTag_SAD:return "sck";        /* Sadri */
        case TsTag_SAN:return "sa";         /* Sanskrit */
        case TsTag_SAT:return "sat";        /* Santali */
        case TsTag_SAY:return "chp";        /* Sayisi (Dene Suline) */
        case TsTag_SEK:return "xan" ;       /* Sekota */
        case TsTag_SEL:return "sel";        /* Selkup */
        case TsTag_SGO:return "sg";         /* Sango */
        case TsTag_SHN:return "shn";        /* Shan */
        case TsTag_SIB:return "nco";        /* Sibe */
        case TsTag_SID:return "sid";        /* Sidamo */
        case TsTag_SIG:return "stv";        /* Silt'e Gurage */
        case TsTag_SKS:return "sms";        /* Skolt Sami */
        case TsTag_SKY:return "sk";         /* Slovak */
        case TsTag_SLA:return "scs";        /* Slavey (North)*/
        case TsTag_SLV:return "sl";         /* Slovenian */
        case TsTag_SML:return "so";         /* Somali */
        case TsTag_SMO:return "sm";         /* Samoan */
        case TsTag_SNA:return "seh";        /* Sena */
        case TsTag_SND:return "sd";         /* Sindhi */
        case TsTag_SNH:return "si";         /* Sinhalese */
        case TsTag_SNK:return "snk";        /* Soninke */
        case TsTag_SOG:return "gru";        /* Soddo Gurage */
        case TsTag_SOT:return "st";         /* Sotho */
        case TsTag_SQI:return "sq";         /* Albanian */
        case TsTag_SRB:return "sr";         /* Serbian */
        case TsTag_SRK:return "skr";        /* Saraiki */
        case TsTag_SRR:return "srr";        /* Serer */
        case TsTag_SSL:return "xsl";        /* South Slavey */
        case TsTag_SSM:return "sma";        /* Southern Sami */
        case TsTag_SUR:return "suq";        /* Suri */
        case TsTag_SVA:return "sva";        /* Svan */
        case TsTag_SVE:return "sv";         /* Swedish */
        case TsTag_SWA:return "aii";        /* Suryaya Swadaya(Assyrian Neo-Aramaic) */
        case TsTag_SWK:return "sw";         /* Swahili */
        case TsTag_SWZ:return "ss";         /* Swazi */
        case TsTag_SXT:return "st";         /* Sutu (Sesotho) */
        case TsTag_SYR:return "syr";        /* Syriac */
        case TsTag_TAB:return "tab";        /* Tabasaran */
        case TsTag_TAJ:return "tg";         /* Tajiki */
        case TsTag_TAM:return "ta";         /* Tamil */
        case TsTag_TAT:return "tt";         /* Tatar */
        case TsTag_TCR:return "cwd";        /* TH-Cree (Woods) */
        case TsTag_TEL:return "te";         /* Telugu */
        case TsTag_TGN:return "to";         /* Tongan */
        case TsTag_TGR:return "tig";        /* Tigre */
        case TsTag_TGY:return "ti";         /* Tigrinya */
        case TsTag_THA:return "th";         /* Thai */
        case TsTag_THT:return "ty";         /* Tahitian */
        case TsTag_TIB:return "bo";         /* Tibetan */
        case TsTag_TKM:return "tk";         /* Turkmen */
        case TsTag_TMN:return "tem";        /* Temne */
        case TsTag_TNA:return "tn";         /* Tswana */
        case TsTag_TNE:return "yrk-tun";    /* Tundra Nenets (Samoyedic)*/
        case TsTag_TNG:return "toi";        /* Tonga (Zambia) */
        case TsTag_TOD:return "tcx";        /* Todo (Toda??) */
        case TsTag_TRK:return "tr";         /* Turkish */
        case TsTag_TSG:return "ts";         /* Tsonga */
        case TsTag_TUA:return "tru";        /* Turoyo(Surayt) Aramaic */
        case TsTag_TUL:return "tcy";        /* Tulu */
        case TsTag_TUV:return "tyv";        /* Tuvan */
        case TsTag_TWI:return "tw";         /* Twi */
        case TsTag_UDM:return "udm";        /* Udmurt */
        case TsTag_UKR:return "uk";         /* Ukrainian */
        case TsTag_URD:return "ur";         /* Urdu */
        case TsTag_USB:return "hsb";        /* Upper Sorbian */
        case TsTag_UYG:return "ug";         /* Uyghur */
        case TsTag_UZB:return "uz";         /* Uzbek */
        case TsTag_VEN:return "ve";         /* Venda */
        case TsTag_VIT:return "vi";         /* Vietnamese */
        case TsTag_WA :return "wbm";        /* Wa */
        case TsTag_WAG:return "wbr";        /* Wagdi */
        case TsTag_WCR:return "crk";        /* Western Cree */
        case TsTag_WEL:return "cy";         /* Welsh */
        case TsTag_WLF:return "wo";         /* Wolof */
        case TsTag_XBD:return "khb";        /* Tai Lue */
        case TsTag_XHS:return "xh";         /* Xhosa */
        case TsTag_YAK:return "sah";        /* Yakut */
        case TsTag_YBA:return "yo";         /* Yoruba */
        case TsTag_YCR:return "crk";        /* Y-Cree (Plain) */
        case TsTag_YIC:return "yix" ;       /* Yi Classic */
        case TsTag_YIM:return "ii" ;        /* Yi Modern */
        case TsTag_ZHP:return "zh";         /* Chinese Phonetic */
        case TsTag_ZHS:return "zh-Hans";    /* Chinese Simplified */
        case TsTag_ZHT:return "zh-Hant";    /* Chinese Traditional */
        case TsTag_ZND:return "zne";        /* Zande */
        case TsTag_ZUL:return "zu";         /* Zulu */
        default: return NULL;
    }
}
/*lint -fpn*/ /* turn off checking for NULL pointer issues */
