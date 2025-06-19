#pragma warning(disable: 4786)
#include <stdio.h>
#include <map>
#include <ctype.h>
#include <string.h>

#define NEED_BASIC_TYPES

#include "../zlib/unzip.h"

#include "errs.h"
#include "load.h"
#include "fdcon.h"
#include "reheat.h"

typedef struct reHeatMethodID
{
	u32 name_hash;
	u32 sig_hash;
	friend bool operator<(const reHeatMethodID& id1, const reHeatMethodID& id2)
	{
		if(id1.name_hash < id2.name_hash)
		{
			return true;
		}
		else
		{
			if(id1.name_hash == id2.name_hash)
			{
				if(id1.sig_hash <= id1.sig_hash)		return true;
				else		return false;
			}
			else
			{
				return false;
			}
		}
	}
}ReHeatMethodID;
typedef std::map<unsigned int, char*> tClassIdToSourceFileName;

static tClassIdToSourceFileName* pClassIdToSourceFileName = NULL;

typedef std::map<ReHeatMethodID, char*> tMethodIdToLineNumberTable;
typedef std::map<unsigned int, tMethodIdToLineNumberTable*> tClassIdToMethodMapLineNumber;

static tClassIdToMethodMapLineNumber* pClassIdToMethodMapLineNumber = NULL;

typedef std::map<ReHeatMethodID, char*> tMethodIdToLocalVariableTable;
typedef std::map<unsigned int, tMethodIdToLocalVariableTable*> tClassIdToMethodMapLocalVariable;

static tClassIdToMethodMapLocalVariable* pClassIdToMethodMapLocalVariable = NULL;

typedef std::map<unsigned int, char*> tClassIdToClassName;

static tClassIdToClassName* pClassIdToClassName = NULL;

typedef std::map<unsigned int, char*> tFieldIdToName;
typedef std::map<unsigned int, tFieldIdToName*> tClassIdToFieldMapName;

static tClassIdToFieldMapName* pClassIdToFieldMapName = NULL;

typedef std::map<ReHeatMethodID, char*> tMethodIdToName;
typedef std::map<unsigned int, tMethodIdToName*> tClassIdToMethodMapName;

static tClassIdToMethodMapName* pClassIdToMethodMapName = NULL;

typedef std::map<unsigned int, int> tClassIdToAccessFlags;

static tClassIdToAccessFlags* pClassIdToAccessFlags = NULL;

typedef std::map<unsigned int, int> tFieldIdToAccessFlags;
typedef std::map<unsigned int, tFieldIdToAccessFlags*> tClassIdToFieldMapAccessFlags;

static tClassIdToFieldMapAccessFlags* pClassIdToFieldMapAccessFlags = NULL;

typedef std::map<ReHeatMethodID, int> tMethodIdToAccessFlags;
typedef std::map<unsigned int, tMethodIdToAccessFlags*> tClassIdToMethodMapAccessFlags;

static tClassIdToMethodMapAccessFlags* pClassIdToMethodMapAccessFlags = NULL;
unsigned int ClassID2NameHash(int classID);

static unsigned int Read4(FILE* fp)
{
	unsigned int data;

	data  = (fgetc(fp) & 0xFF) << 24;
	data |= (fgetc(fp) & 0xFF) << 16;
	data |= (fgetc(fp) & 0xFF) << 8;
	data |= (fgetc(fp) & 0xFF);

	return data;
}

static unsigned short Read2(FILE* fp)
{
	unsigned short data;

	data  = (fgetc(fp) & 0xFF) << 8;
	data |= (fgetc(fp) & 0xFF);

	return data;
}

static void Write4(unsigned int data, FILE* fp)
{
	fputc(((data >> 24) & 0xFF), fp);
	fputc(((data >> 16) & 0xFF), fp);
	fputc(((data >> 8) & 0xFF), fp);
	fputc((data & 0xFF), fp);
}

static void Write2(unsigned short data, FILE* fp)
{
	fputc(((data >> 8) & 0xFF), fp);
	fputc((data & 0xFF), fp);
}
int  ClsHash2CLSID(u32 clsHash);

void ReadReheatFile(const char* rheFileName)
{
	FILE* fRhe;
	int nLineNumberTableOffset;
	int nLocalVariableTableOffset;
	int nSourceFileNameOffset;
	int nClassNameOffset;
	int nFieldNameOffset;
	int nMethodNameOffset;
	int nClassAccessFlagsOffset;
	int nFieldAccessFlagsOffset;
	int nMethodAccessFlagsOffset;

	fRhe = fopen(rheFileName, "rb");

	if(!fRhe) return;

	nLineNumberTableOffset = Read4(fRhe);
	nLocalVariableTableOffset = Read4(fRhe);
	nSourceFileNameOffset = Read4(fRhe);
	nClassNameOffset = Read4(fRhe);
	nFieldNameOffset = Read4(fRhe);
	nMethodNameOffset = Read4(fRhe);
	nClassAccessFlagsOffset = Read4(fRhe);
	nFieldAccessFlagsOffset = Read4(fRhe);
	nMethodAccessFlagsOffset = Read4(fRhe);

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nLineNumberTableOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nMethodMapOffset;
			int nMethodIDs;
			int nMethodIDPos;

			fseek(fRhe, nLineNumberTableOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);
			nMethodMapOffset = Read4(fRhe);

			fseek(fRhe, nMethodMapOffset, SEEK_SET);
			nMethodIDs = Read4(fRhe);

			for(nMethodIDPos = 0; nMethodIDPos < nMethodIDs; ++nMethodIDPos)
			{
				ReHeatMethodID nMethodID;
				int nLineTableOffset;
				int nLineNumbers;
				char* lineTable;

				fseek(fRhe, nMethodMapOffset + 4 + (nMethodIDPos * 12), SEEK_SET);
				nMethodID.name_hash = Read4(fRhe);
				nMethodID.sig_hash = Read4(fRhe);
				nLineTableOffset = Read4(fRhe);

				fseek(fRhe, nLineTableOffset, SEEK_SET);
				nLineNumbers = Read2(fRhe);

				fseek(fRhe, nLineTableOffset, SEEK_SET);
				lineTable = new char[2 + (nLineNumbers * 4)];
				fread(lineTable, (2 + (nLineNumbers * 4)), 1, fRhe);

				AddLineNumbersTableToReHeat(nClassHash, nMethodID.name_hash, nMethodID.sig_hash, lineTable);

				delete[] lineTable;
			}
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nLocalVariableTableOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nMethodMapOffset;
			int nMethodIDs;
			int nMethodIDPos;

			fseek(fRhe, nLocalVariableTableOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);		// No need to convert to classID as we are directly adding to the MAP
			nMethodMapOffset = Read4(fRhe);

			fseek(fRhe, nMethodMapOffset, SEEK_SET);
			nMethodIDs = Read4(fRhe);

			for(nMethodIDPos = 0; nMethodIDPos < nMethodIDs; ++nMethodIDPos)
			{
				ReHeatMethodID nMethodID;
				int nLocalTableOffset;
				int nLocalVariables;
				int nDescriptorOffset;
				char* localTable;
				tClassIdToMethodMapLocalVariable::iterator itClass;
				tMethodIdToLocalVariableTable* pMethodIdToLocalVariableTable;

				fseek(fRhe, nMethodMapOffset + 4 + (nMethodIDPos * 12), SEEK_SET);
				nMethodID.name_hash = Read4(fRhe);
				nMethodID.sig_hash = Read4(fRhe);
				nLocalTableOffset = Read4(fRhe);

				fseek(fRhe, nLocalTableOffset, SEEK_SET);
				nLocalVariables = Read2(fRhe);

				/* find last descriptor offset */
				fseek(fRhe, nLocalTableOffset + 2 + (10*(nLocalVariables-1)) + 6, SEEK_SET);
				
				nDescriptorOffset = Read2(fRhe);
				fseek(fRhe, nLocalTableOffset + nDescriptorOffset, SEEK_SET);

				while(fgetc(fRhe) != 0)
				{
					++nDescriptorOffset;
				}
				++nDescriptorOffset;
				
				localTable = new char[4+nDescriptorOffset];
				fseek(fRhe, nLocalTableOffset, SEEK_SET);

				localTable[0] = (nDescriptorOffset >> 24) & 0xFF;
				localTable[1] = (nDescriptorOffset >> 16) & 0xFF;
				localTable[2] = (nDescriptorOffset >> 8) & 0xFF;
				localTable[3] = nDescriptorOffset & 0xFF;
				fread(&localTable[4], nDescriptorOffset, 1, fRhe);

				if(pClassIdToMethodMapLocalVariable == NULL)
				{
					pClassIdToMethodMapLocalVariable = new tClassIdToMethodMapLocalVariable;
				}

				itClass = pClassIdToMethodMapLocalVariable->find(nClassHash);
				if(itClass == pClassIdToMethodMapLocalVariable->end())
				{
					pMethodIdToLocalVariableTable = new tMethodIdToLocalVariableTable;
					pClassIdToMethodMapLocalVariable->insert(tClassIdToMethodMapLocalVariable::value_type(nClassHash, pMethodIdToLocalVariableTable));	
				}
				else
				{
					pMethodIdToLocalVariableTable = itClass->second;
				}

				pMethodIdToLocalVariableTable->insert(tMethodIdToLocalVariableTable::value_type(nMethodID, localTable));
			}
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nSourceFileNameOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nSourceFileOffset;
			char sourceFile[256];
			int nCharPos;

			fseek(fRhe, nSourceFileNameOffset + 4 + (nClassIDPos * 8), SEEK_SET);

			nClassHash = Read4(fRhe);
			nSourceFileOffset = Read4(fRhe);

			fseek(fRhe, nSourceFileOffset, SEEK_SET);

			nCharPos = 0;
			do
			{
				sourceFile[nCharPos] = fgetc(fRhe);
			} while (sourceFile[nCharPos++] != 0);

			AddSourceFileNameToReHeat(nClassHash, sourceFile);
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nClassNameOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nNameOffset;
			char className[256];
			int nCharPos;

			fseek(fRhe, nClassNameOffset + 4 + (nClassIDPos * 8), SEEK_SET);

			nClassHash = Read4(fRhe);
			nNameOffset = Read4(fRhe);

			fseek(fRhe, nNameOffset, SEEK_SET);

			nCharPos = 0;
			do
			{
				className[nCharPos] = fgetc(fRhe);
			} while (className[nCharPos++] != 0);

			AddClassNameToReHeat(nClassHash, className);
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nFieldNameOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nFieldMapOffset;
			int nFieldIDs;
			int nFieldIDPos;

			fseek(fRhe, nFieldNameOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);
			nFieldMapOffset = Read4(fRhe);

			fseek(fRhe, nFieldMapOffset, SEEK_SET);
			nFieldIDs = Read4(fRhe);

			for(nFieldIDPos = 0; nFieldIDPos < nFieldIDs; ++nFieldIDPos)
			{
				int nFieldID;
				int nNameOffset;
				char strName[1024];
				char strSig[1024];
				int nCharPos;

				fseek(fRhe, nFieldMapOffset + 4 + (nFieldIDPos * 8), SEEK_SET);
				nFieldID = Read4(fRhe);
				nNameOffset = Read4(fRhe);

				fseek(fRhe, nNameOffset, SEEK_SET);

				nCharPos = 0;
				do
				{
					strName[nCharPos] = fgetc(fRhe);
				} while (strName[nCharPos++] != 0);

				nCharPos = 0;
				do
				{
					strSig[nCharPos] = fgetc(fRhe);
				} while (strSig[nCharPos++] != 0);


				AddFieldNameToReHeat(nClassHash, nFieldID, strName, strSig);
			}
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nMethodNameOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nMethodMapOffset;
			int nMethodIDs;
			int nMethodIDPos;
			int nCharPos;

			fseek(fRhe, nMethodNameOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);
			nMethodMapOffset = Read4(fRhe);

			fseek(fRhe, nMethodMapOffset, SEEK_SET);
			nMethodIDs = Read4(fRhe);

			for(nMethodIDPos = 0; nMethodIDPos < nMethodIDs; ++nMethodIDPos)
			{
				ReHeatMethodID nMethodID;
				int nNameOffset;
				char strName[1024];
				char strSig[1024];

				fseek(fRhe, nMethodMapOffset + 4 + (nMethodIDPos * 12), SEEK_SET);
				nMethodID.name_hash = Read4(fRhe);
				nMethodID.sig_hash = Read4(fRhe);
				nNameOffset = Read4(fRhe);

				fseek(fRhe, nNameOffset, SEEK_SET);

				nCharPos = 0;
				do
				{
					strName[nCharPos] = fgetc(fRhe);
				} while (strName[nCharPos++] != 0);

				nCharPos = 0;
				do
				{
					strSig[nCharPos] = fgetc(fRhe);
				} while (strSig[nCharPos++] != 0);


				AddMethodNameToReHeat(nClassHash, nMethodID.name_hash, nMethodID.sig_hash, strName, strSig);
			}
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nClassAccessFlagsOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nAccessFlags;

			fseek(fRhe, nClassAccessFlagsOffset + 4 + (nClassIDPos * 8), SEEK_SET);

			nClassHash = Read4(fRhe);
			nAccessFlags = Read4(fRhe);

			AddClassAccessFlagsToReHeat(nClassHash, nAccessFlags);
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nFieldAccessFlagsOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nFieldMapOffset;
			int nFieldIDs;
			int nFieldIDPos;

			fseek(fRhe, nFieldAccessFlagsOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);
			nFieldMapOffset = Read4(fRhe);

			fseek(fRhe, nFieldMapOffset, SEEK_SET);
			nFieldIDs = Read4(fRhe);

			for(nFieldIDPos = 0; nFieldIDPos < nFieldIDs; ++nFieldIDPos)
			{
				int nFieldID;
				int nAccessFlags;

				fseek(fRhe, nFieldMapOffset + 4 + (nFieldIDPos * 8), SEEK_SET);
				nFieldID = Read4(fRhe);
				nAccessFlags = Read4(fRhe);

				AddFieldAccessFlagsToReHeat(nClassHash, nFieldID, nAccessFlags);
			}
		}
	}

	{
		int nClassIDs;
		int nClassIDPos;

		fseek(fRhe, nMethodAccessFlagsOffset, SEEK_SET);
		nClassIDs = Read4(fRhe);

		for(nClassIDPos = 0; nClassIDPos < nClassIDs; ++nClassIDPos)
		{
			unsigned int nClassHash;
			int nMethodMapOffset;
			int nMethodIDs;
			int nMethodIDPos;

			fseek(fRhe, nMethodAccessFlagsOffset + 4 + (nClassIDPos * 8), SEEK_SET);
			nClassHash = Read4(fRhe);
			nMethodMapOffset = Read4(fRhe);

			fseek(fRhe, nMethodMapOffset, SEEK_SET);
			nMethodIDs = Read4(fRhe);

			for(nMethodIDPos = 0; nMethodIDPos < nMethodIDs; ++nMethodIDPos)
			{
				ReHeatMethodID nMethodID;
				int nAccessFlags;

				fseek(fRhe, nMethodMapOffset + 4 + (nMethodIDPos * 12), SEEK_SET);
				nMethodID.name_hash = Read4(fRhe);
				nMethodID.sig_hash = Read4(fRhe);
				nAccessFlags = Read4(fRhe);

				AddMethodAccessFlagsToReHeat(nClassHash, nMethodID.name_hash, nMethodID.sig_hash, nAccessFlags);
			}
		}
	}

}

void WriteReHeatFile(FILE* fp)
{
	int nOffset = 0;
	int nLineNumberTableOffset = 36;
	int nLocalVariableTableOffset = 36;
	int nSourceFileNameOffset = 36;
	int nClassNameOffset = 36;
	int nFieldNameOffset = 36;
	int nMethodNameOffset = 36;
	int nClassAccessFlagsOffset = 36;
	int nFieldAccessFlagsOffset = 36;
	int nMethodAccessFlagsOffset = 36;

	if(pClassIdToMethodMapLineNumber != NULL)
	{
		tClassIdToMethodMapLineNumber::iterator itClass;
		tMethodIdToLineNumberTable::iterator itMethod;
		tMethodIdToLineNumberTable* pMethodIdToLineNumberTable;
		int nLineNumberTableLen;
		char* pLineNumberTable;
		u32 name_hash,sig_hash;

		Write4(nLineNumberTableOffset, fp);
		fseek(fp, nLineNumberTableOffset, SEEK_SET);

		nOffset = nLineNumberTableOffset;
		
		Write4(pClassIdToMethodMapLineNumber->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToMethodMapLineNumber->size();
		itClass = pClassIdToMethodMapLineNumber->begin();
		while(itClass != pClassIdToMethodMapLineNumber->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);
			nOffset += 4 + (12 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToMethodMapLineNumber->begin();
		while(itClass != pClassIdToMethodMapLineNumber->end())
		{
			pMethodIdToLineNumberTable = itClass->second;

			Write4(pMethodIdToLineNumberTable->size(), fp);
			itMethod = pMethodIdToLineNumberTable->begin();
			while(itMethod != pMethodIdToLineNumberTable->end())
			{
				pLineNumberTable = itMethod->second;
				nLineNumberTableLen  = ((unsigned int)pLineNumberTable[0] & 0xFF) << 8;
				nLineNumberTableLen |= ((unsigned int)pLineNumberTable[1] & 0xFF);

				name_hash = (itMethod->first).name_hash;
				sig_hash = (itMethod->first).sig_hash;
				Write4(name_hash, fp);				
				Write4(sig_hash, fp);
				Write4(nOffset, fp);
				nOffset += 2 + 4*nLineNumberTableLen;
				++itMethod;
			}
			++itClass;
		}
		itClass = pClassIdToMethodMapLineNumber->begin();
		while(itClass != pClassIdToMethodMapLineNumber->end())
		{
			pMethodIdToLineNumberTable = itClass->second;

			itMethod = pMethodIdToLineNumberTable->begin();
			while(itMethod != pMethodIdToLineNumberTable->end())
			{
				pLineNumberTable = itMethod->second;
				nLineNumberTableLen  = ((unsigned int)pLineNumberTable[0] & 0xFF) << 8;
				nLineNumberTableLen |= ((unsigned int)pLineNumberTable[1] & 0xFF);

				fwrite(pLineNumberTable, 2 + (4 * nLineNumberTableLen), 1, fp);

				++itMethod;
			}
			++itClass;
		}
		nLocalVariableTableOffset = nOffset;
		nSourceFileNameOffset = nOffset;
		nClassNameOffset = nOffset;
		nFieldNameOffset = nOffset;
		nMethodNameOffset = nOffset;
		nClassAccessFlagsOffset = nOffset;
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //LineNumberTableOffset;
	}

	fseek(fp, 4, SEEK_SET);

	if(pClassIdToMethodMapLocalVariable != NULL)
	{
		tClassIdToMethodMapLocalVariable::iterator itClass;
		tMethodIdToLocalVariableTable::iterator itMethod;
		tMethodIdToLocalVariableTable* pMethodIdToLocalVariableTable;
		int nLocalVariableTableLen;
		char* pLocalVariableTable;
		u32 name_hash,sig_hash;

		Write4(nLocalVariableTableOffset, fp);
		nOffset = nLocalVariableTableOffset;
		
		fseek(fp, nLocalVariableTableOffset, SEEK_SET);
		
		Write4(pClassIdToMethodMapLocalVariable->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToMethodMapLocalVariable->size();
		itClass = pClassIdToMethodMapLocalVariable->begin();
		while(itClass != pClassIdToMethodMapLocalVariable->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += 4 + (12 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToMethodMapLocalVariable->begin();
		while(itClass != pClassIdToMethodMapLocalVariable->end())
		{
			pMethodIdToLocalVariableTable = itClass->second;

			Write4(pMethodIdToLocalVariableTable->size(), fp);
			itMethod = pMethodIdToLocalVariableTable->begin();
			while(itMethod != pMethodIdToLocalVariableTable->end())
			{
				pLocalVariableTable = itMethod->second;
				nLocalVariableTableLen  = ((unsigned int)pLocalVariableTable[0] & 0xFF) << 24;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[1] & 0xFF) << 16;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[2] & 0xFF) << 8;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[3] & 0xFF);

				name_hash = (itMethod->first).name_hash;
				sig_hash = (itMethod->first).sig_hash;
				Write4(name_hash, fp);				
				Write4(sig_hash, fp);
				Write4(nOffset, fp);
				nOffset += nLocalVariableTableLen;

				++itMethod;
			}
			++itClass;
		}
		itClass = pClassIdToMethodMapLocalVariable->begin();
		while(itClass != pClassIdToMethodMapLocalVariable->end())
		{
			pMethodIdToLocalVariableTable = itClass->second;

			itMethod = pMethodIdToLocalVariableTable->begin();
			while(itMethod != pMethodIdToLocalVariableTable->end())
			{
				pLocalVariableTable = itMethod->second;
				nLocalVariableTableLen  = ((unsigned int)pLocalVariableTable[0] & 0xFF) << 24;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[1] & 0xFF) << 16;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[2] & 0xFF) << 8;
				nLocalVariableTableLen |= ((unsigned int)pLocalVariableTable[3] & 0xFF);

				fwrite(&pLocalVariableTable[4], nLocalVariableTableLen, 1, fp);

				++itMethod;
			}
			++itClass;
		}
		nSourceFileNameOffset = ftell(fp);
		nClassNameOffset = ftell(fp);
		nFieldNameOffset = ftell(fp);
		nMethodNameOffset = ftell(fp);
		nClassAccessFlagsOffset = ftell(fp);
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //LocalVariableTableOffset;
	}

	fseek(fp, 8, SEEK_SET);

	if(pClassIdToSourceFileName != NULL)
	{
		tClassIdToSourceFileName::iterator itClass;

		Write4(nSourceFileNameOffset, fp);
		fseek(fp, nSourceFileNameOffset, SEEK_SET);

		nOffset = nSourceFileNameOffset;
		
		Write4(pClassIdToSourceFileName->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToSourceFileName->size();
		itClass = pClassIdToSourceFileName->begin();
		while(itClass != pClassIdToSourceFileName->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += (1 + strlen(itClass->second));
			++itClass;
		}

		itClass = pClassIdToSourceFileName->begin();
		while(itClass != pClassIdToSourceFileName->end())
		{
			fwrite(itClass->second, (1 + strlen(itClass->second)), 1, fp);
			++itClass;
		}

		nClassNameOffset = ftell(fp);
		nFieldNameOffset = ftell(fp);
		nMethodNameOffset = ftell(fp);
		nClassAccessFlagsOffset = ftell(fp);
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //nSourceFileNameOffset;
	}

	fseek(fp, 12, SEEK_SET);
	if(pClassIdToClassName != NULL)
	{
		tClassIdToClassName::iterator itClass;

		Write4(nClassNameOffset, fp);
		fseek(fp, nClassNameOffset, SEEK_SET);

		nOffset = nClassNameOffset;
		
		Write4(pClassIdToClassName->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToClassName->size();
		itClass = pClassIdToClassName->begin();
		while(itClass != pClassIdToClassName->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += (1 + strlen(itClass->second));
			++itClass;
		}

		itClass = pClassIdToClassName->begin();
		while(itClass != pClassIdToClassName->end())
		{
			fwrite(itClass->second, (1 + strlen(itClass->second)), 1, fp);
			++itClass;
		}

		nFieldNameOffset = ftell(fp);
		nMethodNameOffset = ftell(fp);
		nClassAccessFlagsOffset = ftell(fp);
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //nClassNameOffset;
	}

	fseek(fp, 16, SEEK_SET);

	if(pClassIdToFieldMapName != NULL)
	{
		tClassIdToFieldMapName::iterator itClass;
		tFieldIdToName::iterator itField;
		tFieldIdToName* pFieldIdToName;
		int nNameLen;
		char* pName;

		Write4(nFieldNameOffset, fp);
		fseek(fp, nFieldNameOffset, SEEK_SET);

		nOffset = nFieldNameOffset;
		
		Write4(pClassIdToFieldMapName->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToFieldMapName->size();
		itClass = pClassIdToFieldMapName->begin();
		while(itClass != pClassIdToFieldMapName->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += 4 + (8 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToFieldMapName->begin();
		while(itClass != pClassIdToFieldMapName->end())
		{
			pFieldIdToName = itClass->second;

			Write4(pFieldIdToName->size(), fp);
			itField = pFieldIdToName->begin();
			while(itField != pFieldIdToName->end())
			{
				pName = itField->second;
				nNameLen = 1 + strlen(pName);
				nNameLen += 1 + strlen(&pName[nNameLen]);

				Write4(itField->first, fp);
				Write4(nOffset, fp);
				nOffset += nNameLen;
				++itField;
			}
			++itClass;
		}
		itClass = pClassIdToFieldMapName->begin();
		while(itClass != pClassIdToFieldMapName->end())
		{
			pFieldIdToName = itClass->second;

			itField = pFieldIdToName->begin();
			while(itField != pFieldIdToName->end())
			{
				pName = itField->second;
				nNameLen = 1 + strlen(pName);
				nNameLen += 1 + strlen(&pName[nNameLen]);

				fwrite(pName, nNameLen, 1, fp);

				++itField;
			}
			++itClass;
		}
		nMethodNameOffset = nOffset;
		nClassAccessFlagsOffset = nOffset;
		nFieldAccessFlagsOffset = nOffset;
	}
	else
	{
		Write4(-1, fp); //nFieldNameOffset;
	}

	fseek(fp, 20, SEEK_SET);

	if(pClassIdToMethodMapName != NULL)
	{
		tClassIdToMethodMapName::iterator itClass;
		tMethodIdToName::iterator itMethod;
		tMethodIdToName* pMethodIdToName;
		int nNameLen;
		char* pName;
		u32 name_hash,sig_hash;

		Write4(nMethodNameOffset, fp);
		fseek(fp, nMethodNameOffset, SEEK_SET);

		nOffset = nMethodNameOffset;
		
		Write4(pClassIdToMethodMapName->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToMethodMapName->size();
		itClass = pClassIdToMethodMapName->begin();
		while(itClass != pClassIdToMethodMapName->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += 4 + (12 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToMethodMapName->begin();
		while(itClass != pClassIdToMethodMapName->end())
		{
			pMethodIdToName = itClass->second;

			Write4(pMethodIdToName->size(), fp);
			itMethod = pMethodIdToName->begin();
			while(itMethod != pMethodIdToName->end())
			{
				pName = itMethod->second;
				nNameLen = 1 + strlen(pName);
				nNameLen += 1 + strlen(&pName[nNameLen]);

				name_hash = (itMethod->first).name_hash;
				sig_hash = (itMethod->first).sig_hash;
				Write4(name_hash, fp);				
				Write4(sig_hash, fp);
				Write4(nOffset, fp);
				nOffset += nNameLen;
				++itMethod;
			}
			++itClass;
		}

		itClass = pClassIdToMethodMapName->begin();
		while(itClass != pClassIdToMethodMapName->end())
		{
			pMethodIdToName = itClass->second;

			itMethod = pMethodIdToName->begin();
			while(itMethod != pMethodIdToName->end())
			{
				pName = itMethod->second;
				nNameLen = 1 + strlen(pName);
				nNameLen += 1 + strlen(&pName[nNameLen]);

				fwrite(pName, nNameLen, 1, fp);

				++itMethod;
			}
			++itClass;
		}
		nClassAccessFlagsOffset = ftell(fp);
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //nMethodNameOffset;
	}

	fseek(fp, 24, SEEK_SET);

	if(pClassIdToAccessFlags != NULL)
	{
		tClassIdToAccessFlags::iterator itClass;

		Write4(nClassAccessFlagsOffset, fp);
		fseek(fp, nClassAccessFlagsOffset, SEEK_SET);

		Write4(pClassIdToAccessFlags->size(), fp);

		itClass = pClassIdToAccessFlags ->begin();
		while(itClass != pClassIdToAccessFlags ->end())
		{
			Write4(itClass->first, fp);
			Write4(itClass->second, fp);

			++itClass;
		}
		nFieldAccessFlagsOffset = ftell(fp);
	}
	else
	{
		Write4(-1, fp); //nClassAccessFlagsOffset;
	}

	fseek(fp, 28, SEEK_SET);

	if(pClassIdToFieldMapAccessFlags != NULL)
	{
		tClassIdToFieldMapAccessFlags::iterator itClass;
		tFieldIdToAccessFlags::iterator itField;

		Write4(nFieldAccessFlagsOffset, fp);
		fseek(fp, nFieldAccessFlagsOffset, SEEK_SET);

		nOffset = nFieldAccessFlagsOffset;
		
		Write4(pClassIdToFieldMapAccessFlags->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToFieldMapAccessFlags->size();
		itClass = pClassIdToFieldMapAccessFlags->begin();
		while(itClass != pClassIdToFieldMapAccessFlags->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += 4 + (8 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToFieldMapAccessFlags->begin();
		while(itClass != pClassIdToFieldMapAccessFlags->end())
		{
			tFieldIdToAccessFlags* pFieldIdToAccessFlags;

			pFieldIdToAccessFlags = itClass->second;

			Write4(pFieldIdToAccessFlags->size(), fp);
			itField = pFieldIdToAccessFlags->begin();
			while(itField != pFieldIdToAccessFlags->end())
			{
				Write4(itField->first, fp);
				Write4(itField->second, fp);
				++itField;
			}
			++itClass;
		}
		nMethodAccessFlagsOffset = nOffset;
	}
	else
	{
		Write4(-1, fp); //nFieldAccessFlagsOffset;
	}

	fseek(fp, 32, SEEK_SET);

	if(pClassIdToMethodMapAccessFlags != NULL)
	{
		tClassIdToMethodMapAccessFlags::iterator itClass;
		tMethodIdToAccessFlags::iterator itMethod;
		u32 name_hash,sig_hash;

		Write4(nMethodAccessFlagsOffset, fp);
		fseek(fp, nMethodAccessFlagsOffset, SEEK_SET);

		nOffset = nMethodAccessFlagsOffset;
		
		Write4(pClassIdToMethodMapAccessFlags->size(), fp);
		nOffset += 4;

		nOffset += 8*pClassIdToMethodMapAccessFlags->size();
		itClass = pClassIdToMethodMapAccessFlags->begin();
		while(itClass != pClassIdToMethodMapAccessFlags->end())
		{
			Write4(itClass->first, fp);
			Write4(nOffset, fp);

			nOffset += 4 + (12 * itClass->second->size());
			++itClass;
		}

		itClass = pClassIdToMethodMapAccessFlags->begin();
		while(itClass != pClassIdToMethodMapAccessFlags->end())
		{
			tMethodIdToAccessFlags* pMethodIdToAccessFlags;
			pMethodIdToAccessFlags = itClass->second;

			Write4(pMethodIdToAccessFlags->size(), fp);
			itMethod = pMethodIdToAccessFlags->begin();
			while(itMethod != pMethodIdToAccessFlags->end())
			{
				name_hash = (itMethod->first).name_hash;
				sig_hash = (itMethod->first).sig_hash;
				Write4(name_hash, fp);				
				Write4(sig_hash, fp);
				Write4(itMethod->second, fp);
				++itMethod;
			}
			++itClass;
		}
	}
	else
	{
		Write4(-1, fp); //nMethodAccessFlagsOffset;
	}

}

void AddSourceFileNameToReHeat(u32 nClsHash, char* strSourceFileName)
{
	char* source = new char[1 + strlen(strSourceFileName)];
	strcpy(source, strSourceFileName);

	if(pClassIdToSourceFileName == NULL)
	{
		pClassIdToSourceFileName = new tClassIdToSourceFileName;
	}
	pClassIdToSourceFileName->insert(tClassIdToSourceFileName::value_type(nClsHash, source));
}

void AddLineNumbersTableToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, char* table)
{
	tClassIdToMethodMapLineNumber::iterator itClass;
	tMethodIdToLineNumberTable* pMethodIdToLineNumberTable;
	ReHeatMethodID nMethodID;

	nMethodID.name_hash = nMethodNameHash;
	nMethodID.sig_hash = nMethodSigHash;
	int nMyTableLen = ((((unsigned int)table[0]) & 0xFF) << 8) | ((unsigned int)table[1]) & 0xFF;
	char* myTable = new char[2 + (nMyTableLen * 4)];

	memcpy(myTable, table, 2 + (nMyTableLen * 4));

	if(pClassIdToMethodMapLineNumber == NULL)
	{
		pClassIdToMethodMapLineNumber = new tClassIdToMethodMapLineNumber;
	}

	itClass = pClassIdToMethodMapLineNumber->find(nClsHash);
	if(itClass == pClassIdToMethodMapLineNumber->end())
	{
		pMethodIdToLineNumberTable = new tMethodIdToLineNumberTable;
		pClassIdToMethodMapLineNumber->insert(tClassIdToMethodMapLineNumber::value_type(nClsHash, pMethodIdToLineNumberTable));	
	}
	else
	{
		pMethodIdToLineNumberTable = itClass->second;
	}

	pMethodIdToLineNumberTable->insert(tMethodIdToLineNumberTable::value_type(nMethodID, myTable));
}

void AddLocalVariableTableToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash,char* table, PreconClass **ppc)
{
	tClassIdToMethodMapLocalVariable::iterator itClass;
	tMethodIdToLocalVariableTable* pMethodIdToLocalVariableTable;
	int variable;
	int name_index;
	int sig_index;
	char* name;
	char* sig;
	int nOffset = 0;
	PreconClass *pc = *ppc;
	CPEntry *cp = pc->lc->cp;
	int nMyTableLen = ((((unsigned int)table[0]) & 0xFF) << 8) | ((unsigned int)table[1]) & 0xFF;
	char* myTable;
	ReHeatMethodID nMethodID;
	
	nMethodID.name_hash = nMethodNameHash;
	nMethodID.sig_hash = nMethodSigHash;
	nOffset = 2 + (nMyTableLen * 10);
	for(variable = 0; variable < nMyTableLen ; ++variable)
	{
		name_index  = ((unsigned int)table[6 + variable*10] & 0xFF) << 8;
		name_index |= ((unsigned int)table[7 + variable*10] & 0xFF);
		sig_index  = ((unsigned int)table[8 + variable*10] & 0xFF) << 8;
		sig_index |= ((unsigned int)table[9 + variable*10] & 0xFF);

		name = (char*)cp[name_index].str;
		sig = (char*)cp[sig_index].str;

		nOffset += strlen(name) + 1;
		nOffset += strlen(sig) + 1;
	}

	myTable = new char[4+nOffset];		// Harsha : Changed (2 + nOffset) to (4 + nOffset) since it was causing buffer overflow

	myTable[0] = (nOffset >> 24) & 0xFF;
	myTable[1] = (nOffset >> 16) & 0xFF;
	myTable[2] = (nOffset >> 8) & 0xFF;
	myTable[3] = nOffset & 0xFF;

	nOffset = 2 + (nMyTableLen * 10);
	memcpy(&myTable[4], table, 2 + (nMyTableLen * 10));
	for(variable = 0; variable < nMyTableLen ; ++variable)
	{
		name_index  = ((unsigned int)table[6 + variable*10] & 0xFF) << 8;
		name_index |= ((unsigned int)table[7 + variable*10] & 0xFF);
		sig_index  = ((unsigned int)table[8 + variable*10] & 0xFF) << 8;
		sig_index |= ((unsigned int)table[9 + variable*10] & 0xFF);

		name = (char*)cp[name_index].str;
		sig = (char*)cp[sig_index].str;

		myTable[10 + variable*10] = (nOffset >> 8) & 0xFF;
		myTable[11 + variable*10] = nOffset & 0xFF;
		strcpy(&myTable[nOffset+4], name);
		nOffset += strlen(name) + 1;

		myTable[12 + variable*10] = (nOffset >> 8) & 0xFF;
		myTable[13 + variable*10] = nOffset & 0xFF;
		strcpy(&myTable[nOffset+4], sig);
		nOffset += strlen(sig) + 1;
	}

	if(pClassIdToMethodMapLocalVariable == NULL)
	{
		pClassIdToMethodMapLocalVariable = new tClassIdToMethodMapLocalVariable;
	}

	itClass = pClassIdToMethodMapLocalVariable->find(nClsHash);
	if(itClass == pClassIdToMethodMapLocalVariable->end())
	{
		pMethodIdToLocalVariableTable = new tMethodIdToLocalVariableTable;
		pClassIdToMethodMapLocalVariable->insert(tClassIdToMethodMapLocalVariable::value_type(nClsHash, pMethodIdToLocalVariableTable));	
	}
	else
	{
		pMethodIdToLocalVariableTable = itClass->second;
	}
	pMethodIdToLocalVariableTable->insert(tMethodIdToLocalVariableTable::value_type(nMethodID, myTable));
}

void AddClassNameToReHeat(u32 nClsHash, char* strClassName)
{
	char* name = new char[1 + strlen(strClassName)];
	strcpy(name, strClassName);



	if(pClassIdToClassName == NULL)
	{
		pClassIdToClassName = new tClassIdToClassName;
	}
	pClassIdToClassName->insert(tClassIdToClassName::value_type(nClsHash, name));
}

void AddFieldNameToReHeat(u32 nClsHash, unsigned int nFieldID, char* strFieldName, char* strFieldSig)
{
	tClassIdToFieldMapName::iterator itClass;
	tFieldIdToName* pFieldIdToName;
	char* strName;

	strName = new char[strlen(strFieldName)+1+strlen(strFieldSig)+1];
	strcpy(strName, strFieldName);
	strcpy(&strName[strlen(strFieldName)+1], strFieldSig);

	if(pClassIdToFieldMapName == NULL)
	{
		pClassIdToFieldMapName = new tClassIdToFieldMapName;
	}

	itClass = pClassIdToFieldMapName->find(nClsHash);
	if(itClass == pClassIdToFieldMapName->end())
	{
		pFieldIdToName = new tFieldIdToName;
		pClassIdToFieldMapName->insert(tClassIdToFieldMapName::value_type(nClsHash, pFieldIdToName));	
	}
	else
	{
		pFieldIdToName = itClass->second;
	}

	pFieldIdToName->insert(tFieldIdToName::value_type(nFieldID, strName));
}

void AddMethodNameToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, char* strMethodName, char* strMethodSig)
{
	tClassIdToMethodMapName::iterator itClass;
	tMethodIdToName* pMethodIdToName;
	char* strName;
	ReHeatMethodID nMethodID;
	nMethodID.name_hash = nMethodNameHash;
	nMethodID.sig_hash = nMethodSigHash;
	strName = new char[strlen(strMethodName)+1+strlen(strMethodSig)+1];
	strcpy(strName, strMethodName);
	strcpy(&strName[strlen(strMethodName)+1], strMethodSig);

	if(pClassIdToMethodMapName == NULL)
	{
		pClassIdToMethodMapName = new tClassIdToMethodMapName;
	}

	itClass = pClassIdToMethodMapName->find(nClsHash);
	if(itClass == pClassIdToMethodMapName->end())
	{
		pMethodIdToName = new tMethodIdToName;
		pClassIdToMethodMapName->insert(tClassIdToMethodMapName::value_type(nClsHash, pMethodIdToName));	
	}
	else
	{
		pMethodIdToName = itClass->second;
	}

	pMethodIdToName->insert(tMethodIdToName::value_type(nMethodID, strName));
}

void AddClassAccessFlagsToReHeat(u32 nClsHash, unsigned short nAccessFlags)
{
	if(pClassIdToAccessFlags == NULL)
	{
		pClassIdToAccessFlags = new tClassIdToAccessFlags;
	}
	pClassIdToAccessFlags->insert(tClassIdToAccessFlags::value_type(nClsHash, nAccessFlags));
}

void AddFieldAccessFlagsToReHeat(u32 nClsHash, unsigned int nFieldID, unsigned short nAccessFlags)
{
	tClassIdToFieldMapAccessFlags::iterator itClass;
	tFieldIdToAccessFlags* pFieldIdToAccessFlags;

	if(pClassIdToFieldMapAccessFlags == NULL)
	{
		pClassIdToFieldMapAccessFlags = new tClassIdToFieldMapAccessFlags;
	}

	itClass = pClassIdToFieldMapAccessFlags->find(nClsHash);
	if(itClass == pClassIdToFieldMapAccessFlags->end())
	{
		pFieldIdToAccessFlags = new tFieldIdToAccessFlags;
		pClassIdToFieldMapAccessFlags->insert(tClassIdToFieldMapAccessFlags::value_type(nClsHash, pFieldIdToAccessFlags));	
	}
	else
	{
		pFieldIdToAccessFlags = itClass->second;
	}

	pFieldIdToAccessFlags->insert(tFieldIdToAccessFlags::value_type(nFieldID, nAccessFlags));
}

void AddMethodAccessFlagsToReHeat(u32 nClsHash, u32 nMethodNameHash, u32 nMethodSigHash, unsigned short nAccessFlags)
{
	tClassIdToMethodMapAccessFlags::iterator itClass;
	tMethodIdToAccessFlags* pMethodIdToAccessFlags;
	ReHeatMethodID nMethodID;

	nMethodID.name_hash = nMethodNameHash;
	nMethodID.sig_hash = nMethodSigHash;
	if(pClassIdToMethodMapAccessFlags == NULL)
	{
		pClassIdToMethodMapAccessFlags = new tClassIdToMethodMapAccessFlags;
	}

	itClass = pClassIdToMethodMapAccessFlags->find(nClsHash);
	if(itClass == pClassIdToMethodMapAccessFlags->end())
	{
		pMethodIdToAccessFlags = new tMethodIdToAccessFlags;
		pClassIdToMethodMapAccessFlags->insert(tClassIdToMethodMapAccessFlags::value_type(nClsHash, pMethodIdToAccessFlags));	
	}
	else
	{
		pMethodIdToAccessFlags = itClass->second;
	}

	pMethodIdToAccessFlags->insert(tMethodIdToAccessFlags::value_type(nMethodID, nAccessFlags));
}

