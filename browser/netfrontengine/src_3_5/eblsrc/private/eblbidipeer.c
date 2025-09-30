/*
	eblbidipeer.c
	Copyright(c) 1996-2005 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/basis/bidi.h>

typedef struct _boundaries{
    int lower;
    int upper;
}TBoundaries;

/* http://www.unicode.org/Public/UNIDATA/extracted/DerivedBidiClass.txt */

    /*Bidi_Class=Right_To_Left*/
    const TBoundaries R_Class[] =
    {
        {0x0590,         },  /* R # Cn       <reserved-0590>*/
        {0x05BA,         },  /* R # Cn       <reserved-05BA> */
        {0x05BE,         },  /* R # Po       HEBREW PUNCTUATION MAQAF */
        {0x05C0,         },  /* R # Po       HEBREW PUNCTUATION PASEQ*/
        {0x05C3,         },  /* R # Po       HEBREW PUNCTUATION SOF PASUQ*/
        {0x05C6,         },  /* R # Po       HEBREW PUNCTUATION NUN HAFUKHA*/
        {0x05C8,  0x005FF},
        {0x07C0,  0x008FF},  /* R # Cn [320] <reserved-07C0>, 0x<reserved-08FF>*/
        {0x200F,         },  /* R # Cf       RIGHT-TO-LEFT MARK*/
        {0xFB1D,         },  /* R # Lo       HEBREW LETTER YOD WITH HIRIQ*/
        {0xFB1F,  0x0FB28},  /* R # Lo  [10] HEBREW LIGATURE YIDDISH YOD YOD PATAH, 0xHEBREW LETTER WIDE TAV*/
        {0xFB2A,  0x0FB4F},
        {0x10800, 0x10A00}, 
        {0x10A04,        },  /* R # Cn       <reserved-10A04>*/
        {0x10A07, 0x10A0B},  /* R # Cn   [5] <reserved-10A07>, 0x<reserved-10A0B>*/
        {0x10A10, 0x10A37},
        {0x10A3B, 0x10A3E},  /* R # Cn   [4] <reserved-10A3B>, 0x<reserved-10A3E>*/
        {0x10A40, 0x10FFF}
    };


    const TBoundaries NSM_Class[] = 
    {
        {0x0300,0x036F   }, // NSM # Mn [112] COMBINING GRAVE ACCENT,0xCOMBINING LATIN SMALL LETTER X
        {0x0483,0x0486    }, // NSM # Mn   [4] COMBINING CYRILLIC TITLO,0xCOMBINING CYRILLIC PSILI PNEUMATA
        {0x0488,0x0489    }, // NSM # Me   [2] COMBINING CYRILLIC HUNDRED THOUSANDS SIGN,0xCOMBINING CYRILLIC MILLIONS SIGN
        {0x0591,0x05B9    }, // NSM # Mn  [41] HEBREW ACCENT ETNAHTA,0xHEBREW POINT HOLAM
        {0x05BB,0x05BD    }, // NSM # Mn   [3] HEBREW POINT QUBUTS,0xHEBREW POINT METEG
        {0x05BF,0x05BF    }, // NSM # Mn       HEBREW POINT RAFE
        {0x05C1,0x05C2    }, // NSM # Mn   [2] HEBREW POINT SHIN DOT,0xHEBREW POINT SIN DOT
        {0x05C4,0x05C5    }, // NSM # Mn   [2] HEBREW MARK UPPER DOT,0xHEBREW MARK LOWER DOT
        {0x05C7,0x05C7    }, // NSM # Mn       HEBREW POINT QAMATS QATAN
        {0x0610,0x0615    }, // NSM # Mn   [6] ARABIC SIGN SALLALLAHOU ALAYHE WASSALLAM,0xARABIC SMALL HIGH TAH
        {0x064B,0x065E    }, // NSM # Mn  [20] ARABIC FATHATAN,0xARABIC FATHA WITH TWO DOTS
        {0x0670,0x0670    }, // NSM # Mn       ARABIC LETTER SUPERSCRIPT ALEF
        {0x06D6,0x06DC    }, // NSM # Mn   [7] ARABIC SMALL HIGH LIGATURE SAD WITH LAM WITH ALEF MAKSURA,0xARABIC SMALL HIGH SEEN
        {0x06DE,0x06E4    },
        {0x06E7,0x06E8    }, // NSM # Mn   [2] ARABIC SMALL HIGH YEH,0xARABIC SMALL HIGH NOON
        {0x06EA,0x06ED    }, // NSM # Mn   [4] ARABIC EMPTY CENTRE LOW STOP,0xARABIC SMALL LOW MEEM
        {0x0711,0x0711    }, // NSM # Mn       SYRIAC LETTER SUPERSCRIPT ALAPH
        {0x0730,0x074A    }, // NSM # Mn  [27] SYRIAC PTHAHA ABOVE,0xSYRIAC BARREKH
        {0x07A6,0x07B0    }, // NSM # Mn  [11] THAANA ABAFILI,0xTHAANA SUKUN
        {0x0901,0x0902    }, // NSM # Mn   [2] DEVANAGARI SIGN CANDRABINDU,0xDEVANAGARI SIGN ANUSVARA
        {0x093C,0x093C    }, // NSM # Mn       DEVANAGARI SIGN NUKTA
        {0x0941,0x0948    }, // NSM # Mn   [8] DEVANAGARI VOWEL SIGN U,0xDEVANAGARI VOWEL SIGN AI
        {0x094D,0x094D    }, // NSM # Mn       DEVANAGARI SIGN VIRAMA
        {0x0951,0x0954    }, // NSM # Mn   [4] DEVANAGARI STRESS SIGN UDATTA,0xDEVANAGARI ACUTE ACCENT
        {0x0962,0x0963    }, // NSM # Mn   [2] DEVANAGARI VOWEL SIGN VOCALIC L,0xDEVANAGARI VOWEL SIGN VOCALIC LL
        {0x0981,0x0981    }, // NSM # Mn       BENGALI SIGN CANDRABINDU
        {0x09BC,0x09BC    }, // NSM # Mn       BENGALI SIGN NUKTA
        {0x09C1,0x09C4    }, // NSM # Mn   [4] BENGALI VOWEL SIGN U,0xBENGALI VOWEL SIGN VOCALIC RR
        {0x09CD,0x09CD    }, // NSM # Mn       BENGALI SIGN VIRAMA
        {0x09E2,0x09E3    }, // NSM # Mn   [2] BENGALI VOWEL SIGN VOCALIC L,0xBENGALI VOWEL SIGN VOCALIC LL
        {0x0A01,0x0A02    }, // NSM # Mn   [2] GURMUKHI SIGN ADAK BINDI,0xGURMUKHI SIGN BINDI
        {0x0A3C,0x0A3C    }, // NSM # Mn       GURMUKHI SIGN NUKTA
        {0x0A41,0x0A42    }, // NSM # Mn   [2] GURMUKHI VOWEL SIGN U,0xGURMUKHI VOWEL SIGN UU
        {0x0A47,0x0A48    }, // NSM # Mn   [2] GURMUKHI VOWEL SIGN EE,0xGURMUKHI VOWEL SIGN AI
        {0x0A4B,0x0A4D    }, // NSM # Mn   [3] GURMUKHI VOWEL SIGN OO,0xGURMUKHI SIGN VIRAMA
        {0x0A70,0x0A71    }, // NSM # Mn   [2] GURMUKHI TIPPI,0xGURMUKHI ADDAK
        {0x0A81,0x0A82    }, // NSM # Mn   [2] GUJARATI SIGN CANDRABINDU,0xGUJARATI SIGN ANUSVARA
        {0x0ABC,0x0ABC    }, // NSM # Mn       GUJARATI SIGN NUKTA
        {0x0AC1,0x0AC5    }, // NSM # Mn   [5] GUJARATI VOWEL SIGN U,0xGUJARATI VOWEL SIGN CANDRA E
        {0x0AC7,0x0AC8    }, // NSM # Mn   [2] GUJARATI VOWEL SIGN E,0xGUJARATI VOWEL SIGN AI
        {0x0ACD,0x0ACD    }, // NSM # Mn       GUJARATI SIGN VIRAMA
        {0x0AE2,0x0AE3    }, // NSM # Mn   [2] GUJARATI VOWEL SIGN VOCALIC L,0xGUJARATI VOWEL SIGN VOCALIC LL
        {0x0B01,0x0B01    }, // NSM # Mn       ORIYA SIGN CANDRABINDU
        {0x0B3C,0x0B3C    }, // NSM # Mn       ORIYA SIGN NUKTA
        {0x0B3F,0x0B3F    }, // NSM # Mn       ORIYA VOWEL SIGN I
        {0x0B41,0x0B43    }, // NSM # Mn   [3] ORIYA VOWEL SIGN U,0xORIYA VOWEL SIGN VOCALIC R
        {0x0B4D,0x0B4D    }, // NSM # Mn       ORIYA SIGN VIRAMA
        {0x0B56,0x0B56    }, // NSM # Mn       ORIYA AI LENGTH MARK
        {0x0B82,0x0B82    }, // NSM # Mn       TAMIL SIGN ANUSVARA
        {0x0BC0,0x0BC0    }, // NSM # Mn       TAMIL VOWEL SIGN II
        {0x0BCD,0x0BCD    }, // NSM # Mn       TAMIL SIGN VIRAMA
        {0x0C3E,0x0C40    }, // NSM # Mn   [3] TELUGU VOWEL SIGN AA,0xTELUGU VOWEL SIGN II
        {0x0C46,0x0C48    }, // NSM # Mn   [3] TELUGU VOWEL SIGN E,0xTELUGU VOWEL SIGN AI
        {0x0C4A,0x0C4D    }, // NSM # Mn   [4] TELUGU VOWEL SIGN O,0xTELUGU SIGN VIRAMA
        {0x0C55,0x0C56    }, // NSM # Mn   [2] TELUGU LENGTH MARK,0xTELUGU AI LENGTH MARK
        {0x0CBC,0x0CBC    }, // NSM # Mn       KANNADA SIGN NUKTA
        {0x0CCC,0x0CCD    }, // NSM # Mn   [2] KANNADA VOWEL SIGN AU,0xKANNADA SIGN VIRAMA
        {0x0D41,0x0D43    }, // NSM # Mn   [3] MALAYALAM VOWEL SIGN U,0xMALAYALAM VOWEL SIGN VOCALIC R
        {0x0D4D,0x0D4D    }, // NSM # Mn       MALAYALAM SIGN VIRAMA
        {0x0DCA,0x0DCA    }, // NSM # Mn       SINHALA SIGN AL-LAKUNA
        {0x0DD2,0x0DD4    }, // NSM # Mn   [3] SINHALA VOWEL SIGN KETTI IS-PILLA,0xSINHALA VOWEL SIGN KETTI PAA-PILLA
        {0x0DD6,0x0DD6    }, // NSM # Mn       SINHALA VOWEL SIGN DIGA PAA-PILLA
        {0x0E31,0x0E31    }, // NSM # Mn       THAI CHARACTER MAI HAN-AKAT
        {0x0E34,0x0E3A    }, // NSM # Mn   [7] THAI CHARACTER SARA I,0xTHAI CHARACTER PHINTHU
        {0x0E47,0x0E4E    }, // NSM # Mn   [8] THAI CHARACTER MAITAIKHU,0xTHAI CHARACTER YAMAKKAN
        {0x0EB1,0x0EB1    }, // NSM # Mn       LAO VOWEL SIGN MAI KAN
        {0x0EB4,0x0EB9    }, // NSM # Mn   [6] LAO VOWEL SIGN I,0xLAO VOWEL SIGN UU
        {0x0EBB,0x0EBC    }, // NSM # Mn   [2] LAO VOWEL SIGN MAI KON,0xLAO SEMIVOWEL SIGN LO
        {0x0EC8,0x0ECD    }, // NSM # Mn   [6] LAO TONE MAI EK,0xLAO NIGGAHITA
        {0x0F18,0x0F19    }, // NSM # Mn   [2] TIBETAN ASTROLOGICAL SIGN -KHYUD PA,0xTIBETAN ASTROLOGICAL SIGN SDONG TSHUGS
        {0x0F35,0x0F35    }, // NSM # Mn       TIBETAN MARK NGAS BZUNG NYI ZLA
        {0x0F37,0x0F37    }, // NSM # Mn       TIBETAN MARK NGAS BZUNG SGOR RTAGS
        {0x0F39,0x0F39    }, // NSM # Mn       TIBETAN MARK TSA -PHRU
        {0x0F71,0x0F7E    }, // NSM # Mn  [14] TIBETAN VOWEL SIGN AA,0xTIBETAN SIGN RJES SU NGA RO
        {0x0F80,0x0F84    }, // NSM # Mn   [5] TIBETAN VOWEL SIGN REVERSED I,0xTIBETAN MARK HALANTA
        {0x0F86,0x0F87    }, // NSM # Mn   [2] TIBETAN SIGN LCI RTAGS,0xTIBETAN SIGN YANG RTAGS
        {0x0F90,0x0F97    }, // NSM # Mn   [8] TIBETAN SUBJOINED LETTER KA,0xTIBETAN SUBJOINED LETTER JA
        {0x0F99,0x0FBC    }, // NSM # Mn  [36] TIBETAN SUBJOINED LETTER NYA,0xTIBETAN SUBJOINED LETTER FIXED-FORM RA
        {0x0FC6,0x0FC6    }, // NSM # Mn       TIBETAN SYMBOL PADMA GDAN
        {0x102D,0x1030    }, // NSM # Mn   [4] MYANMAR VOWEL SIGN I,0xMYANMAR VOWEL SIGN UU
        {0x1032,0x1032    }, // NSM # Mn       MYANMAR VOWEL SIGN AI
        {0x1036,0x1037    }, // NSM # Mn   [2] MYANMAR SIGN ANUSVARA,0xMYANMAR SIGN DOT BELOW
        {0x1039,0x1039    }, // NSM # Mn       MYANMAR SIGN VIRAMA
        {0x1058,0x1059    }, // NSM # Mn   [2] MYANMAR VOWEL SIGN VOCALIC L,0xMYANMAR VOWEL SIGN VOCALIC LL
        {0x135F,0x135F    }, // NSM # Mn       ETHIOPIC COMBINING GEMINATION MARK
        {0x1712,0x1714    }, // NSM # Mn   [3] TAGALOG VOWEL SIGN I,0xTAGALOG SIGN VIRAMA
        {0x1732,0x1734    }, // NSM # Mn   [3] HANUNOO VOWEL SIGN I,0xHANUNOO SIGN PAMUDPOD
        {0x1752,0x1753    }, // NSM # Mn   [2] BUHID VOWEL SIGN I,0xBUHID VOWEL SIGN U
        {0x1772,0x1773    }, // NSM # Mn   [2] TAGBANWA VOWEL SIGN I,0xTAGBANWA VOWEL SIGN U
        {0x17B7,0x17BD    }, // NSM # Mn   [7] KHMER VOWEL SIGN I,0xKHMER VOWEL SIGN UA
        {0x17C6,0x17C6    }, // NSM # Mn       KHMER SIGN NIKAHIT
        {0x17C9,0x17D3    }, // NSM # Mn  [11] KHMER SIGN MUUSIKATOAN,0xKHMER SIGN BATHAMASAT
        {0x17DD,0x17DD    }, // NSM # Mn       KHMER SIGN ATTHACAN
        {0x180B,0x180D    }, // NSM # Mn   [3] MONGOLIAN FREE VARIATION SELECTOR ONE,0xMONGOLIAN FREE VARIATION SELECTOR THREE
        {0x18A9,0x18A9    }, // NSM # Mn       MONGOLIAN LETTER ALI GALI DAGALGA
        {0x1920,0x1922    }, // NSM # Mn   [3] LIMBU VOWEL SIGN A,0xLIMBU VOWEL SIGN U
        {0x1927,0x192B    },
        {0x1932,0x1932    }, // NSM # Mn       LIMBU SMALL LETTER ANUSVARA
        {0x1939,0x193B    }, // NSM # Mn   [3] LIMBU SIGN MUKPHRENG,0xLIMBU SIGN SA-I
        {0x1A17,0x1A18    }, // NSM # Mn   [2] BUGINESE VOWEL SIGN I,0xBUGINESE VOWEL SIGN U
        {0x1DC0,0x1DC3    }, // NSM # Mn   [4] COMBINING DOTTED GRAVE ACCENT,0xCOMBINING SUSPENSION MARK
        {0x20D0,0x20EB    },
        {0x302A,0x302F    }, // NSM # Mn   [6] IDEOGRAPHIC LEVEL TONE MARK,0xHANGUL DOUBLE DOT TONE MARK
        {0x3099,0x309A    }, // NSM # Mn   [2] COMBINING KATAKANA-HIRAGANA VOICED SOUND MARK,0xCOMBINING KATAKANA-HIRAGANA SEMI-VOICED SOUND MARK
        {0xA802,0xA802    }, // NSM # Mc       SYLOTI NAGRI SIGN DVISVARA
        {0xA806,0xA806    }, // NSM # Mn       SYLOTI NAGRI SIGN HASANTA
        {0xA80B,0xA80B    }, // NSM # Mn       SYLOTI NAGRI SIGN ANUSVARA
        {0xA825,0xA826    }, // NSM # Mn   [2] SYLOTI NAGRI VOWEL SIGN U,0xSYLOTI NAGRI VOWEL SIGN E
        {0xFB1E,0xFB1E    }, // NSM # Mn       HEBREW POINT JUDEO-SPANISH VARIKA
        {0xFE00,0xFE0F    }, // NSM # Mn  [16] VARIATION SELECTOR-1,0xVARIATION SELECTOR-16
        {0xFE20,0xFE23    }, // NSM # Mn   [4] COMBINING LIGATURE LEFT HALF,0xCOMBINING DOUBLE TILDE RIGHT HALF
        {0x10A01,0x10A03  }, // NSM # Mn   [3] KHAROSHTHI VOWEL SIGN I,0xKHAROSHTHI VOWEL SIGN VOCALIC R
        {0x10A05,0x10A06  }, // NSM # Mn   [2] KHAROSHTHI VOWEL SIGN E,0xKHAROSHTHI VOWEL SIGN O
        {0x10A0C,0x10A0F  }, // NSM # Mn   [4] KHAROSHTHI VOWEL LENGTH MARK,0xKHAROSHTHI SIGN VISARGA
        {0x10A38,0x10A3A  }, // NSM # Mn   [3] KHAROSHTHI SIGN BAR ABOVE,0xKHAROSHTHI SIGN DOT BELOW
        {0x10A3F,0x10A3F  }, // NSM # Mn       KHAROSHTHI VIRAMA
        {0x1D167,0x1D169  }, // NSM # Mn   [3] MUSICAL SYMBOL COMBINING TREMOLO-1,0xMUSICAL SYMBOL COMBINING TREMOLO-3
        {0x1D17B,0x1D182  }, // NSM # Mn   [8] MUSICAL SYMBOL COMBINING ACCENT,0xMUSICAL SYMBOL COMBINING LOURE
        {0x1D185,0x1D18B  }, // NSM # Mn   [7] MUSICAL SYMBOL COMBINING DOIT,0xMUSICAL SYMBOL COMBINING TRIPLE TONGUE
        {0x1D1AA,0x1D1AD  }, // NSM # Mn   [4] MUSICAL SYMBOL COMBINING DOWN BOW,0xMUSICAL SYMBOL COMBINING SNAP PIZZICATO
        {0x1D242,0x1D244  }, // NSM # Mn   [3] COMBINING GREEK MUSICAL TRISEME,0xCOMBINING GREEK MUSICAL PENTASEME
        {0xE0100,0xE01EF  }  // NSM # Mn [240] VARIATION SELECTOR-17,0xVARIATION SELECTOR-256
    }; 

    const TBoundaries AL_Class[]=
    {
        {0x0600,0x060B   },
        {0x060D          }, //AL # Po       ARABIC DATE SEPARATOR
        {0x0616,0x064A   },
        {0x065F          }, //AL # Cn       <reserved-065F>
        {0x066D,0x066F   }, 
        {0x0671,0x06D5   }, 
        {0x06DD          }, //AL # Cf       ARABIC END OF AYAH
        {0x06E5,0x06E6   }, //AL # Lm   [2] ARABIC SMALL WAW,0xARABIC SMALL YEH
        {0x06EE,0x06EF   }, //AL # Lo   [2] ARABIC LETTER DAL WITH INVERTED V,0xARABIC LETTER REH WITH INVERTED V
        {0x06FA,0x070E   }, 
        {0x0710          }, //AL # Lo       SYRIAC LETTER ALAPH
        {0x0712,0x072F   }, //AL # Lo  [30] SYRIAC LETTER BETH,0xSYRIAC LETTER PERSIAN DHALATH
        {0x074B,0x07A5   }, 
        {0x07B1,0x07BF   }, 
        {0xFB50,0xFD3D   }, 
        {0xFD40,0xFDCF   }, 
        {0xFDF0,0xFDFC   },
        {0xFDFE,0xFDFF   }, //AL # Cn   [2] <reserved-FDFE>,0x<reserved-FDFF>
        {0xFE70,0xFEFE   }
    }; 

    //# Bidi_Class=European_Number
    const TBoundaries EN_Class[] =
    {
        {0x0030, 0x0039    }, // EN # Nd  [10] DIGIT ZERO, 0xDIGIT NINE
        {0x00B2, 0x00B3    }, // EN # No   [2] SUPERSCRIPT TWO, 0xSUPERSCRIPT THREE
        {0x00B9            }, // EN # No       SUPERSCRIPT ONE
        {0x06F0, 0x06F9    }, // EN # Nd  [10] EXTENDED ARABIC-INDIC DIGIT ZERO, 0xEXTENDED ARABIC-INDIC DIGIT NINE
        {0x2070            }, // EN # No       SUPERSCRIPT ZERO
        {0x2074, 0x2089    }, 
        {0x2488, 0x249B    }, // EN # No  [20] DIGIT ONE FULL STOP, 0xNUMBER TWENTY FULL STOP
        {0xFF10, 0xFF19    }, // EN # Nd  [10] FULLWIDTH DIGIT ZERO, 0xFULLWIDTH DIGIT NINE
        {0x1D7CE, 0x1D7FF  }  // EN # Nd  [50] MATHEMATICAL BOLD DIGIT ZERO, 0xMATHEMATICAL MONOSPACE DIGIT NINE
    }; 

    //# Bidi_Class=European_Separator
    const TBoundaries ES_Class[] = 
    {
        {0x002B          }, // ES # Sm       PLUS SIGN
        {0x002D          }, // ES # Pd       HYPHEN-MINUS
        {0x207A, 0x207B  }, // ES # Sm   [2] SUPERSCRIPT PLUS SIGN, 0xSUPERSCRIPT MINUS
        {0x208A, 0x208B  }, // ES # Sm   [2] SUBSCRIPT PLUS SIGN, 0xSUBSCRIPT MINUS
        {0x2212          }, // ES # Sm       MINUS SIGN
        {0xFB29          }, // ES # Sm       HEBREW LETTER ALTERNATIVE PLUS SIGN
        {0xFE62, 0xFE63  }, // ES # Sm       SMALL PLUS SIGN
        {0xFF0B          }, // ES # Sm       FULLWIDTH PLUS SIGN
        {0xFF0D          }  // ES # Pd       FULLWIDTH HYPHEN-MINUS
    }; 

    const TBoundaries ET_Class[]=
    {
        {0x0023,0x0025   }, 
        {0x00A2, 0x00A5  }, // ET # Sc   [4] CENT SIGN, 0xYEN SIGN
        {0x00B0, 0x00B1  }, // ET # So       DEGREE SIGN
        {0x066A          }, // ET # Po       ARABIC PERCENT SIGN
        {0x09F2, 0x09F3  }, // ET # Sc   [2] BENGALI RUPEE MARK, 0xBENGALI RUPEE SIGN
        {0x0AF1          }, // ET # Sc       GUJARATI RUPEE SIGN
        {0x0BF9          }, // ET # Sc       TAMIL RUPEE SIGN
        {0x0E3F          }, // ET # Sc       THAI CURRENCY SYMBOL BAHT
        {0x17DB          }, // ET # Sc       KHMER CURRENCY SYMBOL RIEL
        {0x2030, 0x2034  }, // ET # Po   [5] PER MILLE SIGN, 0xTRIPLE PRIME
        {0x20A0, 0x20B5  }, // ET # Sc  [22] EURO-CURRENCY SIGN, 0xCEDI SIGN
        {0x212E          }, // ET # So       ESTIMATED SYMBOL
        {0x2213          }, // ET # Sm       MINUS-OR-PLUS SIGN
        {0xFE5F          }, // ET # Po       SMALL NUMBER SIGN
        {0xFE69          }, // ET # Sc       SMALL DOLLAR SIGN
        {0xFE6A          }, // ET # Po       SMALL PERCENT SIGN
        {0xFF03, 0xFF05  }, 
        {0xFFE0, 0xFFE1  }, // ET # Sc   [2] FULLWIDTH CENT SIGN, 0xFULLWIDTH POUND SIGN
        {0xFFE5, 0xFFE6  } // ET # Sc   [2] FULLWIDTH YEN SIGN, 0xFULLWIDTH WON SIGN
    }; 

    const TBoundaries AN_Class[]=
    {
        {0x0660, 0x0669    }, // AN # Nd  [10] ARABIC-INDIC DIGIT ZERO, 0xARABIC-INDIC DIGIT NINE
        {0x066B, 0x066C    }  // AN # Po   [2] ARABIC DECIMAL SEPARATOR, 0xARABIC THOUSANDS SEPARATOR
    }; 

    /* Bidi_Class=Common_Separator */
    const TBoundaries CS_Class[]=
    {
        {0x002C          }, // CS # Po       COMMA
        {0x002E, 0x002F  }, // CS # Po   [2] FULL STOP, 0xSOLIDUS
        {0x003A          }, // CS # Po       COLON
        {0x00A0          }, // CS # Zs       NO-BREAK SPACE
        {0x060C          }, // CS # Po       ARABIC COMMA
        {0x202F          }, // CS # Zs       NARROW NO-BREAK SPACE
        {0x2044          }, // CS # Sm       FRACTION SLASH
        {0xFE50          }, // CS # Po       SMALL COMMA
        {0xFE52          }, // CS # Po       SMALL FULL STOP
        {0xFE55          }, // CS # Po       SMALL COLON
        {0xFF0C          }, // CS # Po       FULLWIDTH COMMA
        {0xFF0E, 0xFF0F  }, // CS # Po   [2] FULLWIDTH FULL STOP, 0xFULLWIDTH SOLIDUS
        {0xFF1A          }, // CS # Po       FULLWIDTH COLON002C         
    };

    /*  Bidi_Class=Paragraph_Separator */
    const TBoundaries B_Class[]=
    {
        {0x000A         }, // B # Cc       <control-000A>
        {0x000D         }, // B # Cc       <control-000D>
        {0x001C, 0x001E }, // B # Cc   [3] <control-001C>, 0x<control-001E>
        {0x0085         }, // B # Cc       <control-0085>
        {0x2029         }  // B # Zp       PARAGRAPH SEPARATOR
    }; 

    /* Bidi_Class=Segment_Separator */
    const TBoundaries S_Class[]=
    {
        {0x0009          }, // S # Cc       <control-0009>
        {0x000B          }, // S # Cc       <control-000B>
        {0x001F          }  // S # Cc       <control-001F>
    }; 

    /* Bidi_Class=White_Space */
    const TBoundaries WS_Class[]=
    {
        {0x000C          }, // WS # Cc       <control-000C>
        {0x0020          }, // WS # Zs       SPACE
        {0x1680          }, // WS # Zs       OGHAM SPACE MARK
        {0x180E          }, // WS # Zs       MONGOLIAN VOWEL SEPARATOR
        {0x2000, 0x200A  }, // WS # Zs  [11] EN QUAD, 0xHAIR SPACE
        {0x2028          }, // WS # Zl       LINE SEPARATOR
        {0x205F          }, // WS # Zs       MEDIUM MATHEMATICAL SPACE
        {0x3000          }  // WS # Zs       IDEOGRAPHIC SPACE
    }; 


    /* Bidi_Class=Other_Neutral */
    const TBoundaries ON_Class[]=
    {
        {0x0021, 0x0022    }, // ON # Po   [2] EXCLAMATION MARK, 0xQUOTATION MARK
        {0x0026, 0x002A    }, 
        {0x003B, 0x0040    }, 
        {0x005B, 0x0060    }, 
        {0x007B, 0x007E    }, 
        {0x00A1            }, // ON # Po       INVERTED EXCLAMATION MARK
        {0x00A6, 0x00A9    }, 
        {0x00AB, 0x00AC    },
        {0x00AE,0x00AF     }, 
        {0x00B4            }, // ON # Sk       ACUTE ACCENT
        {0x00B6, 0x00B8    }, 
        {0x00BB,0x00BF     },
        {0x00D7            }, // ON # Sm       MULTIPLICATION SIGN
        {0x00F7            }, // ON # Sm       DIVISION SIGN
        {0x02B9, 0x02BA    }, // ON # Lm   [2] MODIFIER LETTER PRIME, 0xMODIFIER LETTER DOUBLE PRIME
        {0x02C2, 0x02CF    }, 
        {0x02D2, 0x02DF    }, // ON # Sk  [14] MODIFIER LETTER CENTRED RIGHT HALF RING, 0xMODIFIER LETTER CROSS ACCENT
        {0x02E5, 0x02ED    }, // ON # Sk   [9] MODIFIER LETTER EXTRA-HIGH TONE BAR, 0xMODIFIER LETTER UNASPIRATED
        {0x02EF, 0x02FF    }, // ON # Sk  [17] MODIFIER LETTER LOW DOWN ARROWHEAD, 0xMODIFIER LETTER LOW LEFT ARROW
        {0x0374, 0x0375    }, // ON # Sk   [2] GREEK NUMERAL SIGN, 0xGREEK LOWER NUMERAL SIGN
        {0x037E            }, // ON # Po       GREEK QUESTION MARK
        {0x0384, 0x0385    }, // ON # Sk   [2] GREEK TONOS, 0xGREEK DIALYTIKA TONOS
        {0x0387            }, // ON # Po       GREEK ANO TELEIA
        {0x03F6            }, // ON # Sm       GREEK REVERSED LUNATE EPSILON SYMBOL
        {0x058A            }, // ON # Pd       ARMENIAN HYPHEN
        {0x060E, 0x060F    }, // ON # So   [2] ARABIC POETIC VERSE SIGN, 0xARABIC SIGN MISRA
        {0x06E9            }, // ON # So       ARABIC PLACE OF SAJDAH
        {0x0BF3, 0x0BF8    }, // ON # So   [6] TAMIL DAY SIGN, 0xTAMIL AS ABOVE SIGN
        {0x0BFA            }, // ON # So       TAMIL NUMBER SIGN
        {0x0F3A, 0x0F3D    }, 
        {0x1390, 0x1399    }, // ON # So  [10] ETHIOPIC TONAL MARK YIZET, 0xETHIOPIC TONAL MARK KURT
        {0x169B,0x169C     }, 
        {0x17F0, 0x17F9    }, // ON # No  [10] KHMER SYMBOL LEK ATTAK SON, 0xKHMER SYMBOL LEK ATTAK PRAM-BUON
        {0x1800, 0x180A    }, 
        {0x1940            }, // ON # So       LIMBU SIGN LOO
        {0x1944, 0x1945    }, // ON # Po   [2] LIMBU EXCLAMATION MARK, 0xLIMBU QUESTION MARK
        {0x19DE, 0x19FF    }, 
        {0x1FBD            }, // ON # Sk       GREEK KORONIS
        {0x1FBF, 0x1FC1    }, // ON # Sk   [3] GREEK PSILI, 0xGREEK DIALYTIKA AND PERISPOMENI
        {0x1FCD, 0x1FCF    }, // ON # Sk   [3] GREEK PSILI AND VARIA, 0xGREEK PSILI AND PERISPOMENI
        {0x1FDD, 0x1FDF    }, // ON # Sk   [3] GREEK DASIA AND VARIA, 0xGREEK DASIA AND PERISPOMENI
        {0x1FED, 0x1FEF    }, // ON # Sk   [3] GREEK DIALYTIKA AND VARIA, 0xGREEK VARIA
        {0x1FFD, 0x1FFE    }, // ON # Sk   [2] GREEK OXIA, 0xGREEK DASIA
        {0x2010, 0x2027    }, 
        {0x2035, 0x2043    }, 
        {0x2045, 0x205E    }, 
        {0x207C, 0x207E    }, 
        {0x208C, 0x208E    }, 
        {0x2100, 0x2101    }, // ON # So   [2] ACCOUNT OF, 0xADDRESSED TO THE SUBJECT
        {0x2103, 0x2106    }, // ON # So   [4] DEGREE CELSIUS, 0xCADA UNA
        {0x2108, 0x2109    }, // ON # So   [2] SCRUPLE, 0xDEGREE FAHRENHEIT
        {0x2114            }, // ON # So       L B BAR SYMBOL
        {0x2116, 0x2118    }, // ON # So   [3] NUMERO SIGN, 0xSCRIPT CAPITAL P
        {0x211E, 0x2123    }, // ON # So   [6] PRESCRIPTION TAKE, 0xVERSICLE
        {0x2125            }, // ON # So       OUNCE SIGN
        {0x2127            }, // ON # So       INVERTED OHM SIGN
        {0x2129            }, // ON # So       TURNED GREEK SMALL LETTER IOTA
        {0x2132            }, // ON # So       TURNED CAPITAL F
        {0x213A, 0x213B    }, // ON # So   [2] ROTATED CAPITAL Q, 0xFACSIMILE SIGN
        {0x2140, 0x2144    }, // ON # Sm   [5] DOUBLE-STRUCK N-ARY SUMMATION, 0xTURNED SANS-SERIF CAPITAL Y
        {0x214A, 0x214     },
        {0x2153, 0x215F    }, // ON # No  [13] VULGAR FRACTION ONE THIRD, 0xFRACTION NUMERATOR ONE
        {0x2190, 0x2211    }, 
        {0x2214, 0x2335    }, 
        {0x237B, 0x2394    }, 
        {0x2396, 0x23DB    }, 
        {0x2400, 0x2426    }, // ON # So  [39] SYMBOL FOR NULL, 0xSYMBOL FOR SUBSTITUTE FORM TWO
        {0x2440, 0x244A    }, // ON # So  [11] OCR HOOK, 0xOCR DOUBLE BACKSLASH
        {0x2460, 0x2487    }, // ON # No  [40] CIRCLED DIGIT ONE, 0xPARENTHESIZED NUMBER TWENTY
        {0x24EA, 0x269C    }, 
        {0x26A0, 0x26AB    }, // ON # So  [12] WARNING SIGN, 0xMEDIUM BLACK CIRCLE
        {0x26AD, 0x26B1    }, // ON # So   [5] MARRIAGE SYMBOL, 0xFUNERAL URN
        {0x2701, 0x2704    }, // ON # So   [4] UPPER BLADE SCISSORS, 0xWHITE SCISSORS
        {0x2706, 0x2709    }, // ON # So   [4] TELEPHONE LOCATION SIGN, 0xENVELOPE
        {0x270C, 0x2727    }, // ON # So  [28] VICTORY HAND, 0xWHITE FOUR POINTED STAR
        {0x2729, 0x274B    }, // ON # So  [35] STRESS OUTLINED WHITE STAR, 0xHEAVY EIGHT TEARDROP-SPOKED PROPELLER ASTERISK
        {0x274D            }, // ON # So       SHADOWED WHITE CIRCLE
        {0x274F, 0x2752    }, // ON # So   [4] LOWER RIGHT DROP-SHADOWED WHITE SQUARE, 0xUPPER RIGHT SHADOWED WHITE SQUARE
        {0x2756            }, // ON # So       BLACK DIAMOND MINUS WHITE X
        {0x2758, 0x275E    }, // ON # So   [7] LIGHT VERTICAL BAR, 0xHEAVY DOUBLE COMMA QUOTATION MARK ORNAMENT
        {0x2761, 0x2794    }, 
        {0x2798, 0x27AF    }, // ON # So  [24] HEAVY SOUTH EAST ARROW, 0xNOTCHED LOWER RIGHT-SHADOWED WHITE RIGHTWARDS ARROW
        {0x27B1, 0x27BE    }, // ON # So  [14] NOTCHED UPPER RIGHT-SHADOWED WHITE RIGHTWARDS ARROW, 0xOPEN-OUTLINED RIGHTWARDS ARROW
        {0x27C0, 0x27C6    }, 
        {0x27D0, 0x27EB    }, 
        {0x27F0, 0x27FF    }, // ON # Sm  [16] UPWARDS QUADRUPLE ARROW, 0xLONG RIGHTWARDS SQUIGGLE ARROW
        {0x2900, 0x2B13    }, 
        {0x2CE5, 0x2CEA    }, // ON # So   [6] COPTIC SYMBOL MI RO, 0xCOPTIC SYMBOL SHIMA SIMA
        {0x2CF9, 0x2CFF    }, 
        {0x2E00, 0x2E17    },
        {0x2E1C, 0x2E1D    }, 
        {0x2E80, 0x2E99    }, // ON # So  [26] CJK RADICAL REPEAT, 0xCJK RADICAL RAP
        {0x2E9B, 0x2EF3    }, // ON # So  [89] CJK RADICAL CHOKE, 0xCJK RADICAL C-SIMPLIFIED TURTLE
        {0x2F00, 0x2FD5    }, // ON # So [214] KANGXI RADICAL ONE, 0xKANGXI RADICAL FLUTE
        {0x2FF0, 0x2FFB    }, // ON # So  [12] IDEOGRAPHIC DESCRIPTION CHARACTER LEFT TO RIGHT, 0xIDEOGRAPHIC DESCRIPTION CHARACTER OVERLAID
        {0x3001, 0x3004    }, 
        {0x3008, 0x3020    }, 
        {0x3030            }, // ON # Pd       WAVY DASH
        {0x3036, 0x3037    }, // ON # So   [2] CIRCLED POSTAL MARK, 0xIDEOGRAPHIC TELEGRAPH LINE FEED SEPARATOR SYMBOL
        {0x303D, 0x303F    },
        {0x309B, 0x309C    }, // ON # Sk   [2] KATAKANA-HIRAGANA VOICED SOUND MARK, 0xKATAKANA-HIRAGANA SEMI-VOICED SOUND MARK
        {0x30A0            }, // ON # Pd       KATAKANA-HIRAGANA DOUBLE HYPHEN
        {0x30FB            }, // ON # Po       KATAKANA MIDDLE DOT
        {0x31C0, 0x31CF    }, // ON # So  [16] CJK STROKE T, 0xCJK STROKE N
        {0x321D, 0x321E    }, // ON # So   [2] PARENTHESIZED KOREAN CHARACTER OJEON, 0xPARENTHESIZED KOREAN CHARACTER O HU
        {0x3250, 0x325F    }, 
        {0x327C, 0x327E    }, // ON # So   [3] CIRCLED KOREAN CHARACTER CHAMKO, 0xCIRCLED HANGUL IEUNG U
        {0x32B1, 0x32BF    }, // ON # No  [15] CIRCLED NUMBER THIRTY SIX, 0xCIRCLED NUMBER FIFTY
        {0x32CC, 0x32CF    }, // ON # So   [4] SQUARE HG, 0xLIMITED LIABILITY SIGN
        {0x3377, 0x337A    }, // ON # So   [4] SQUARE DM, 0xSQUARE IU
        {0x33DE, 0x33DF    }, // ON # So   [2] SQUARE V OVER M, 0xSQUARE A OVER M
        {0x33FF            }, // ON # So       SQUARE GAL
        {0x4DC0, 0x4DFF    }, // ON # So  [64] HEXAGRAM FOR THE CREATIVE HEAVEN, 0xHEXAGRAM FOR BEFORE COMPLETION
        {0xA490, 0xA4C6    }, // ON # So  [55] YI RADICAL QOT, 0xYI RADICAL KE
        {0xA700, 0xA716    }, // ON # Sk  [23] MODIFIER LETTER CHINESE TONE YIN PING, 0xMODIFIER LETTER EXTRA-LOW LEFT-STEM TONE BAR
        {0xA828, 0xA82B    }, // ON # So   [4] SYLOTI NAGRI POETRY MARK-1, 0xSYLOTI NAGRI POETRY MARK-4
        {0xFD3E, 0xFD3F    }, // ON # Ps       ORNATE LEFT PARENTHESIS
        {0xFDFD            }, // ON # So       ARABIC LIGATURE BISMILLAH AR-RAHMAN AR-RAHEEM
        {0xFE10, 0xFE19    }, 
        {0xFE30, 0xFE4F    },
        {0xFE51            }, // ON # Po       SMALL IDEOGRAPHIC COMMA
        {0xFE54            }, // ON # Po       SMALL SEMICOLON
        {0xFE56, 0xFE61    }, 
        {0xFE64, 0xFE66    }, // ON # Sm   [3] SMALL LESS-THAN SIGN, 0xSMALL EQUALS SIGN
        {0xFE68            }, // ON # Po       SMALL REVERSE SOLIDUS
        {0xFE6B            }, // ON # Po       SMALL COMMERCIAL AT
        {0xFF01, 0xFF02    }, // ON # Po   [2] FULLWIDTH EXCLAMATION MARK, 0xFULLWIDTH QUOTATION MARK
        {0xFF06, 0xFF20    }, 
        {0xFF3B, 0xFF40    }, // ON # Ps       FULLWIDTH LEFT SQUARE BRACKET
        {0xFF5B, 0xFF65    }, 
        {0xFFE2, 0xFFE4    }, 
        {0xFFE8, 0xFFEE    }, 
        {0xFFF9, 0xFFFD    }, 
        {0x10101           }, // ON # Po       AEGEAN WORD SEPARATOR DOT
        {0x10140, 0x1018A  }, 
        {0x103D1, 0x103D5  }, // ON # Nl   [5] OLD PERSIAN NUMBER ONE, 0xOLD PERSIAN NUMBER HUNDRED
        {0x1D200, 0x1D241  }, // ON # So  [66] GREEK VOCAL NOTATION SYMBOL-1, 0xGREEK INSTRUMENTAL NOTATION SYMBOL-54
        {0x1D245           }, // ON # So       GREEK MUSICAL LEIMMA
        {0x1D300, 0x1D356  } // ON # So  [87] MONOGRAM FOR EARTH, 0xTETRAGRAM FOR FOSTERING
    }; 

    /*  Bidi_Class=Boundary_Neutral */
    const TBoundaries BN_Class[] = 
    {
        {0x0000, 0x0008    }, // BN # Cc   [9] <control-0000>, 0x<control-0008>
        {0x000E, 0x001B    }, // BN # Cc  [14] <control-000E>, 0x<control-001B>
        {0x007F, 0x0084    }, // BN # Cc   [6] <control-007F>, 0x<control-0084>
        {0x0086, 0x009F    }, // BN # Cc  [26] <control-0086>, 0x<control-009F>
        {0x00AD            }, // BN # Cf       SOFT HYPHEN
        {0x070F            }, // BN # Cf       SYRIAC ABBREVIATION MARK
        {0x200B, 0x200D    }, // BN # Cf   [3] ZERO WIDTH SPACE, 0xZERO WIDTH JOINER
        {0x2060, 0x2069    }, 
        {0x206A, 0x206F    }, // BN # Cf   [6] INHIBIT SYMMETRIC SWAPPING, 0xNOMINAL DIGIT SHAPES
        {0xFDD0, 0xFDEF    }, // BN # Cn  [32] <noncharacter-FDD0>, 0x<noncharacter-FDEF>
        {0xFEFF            }, // BN # Cf       ZERO WIDTH NO-BREAK SPACE
        {0xFFF0, 0xFFF8    }, // BN # Cn   [9] <reserved-FFF0>, 0x<reserved-FFF8>
        {0xFFFE, 0xFFFF    }, // BN # Cn   [2] <noncharacter-FFFE>, 0x<noncharacter-FFFF>
        {0x1D173, 0x1D17A  }, // BN # Cf   [8] MUSICAL SYMBOL BEGIN BEAM, 0xMUSICAL SYMBOL END PHRASE
        {0x1FFFE, 0x1FFFF  }, // BN # Cn   [2] <noncharacter-1FFFE>, 0x<noncharacter-1FFFF>
        {0x2FFFE, 0x2FFFF  }, // BN # Cn   [2] <noncharacter-2FFFE>, 0x<noncharacter-2FFFF>
        {0x3FFFE, 0x3FFFF  }, // BN # Cn   [2] <noncharacter-3FFFE>, 0x<noncharacter-3FFFF>
        {0x4FFFE, 0x4FFFF  }, // BN # Cn   [2] <noncharacter-4FFFE>, 0x<noncharacter-4FFFF>
        {0x5FFFE, 0x5FFFF  }, // BN # Cn   [2] <noncharacter-5FFFE>, 0x<noncharacter-5FFFF>
        {0x6FFFE, 0x6FFFF  }, // BN # Cn   [2] <noncharacter-6FFFE>, 0x<noncharacter-6FFFF>
        {0x7FFFE, 0x7FFFF  }, // BN # Cn   [2] <noncharacter-7FFFE>, 0x<noncharacter-7FFFF>
        {0x8FFFE, 0x8FFFF  }, // BN # Cn   [2] <noncharacter-8FFFE>, 0x<noncharacter-8FFFF>
        {0x9FFFE, 0x9FFFF  }, // BN # Cn   [2] <noncharacter-9FFFE>, 0x<noncharacter-9FFFF>
        {0xAFFFE, 0xAFFFF  }, // BN # Cn   [2] <noncharacter-AFFFE>, 0x<noncharacter-AFFFF>
        {0xBFFFE, 0xBFFFF  }, // BN # Cn   [2] <noncharacter-BFFFE>, 0x<noncharacter-BFFFF>
        {0xCFFFE, 0xCFFFF  }, // BN # Cn   [2] <noncharacter-CFFFE>, 0x<noncharacter-CFFFF>
        {0xDFFFE, 0xE00FF  }, 
        {0xE01F0, 0xE0FFF  }, // BN # Cn [3600] <reserved-E01F0>, 0x<reserved-E0FFF>
        {0xEFFFE, 0xEFFFF  }, // BN # Cn   [2] <noncharacter-EFFFE>, 0x<noncharacter-EFFFF>
        {0xFFFFE, 0xFFFFF  }, // BN # Cn   [2] <noncharacter-FFFFE>, 0x<noncharacter-FFFFF>
        {0x10FFFE, 0x10FFFF}  // BN # Cn   [2] <noncharacter-10FFFE>, 0x<noncharacter-10FFFF>
    }; 

    //# Bidi_Class=Left_To_Right_Override
    const TBoundaries LRO_Class[]=
    {
        {0x202D          } // LRO # Cf       LEFT-TO-RIGHT OVERRIDE
    }; 


    //# Bidi_Class=Right_To_Left_Override
    const TBoundaries RLO_Class[] = 
    {
        {0x202E          } // RLO # Cf       RIGHT-TO-LEFT OVERRIDE
    }; 

    //# Bidi_Class=Left_To_Right_Embedding
    const TBoundaries LRE_Class[] = 
    {
        {0x202A          } // LRE # Cf       LEFT-TO-RIGHT EMBEDDING
    }; 

    //# Bidi_Class=Right_To_Left_Embedding
    const TBoundaries RLE_Class[] = 
    {
        {0x202B          }  //RLE # Cf       RIGHT-TO-LEFT EMBEDDING
    };

    //# Bidi_Class=Pop_Directional_Format
    const TBoundaries PDF_Class[] = 
    {
        {0x202C          } //PDF # Cf       POP DIRECTIONAL FORMATTING
    }; 

    typedef struct _BidiClasses{
        slim_byte          fClassType;
        const TBoundaries *fClassData;
        TBoundaries        fBoundaries;
        slim_int           fElements;
    } TBidiClasses;

    const TBidiClasses BidiClasses[] =
    {
        {SLIM_BIDI_TYPE_R,    R_Class,   {0x0590, 0x10FFF},  (sizeof(R_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_LRE,  LRE_Class, {0x202A, 0x202A},   (sizeof(LRE_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_LRO,  LRO_Class, {0x202D, 0x202D},   (sizeof(LRO_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_AL,   AL_Class,  {0x0600, 0xFEFE},   (sizeof(AL_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_RLE,  RLE_Class, {0x202B, 0x202B},   (sizeof(RLE_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_RLO,  RLO_Class, {0x202E, 0x202E},   (sizeof(RLO_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_PDF,  PDF_Class, {0x202C, 0x202C},   (sizeof(PDF_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_EN,   EN_Class,  {0x0030, 0x1D7FF},  (sizeof(EN_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_ES,   ES_Class,  {0x002B, 0xFF0D},   (sizeof(ES_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_ET,   ET_Class,  {0x0023, 0xFFE6},   (sizeof(ET_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_AN,   AN_Class,  {0x0660, 0x066C},   (sizeof(AN_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_CS,   CS_Class,  {0x002C, 0xFF1A},   (sizeof(CS_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_NSM,  NSM_Class, {0x0300, 0xE01EF},  (sizeof(NSM_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_BN,   BN_Class,  {0x0000, 0x10FFFF}, (sizeof(BN_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_B,    B_Class,   {0x000A, 0x2029},   (sizeof(B_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_S,    S_Class,   {0x0009, 0x001F},   (sizeof(S_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_WS,   WS_Class,  {0x000C, 0x3000},   (sizeof(WS_Class)/sizeof(TBoundaries))},
        {SLIM_BIDI_TYPE_ON,   ON_Class,  {0x0021, 0x1D356},  (sizeof(ON_Class)/sizeof(TBoundaries))}
    };


    typedef struct _BidiMirror{
        int fOriginal;
        int fMirror;
    }TBidiMirror;

   
    //http://www.unicode.org/Public/4.1.0/ucd/BidiMirroring.txt

    const TBidiMirror mirrorData[] = 
    {{0x0028, 0x0029}, // LEFT PARENTHESIS
    {0x0029, 0x0028}, // RIGHT PARENTHESIS
    {0x003C, 0x003E}, // LESS-THAN SIGN
    {0x003E, 0x003C}, // GREATER-THAN SIGN
    {0x005B, 0x005D}, // LEFT SQUARE BRACKET
    {0x005D, 0x005B}, // RIGHT SQUARE BRACKET
    {0x007B, 0x007D}, // LEFT CURLY BRACKET
    {0x007D, 0x007B}, // RIGHT CURLY BRACKET
    {0x00AB, 0x00BB}, // LEFT-POINTING DOUBLE ANGLE QUOTATION MARK
    {0x00BB, 0x00AB}, // RIGHT-POINTING DOUBLE ANGLE QUOTATION MARK
    {0x2039, 0x203A}, // SINGLE LEFT-POINTING ANGLE QUOTATION MARK
    {0x203A, 0x2039}, // SINGLE RIGHT-POINTING ANGLE QUOTATION MARK
    {0x2045, 0x2046}, // LEFT SQUARE BRACKET WITH QUILL
    {0x2046, 0x2045}, // RIGHT SQUARE BRACKET WITH QUILL
    {0x207D, 0x207E}, // SUPERSCRIPT LEFT PARENTHESIS
    {0x207E, 0x207D}, // SUPERSCRIPT RIGHT PARENTHESIS
    {0x208D, 0x208E}, // SUBSCRIPT LEFT PARENTHESIS
    {0x208E, 0x208D}, // SUBSCRIPT RIGHT PARENTHESIS
    {0x2208, 0x220B}, // ELEMENT OF
    {0x2209, 0x220C}, // NOT AN ELEMENT OF
    {0x220A, 0x220D}, // SMALL ELEMENT OF
    {0x220B, 0x2208}, // CONTAINS AS MEMBER
    {0x220C, 0x2209}, // DOES NOT CONTAIN AS MEMBER
    {0x220D, 0x220A}, // SMALL CONTAINS AS MEMBER
    {0x2215, 0x29F5}, // DIVISION SLASH
    {0x223C, 0x223D}, // TILDE OPERATOR
    {0x223D, 0x223C}, // REVERSED TILDE
    {0x2243, 0x22CD}, // ASYMPTOTICALLY EQUAL TO
    {0x2252, 0x2253}, // APPROXIMATELY EQUAL TO OR THE IMAGE OF
    {0x2253, 0x2252}, // IMAGE OF OR APPROXIMATELY EQUAL TO
    {0x2254, 0x2255}, // COLON EQUALS
    {0x2255, 0x2254}, // EQUALS COLON
    {0x2264, 0x2265}, // LESS-THAN OR EQUAL TO
    {0x2265, 0x2264}, // GREATER-THAN OR EQUAL TO
    {0x2266, 0x2267}, // LESS-THAN OVER EQUAL TO
    {0x2267, 0x2266}, // GREATER-THAN OVER EQUAL TO
    {0x2268, 0x2269}, // [BEST FIT] LESS-THAN BUT NOT EQUAL TO
    {0x2269, 0x2268}, // [BEST FIT] GREATER-THAN BUT NOT EQUAL TO
    {0x226A, 0x226B}, // MUCH LESS-THAN
    {0x226B, 0x226A}, // MUCH GREATER-THAN
    {0x226E, 0x226F}, // [BEST FIT] NOT LESS-THAN
    {0x226F, 0x226E}, // [BEST FIT] NOT GREATER-THAN
    {0x2270, 0x2271}, // [BEST FIT] NEITHER LESS-THAN NOR EQUAL TO
    {0x2271, 0x2270}, // [BEST FIT] NEITHER GREATER-THAN NOR EQUAL TO
    {0x2272, 0x2273}, // [BEST FIT] LESS-THAN OR EQUIVALENT TO
    {0x2273, 0x2272}, // [BEST FIT] GREATER-THAN OR EQUIVALENT TO
    {0x2274, 0x2275}, // [BEST FIT] NEITHER LESS-THAN NOR EQUIVALENT TO
    {0x2275, 0x2274}, // [BEST FIT] NEITHER GREATER-THAN NOR EQUIVALENT TO
    {0x2276, 0x2277}, // LESS-THAN OR GREATER-THAN
    {0x2277, 0x2276}, // GREATER-THAN OR LESS-THAN
    {0x2278, 0x2279}, // NEITHER LESS-THAN NOR GREATER-THAN
    {0x2279, 0x2278}, // NEITHER GREATER-THAN NOR LESS-THAN
    {0x227A, 0x227B}, // PRECEDES
    {0x227B, 0x227A}, // SUCCEEDS
    {0x227C, 0x227D}, // PRECEDES OR EQUAL TO
    {0x227D, 0x227C}, // SUCCEEDS OR EQUAL TO
    {0x227E, 0x227F}, // [BEST FIT] PRECEDES OR EQUIVALENT TO
    {0x227F, 0x227E}, // [BEST FIT] SUCCEEDS OR EQUIVALENT TO
    {0x2280, 0x2281}, // [BEST FIT] DOES NOT PRECEDE
    {0x2281, 0x2280}, // [BEST FIT] DOES NOT SUCCEED
    {0x2282, 0x2283}, // SUBSET OF
    {0x2283, 0x2282}, // SUPERSET OF
    {0x2284, 0x2285}, // [BEST FIT] NOT A SUBSET OF
    {0x2285, 0x2284}, // [BEST FIT] NOT A SUPERSET OF
    {0x2286, 0x2287}, // SUBSET OF OR EQUAL TO
    {0x2287, 0x2286}, // SUPERSET OF OR EQUAL TO
    {0x2288, 0x2289}, // [BEST FIT] NEITHER A SUBSET OF NOR EQUAL TO
    {0x2289, 0x2288}, // [BEST FIT] NEITHER A SUPERSET OF NOR EQUAL TO
    {0x228A, 0x228B}, // [BEST FIT] SUBSET OF WITH NOT EQUAL TO
    {0x228B, 0x228A}, // [BEST FIT] SUPERSET OF WITH NOT EQUAL TO
    {0x228F, 0x2290}, // SQUARE IMAGE OF
    {0x2290, 0x228F}, // SQUARE ORIGINAL OF
    {0x2291, 0x2292}, // SQUARE IMAGE OF OR EQUAL TO
    {0x2292, 0x2291}, // SQUARE ORIGINAL OF OR EQUAL TO
    {0x2298, 0x29B8}, // CIRCLED DIVISION SLASH
    {0x22A2, 0x22A3}, // RIGHT TACK
    {0x22A3, 0x22A2}, // LEFT TACK
    {0x22A6, 0x2ADE}, // ASSERTION
    {0x22A8, 0x2AE4}, // TRUE
    {0x22A9, 0x2AE3}, // FORCES
    {0x22AB, 0x2AE5}, // DOUBLE VERTICAL BAR DOUBLE RIGHT TURNSTILE
    {0x22B0, 0x22B1}, // PRECEDES UNDER RELATION
    {0x22B1, 0x22B0}, // SUCCEEDS UNDER RELATION
    {0x22B2, 0x22B3}, // NORMAL SUBGROUP OF
    {0x22B3, 0x22B2}, // CONTAINS AS NORMAL SUBGROUP
    {0x22B4, 0x22B5}, // NORMAL SUBGROUP OF OR EQUAL TO
    {0x22B5, 0x22B4}, // CONTAINS AS NORMAL SUBGROUP OR EQUAL TO
    {0x22B6, 0x22B7}, // ORIGINAL OF
    {0x22B7, 0x22B6}, // IMAGE OF
    {0x22C9, 0x22CA}, // LEFT NORMAL FACTOR SEMIDIRECT PRODUCT
    {0x22CA, 0x22C9}, // RIGHT NORMAL FACTOR SEMIDIRECT PRODUCT
    {0x22CB, 0x22CC}, // LEFT SEMIDIRECT PRODUCT
    {0x22CC, 0x22CB}, // RIGHT SEMIDIRECT PRODUCT
    {0x22CD, 0x2243}, // REVERSED TILDE EQUALS
    {0x22D0, 0x22D1}, // DOUBLE SUBSET
    {0x22D1, 0x22D0}, // DOUBLE SUPERSET
    {0x22D6, 0x22D7}, // LESS-THAN WITH DOT
    {0x22D7, 0x22D6}, // GREATER-THAN WITH DOT
    {0x22D8, 0x22D9}, // VERY MUCH LESS-THAN
    {0x22D9, 0x22D8}, // VERY MUCH GREATER-THAN
    {0x22DA, 0x22DB}, // LESS-THAN EQUAL TO OR GREATER-THAN
    {0x22DB, 0x22DA}, // GREATER-THAN EQUAL TO OR LESS-THAN
    {0x22DC, 0x22DD}, // EQUAL TO OR LESS-THAN
    {0x22DD, 0x22DC}, // EQUAL TO OR GREATER-THAN
    {0x22DE, 0x22DF}, // EQUAL TO OR PRECEDES
    {0x22DF, 0x22DE}, // EQUAL TO OR SUCCEEDS
    {0x22E0, 0x22E1}, // [BEST FIT] DOES NOT PRECEDE OR EQUAL
    {0x22E1, 0x22E0}, // [BEST FIT] DOES NOT SUCCEED OR EQUAL
    {0x22E2, 0x22E3}, // [BEST FIT] NOT SQUARE IMAGE OF OR EQUAL TO
    {0x22E3, 0x22E2}, // [BEST FIT] NOT SQUARE ORIGINAL OF OR EQUAL TO
    {0x22E4, 0x22E5}, // [BEST FIT] SQUARE IMAGE OF OR NOT EQUAL TO
    {0x22E5, 0x22E4}, // [BEST FIT] SQUARE ORIGINAL OF OR NOT EQUAL TO
    {0x22E6, 0x22E7}, // [BEST FIT] LESS-THAN BUT NOT EQUIVALENT TO
    {0x22E7, 0x22E6}, // [BEST FIT] GREATER-THAN BUT NOT EQUIVALENT TO
    {0x22E8, 0x22E9}, // [BEST FIT] PRECEDES BUT NOT EQUIVALENT TO
    {0x22E9, 0x22E8}, // [BEST FIT] SUCCEEDS BUT NOT EQUIVALENT TO
    {0x22EA, 0x22EB}, // [BEST FIT] NOT NORMAL SUBGROUP OF
    {0x22EB, 0x22EA}, // [BEST FIT] DOES NOT CONTAIN AS NORMAL SUBGROUP
    {0x22EC, 0x22ED}, // [BEST FIT] NOT NORMAL SUBGROUP OF OR EQUAL TO
    {0x22ED, 0x22EC}, // [BEST FIT] DOES NOT CONTAIN AS NORMAL SUBGROUP OR EQUAL
    {0x22F0, 0x22F1}, // UP RIGHT DIAGONAL ELLIPSIS
    {0x22F1, 0x22F0}, // DOWN RIGHT DIAGONAL ELLIPSIS
    {0x22F2, 0x22FA}, // ELEMENT OF WITH LONG HORIZONTAL STROKE
    {0x22F3, 0x22FB}, // ELEMENT OF WITH VERTICAL BAR AT END OF HORIZONTAL STROKE
    {0x22F4, 0x22FC}, // SMALL ELEMENT OF WITH VERTICAL BAR AT END OF HORIZONTAL STROKE
    {0x22F6, 0x22FD}, // ELEMENT OF WITH OVERBAR
    {0x22F7, 0x22FE}, // SMALL ELEMENT OF WITH OVERBAR
    {0x22FA, 0x22F2}, // CONTAINS WITH LONG HORIZONTAL STROKE
    {0x22FB, 0x22F3}, // CONTAINS WITH VERTICAL BAR AT END OF HORIZONTAL STROKE
    {0x22FC, 0x22F4}, // SMALL CONTAINS WITH VERTICAL BAR AT END OF HORIZONTAL STROKE
    {0x22FD, 0x22F6}, // CONTAINS WITH OVERBAR
    {0x22FE, 0x22F7}, // SMALL CONTAINS WITH OVERBAR
    {0x2308, 0x2309}, // LEFT CEILING
    {0x2309, 0x2308}, // RIGHT CEILING
    {0x230A, 0x230B}, // LEFT FLOOR
    {0x230B, 0x230A}, // RIGHT FLOOR
    {0x2329, 0x232A}, // LEFT-POINTING ANGLE BRACKET
    {0x232A, 0x2329}, // RIGHT-POINTING ANGLE BRACKET
    {0x2768, 0x2769}, // MEDIUM LEFT PARENTHESIS ORNAMENT
    {0x2769, 0x2768}, // MEDIUM RIGHT PARENTHESIS ORNAMENT
    {0x276A, 0x276B}, // MEDIUM FLATTENED LEFT PARENTHESIS ORNAMENT
    {0x276B, 0x276A}, // MEDIUM FLATTENED RIGHT PARENTHESIS ORNAMENT
    {0x276C, 0x276D}, // MEDIUM LEFT-POINTING ANGLE BRACKET ORNAMENT
    {0x276D, 0x276C}, // MEDIUM RIGHT-POINTING ANGLE BRACKET ORNAMENT
    {0x276E, 0x276F}, // HEAVY LEFT-POINTING ANGLE QUOTATION MARK ORNAMENT
    {0x276F, 0x276E}, // HEAVY RIGHT-POINTING ANGLE QUOTATION MARK ORNAMENT
    {0x2770, 0x2771}, // HEAVY LEFT-POINTING ANGLE BRACKET ORNAMENT
    {0x2771, 0x2770}, // HEAVY RIGHT-POINTING ANGLE BRACKET ORNAMENT
    {0x2772, 0x2773}, // LIGHT LEFT TORTOISE SHELL BRACKET
    {0x2773, 0x2772}, // LIGHT RIGHT TORTOISE SHELL BRACKET
    {0x2774, 0x2775}, // MEDIUM LEFT CURLY BRACKET ORNAMENT
    {0x2775, 0x2774}, // MEDIUM RIGHT CURLY BRACKET ORNAMENT
    {0x27C3, 0x27C4}, // OPEN SUBSET
    {0x27C4, 0x27C3}, // OPEN SUPERSET
    {0x27C5, 0x27C6}, // LEFT S-SHAPED BAG DELIMITER
    {0x27C6, 0x27C5}, // RIGHT S-SHAPED BAG DELIMITER
    {0x27D5, 0x27D6}, // LEFT OUTER JOIN
    {0x27D6, 0x27D5}, // RIGHT OUTER JOIN
    {0x27DD, 0x27DE}, // LONG RIGHT TACK
    {0x27DE, 0x27DD}, // LONG LEFT TACK
    {0x27E2, 0x27E3}, // WHITE CONCAVE-SIDED DIAMOND WITH LEFTWARDS TICK
    {0x27E3, 0x27E2}, // WHITE CONCAVE-SIDED DIAMOND WITH RIGHTWARDS TICK
    {0x27E4, 0x27E5}, // WHITE SQUARE WITH LEFTWARDS TICK
    {0x27E5, 0x27E4}, // WHITE SQUARE WITH RIGHTWARDS TICK
    {0x27E6, 0x27E7}, // MATHEMATICAL LEFT WHITE SQUARE BRACKET
    {0x27E7, 0x27E6}, // MATHEMATICAL RIGHT WHITE SQUARE BRACKET
    {0x27E8, 0x27E9}, // MATHEMATICAL LEFT ANGLE BRACKET
    {0x27E9, 0x27E8}, // MATHEMATICAL RIGHT ANGLE BRACKET
    {0x27EA, 0x27EB}, // MATHEMATICAL LEFT DOUBLE ANGLE BRACKET
    {0x27EB, 0x27EA}, // MATHEMATICAL RIGHT DOUBLE ANGLE BRACKET
    {0x2983, 0x2984}, // LEFT WHITE CURLY BRACKET
    {0x2984, 0x2983}, // RIGHT WHITE CURLY BRACKET
    {0x2985, 0x2986}, // LEFT WHITE PARENTHESIS
    {0x2986, 0x2985}, // RIGHT WHITE PARENTHESIS
    {0x2987, 0x2988}, // Z NOTATION LEFT IMAGE BRACKET
    {0x2988, 0x2987}, // Z NOTATION RIGHT IMAGE BRACKET
    {0x2989, 0x298A}, // Z NOTATION LEFT BINDING BRACKET
    {0x298A, 0x2989}, // Z NOTATION RIGHT BINDING BRACKET
    {0x298B, 0x298C}, // LEFT SQUARE BRACKET WITH UNDERBAR
    {0x298C, 0x298B}, // RIGHT SQUARE BRACKET WITH UNDERBAR
    {0x298D, 0x2990}, // LEFT SQUARE BRACKET WITH TICK IN TOP CORNER
    {0x298E, 0x298F}, // RIGHT SQUARE BRACKET WITH TICK IN BOTTOM CORNER
    {0x298F, 0x298E}, // LEFT SQUARE BRACKET WITH TICK IN BOTTOM CORNER
    {0x2990, 0x298D}, // RIGHT SQUARE BRACKET WITH TICK IN TOP CORNER
    {0x2991, 0x2992}, // LEFT ANGLE BRACKET WITH DOT
    {0x2992, 0x2991}, // RIGHT ANGLE BRACKET WITH DOT
    {0x2993, 0x2994}, // LEFT ARC LESS-THAN BRACKET
    {0x2994, 0x2993}, // RIGHT ARC GREATER-THAN BRACKET
    {0x2995, 0x2996}, // DOUBLE LEFT ARC GREATER-THAN BRACKET
    {0x2996, 0x2995}, // DOUBLE RIGHT ARC LESS-THAN BRACKET
    {0x2997, 0x2998}, // LEFT BLACK TORTOISE SHELL BRACKET
    {0x2998, 0x2997}, // RIGHT BLACK TORTOISE SHELL BRACKET
    {0x29B8, 0x2298}, // CIRCLED REVERSE SOLIDUS
    {0x29C0, 0x29C1}, // CIRCLED LESS-THAN
    {0x29C1, 0x29C0}, // CIRCLED GREATER-THAN
    {0x29C4, 0x29C5}, // SQUARED RISING DIAGONAL SLASH
    {0x29C5, 0x29C4}, // SQUARED FALLING DIAGONAL SLASH
    {0x29CF, 0x29D0}, // LEFT TRIANGLE BESIDE VERTICAL BAR
    {0x29D0, 0x29CF}, // VERTICAL BAR BESIDE RIGHT TRIANGLE
    {0x29D1, 0x29D2}, // BOWTIE WITH LEFT HALF BLACK
    {0x29D2, 0x29D1}, // BOWTIE WITH RIGHT HALF BLACK
    {0x29D4, 0x29D5}, // TIMES WITH LEFT HALF BLACK
    {0x29D5, 0x29D4}, // TIMES WITH RIGHT HALF BLACK
    {0x29D8, 0x29D9}, // LEFT WIGGLY FENCE
    {0x29D9, 0x29D8}, // RIGHT WIGGLY FENCE
    {0x29DA, 0x29DB}, // LEFT DOUBLE WIGGLY FENCE
    {0x29DB, 0x29DA}, // RIGHT DOUBLE WIGGLY FENCE
    {0x29F5, 0x2215}, // REVERSE SOLIDUS OPERATOR
    {0x29F8, 0x29F9}, // BIG SOLIDUS
    {0x29F9, 0x29F8}, // BIG REVERSE SOLIDUS
    {0x29FC, 0x29FD}, // LEFT-POINTING CURVED ANGLE BRACKET
    {0x29FD, 0x29FC}, // RIGHT-POINTING CURVED ANGLE BRACKET
    {0x2A2B, 0x2A2C}, // MINUS SIGN WITH FALLING DOTS
    {0x2A2C, 0x2A2B}, // MINUS SIGN WITH RISING DOTS
    {0x2A2D, 0x2A2E}, // PLUS SIGN IN LEFT HALF CIRCLE
    {0x2A2E, 0x2A2D}, // PLUS SIGN IN RIGHT HALF CIRCLE
    {0x2A34, 0x2A35}, // MULTIPLICATION SIGN IN LEFT HALF CIRCLE
    {0x2A35, 0x2A34}, // MULTIPLICATION SIGN IN RIGHT HALF CIRCLE
    {0x2A3C, 0x2A3D}, // INTERIOR PRODUCT
    {0x2A3D, 0x2A3C}, // RIGHTHAND INTERIOR PRODUCT
    {0x2A64, 0x2A65}, // Z NOTATION DOMAIN ANTIRESTRICTION
    {0x2A65, 0x2A64}, // Z NOTATION RANGE ANTIRESTRICTION
    {0x2A79, 0x2A7A}, // LESS-THAN WITH CIRCLE INSIDE
    {0x2A7A, 0x2A79}, // GREATER-THAN WITH CIRCLE INSIDE
    {0x2A7D, 0x2A7E}, // LESS-THAN OR SLANTED EQUAL TO
    {0x2A7E, 0x2A7D}, // GREATER-THAN OR SLANTED EQUAL TO
    {0x2A7F, 0x2A80}, // LESS-THAN OR SLANTED EQUAL TO WITH DOT INSIDE
    {0x2A80, 0x2A7F}, // GREATER-THAN OR SLANTED EQUAL TO WITH DOT INSIDE
    {0x2A81, 0x2A82}, // LESS-THAN OR SLANTED EQUAL TO WITH DOT ABOVE
    {0x2A82, 0x2A81}, // GREATER-THAN OR SLANTED EQUAL TO WITH DOT ABOVE
    {0x2A83, 0x2A84}, // LESS-THAN OR SLANTED EQUAL TO WITH DOT ABOVE RIGHT
    {0x2A84, 0x2A83}, // GREATER-THAN OR SLANTED EQUAL TO WITH DOT ABOVE LEFT
    {0x2A8B, 0x2A8C}, // LESS-THAN ABOVE DOUBLE-LINE EQUAL ABOVE GREATER-THAN
    {0x2A8C, 0x2A8B}, // GREATER-THAN ABOVE DOUBLE-LINE EQUAL ABOVE LESS-THAN
    {0x2A91, 0x2A92}, // LESS-THAN ABOVE GREATER-THAN ABOVE DOUBLE-LINE EQUAL
    {0x2A92, 0x2A91}, // GREATER-THAN ABOVE LESS-THAN ABOVE DOUBLE-LINE EQUAL
    {0x2A93, 0x2A94}, // LESS-THAN ABOVE SLANTED EQUAL ABOVE GREATER-THAN ABOVE SLANTED EQUAL
    {0x2A94, 0x2A93}, // GREATER-THAN ABOVE SLANTED EQUAL ABOVE LESS-THAN ABOVE SLANTED EQUAL
    {0x2A95, 0x2A96}, // SLANTED EQUAL TO OR LESS-THAN
    {0x2A96, 0x2A95}, // SLANTED EQUAL TO OR GREATER-THAN
    {0x2A97, 0x2A98}, // SLANTED EQUAL TO OR LESS-THAN WITH DOT INSIDE
    {0x2A98, 0x2A97}, // SLANTED EQUAL TO OR GREATER-THAN WITH DOT INSIDE
    {0x2A99, 0x2A9A}, // DOUBLE-LINE EQUAL TO OR LESS-THAN
    {0x2A9A, 0x2A99}, // DOUBLE-LINE EQUAL TO OR GREATER-THAN
    {0x2A9B, 0x2A9C}, // DOUBLE-LINE SLANTED EQUAL TO OR LESS-THAN
    {0x2A9C, 0x2A9B}, // DOUBLE-LINE SLANTED EQUAL TO OR GREATER-THAN
    {0x2AA1, 0x2AA2}, // DOUBLE NESTED LESS-THAN
    {0x2AA2, 0x2AA1}, // DOUBLE NESTED GREATER-THAN
    {0x2AA6, 0x2AA7}, // LESS-THAN CLOSED BY CURVE
    {0x2AA7, 0x2AA6}, // GREATER-THAN CLOSED BY CURVE
    {0x2AA8, 0x2AA9}, // LESS-THAN CLOSED BY CURVE ABOVE SLANTED EQUAL
    {0x2AA9, 0x2AA8}, // GREATER-THAN CLOSED BY CURVE ABOVE SLANTED EQUAL
    {0x2AAA, 0x2AAB}, // SMALLER THAN
    {0x2AAB, 0x2AAA}, // LARGER THAN
    {0x2AAC, 0x2AAD}, // SMALLER THAN OR EQUAL TO
    {0x2AAD, 0x2AAC}, // LARGER THAN OR EQUAL TO
    {0x2AAF, 0x2AB0}, // PRECEDES ABOVE SINGLE-LINE EQUALS SIGN
    {0x2AB0, 0x2AAF}, // SUCCEEDS ABOVE SINGLE-LINE EQUALS SIGN
    {0x2AB3, 0x2AB4}, // PRECEDES ABOVE EQUALS SIGN
    {0x2AB4, 0x2AB3}, // SUCCEEDS ABOVE EQUALS SIGN
    {0x2ABB, 0x2ABC}, // DOUBLE PRECEDES
    {0x2ABC, 0x2ABB}, // DOUBLE SUCCEEDS
    {0x2ABD, 0x2ABE}, // SUBSET WITH DOT
    {0x2ABE, 0x2ABD}, // SUPERSET WITH DOT
    {0x2ABF, 0x2AC0}, // SUBSET WITH PLUS SIGN BELOW
    {0x2AC0, 0x2ABF}, // SUPERSET WITH PLUS SIGN BELOW
    {0x2AC1, 0x2AC2}, // SUBSET WITH MULTIPLICATION SIGN BELOW
    {0x2AC2, 0x2AC1}, // SUPERSET WITH MULTIPLICATION SIGN BELOW
    {0x2AC3, 0x2AC4}, // SUBSET OF OR EQUAL TO WITH DOT ABOVE
    {0x2AC4, 0x2AC3}, // SUPERSET OF OR EQUAL TO WITH DOT ABOVE
    {0x2AC5, 0x2AC6}, // SUBSET OF ABOVE EQUALS SIGN
    {0x2AC6, 0x2AC5}, // SUPERSET OF ABOVE EQUALS SIGN
    {0x2ACD, 0x2ACE}, // SQUARE LEFT OPEN BOX OPERATOR
    {0x2ACE, 0x2ACD}, // SQUARE RIGHT OPEN BOX OPERATOR
    {0x2ACF, 0x2AD0}, // CLOSED SUBSET
    {0x2AD0, 0x2ACF}, // CLOSED SUPERSET
    {0x2AD1, 0x2AD2}, // CLOSED SUBSET OR EQUAL TO
    {0x2AD2, 0x2AD1}, // CLOSED SUPERSET OR EQUAL TO
    {0x2AD3, 0x2AD4}, // SUBSET ABOVE SUPERSET
    {0x2AD4, 0x2AD3}, // SUPERSET ABOVE SUBSET
    {0x2AD5, 0x2AD6}, // SUBSET ABOVE SUBSET
    {0x2AD6, 0x2AD5}, // SUPERSET ABOVE SUPERSET
    {0x2ADE, 0x22A6}, // SHORT LEFT TACK
    {0x2AE3, 0x22A9}, // DOUBLE VERTICAL BAR LEFT TURNSTILE
    {0x2AE4, 0x22A8}, // VERTICAL BAR DOUBLE LEFT TURNSTILE
    {0x2AE5, 0x22AB}, // DOUBLE VERTICAL BAR DOUBLE LEFT TURNSTILE
    {0x2AEC, 0x2AED}, // DOUBLE STROKE NOT SIGN
    {0x2AED, 0x2AEC}, // REVERSED DOUBLE STROKE NOT SIGN
    {0x2AF7, 0x2AF8}, // TRIPLE NESTED LESS-THAN
    {0x2AF8, 0x2AF7}, // TRIPLE NESTED GREATER-THAN
    {0x2AF9, 0x2AFA}, // DOUBLE-LINE SLANTED LESS-THAN OR EQUAL TO
    {0x2AFA, 0x2AF9}, // DOUBLE-LINE SLANTED GREATER-THAN OR EQUAL TO
    {0x2E02, 0x2E03}, // LEFT SUBSTITUTION BRACKET
    {0x2E03, 0x2E02}, // RIGHT SUBSTITUTION BRACKET
    {0x2E04, 0x2E05}, // LEFT DOTTED SUBSTITUTION BRACKET
    {0x2E05, 0x2E04}, // RIGHT DOTTED SUBSTITUTION BRACKET
    {0x2E09, 0x2E0A}, // LEFT TRANSPOSITION BRACKET
    {0x2E0A, 0x2E09}, // RIGHT TRANSPOSITION BRACKET
    {0x2E0C, 0x2E0D}, // LEFT RAISED OMISSION BRACKET
    {0x2E0D, 0x2E0C}, // RIGHT RAISED OMISSION BRACKET
    {0x2E1C, 0x2E1D}, // LEFT LOW PARAPHRASE BRACKET
    {0x2E1D, 0x2E1C}, // RIGHT LOW PARAPHRASE BRACKET
    {0x3008, 0x3009}, // LEFT ANGLE BRACKET
    {0x3009, 0x3008}, // RIGHT ANGLE BRACKET
    {0x300A, 0x300B}, // LEFT DOUBLE ANGLE BRACKET
    {0x300B, 0x300A}, // RIGHT DOUBLE ANGLE BRACKET
    {0x300C, 0x300D}, // [BEST FIT] LEFT CORNER BRACKET
    {0x300D, 0x300C}, // [BEST FIT] RIGHT CORNER BRACKET
    {0x300E, 0x300F}, // [BEST FIT] LEFT WHITE CORNER BRACKET
    {0x300F, 0x300E}, // [BEST FIT] RIGHT WHITE CORNER BRACKET
    {0x3010, 0x3011}, // LEFT BLACK LENTICULAR BRACKET
    {0x3011, 0x3010}, // RIGHT BLACK LENTICULAR BRACKET
    {0x3014, 0x3015}, // LEFT TORTOISE SHELL BRACKET
    {0x3015, 0x3014}, // RIGHT TORTOISE SHELL BRACKET
    {0x3016, 0x3017}, // LEFT WHITE LENTICULAR BRACKET
    {0x3017, 0x3016}, // RIGHT WHITE LENTICULAR BRACKET
    {0x3018, 0x3019}, // LEFT WHITE TORTOISE SHELL BRACKET
    {0x3019, 0x3018}, // RIGHT WHITE TORTOISE SHELL BRACKET
    {0x301A, 0x301B}, // LEFT WHITE SQUARE BRACKET
    {0x301B, 0x301A}, // RIGHT WHITE SQUARE BRACKET
    {0xFF08, 0xFF09}, // FULLWIDTH LEFT PARENTHESIS
    {0xFF09, 0xFF08}, // FULLWIDTH RIGHT PARENTHESIS
    {0xFF1C, 0xFF1E}, // FULLWIDTH LESS-THAN SIGN
    {0xFF1E, 0xFF1C}, // FULLWIDTH GREATER-THAN SIGN
    {0xFF3B, 0xFF3D}, // FULLWIDTH LEFT SQUARE BRACKET
    {0xFF3D, 0xFF3B}, // FULLWIDTH RIGHT SQUARE BRACKET
    {0xFF5B, 0xFF5D}, // FULLWIDTH LEFT CURLY BRACKET
    {0xFF5D, 0xFF5B}, // FULLWIDTH RIGHT CURLY BRACKET
    {0xFF5F, 0xFF60}, // FULLWIDTH LEFT WHITE PARENTHESIS
    {0xFF60, 0xFF5F}, // FULLWIDTH RIGHT WHITE PARENTHESIS
    {0xFF62, 0xFF63}, // [BEST FIT] HALFWIDTH LEFT CORNER BRACKET
    {0xFF63, 0xFF62}}; // [BEST FIT] HALFWIDTH RIGHT CORNER BRACKET



/*
 * @retval SLIM_E_OK Successful.
 * @retval SLIM_E_INVAL Invald arguments.
 * @retval SLIM_E_NOTSUPPORTED Unsupported character.
 * @retval SLIM_E_GENERIC Other error.
 */
SLIM_API slim_int slimBiDiGetPropertyPeer(slim_byte *in_char, 
                                          slim_int in_bytes, 
                                          slim_int in_charset, 
                                          TBiDiProperty *out_property)
{
    slim_byte bidi_class = SLIM_BIDI_TYPE_UNKNOWN;
    slim_byte mirror_exist = 0;

	slim_int tmp_len;
	slim_split_ss ss;
	slim_byte buf[4];
	slim_int unicode;
	slim_int classes;
    slim_int found = 0;
    slim_int i;

	SLIM_SPLIT_SS_SET(ss, in_char, in_bytes);

	tmp_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if ((tmp_len <= 0) || (tmp_len > 4))
	{
		return SLIM_E_GENERIC;
	}
	
	tmp_len = CharSet_Convert(&(buf[0]), &ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if ((tmp_len <= 0) || (tmp_len > 4))
	{
		return SLIM_E_GENERIC;
	}

    unicode = buf[3] + (buf[2] << 8) + (buf[1] << 16) + (buf[0] << 24);

    //Search for the correct bidi class
    //Need to implement binary search here!!
    for (classes = 0; classes < (sizeof(BidiClasses) / sizeof(TBidiClasses)); classes++)
    {
        if ((unicode >= BidiClasses[classes].fBoundaries.lower) &&
            (unicode <= BidiClasses[classes].fBoundaries.upper))
        {
            for (i = 0; i < BidiClasses[classes].fElements; i++)
            {
                if (BidiClasses[classes].fClassData[i].upper == 0)
                {
                    if (unicode == BidiClasses[classes].fClassData[i].lower)
                    {
                        bidi_class = BidiClasses[classes].fClassType;
                        found = 1;
					}
                }
                else if ((unicode >= BidiClasses[classes].fClassData[i].lower) &&
                         (unicode <= BidiClasses[classes].fClassData[i].upper))
                {
                  bidi_class = BidiClasses[classes].fClassType;
                  found = 1;
                }
                
				if (found == 1) break;
            }
            
            if (found == 1) break;
		}
    }


    if (bidi_class == SLIM_BIDI_TYPE_UNKNOWN)
    {
        bidi_class = SLIM_BIDI_TYPE_L;
    }

    //Check if it is a mirroring character
    for (i = 0; i < (sizeof(mirrorData) / sizeof(TBidiMirror));i++)
    {
        if (unicode == mirrorData[i].fOriginal)
        {
            mirror_exist = 1;
            break;
        }
    }

    out_property->fType = bidi_class;
    out_property->fMirror = mirror_exist;

    return SLIM_E_OK;
}



/*
 * @retval >0 Bytes of out_char.
 * @retval <0 Invalid arguments or there is no mirrored character related to in_char.
 */

SLIM_API slim_int slimBiDiGetMirroredCharPeer(slim_byte *in_char, 
                                              slim_int in_bytes, 
                                              slim_int in_charset, 
                                              slim_byte *out_char)
{
    int unicode_mirror = 0;

	slim_int tmp_len;
	slim_split_ss ss;
	slim_byte buf[4];
	slim_int unicode;
    slim_int i;

	SLIM_SPLIT_SS_SET(ss, in_char, in_bytes);

	tmp_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if ((tmp_len <= 0) || (tmp_len > 4))
	{
		return SLIM_E_GENERIC;
	}
	
	tmp_len = CharSet_Convert(&(buf[0]), &ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if ((tmp_len <= 0) || (tmp_len > 4))
	{
		return SLIM_E_GENERIC;
	}

    unicode = buf[3] + (buf[2] << 8) + (buf[1] << 16) + (buf[0] << 24);
   
      
    //Need to implement binary search here!
    for (i = 0; i < (sizeof(mirrorData) / sizeof(TBidiMirror));i++)
    {
        if (unicode == mirrorData[i].fOriginal)
        {
            unicode_mirror = mirrorData[i].fMirror;
            break;
        }
    }

    buf[0] = (slim_byte)((unicode_mirror >> 24) & 0xFF);
    buf[1] = (slim_byte)((unicode_mirror >> 16) & 0xFF);
    buf[2] = (slim_byte)((unicode_mirror >> 8)  & 0xFF);
    buf[3] = (slim_byte)(unicode_mirror & 0xFF);

    SLIM_SPLIT_SS_SET(ss, buf, 4);
    return CharSet_Convert(out_char, &ss, in_charset, SLIM_CHARSET_UCS_4BE); 
}



