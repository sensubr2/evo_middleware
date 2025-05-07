
#ifdef    XTVSER_FEATURE_GROUP_PROP_IN_HDD

PUBFUNC XSTATUS PCDB_Group_table_create(_in_ XULONG* dbHandle);

PUBFUNC XCHAR* PCDB_Group_GetGroupName(_in_ XULONG* dbHandle,
                                       _in_ XULONG group_Id, 
                                      _out_ XCHAR* group_string);
PUBFUNC XSTATUS PCDB_Group_GetGroupId(_in_ XULONG* dbHandle,
                                      _in_ XCHAR* group_string, 
                                      _out_ XULONG* group_Id);
PUBFUNC XSTATUS PCDB_Group_InsertGroupId(_in_ XULONG* dbHandle,
                                         _in_ XCHAR* group_string,
										 _in_ PCDB_GROUP_TYPE groupType,
                                         _out_ XULONG* group_Id);


extern XCHAR* dropGrpTbl;

#endif /* XTVSER_FEATURE_GROUP_PROP_IN_HDD*/