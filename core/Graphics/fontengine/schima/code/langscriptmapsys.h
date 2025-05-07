/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       langscriptmapsys.h
 * Author          :       Sindhura
 * Creation Date   :       10/04/2014
 *
 * Description     :       This file includes all function prototypes and structuresof 
 *                         langscriptmapsys.
 *
 ************************************************************************** */



#ifndef LANGSCRIPTMAPSYS_H
#define LANGSCRIPTMAPSYS_H

typedef struct tagUnicodeRangeScript
{
	int32_t tag;
	int16_t startUni;
	int16_t endUni;
}UnicodeRangeScript;

typedef struct tagUniRangeScriptNode
{
	const  UnicodeRangeScript * rangeArray;
	int32_t arrayLength;
}UniRangeScriptNode;

#define SPECIAL_UNICODE_VALUE(unicode) (unicode == 0x0020 || (unicode >= 0x0021 && unicode <= 0x002f) || (unicode >= 0x003a && unicode <= 0x0040) || (unicode >= 0x005b && unicode <= 0x0060) || (unicode >= 0x007b && unicode <= 0x00a1)|| (unicode >= 0x2000 && unicode <= 0x200d))


int32_t getComplexScriptValue(int32_t unicode,int32_t previousScript);


#endif

