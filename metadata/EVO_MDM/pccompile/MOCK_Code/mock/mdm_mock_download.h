
void mdxcim_BuildIndexFile();

void Mdxcim_RetrieveImage();

void MDMXCIM_MemInit(void);

void mdmxcim_insert_indexfile();

void Mdxcim_StartDownload();

int select_callback(void *p_data, int num_fields, char **p_fields, char **p_col_names);

int select1_callback(void *p_data, int num_fields, char **p_fields, char **p_col_names);

int select_callback_download(void *p_data, int num_fields, char **p_fields, char **p_col_names);

void select_stmt(const char* stmt);

void select1_stmt(const char* stmt);

void select_stmt_download(const char* stmt);

void sql_stmt(const char* stmt);

void insert_db(void);

void create_db_thumbnail(void);

int select_Retrieve(void);

void select_db_download();

void open_db(char*);

void close_db(void);

void test_function(void);

void MDM_PostMsg();

void RemoveFromList(OBJ_TAG object_tag);

char* ReadFile(char *name, ULONG * size);

int write_data(void *ptr, int size, int nmemb, void *stream);

PL_OFS_OBJECT_ACQUIRED* Add_to_List(OBJ_TAG object_tag, char* buf, ULONG size);

void MDM_MOCK_OFS_updateEthernetStatus(
                             MODEM_CONNECTION   modem_state);

