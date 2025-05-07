/*
 * otflangsys.c
 * $Header: /home/archive/Panorama/layout/otf/src/otflangsys.c,v 1.23 2011/12/30 12:42:27 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Lokesh
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */
#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTFLANGSYS_HEADER
#include LLM_OTFCOMMON_HEADER


#if defined(ENABLE_LLE) && defined(ENABLE_OTF)



#define LlmMakeTag(t1, t2, t3, t4) ( (((uint32)t1 & 0xff) << 24) | \
	                              (((uint32)t2 & 0xff) << 16) | \
								  (((uint32)t3 & 0xff) << 8) | \
								  (((uint32)t4 & 0xff) ))

#ifdef ENABLE_OTFTAGS_STRINGS
#define LLM_OTF_LANSYS_TAG_STRING(__string__)	__string__ ,
#else
#define LLM_OTF_LANSYS_TAG_STRING(__string__)
#endif 




static const OTFLangsysTag DefaultLangsysTag = { LlmMakeTag('d','f','l','t'),	LLM_OTF_LANSYS_TAG_STRING("Default")	OTF_LANGSYS_DEFAULT	};



static const OTFLangsysTag LatinTagArray[] = {
	{ LlmMakeTag('A','F','R',' '), LLM_OTF_LANSYS_TAG_STRING("Afar")				OTF_LANGSYS_AFAR			},
	{ LlmMakeTag('A','Z','I',' '), LLM_OTF_LANSYS_TAG_STRING("Azeri")				OTF_LANGSYS_AZERI_LATIN		},
	{ LlmMakeTag('C','R','T',' '), LLM_OTF_LANSYS_TAG_STRING("Crimean Tatar")		OTF_LANGSYS_CRIMEANTATAR	},
	{ LlmMakeTag('D','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Danish")				OTF_LANGSYS_DANISH			},
	{ LlmMakeTag('N','L','D',' '), LLM_OTF_LANSYS_TAG_STRING("Dutch")				OTF_LANGSYS_DUTCH			},
	{ LlmMakeTag('E','N','G',' '), LLM_OTF_LANSYS_TAG_STRING("English")				OTF_LANGSYS_ENGLISH			},
	{ LlmMakeTag('F','O','S',' '), LLM_OTF_LANSYS_TAG_STRING("Faroese")				OTF_LANGSYS_FAROESE			},
	{ LlmMakeTag('F','I','N',' '), LLM_OTF_LANSYS_TAG_STRING("Finish")				OTF_LANGSYS_FINISH			},
	{ LlmMakeTag('F','L','E',' '), LLM_OTF_LANSYS_TAG_STRING("Flemish")				OTF_LANGSYS_FLEMISH			},
	{ LlmMakeTag('D','E','U',' '), LLM_OTF_LANSYS_TAG_STRING("German")				OTF_LANGSYS_GERMAN			},
	{ LlmMakeTag('I','S','L',' '), LLM_OTF_LANSYS_TAG_STRING("Icelandic")			OTF_LANGSYS_ICELANDIC		},
	{ LlmMakeTag('I','R','I',' '), LLM_OTF_LANSYS_TAG_STRING("Irish")				OTF_LANGSYS_IRISH			},
	{ LlmMakeTag('I','T','A',' '), LLM_OTF_LANSYS_TAG_STRING("Italian")				OTF_LANGSYS_ITALIAN			},
	{ LlmMakeTag('N','O','R',' '), LLM_OTF_LANSYS_TAG_STRING("Norwegian")			OTF_LANGSYS_NORWEGIAN		},
	{ LlmMakeTag('P','T','G',' '), LLM_OTF_LANSYS_TAG_STRING("Portuguese")			OTF_LANGSYS_PORTUGUESE		},
	{ LlmMakeTag('E','S','P',' '), LLM_OTF_LANSYS_TAG_STRING("Spanish")				OTF_LANGSYS_SPANISH			},
	{ LlmMakeTag('S','V','E',' '), LLM_OTF_LANSYS_TAG_STRING("Swedish")				OTF_LANGSYS_SWEDISH			},
	{ LlmMakeTag('A','F','K',' '), LLM_OTF_LANSYS_TAG_STRING("Afrikaans")			OTF_LANGSYS_AFRIKAANS		},
	{ LlmMakeTag('E','U','Q',' '), LLM_OTF_LANSYS_TAG_STRING("Basque")				OTF_LANGSYS_BASQUE			},
	{ LlmMakeTag('B','R','E',' '), LLM_OTF_LANSYS_TAG_STRING("Breton")				OTF_LANGSYS_BRETON			},
	{ LlmMakeTag('C','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Catalan")				OTF_LANGSYS_CATALAN			},
	{ LlmMakeTag('H','R','V',' '), LLM_OTF_LANSYS_TAG_STRING("Croatian")			OTF_LANGSYS_CROATIAN		},
	{ LlmMakeTag('C','S','Y',' '), LLM_OTF_LANSYS_TAG_STRING("Czech")				OTF_LANGSYS_CZECH			},
	{ LlmMakeTag('N','T','O',' '), LLM_OTF_LANSYS_TAG_STRING("Esperanto")			OTF_LANGSYS_ESPERANTO		},
	{ LlmMakeTag('E','T','I',' '), LLM_OTF_LANSYS_TAG_STRING("Estonian")			OTF_LANGSYS_ESTONIAN		},
	{ LlmMakeTag('F','R','A',' '), LLM_OTF_LANSYS_TAG_STRING("French")				OTF_LANGSYS_FRENCH			},
	{ LlmMakeTag('F','R','I',' '), LLM_OTF_LANSYS_TAG_STRING("Frisian")				OTF_LANGSYS_FRISIAN			},
	{ LlmMakeTag('G','R','N',' '), LLM_OTF_LANSYS_TAG_STRING("Greenlandic")			OTF_LANGSYS_GREENLANDIC		},
	{ LlmMakeTag('H','U','N',' '), LLM_OTF_LANSYS_TAG_STRING("Hungarian")			OTF_LANGSYS_HUNGARIAN		},
	{ LlmMakeTag('L','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Latin")				OTF_LANGSYS_LANG_LATIN		},
	{ LlmMakeTag('L','V','I',' '), LLM_OTF_LANSYS_TAG_STRING("Latvian")				OTF_LANGSYS_LATVIAN			},
	{ LlmMakeTag('L','T','H',' '), LLM_OTF_LANSYS_TAG_STRING("Lithuanian")			OTF_LANGSYS_LITHUANIAN		},
	{ LlmMakeTag('M','T','S',' '), LLM_OTF_LANSYS_TAG_STRING("Maltese")				OTF_LANGSYS_MALTESE			},
	{ LlmMakeTag('M','O','L',' '), LLM_OTF_LANSYS_TAG_STRING("Moldavian")			OTF_LANGSYS_MOLDAVIAN		},
	{ LlmMakeTag('P','L','K',' '), LLM_OTF_LANSYS_TAG_STRING("Polish")				OTF_LANGSYS_POLISH			},
	{ LlmMakeTag('P','R','O',' '), LLM_OTF_LANSYS_TAG_STRING("Provencal")			OTF_LANGSYS_PROVENCAL		},
	{ LlmMakeTag('R','M','S',' '), LLM_OTF_LANSYS_TAG_STRING("Rhaeto-Romantic")		OTF_LANGSYS_RHAETO_ROMANTIC	},
	{ LlmMakeTag('R','O','M',' '), LLM_OTF_LANSYS_TAG_STRING("Romanian")			OTF_LANGSYS_ROMANIAN		},
	{ LlmMakeTag('R','O','Y',' '), LLM_OTF_LANSYS_TAG_STRING("Romany")				OTF_LANGSYS_ROMANY			},
	{ LlmMakeTag('S','K','Y',' '), LLM_OTF_LANSYS_TAG_STRING("Slovak")				OTF_LANGSYS_SLOVAK			},
	{ LlmMakeTag('S','L','V',' '), LLM_OTF_LANSYS_TAG_STRING("Slovenian")			OTF_LANGSYS_SLOVENIAN		},
	{ LlmMakeTag('L','S','B',' '), LLM_OTF_LANSYS_TAG_STRING("Sorbian_Lower")		OTF_LANGSYS_SORBIAN_LOWER	},
	{ LlmMakeTag('U','S','B',' '), LLM_OTF_LANSYS_TAG_STRING("Sorbian_Upper")		OTF_LANGSYS_SORBIAN_UPPER	},
	{ LlmMakeTag('T','R','K',' '), LLM_OTF_LANSYS_TAG_STRING("Turkish")				OTF_LANGSYS_TURKISH			},
	{ LlmMakeTag('W','E','L',' '), LLM_OTF_LANSYS_TAG_STRING("Welsh")				OTF_LANGSYS_WELSH			},
	{ LlmMakeTag('V','I','T',' '), LLM_OTF_LANSYS_TAG_STRING("Vietnamese")			OTF_LANGSYS_VIETNAMESE		}
};


static const OTFLangSysHead LatinLangSysHead = 
{
	LatinTagArray,
	sizeof(LatinTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_LATIN,
	OTF_LANGSYS_AFAR,
	OTF_LANGSYS_VIETNAMESE 
};

static const OTFLangsysTag CyrillicTagArray[] = {
	{ LlmMakeTag('A','Z','I',' '), LLM_OTF_LANSYS_TAG_STRING("Azeri")	OTF_LANGSYS_AZERI_CYRILLIC	},
	{ LlmMakeTag('R','U','S',' '), LLM_OTF_LANSYS_TAG_STRING("Russian") OTF_LANGSYS_RUSSIAN			},
	{ LlmMakeTag('S','R','B',' '), LLM_OTF_LANSYS_TAG_STRING("Serbian") OTF_LANGSYS_SERBIAN			},
};


static const OTFLangSysHead CyrillicLangSysHead = 
{
	CyrillicTagArray,
	sizeof(CyrillicTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_CYRILLIC,
	OTF_LANGSYS_AZERI_CYRILLIC,
	OTF_LANGSYS_SERBIAN 
};

static const OTFLangsysTag GreekTagArray[] = {
	{ LlmMakeTag('C','O','P',' '), LLM_OTF_LANSYS_TAG_STRING("Coptic") OTF_LANGSYS_COPTIC	},
	{ LlmMakeTag('E','L','L',' '), LLM_OTF_LANSYS_TAG_STRING("Greek")  OTF_LANGSYS_GREEK	},
};


static const OTFLangSysHead GreekLangSysHead = 
{
	GreekTagArray,
	sizeof(GreekTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_GREEK,
	OTF_LANGSYS_COPTIC,
	OTF_LANGSYS_GREEK 
};

static const OTFLangsysTag ArmenianTagArray[] = {
	{ LlmMakeTag('H','V','E',' '), LLM_OTF_LANSYS_TAG_STRING("Armenian") OTF_LANGSYS_ARMENIAN },
};



static const OTFLangSysHead ArmenianLangSysHead = 
{
	ArmenianTagArray,
	sizeof(ArmenianTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_ARMENIAN,
	OTF_LANGSYS_ARMENIAN,
	OTF_LANGSYS_ARMENIAN 
};

static const OTFLangsysTag GeorgianTagArray[] = {
	{ LlmMakeTag('K','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Georgian") OTF_LANGSYS_GEORGIAN },
};



static const OTFLangSysHead GeorgianLangSysHead = 
{
	GeorgianTagArray,
	sizeof(GeorgianTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_GEORGIAN,
	OTF_LANGSYS_GEORGIAN,
	OTF_LANGSYS_GEORGIAN 
};



static const OTFLangsysTag ArabicTagArray[] = 
{
	{ LlmMakeTag('A','R','A',' '), LLM_OTF_LANSYS_TAG_STRING("Arabic")		OTF_LANGSYS_ARABIC		},
	{ LlmMakeTag('A','Z','I',' '), LLM_OTF_LANSYS_TAG_STRING("Azeri")		OTF_LANGSYS_AZERI_ARABIC},
	{ LlmMakeTag('B','L','I',' '), LLM_OTF_LANSYS_TAG_STRING("Balochi")		OTF_LANGSYS_BALOCHI		},
	{ LlmMakeTag('B','L','T',' '), LLM_OTF_LANSYS_TAG_STRING("Balti")		OTF_LANGSYS_BALTI		},
	{ LlmMakeTag('B','B','R',' '), LLM_OTF_LANSYS_TAG_STRING("Berber")		OTF_LANGSYS_BERBER		},
	{ LlmMakeTag('B','R','H',' '), LLM_OTF_LANSYS_TAG_STRING("Brahui")		OTF_LANGSYS_BRAHUI		},
	{ LlmMakeTag('D','G','R',' '), LLM_OTF_LANSYS_TAG_STRING("Dogri")		OTF_LANGSYS_DOGRI		},	
	{ LlmMakeTag('F','A','R',' '), LLM_OTF_LANSYS_TAG_STRING("Farsi")		OTF_LANGSYS_FARSI		},
	{ LlmMakeTag('F','U','L',' '), LLM_OTF_LANSYS_TAG_STRING("Fulani")		OTF_LANGSYS_FULANI		},
	{ LlmMakeTag('H','A','U',' '), LLM_OTF_LANSYS_TAG_STRING("Hausa")		OTF_LANGSYS_HAUSA		},
	{ LlmMakeTag('H','N','D',' '), LLM_OTF_LANSYS_TAG_STRING("Hindko")		OTF_LANGSYS_HINDKO		},
	{ LlmMakeTag('K','N','R',' '), LLM_OTF_LANSYS_TAG_STRING("Kanuri")		OTF_LANGSYS_KANURI		},
	{ LlmMakeTag('K','S','H',' '), LLM_OTF_LANSYS_TAG_STRING("Kashmiri")	OTF_LANGSYS_ARA_KASHMIRI},
	{ LlmMakeTag('K','H','W',' '), LLM_OTF_LANSYS_TAG_STRING("Khowar")		OTF_LANGSYS_KHOWAR		},
	{ LlmMakeTag('K','I','R',' '), LLM_OTF_LANSYS_TAG_STRING("Kirghiz")		OTF_LANGSYS_KIRGHIZ		},
	{ LlmMakeTag('K','U','R',' '), LLM_OTF_LANSYS_TAG_STRING("Kurdish")		OTF_LANGSYS_KURDISH		},
	{ LlmMakeTag('L','D','K',' '), LLM_OTF_LANSYS_TAG_STRING("Ladakhi")		OTF_LANGSYS_LADAKHI		},
	{ LlmMakeTag('M','L','Y',' '), LLM_OTF_LANSYS_TAG_STRING("Malay")		OTF_LANGSYS_MALAY		},
	{ LlmMakeTag('M','N','D',' '), LLM_OTF_LANSYS_TAG_STRING("Mandinka")	OTF_LANGSYS_MANDINKA	},
	{ LlmMakeTag('P','A','S',' '), LLM_OTF_LANSYS_TAG_STRING("Pashto")		OTF_LANGSYS_PASHTO		},
	{ LlmMakeTag('P','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Punjabi")		OTF_LANGSYS_PUNJABI		},
	{ LlmMakeTag('S','R','K',' '), LLM_OTF_LANSYS_TAG_STRING("Saraiki")		OTF_LANGSYS_SARAIKI		},
	{ LlmMakeTag('S','N','D',' '), LLM_OTF_LANSYS_TAG_STRING("Sindhi")		OTF_LANGSYS_ARA_SINDHI	},
	{ LlmMakeTag('S','W','K',' '), LLM_OTF_LANSYS_TAG_STRING("Swahili")		OTF_LANGSYS_SWAHILI		},
	{ LlmMakeTag('U','R','D',' '), LLM_OTF_LANSYS_TAG_STRING("Urdu")		OTF_LANGSYS_URDU		},
	{ LlmMakeTag('U','Y','G',' '), LLM_OTF_LANSYS_TAG_STRING("Uyghur")		OTF_LANGSYS_UYGHUR		}
};


static const OTFLangSysHead ArabicLangSysHead = 
{
	ArabicTagArray,
	sizeof(ArabicTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_ARABIC,
	OTF_LANGSYS_ARABIC,
	OTF_LANGSYS_UYGHUR 
};


static const OTFLangsysTag BengaliTagArray[] = {
	{ LlmMakeTag('A','S','M',' '), LLM_OTF_LANSYS_TAG_STRING("Assamese")	OTF_LANGSYS_ASSAMESE		},
	{ LlmMakeTag('B','E','N',' '), LLM_OTF_LANSYS_TAG_STRING("Bengali")		OTF_LANGSYS_BENGALI			},
	{ LlmMakeTag('G','R','O',' '), LLM_OTF_LANSYS_TAG_STRING("Garo")		OTF_LANGSYS_GARO			},
	{ LlmMakeTag('K','S','I',' '), LLM_OTF_LANSYS_TAG_STRING("Khasi")		OTF_LANGSYS_KHASI			},
	{ LlmMakeTag('M','N','I',' '), LLM_OTF_LANSYS_TAG_STRING("Manipuri")	OTF_LANGSYS_MANIPURI		},
	{ LlmMakeTag('M','U','N',' '), LLM_OTF_LANSYS_TAG_STRING("Mundari")		OTF_LANGSYS_MUNDARI_BENGALI	},
	{ LlmMakeTag('R','I','A',' '), LLM_OTF_LANSYS_TAG_STRING("Riang")		OTF_LANGSYS_RIANG			},
	{ LlmMakeTag('S','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Santali")		OTF_LANGSYS_SANTALI_BENGALI	}
};


static const OTFLangSysHead BengaliLangSysHead = 
{
	BengaliTagArray,
	sizeof(BengaliTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_BENGALI,
	OTF_LANGSYS_ASSAMESE,
	OTF_LANGSYS_SANTALI_BENGALI 
};

static const OTFLangsysTag DevanagariTagArray[] = {	
	{ LlmMakeTag('A','W','A',' '), LLM_OTF_LANSYS_TAG_STRING("Awadhi")		OTF_LANGSYS_AWADHI				},
	{ LlmMakeTag('B','H','I',' '), LLM_OTF_LANSYS_TAG_STRING("Bhili")		OTF_LANGSYS_BHILI				},
	{ LlmMakeTag('B','H','O',' '), LLM_OTF_LANSYS_TAG_STRING("Bhojpuri")	OTF_LANGSYS_BHOJPURI			},
	{ LlmMakeTag('B','R','I',' '), LLM_OTF_LANSYS_TAG_STRING("Braj Bhasha")	OTF_LANGSYS_BRAJ				},
	{ LlmMakeTag('G','A','W',' '), LLM_OTF_LANSYS_TAG_STRING("Garhwali")	OTF_LANGSYS_GARHWALI			},
	{ LlmMakeTag('G','O','N',' '), LLM_OTF_LANSYS_TAG_STRING("Gondi")		OTF_LANGSYS_GONDI_DEVANAGARI	},
	{ LlmMakeTag('H','I','N',' '), LLM_OTF_LANSYS_TAG_STRING("Hindi")		OTF_LANGSYS_HINDI				},
	{ LlmMakeTag('H','O',' ',' '), LLM_OTF_LANSYS_TAG_STRING("Ho")			OTF_LANGSYS_HO					},
	{ LlmMakeTag('H','A','R',' '), LLM_OTF_LANSYS_TAG_STRING("Harauti")		OTF_LANGSYS_HARAUTI				},
	{ LlmMakeTag('K','A','C',' '), LLM_OTF_LANSYS_TAG_STRING("Kachchi")		OTF_LANGSYS_KACHCHI				},
	{ LlmMakeTag('K','S','H',' '), LLM_OTF_LANSYS_TAG_STRING("Kashmiri")	OTF_LANGSYS_KASHMIRI			},
	{ LlmMakeTag('K','O','K',' '), LLM_OTF_LANSYS_TAG_STRING("Konkani")		OTF_LANGSYS_KONKANI				},
	{ LlmMakeTag('K','U','U',' '), LLM_OTF_LANSYS_TAG_STRING("Kurukh")		OTF_LANGSYS_KURUKH				},
	{ LlmMakeTag('L','M','B',' '), LLM_OTF_LANSYS_TAG_STRING("Limbu")		OTF_LANGSYS_LIMBU				},
	{ LlmMakeTag('M','T','H',' '), LLM_OTF_LANSYS_TAG_STRING("Maithili")	OTF_LANGSYS_MAITHILI			},
	{ LlmMakeTag('M','A','R',' '), LLM_OTF_LANSYS_TAG_STRING("Marathi")		OTF_LANGSYS_MARATHI				},
	{ LlmMakeTag('M','A','W',' '), LLM_OTF_LANSYS_TAG_STRING("Marwari")		OTF_LANGSYS_MARWARI				},
	{ LlmMakeTag('M','U','N',' '), LLM_OTF_LANSYS_TAG_STRING("Mundari")		OTF_LANGSYS_MUNDARI_DEVANAGARI	},
	{ LlmMakeTag('N','E','P',' '), LLM_OTF_LANSYS_TAG_STRING("Nepali")		OTF_LANGSYS_NEPALI				},
	{ LlmMakeTag('N','E','W',' '), LLM_OTF_LANSYS_TAG_STRING("Newari")		OTF_LANGSYS_NEWARI				},
	{ LlmMakeTag('S','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Sanskrit")	OTF_LANGSYS_SANSKRIT			},
	{ LlmMakeTag('S','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Santali")		OTF_LANGSYS_SANTALI_DEVANAGARI	},
	{ LlmMakeTag('S','N','D',' '), LLM_OTF_LANSYS_TAG_STRING("Sindhi")		OTF_LANGSYS_SINDHI				}
};


static const OTFLangSysHead DevanagariLangSysHead = 
{
	DevanagariTagArray,
	sizeof(DevanagariTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_DEVANAGARI,
	OTF_LANGSYS_AWADHI,
	OTF_LANGSYS_SINDHI 
};

static const OTFLangsysTag GujratiTagArray[] = {	
	{ LlmMakeTag('G','U','J',' '), LLM_OTF_LANSYS_TAG_STRING("Gujarati")	OTF_LANGSYS_GUJARATI }
};


static const OTFLangSysHead GujaratiLangSysHead = 
{
	GujratiTagArray,
	sizeof(GujratiTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_GUJARATI,
	OTF_LANGSYS_GUJARATI,
	OTF_LANGSYS_GUJARATI 
};

static const OTFLangsysTag GurmukhiTagArray[] = {	
	{ LlmMakeTag('P','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Gurmukhi")	 OTF_LANGSYS_GURMUKHI }
};


static const OTFLangSysHead GurmukhiLangSysHead = 
{
	GurmukhiTagArray,
	sizeof(GurmukhiTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_GURMUKHI,
	OTF_LANGSYS_GURMUKHI,
	OTF_LANGSYS_GURMUKHI 
};

static const OTFLangsysTag KannadaTagArray[] = {	
	{ LlmMakeTag('K','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Kannada") OTF_LANGSYS_KANNADA },
	{ LlmMakeTag('T','U','L',' '), LLM_OTF_LANSYS_TAG_STRING("Tulu")	OTF_LANGSYS_TULU	}
};


static const OTFLangSysHead KannadaLangSysHead = 
{
	KannadaTagArray,
	sizeof(KannadaTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_KANNADA,
	OTF_LANGSYS_KANNADA,
	OTF_LANGSYS_TULU 
};

static const OTFLangsysTag MalayalamTagArray[] = {		
	{ LlmMakeTag('M','A','L',' '), LLM_OTF_LANSYS_TAG_STRING("Malayalam-Old")		OTF_LANGSYS_MALAYALAM_OLD },
	{ LlmMakeTag('M','L','R',' '), LLM_OTF_LANSYS_TAG_STRING("Malayalam-Reformed")  OTF_LANGSYS_MALAYALAM_NEW }
};


static const OTFLangSysHead MalayalamLangSysHead = 
{
	MalayalamTagArray,
	sizeof(MalayalamTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_MALAYALAM,
	OTF_LANGSYS_MALAYALAM_OLD,
	OTF_LANGSYS_MALAYALAM_NEW 
};

static const OTFLangsysTag OriyaTagArray[] = {	
	{ LlmMakeTag('O','R','I',' '), LLM_OTF_LANSYS_TAG_STRING("Oriya")		OTF_LANGSYS_ORIYA			},
	{ LlmMakeTag('S','A','T',' '), LLM_OTF_LANSYS_TAG_STRING("Santali")		OTF_LANGSYS_SANTALI_ORIYA	}
};


static const OTFLangSysHead OriyaLangSysHead = 
{
	OriyaTagArray,
	sizeof(OriyaTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_ORIYA,
	OTF_LANGSYS_ORIYA,
	OTF_LANGSYS_SANTALI_ORIYA 
};

static const OTFLangsysTag TamilTagArray[] = {	
	{ LlmMakeTag('B','A','D',' '), LLM_OTF_LANSYS_TAG_STRING("Badaga")  OTF_LANGSYS_BADAGA	},
	{ LlmMakeTag('T','A','M',' '), LLM_OTF_LANSYS_TAG_STRING("Tamil")	OTF_LANGSYS_TAMIL	}
};


static const OTFLangSysHead TamilLangSysHead = 
{
	TamilTagArray,
	sizeof(TamilTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_TAMIL,
	OTF_LANGSYS_BADAGA,
	OTF_LANGSYS_TAMIL 
};

static const OTFLangsysTag TeluguTagArray[] = {	
	{ LlmMakeTag('G','O','N',' '), LLM_OTF_LANSYS_TAG_STRING("Gondi")	OTF_LANGSYS_GONDI_TELUGU},
	{ LlmMakeTag('T','E','L',' '), LLM_OTF_LANSYS_TAG_STRING("Telugu")  OTF_LANGSYS_TELUGU		},
};


static const OTFLangSysHead TeluguLangSysHead = 
{
	TeluguTagArray,
	sizeof(TeluguTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_TELUGU,
	OTF_LANGSYS_GONDI_TELUGU,
	OTF_LANGSYS_TELUGU 
};


static const OTFLangsysTag HebrewTagArray[] = {
	{ LlmMakeTag('I','W','R',' '), LLM_OTF_LANSYS_TAG_STRING("Hebrew") OTF_LANGSYS_HEBREW },
	{ LlmMakeTag('J','U','D',' '), LLM_OTF_LANSYS_TAG_STRING("Judezmo") OTF_LANGSYS_JUDEZMO },
	{ LlmMakeTag('J','I','I',' '), LLM_OTF_LANSYS_TAG_STRING("Yiddish") OTF_LANGSYS_YIDDISH }
};


static const OTFLangSysHead HebrewLangSysHead = 
{
	HebrewTagArray,
	sizeof(HebrewTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_HEBREW,
	OTF_LANGSYS_HEBREW,
	OTF_LANGSYS_YIDDISH 
};



static const OTFLangsysTag KoreanTagArray[] = {
	{ LlmMakeTag('K','O','R',' '), LLM_OTF_LANSYS_TAG_STRING("Korean") OTF_LANGSYS_KOREAN }
};


static const OTFLangSysHead KoreanLangSysHead = 
{
	KoreanTagArray,
	sizeof(KoreanTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_HANGUL,
	OTF_LANGSYS_KOREAN,
	OTF_LANGSYS_KOREAN 
};


static const OTFLangsysTag ThaiTagArray[] = {
	{ LlmMakeTag('K','U','Y',' '), LLM_OTF_LANSYS_TAG_STRING("Kuy")				OTF_LANGSYS_KUY				},
	{ LlmMakeTag('P','A','L',' '), LLM_OTF_LANSYS_TAG_STRING("Pali")			OTF_LANGSYS_PALI			},
	{ LlmMakeTag('S','A','N',' '), LLM_OTF_LANSYS_TAG_STRING("Thai-Sanskrit")	OTF_LANGSYS_THAI_SANSKRIT	},
	{ LlmMakeTag('T','H','A',' '), LLM_OTF_LANSYS_TAG_STRING("Thai")			OTF_LANGSYS_THAI			}
};


static const OTFLangSysHead ThaiLangSysHead = 
{
	ThaiTagArray,
	sizeof(ThaiTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_THAI,
	OTF_LANGSYS_KUY,
	OTF_LANGSYS_THAI 
};


static const OTFLangsysTag ThaanaTagArray[] = {
	{ LlmMakeTag('D','I','V',' '), LLM_OTF_LANSYS_TAG_STRING("Divehi")		OTF_LANGSYS_DIVEHI }
};


static const OTFLangSysHead ThaanaLangSysHead = 
{
	ThaanaTagArray,
	sizeof(ThaanaTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_THAANA,
	OTF_LANGSYS_DIVEHI,
	OTF_LANGSYS_DIVEHI 
};



static const OTFLangsysTag LaoTagArray[] = {
	{ LlmMakeTag('L','A','O',' '), LLM_OTF_LANSYS_TAG_STRING("Lao")		OTF_LANGSYS_LAO }
};


static const OTFLangSysHead LaoLangSysHead = 
{
	LaoTagArray,
	sizeof(LaoTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_LAO,
	OTF_LANGSYS_LAO,
	OTF_LANGSYS_LAO 
};



static const OTFLangsysTag SyriacTagArray[] = {
	{ LlmMakeTag('S','Y','R',' '), LLM_OTF_LANSYS_TAG_STRING("Syriac")		OTF_LANGSYS_SYRIAC }
};


static const OTFLangSysHead SyriacLangSysHead = 
{
	SyriacTagArray,
	sizeof(SyriacTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_SYRIAC,
	OTF_LANGSYS_SYRIAC,
	OTF_LANGSYS_SYRIAC 
};



static const OTFLangsysTag KhmerTagArray[] = {
	{ LlmMakeTag('K','H','M',' '), LLM_OTF_LANSYS_TAG_STRING("Khmer")		OTF_LANGSYS_KHMER }
};


static const OTFLangSysHead KhmerLangSysHead = 
{
	KhmerTagArray,
	sizeof(KhmerTagArray)/sizeof(OTFLangsysTag),
	LLM_SCR_KHMER,
	OTF_LANGSYS_KHMER,
	OTF_LANGSYS_KHMER 
};



static const OTFLangSysHead * const LangSysHeadArray [LLM_MAX_OTF_SCRIPT_ID] =
{
	&ArabicLangSysHead,		
	&ArmenianLangSysHead,	
	NULL,					
	&BengaliLangSysHead,	
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	&CyrillicLangSysHead,   
	NULL,					
	&DevanagariLangSysHead,	
	NULL,					
	&GeorgianLangSysHead,	
	NULL,					
	&GreekLangSysHead,		
	&GujaratiLangSysHead,	
	&GurmukhiLangSysHead,	
	NULL,					
	&KoreanLangSysHead,		
	NULL,					
	&HebrewLangSysHead,		
	NULL,					
	&KannadaLangSysHead,	
	NULL,					
	&KhmerLangSysHead,		
	&LaoLangSysHead,		
	&LatinLangSysHead,		
	NULL,					
	&MalayalamLangSysHead,	
    NULL,					
	NULL,					
	NULL,					
	NULL,					
	&OriyaLangSysHead,		
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
	NULL,					
   	&SyriacLangSysHead,		
   	NULL,					
	NULL,					
	NULL,					
	NULL,					
	&TamilLangSysHead,		
	&TeluguLangSysHead,		
	&ThaanaLangSysHead,		
	&ThaiLangSysHead,		
	NULL,					
	NULL,					
	NULL,					
}; 


static const UniRangeScript scriptMappingArray0[] = 
{
	{0x0000,0x036f,LLM_SCR_LATIN	},
	{0x0370,0x03ff,LLM_SCR_GREEK	}
};
static const UniRangeScript scriptMappingArray1[] = 
{
	{0x0400,0x052f,LLM_SCR_CYRILLIC	},
	{0x0530,0x058f,LLM_SCR_ARMENIAN	},
	{0x0590,0x05ff,LLM_SCR_HEBREW	},
	{0x0600,0x06ff,LLM_SCR_ARABIC	},
	{0x0700,0x074f,LLM_SCR_SYRIAC	},
	{0x0750,0x077f,LLM_SCR_ARABIC	},
	{0x0780,0x07bf,LLM_SCR_THAANA	},
	{0x07c0,0x07ff,LLM_SCR_NKO		}
};
static const UniRangeScript scriptMappingArray2[] = 
{
	{0x0900,0x097f,LLM_SCR_DEVANAGARI},
	{0x0980,0x09ff,LLM_SCR_BENGALI	},
	{0x0a00,0x0a7f,LLM_SCR_GURMUKHI	},
	{0x0a80,0x0aff,LLM_SCR_GUJARATI	},
	{0x0b00,0x0b7f,LLM_SCR_ORIYA	},
	{0x0b80,0x0bff,LLM_SCR_TAMIL	}
};
static const UniRangeScript scriptMappingArray3[] = 
{
	{0x0c00,0x0c7f,LLM_SCR_TELUGU	},
	{0x0c80,0x0cff,LLM_SCR_KANNADA	},
	{0x0d00,0x0d7f,LLM_SCR_MALAYALAM},
	{0x0d80,0x0dff,LLM_SCR_SINHALA	},
	{0x0e00,0x0e7f,LLM_SCR_THAI		},
	{0x0e80,0x0eff,LLM_SCR_LAO		},
	{0x0f00,0x0fff,LLM_SCR_TIBETAN	}
};
static const UniRangeScript scriptMappingArray4[] = 
{
	{0x1000,0x109f,LLM_SCR_MYANMAR	},
	{0x10a0,0x10ff,LLM_SCR_GEORGIAN	},
	{0x1100,0x11ff,LLM_SCR_JAMO		},
	{0x1200,0x139f,LLM_SCR_ETHIOPIC	},
	{0x13a0,0x13ff,LLM_SCR_CHEROKEE	}
};
static const UniRangeScript scriptMappingArray5[] = 
{
	{0x1400,0x167f,LLM_SCR_CANADIAN	},
	{0x1680,0x169f,LLM_SCR_OGHAM	},
	{0x16a0,0x16ff,LLM_SCR_RUNIC	},
	{0x1700,0x171f,LLM_SCR_TAGALOG	},
	{0x1720,0x173f,LLM_SCR_HANUNOO	},
	{0x1740,0x175f,LLM_SCR_BUHID	},
	{0x1760,0x177f,LLM_SCR_TAGBANWA	},
	{0x1780,0x17ff,LLM_SCR_KHMER	}
};
static const UniRangeScript scriptMappingArray6[] = 
{
	{0x1800,0x18af,LLM_SCR_MONGOLIAN},
	{0x1900,0x194f,LLM_SCR_LIMBU	},
	{0x1950,0x197f,LLM_SCR_TAILE	},
	{0x1980,0x19df,LLM_SCR_TAILU	},
	{0x19e0,0x19ff,LLM_SCR_KHMER	},
	{0x1a00,0x1a1f,LLM_SCR_BUGINESE	},
	{0x1b00,0x1b7f,LLM_SCR_BALINESE	}
};
static const UniRangeScript scriptMappingArray7[] = 
{
	{0x1d00,0x1dbf,LLM_SCR_PHOENICIAN},
	{0x1dc0,0x1fff,LLM_SCR_LATIN	}
};
static const UniRangeScript scriptMappingArray8[] = 
{
	{0x2000,0x23ff,LLM_SCR_LATIN	}
};
static const UniRangeScript scriptMappingArray9[] = 
{
	{0x2400,0x27ff,LLM_SCR_LATIN	}
};
static const UniRangeScript scriptMappingArray10[] = 
{
	{0x2800,0x28ff,LLM_SCR_BRAILLE  },
	{0x2900,0x2bff,LLM_SCR_LATIN	}
};
static const UniRangeScript scriptMappingArray11[] = 
{
	{0x2c00,0x2c5f,LLM_SCR_GLAGOLITIC},
	{0x2c60,0x2c7f,LLM_SCR_LATIN	},
	{0x2c80,0x2cff,LLM_SCR_COPTIC	},		
	{0x2d00,0x2d2f,LLM_SCR_GEORGIAN	},
	{0x2d30,0x2d7f,LLM_SCR_TIFINAGH	},
	{0x2d80,0x2ddf,LLM_SCR_ETHIOPIC	},
	{0x2e00,0x2e7f,LLM_SCR_LATIN	},
	{0x2e80,0x2fff,LLM_SCR_CJK		},
};
static const UniRangeScript scriptMappingArray12[] = 
{
	{0x3000,0x303f,LLM_SCR_CJK		},
	{0x3040,0x30ff,LLM_SCR_KATAKANA	},
	{0x3100,0x312f,LLM_SCR_BOPOMOFO	},
	{0x3130,0x318f,LLM_SCR_JAMO		},
	{0x3190,0x319f,LLM_SCR_CJK		},
	{0x31a0,0x31bf,LLM_SCR_BOPOMOFO	},
	{0x31c0,0x31ef,LLM_SCR_CJK		},
	{0x31f0,0x31ff,LLM_SCR_KATAKANA	},
	{0x3200,0x33ff,LLM_SCR_CJK		}
};

static const UniRangeScript scriptMappingArray13[] = 
{
	{0x3400,0x37ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray14[] = 
{
	{0x3800,0x3bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray15[] = 
{
	{0x3c00,0x3fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray16[] = 
{
	{0x4000,0x43ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray17[] = 
{
	{0x4400,0x47ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray18[] = 
{
	{0x4800,0x4bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray19[] = 
{
	{0x4c00,0x4dbf,LLM_SCR_CJK		},
	{0x4dc0,0x4dff,LLM_SCR_YI		},
	{0x4e00,0x4fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray20[] = 
{
	{0x5000,0x53ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray21[] = 
{
	{0x5400,0x56ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray22[] = 
{
	{0x5800,0x5bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray23[] = 
{
	{0x5c00,0x5fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray24[] = 
{
	{0x6000,0x63ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray25[] = 
{
	{0x6400,0x67ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray26[] = 
{
	{0x6800,0x6bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray27[] = 
{
	{0x6c00,0x6fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray28[] = 
{
	{0x7000,0x73ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray29[] = 
{
	{0x7400,0x77ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray30[] = 
{
	{0x7800,0x7bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray31[] = 
{
	{0x7c00,0x7fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray32[] = 
{
	{0x8000,0x83ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray33[] = 
{
	{0x8400,0x87ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray34[] = 
{
	{0x8800,0x8bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray35[] = 
{
	{0x8c00,0x8fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray36[] = 
{
	{0x9000,0x93ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray37[] = 
{
	{0x9400,0x97ff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray38[] = 
{
	{0x9800,0x9bff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray39[] = 
{
	{0x9c00,0x9fff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray40[] = 
{
	{0xa000,0xa3ff,LLM_SCR_YI		}
};
static const UniRangeScript scriptMappingArray41[] = 
{
	{0xa400,0xa4cf,LLM_SCR_YI		},
	{0xa700,0xa71f,LLM_SCR_CJK		},
	{0xa720,0xa7ff,LLM_SCR_LATIN	}
};
static const UniRangeScript scriptMappingArray42[] = 
{
	{0xa800,0xa82f,LLM_SCR_SYLOTI	},
	{0xa840,0xa87f,LLM_SCR_PHAG	}
};
static const UniRangeScript scriptMappingArray43[] = 
{
	{0xac00,0xafff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray44[] = 
{
	{0xb000,0xb3ff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray45[] = 
{
	{0xb400,0xb7ff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray46[] = 
{
	{0xb800,0xbbff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray47[] = 
{
	{0xbc00,0xbfff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray48[] = 
{
	{0xc000,0xc3ff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray49[] = 
{
	{0xc400,0xc7ff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray50[] = 
{
	{0xc800,0xcbff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray51[] = 
{
	{0xcc00,0xcfff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray52[] = 
{
	{0xd000,0xd3ff,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray53[] = 
{
	{0xd400,0xd7af,LLM_SCR_HANGUL	}
};
static const UniRangeScript scriptMappingArray54[] = 
{
	{0xd800,0xdbff,LLM_SCR_CJK		}
};
static const UniRangeScript scriptMappingArray55[] = 
{
	{0xdc00,0xdfff,LLM_SCR_CJK		},
};
static const UniRangeScript scriptMappingArray56[] = 
{
	{0xe000,0xe3ff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray57[] = 
{
	{0xe400,0xe7ff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray58[] = 
{
	{0xe800,0xebff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray59[] = 
{
	{0xec00,0xefff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray60[] = 
{
	{0xf000,0xf3ff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray61[] = 
{
	{0xf400,0xf7ff,LLM_SCR_PRIVATE	}
};
static const UniRangeScript scriptMappingArray62[] = 
{
	{0xf800,0xf8ff,LLM_SCR_PRIVATE	},
	{0xf900,0xfaff,LLM_SCR_CJK		},
	{0xfb00,0xfb12,LLM_SCR_LATIN	},
	{0xfb13,0xfb1c,LLM_SCR_ARMENIAN	},
	{0xfb1D,0xfb4f,LLM_SCR_HEBREW	},
	{0xfb50,0xfbff,LLM_SCR_ARABIC	}
};

static const UniRangeScript scriptMappingArray63[] = 
{
	{0xfc00,0xfdff,LLM_SCR_ARABIC	},
	{0xfe30,0xfe4f,LLM_SCR_CJK		},
	{0xfe70,0xfeff,LLM_SCR_ARABIC	}
};

static const uint32 scriptMappingArray63Length = sizeof(scriptMappingArray63)/sizeof(UniRangeScript);

typedef struct UniRangeScriptNode_t
{
	const UniRangeScript * array;
	uint32 arrayLength;

}UniRangeScriptNode;

#define DEFINE_LLM_SCRIPT_MAPPING_NODE(__scriptNode) { __scriptNode, sizeof(__scriptNode)/sizeof(UniRangeScript) }

static const UniRangeScriptNode hashMappingArray[] = 
{
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray0) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray1) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray2) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray3) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray4) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray5) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray6) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray7) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray8) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray9) ,
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray10),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray11),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray12),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray13),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray14),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray15),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray16),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray17),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray18),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray19),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray20),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray21),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray22),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray23),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray24),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray25),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray26),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray27),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray28),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray29),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray30),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray31),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray32),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray33),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray34),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray35),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray36),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray37),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray38),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray39),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray40),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray41),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray42),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray43),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray44),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray45),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray46),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray47),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray48),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray49),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray50),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray51),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray52),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray53),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray54),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray55),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray56),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray57),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray58),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray59),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray60),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray61),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray62),
	DEFINE_LLM_SCRIPT_MAPPING_NODE(scriptMappingArray63)
};

const OTFLangsysTag * 
getLangFromID(LLMScriptName scriptID, LLMLangName langID)
{
	register const OTFLangSysHead * langHead = LangSysHeadArray[scriptID];
	
	if((langHead != NULL) && (langID >= langHead->firstID) && (langID <= langHead->lastID))
	{
		
		return &langHead->tagArray[langID - langHead->firstID];
	}
	else
	{
		
		return &DefaultLangsysTag;
	}
	
}


const OTFLangsysTag * 
getLangFromTag(uint32 tag, LLMScriptName scriptID)
{
	register uint32 index;
	register const OTFLangSysHead * langHead = LangSysHeadArray[scriptID];

#ifdef LLM_DEBUG_PRINT
	printf("%c%c%c%c ", (tag >> 24) & 0xff, (tag >> 16) & 0xff, (tag >> 8) & 0xff, (tag) & 0xff);
#endif 

	LLM_NORMALIZE_TAG_TO_CAPS(tag);
	
	if(langHead == NULL)
	{
		return NULL;
	}

	for(index = 0; index < langHead->arraySize; index ++)
	{
		if(langHead->tagArray[index].tag == tag)
		{
			return &langHead->tagArray[index];
		}
	}

	
	return NULL;

}

const OTFLangSysHead * getLangSysHeadFromID(LLMScriptName scriptEnum INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	LLM_CLIENT_ASSERT((scriptEnum < LLM_MAX_OTF_SCRIPT_ID), LLM_ERR_INTERNAL_GET_LANGSYS, llmEnv);
	return LangSysHeadArray[scriptEnum];
}



const OTFScriptTag * getScriptfromLang(LLMLangName langEnum)
{
	register uint16 index;

	for(index = 0; index < LLM_MAX_OTF_SCRIPT_ID; index ++)
	{
		if((LangSysHeadArray[index] != NULL) && ((langEnum >= LangSysHeadArray[index]->firstID) && (langEnum <= LangSysHeadArray[index]->lastID)))
		{
			return getScriptFromID(LangSysHeadArray[index]->script);
		}
	}

	
	return NULL;

}


uint16 
getScriptType(LLMUnicode unicode)
{
	const UniRangeScript *headNode = hashMappingArray[unicode >> 10].array;
	register const UniRangeScript * obj;
	
	register int mid;
	register int ini = 0;
	register int fin;
	
	fin = hashMappingArray[unicode >> 10].arrayLength;

	while(ini < fin)
	{
		mid = ((ini + fin) >> 1);
		obj = headNode + mid;

		if(unicode > obj->finalUni)
		{
			ini = mid + 1;
		}
		else if(unicode < obj->initialUni)
		{
			fin = mid;
		}
		else
		{
			return (uint16)obj->tag;
		}
	}

	
	if(fin == 1)
	{
		return (uint16)headNode->tag;
	}
	
	return LLM_SCR_DEFAULT;

}


uint8 
LLM_isLangValid( LLMLangName langID, LLMScriptName scriptID)
{
	if((LangSysHeadArray[scriptID] != NULL) && (langID >= LangSysHeadArray[scriptID]->firstID) && (langID <= LangSysHeadArray[scriptID]->lastID) )
	{
		return 1;
	}
	else
	{
		return 0;
	}

}



#endif 



