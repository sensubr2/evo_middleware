#ifndef SCRIPTS_PCDB_H
#define SCRIPTS_PCDB_H

#ifdef XTVSER_FEATURE_PCDB
#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "droid_xtv_interface.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "pcdb.h"
#include "gsa_droid.h"
#include "droid_pcdb.h"


#define Pcdb_TestCase_1  PCDB_TESTCASE_ID_BASE+1 //50641
#define Pcdb_TestCase_2  PCDB_TESTCASE_ID_BASE+2  
#define Pcdb_TestCase_3  PCDB_TESTCASE_ID_BASE+3  
#define Pcdb_TestCase_4  PCDB_TESTCASE_ID_BASE+4  
#define Pcdb_TestCase_5  PCDB_TESTCASE_ID_BASE+5  
#define Pcdb_TestCase_6  PCDB_TESTCASE_ID_BASE+6  
#define Pcdb_TestCase_7  PCDB_TESTCASE_ID_BASE+7  
#define Pcdb_TestCase_8  PCDB_TESTCASE_ID_BASE+8  
#define Pcdb_TestCase_9  PCDB_TESTCASE_ID_BASE+9  
#define Pcdb_TestCase_10 PCDB_TESTCASE_ID_BASE+10  
#define Pcdb_TestCase_11 PCDB_TESTCASE_ID_BASE+11 
#define Pcdb_TestCase_12 PCDB_TESTCASE_ID_BASE+12 
#define Pcdb_TestCase_13 PCDB_TESTCASE_ID_BASE+13 
#define Pcdb_TestCase_14 PCDB_TESTCASE_ID_BASE+14 
#define Pcdb_TestCase_15 PCDB_TESTCASE_ID_BASE+15 
#define Pcdb_TestCase_16 PCDB_TESTCASE_ID_BASE+16 
#define Pcdb_TestCase_17 PCDB_TESTCASE_ID_BASE+17 
#define Pcdb_TestCase_18 PCDB_TESTCASE_ID_BASE+18 
#define Pcdb_TestCase_19 PCDB_TESTCASE_ID_BASE+19 
#define Pcdb_TestCase_20 PCDB_TESTCASE_ID_BASE+20 
#define Pcdb_TestCase_21 PCDB_TESTCASE_ID_BASE+21 
#define Pcdb_TestCase_22 PCDB_TESTCASE_ID_BASE+22 
#define Pcdb_TestCase_23 PCDB_TESTCASE_ID_BASE+23 
#define Pcdb_TestCase_24 PCDB_TESTCASE_ID_BASE+24 
#define Pcdb_TestCase_25 PCDB_TESTCASE_ID_BASE+25 
#define Pcdb_TestCase_26 PCDB_TESTCASE_ID_BASE+26 
#define Pcdb_TestCase_27 PCDB_TESTCASE_ID_BASE+27 
#define Pcdb_TestCase_28 PCDB_TESTCASE_ID_BASE+28 
#define Pcdb_TestCase_29 PCDB_TESTCASE_ID_BASE+29 
#define Pcdb_TestCase_30 PCDB_TESTCASE_ID_BASE+30 
#define Pcdb_TestCase_31 PCDB_TESTCASE_ID_BASE+31 
#define Pcdb_TestCase_32 PCDB_TESTCASE_ID_BASE+32 
#define Pcdb_TestCase_33 PCDB_TESTCASE_ID_BASE+33 
#define Pcdb_TestCase_34 PCDB_TESTCASE_ID_BASE+34 
#define Pcdb_TestCase_35 PCDB_TESTCASE_ID_BASE+35 
#define Pcdb_TestCase_36 PCDB_TESTCASE_ID_BASE+36 
#define Pcdb_TestCase_37 PCDB_TESTCASE_ID_BASE+37 
#define Pcdb_TestCase_38 PCDB_TESTCASE_ID_BASE+38 
#define Pcdb_TestCase_39 PCDB_TESTCASE_ID_BASE+39 
#define Pcdb_TestCase_40 PCDB_TESTCASE_ID_BASE+40 
#define Pcdb_TestCase_41 PCDB_TESTCASE_ID_BASE+41 
#define Pcdb_TestCase_42 PCDB_TESTCASE_ID_BASE+42 
#define Pcdb_TestCase_43 PCDB_TESTCASE_ID_BASE+43 
#define Pcdb_TestCase_44 PCDB_TESTCASE_ID_BASE+44 
#define Pcdb_TestCase_45 PCDB_TESTCASE_ID_BASE+45 
#define Pcdb_TestCase_46 PCDB_TESTCASE_ID_BASE+46 
#define Pcdb_TestCase_47 PCDB_TESTCASE_ID_BASE+47 
#define Pcdb_TestCase_48 PCDB_TESTCASE_ID_BASE+48 
#define Pcdb_TestCase_49 PCDB_TESTCASE_ID_BASE+49 
#define Pcdb_TestCase_50 PCDB_TESTCASE_ID_BASE+50 
#define Pcdb_TestCase_51 PCDB_TESTCASE_ID_BASE+51 
#define Pcdb_TestCase_52 PCDB_TESTCASE_ID_BASE+52 
#define Pcdb_TestCase_53 PCDB_TESTCASE_ID_BASE+53 
#define Pcdb_TestCase_54 PCDB_TESTCASE_ID_BASE+54 
#define Pcdb_TestCase_55 PCDB_TESTCASE_ID_BASE+55 
#define Pcdb_TestCase_56 PCDB_TESTCASE_ID_BASE+56 
#define Pcdb_TestCase_57 PCDB_TESTCASE_ID_BASE+57
#define Pcdb_TestCase_58 PCDB_TESTCASE_ID_BASE+58 
#define Pcdb_TestCase_59 PCDB_TESTCASE_ID_BASE+59
#define Pcdb_TestCase_60 PCDB_TESTCASE_ID_BASE+60 
#define Pcdb_TestCase_61 PCDB_TESTCASE_ID_BASE+61 
#define Pcdb_TestCase_62 PCDB_TESTCASE_ID_BASE+62 
#define Pcdb_TestCase_63 PCDB_TESTCASE_ID_BASE+63 
#define Pcdb_TestCase_64 PCDB_TESTCASE_ID_BASE+64 
#define Pcdb_TestCase_65 PCDB_TESTCASE_ID_BASE+65 
#define Pcdb_TestCase_66 PCDB_TESTCASE_ID_BASE+66 
#define Pcdb_TestCase_67 PCDB_TESTCASE_ID_BASE+67 
#define Pcdb_TestCase_68 PCDB_TESTCASE_ID_BASE+68
#define Pcdb_TestCase_69 PCDB_TESTCASE_ID_BASE+69 
#define Pcdb_TestCase_70 PCDB_TESTCASE_ID_BASE+70 
#define Pcdb_TestCase_71 PCDB_TESTCASE_ID_BASE+71 
#define Pcdb_TestCase_72 PCDB_TESTCASE_ID_BASE+72 
#define Pcdb_TestCase_73 PCDB_TESTCASE_ID_BASE+73 
#define Pcdb_TestCase_74 PCDB_TESTCASE_ID_BASE+74 
#define Pcdb_TestCase_75 PCDB_TESTCASE_ID_BASE+75
#define Pcdb_TestCase_76 PCDB_TESTCASE_ID_BASE+76
#define Pcdb_TestCase_77 PCDB_TESTCASE_ID_BASE+77
#define Pcdb_TestCase_78 PCDB_TESTCASE_ID_BASE+78
#define Pcdb_TestCase_79 PCDB_TESTCASE_ID_BASE+79
#define Pcdb_TestCase_80 PCDB_TESTCASE_ID_BASE+80
#define Pcdb_TestCase_81 PCDB_TESTCASE_ID_BASE+81
#define Pcdb_TestCase_82 PCDB_TESTCASE_ID_BASE+82
#define Pcdb_TestCase_83 PCDB_TESTCASE_ID_BASE+83
#define Pcdb_TestCase_84 PCDB_TESTCASE_ID_BASE+84
#define Pcdb_TestCase_85 PCDB_TESTCASE_ID_BASE+85
#define Pcdb_TestCase_86 PCDB_TESTCASE_ID_BASE+86
#define Pcdb_TestCase_87 PCDB_TESTCASE_ID_BASE+87
#define Pcdb_TestCase_88 PCDB_TESTCASE_ID_BASE+88
#define Pcdb_TestCase_89 PCDB_TESTCASE_ID_BASE+89
#define Pcdb_TestCase_90 PCDB_TESTCASE_ID_BASE+90
#define Pcdb_TestCase_91 PCDB_TESTCASE_ID_BASE+91
#define Pcdb_TestCase_92 PCDB_TESTCASE_ID_BASE+92
#define Pcdb_TestCase_93 PCDB_TESTCASE_ID_BASE+93
#define Pcdb_TestCase_94 PCDB_TESTCASE_ID_BASE+94
#define Pcdb_TestCase_95 PCDB_TESTCASE_ID_BASE+95
#define Pcdb_TestCase_96 PCDB_TESTCASE_ID_BASE+96

#define Pcdb_TestCase_97 PCDB_TESTCASE_ID_BASE+97
#define Pcdb_TestCase_98 PCDB_TESTCASE_ID_BASE+98
#define Pcdb_TestCase_99 PCDB_TESTCASE_ID_BASE+99
#define Pcdb_TestCase_100 PCDB_TESTCASE_ID_BASE+100
#define Pcdb_TestCase_101 PCDB_TESTCASE_ID_BASE+101
#define Pcdb_TestCase_102 PCDB_TESTCASE_ID_BASE+102
#define Pcdb_TestCase_103 PCDB_TESTCASE_ID_BASE+103
#define Pcdb_TestCase_104 PCDB_TESTCASE_ID_BASE+104
#define Pcdb_TestCase_105 PCDB_TESTCASE_ID_BASE+105
#define Pcdb_TestCase_106 PCDB_TESTCASE_ID_BASE+106
#define Pcdb_TestCase_107 PCDB_TESTCASE_ID_BASE+107
#define Pcdb_TestCase_108 PCDB_TESTCASE_ID_BASE+108
#define Pcdb_TestCase_109 PCDB_TESTCASE_ID_BASE+109
#define Pcdb_TestCase_110 PCDB_TESTCASE_ID_BASE+110
#define Pcdb_TestCase_111 PCDB_TESTCASE_ID_BASE+111
#define Pcdb_TestCase_112 PCDB_TESTCASE_ID_BASE+112
#define Pcdb_TestCase_113 PCDB_TESTCASE_ID_BASE+113
#define Pcdb_TestCase_114 PCDB_TESTCASE_ID_BASE+114
#define Pcdb_TestCase_115 PCDB_TESTCASE_ID_BASE+115
#define Pcdb_TestCase_116 PCDB_TESTCASE_ID_BASE+116
#define Pcdb_TestCase_117 PCDB_TESTCASE_ID_BASE+117
#define Pcdb_TestCase_118 PCDB_TESTCASE_ID_BASE+118
#define Pcdb_TestCase_119 PCDB_TESTCASE_ID_BASE+119
#define Pcdb_TestCase_120 PCDB_TESTCASE_ID_BASE+120

#define Pcdb_TestCase_121 PCDB_TESTCASE_ID_BASE+121
#define Pcdb_TestCase_122 PCDB_TESTCASE_ID_BASE+122

#define Pcdb_TestCase_130 PCDB_TESTCASE_ID_BASE+130









	




























































XUSHORT TestSuite_Pcdb(unsigned long testcase_id);

XUSHORT Pcdb_1();
XUSHORT Pcdb_2();
XUSHORT Pcdb_3();
XUSHORT Pcdb_4();
XUSHORT Pcdb_5();
XUSHORT Pcdb_6();
XUSHORT Pcdb_7();
XUSHORT Pcdb_8();
XUSHORT Pcdb_9();
XUSHORT Pcdb_10();
XUSHORT Pcdb_11();
XUSHORT Pcdb_12();
XUSHORT Pcdb_13();
XUSHORT Pcdb_14();
XUSHORT Pcdb_15();
XUSHORT Pcdb_16();
XUSHORT Pcdb_17();
XUSHORT Pcdb_18();
XUSHORT Pcdb_19();
XUSHORT Pcdb_20();
XUSHORT Pcdb_21();
XUSHORT Pcdb_22();
XUSHORT Pcdb_23();
XUSHORT Pcdb_24();
XUSHORT Pcdb_25();
XUSHORT Pcdb_26();
XUSHORT Pcdb_27();
XUSHORT Pcdb_28();
XUSHORT Pcdb_29();
XUSHORT Pcdb_30();
XUSHORT Pcdb_31();
XUSHORT Pcdb_32();
XUSHORT Pcdb_33();
XUSHORT Pcdb_34();
XUSHORT Pcdb_35();
XUSHORT Pcdb_36();
XUSHORT Pcdb_37();
XUSHORT Pcdb_38();
XUSHORT Pcdb_39();
XUSHORT Pcdb_40();
XUSHORT Pcdb_41();
XUSHORT Pcdb_42();
XUSHORT Pcdb_43();
XUSHORT Pcdb_44();
XUSHORT Pcdb_45();
XUSHORT Pcdb_46();
XUSHORT Pcdb_47();
XUSHORT Pcdb_48();
XUSHORT Pcdb_49();
XUSHORT Pcdb_49_1();
XUSHORT Pcdb_49_2();
XUSHORT Pcdb_50();
XUSHORT Pcdb_51();
XUSHORT Pcdb_52();
XUSHORT Pcdb_53();
XUSHORT Pcdb_54();
XUSHORT Pcdb_55();
XUSHORT Pcdb_56();
XUSHORT Pcdb_57();
XUSHORT Pcdb_58();
XUSHORT Pcdb_59();
XUSHORT Pcdb_60();
XUSHORT Pcdb_61();
XUSHORT Pcdb_62();
XUSHORT Pcdb_63();
XUSHORT Pcdb_64();
XUSHORT Pcdb_65();
XUSHORT Pcdb_66();
XUSHORT Pcdb_67();
XUSHORT Pcdb_68();
XUSHORT Pcdb_69();
XUSHORT Pcdb_70();
XUSHORT Pcdb_71();
XUSHORT Pcdb_72();
XUSHORT Pcdb_73();
XUSHORT Pcdb_74();
XUSHORT Pcdb_75();
XUSHORT Pcdb_76();

XUSHORT Pcdb_77();
XUSHORT Pcdb_78();
XUSHORT Pcdb_79();
XUSHORT Pcdb_80();
XUSHORT Pcdb_81();
XUSHORT Pcdb_82();
XUSHORT Pcdb_83();
XUSHORT Pcdb_84();
XUSHORT Pcdb_85();
XUSHORT Pcdb_86();
XUSHORT Pcdb_87();
XUSHORT Pcdb_88();
XUSHORT Pcdb_89();
XUSHORT Pcdb_90();
XUSHORT Pcdb_91();
XUSHORT Pcdb_92();
XUSHORT Pcdb_93();
XUSHORT Pcdb_94();
XUSHORT Pcdb_95();
XUSHORT Pcdb_96();
XUSHORT Pcdb_97();
XUSHORT Pcdb_98();
XUSHORT Pcdb_99();
XUSHORT Pcdb_100();
XUSHORT Pcdb_101();
XUSHORT Pcdb_102();
XUSHORT Pcdb_103();
XUSHORT Pcdb_104();
XUSHORT Pcdb_105();
XUSHORT Pcdb_106();
XUSHORT Pcdb_107();
XUSHORT Pcdb_108();
XUSHORT Pcdb_109();
XUSHORT Pcdb_110();
XUSHORT Pcdb_111();
XUSHORT Pcdb_112();
XUSHORT Pcdb_113();

XUSHORT Pcdb_114();
XUSHORT Pcdb_115();
XUSHORT Pcdb_116();
XUSHORT Pcdb_117();
XUSHORT Pcdb_118();
XUSHORT Pcdb_119();
XUSHORT Pcdb_120();
XUSHORT Pcdb_201();
XUSHORT Pcdb_121();
XUSHORT Pcdb_122();
XUSHORT Pcdb_123();

XUSHORT Pcdb_130();




























































#endif
#endif
