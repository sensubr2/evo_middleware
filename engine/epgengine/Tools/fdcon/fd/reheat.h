#ifndef __REHEAT_H__
#define __REHEAT_H__

#ifdef  __cplusplus
extern "C" {
#endif

extern int do_reheat;

void ReadReheatFile(const char* rheFileName);
void WriteReHeatFile(FILE* fp);
void AddSourceFileNameToReHeat(u32 nClsHash, char* strSourceFileName);
void AddLineNumbersTableToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, char* table);
void AddLocalVariableTableToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash,char* table, PreconClass **ppc);
void AddClassNameToReHeat(u32 nClsHash, char* strClassName);
void AddFieldNameToReHeat(u32 nClsHash, unsigned int nMethodID, char* strMethodName, char* strMethodSig);
void AddMethodNameToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, char* strMethodName, char* strMethodSig);
void AddClassAccessFlagsToReHeat(u32 nClsHash, unsigned short nAccessFlags);
void AddFieldAccessFlagsToReHeat(u32 nClsHash, unsigned int nFieldID, unsigned short nAccessFlags);
void AddMethodAccessFlagsToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, unsigned short nAccessFlags);

#ifdef  __cplusplus
}
#endif

#endif //__REHEAT_H__
