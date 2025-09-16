#ifndef _PROPS_PARSER_
#define _PROPS_PARSER_

class PropsParser
{

public:
	PropsParser();
	void Get37PropName(char* file_name, char* enum_name, char* prefix, char* enum_last, int index, char* name);
	bool isIfdef(char* name1, char* name2, char* name3, char* ifdefName);
	void Get37FuncName(char* full_path, char* file_name, char* prefix1, char* prefix2, char* last_char, int index, char* funcName);
	bool writeFile(char* full_path, char* file_name, char* prefix1, char* prefix2, char* last_char);
	bool writeProps(char* full_path, char* file_name, char* prefix1, char* prefix2, char * lastProp, char* last_char);
	bool writeDefineProps(char* file_name, char* prefix1);
	bool writePropsFile(char* full_path, char* file_name, char * enum_name, char* prefix, char* last_char, char * last_prop);
};

#endif /* _PROPS_PARSER_ */
