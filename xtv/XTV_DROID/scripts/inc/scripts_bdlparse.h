#ifndef SCRIPTS_BDLPARSE_H
#define SCRIPTS_BDLPARSE_H

#include "xtvtypes.h"


#define BdlParse_TestCase_1  BDL_ID_BASE+1 //51136
#define BdlParse_TestCase_2  BDL_ID_BASE+2 //51137
#define BdlParse_TestCase_3  BDL_ID_BASE+3 //51138
#define BdlParse_TestCase_4  BDL_ID_BASE+4 //51139
#define BdlParse_TestCase_5  BDL_ID_BASE+5 //51140
#define BdlParse_TestCase_6  BDL_ID_BASE+6 //51141
#define BdlParse_TestCase_7  BDL_ID_BASE+7 //51142
#define BdlParse_TestCase_8  BDL_ID_BASE+8 //51143
#define BdlParse_TestCase_9  BDL_ID_BASE+9 //51144
#define BdlParse_TestCase_10  BDL_ID_BASE+10 //51145



XUSHORT TestSuite_BDL_PARSE (unsigned long testcase_id);

XUSHORT BDLParseGetOECM_1();
XUSHORT BDLParseGetOECM_2();
XUSHORT BDLParseGetOECM_3();
XUSHORT BDLParseGetFECM_4();
XUSHORT BDLParseGetFECM_5();
XUSHORT BDLParseGetFECM_6();
XUSHORT BDLParseGetFECM_NegativeScenario_7();
XUSHORT BDLParseGetFECM_Validate_Casid_1();
XUSHORT BDLParseGetFECM_Validate_Casid_2();
XUSHORT BDLParseGetFECM_Validate_Casid_3();



#endif
