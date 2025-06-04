typedef struct InclEntry {
	int type;
	i16 class_id;
	i16 id_name;
	i16 id_sig;
	struct InclEntry *next;
} InclEntry;

typedef struct IDStack {
	i16 class_id;
	u16 id_index;
} IDStack;

typedef struct fdcon_globals {
	FDGlobals fdg; /* globals used by the loader */
	char *cp_str;
	char **classpath;
	unzFile *zip_cp_files;
	int num_input_files;
	char **input_files;
	unzFile *input_zip_files;
	int num_classpath;
	int verbose_level;
	long int base_address;
	int do_disassemble;
	int dump_names;
	int do_dump;
	int enable_names;
	int prune_kind;
	int byte_order;
	int must_byteswap;
	int skip_finals;
	long int name_size;
	char *main_class;
	char *fd_name;
	char *incl_file;
	char *base_fd_file;
	char *header_name;
	int num_clist;
	u16 **kids_ptrs;
	char **user_incl_list;
	InclEntry *incl_head;
	InclEntry *incl_tail;

	/* New trees temporarily used for pruning */
	NameBuffer buf;
	NameTree *cls_tree;
	NameTree *fld_meth_tree;
	NameTree *meth_sig_tree;
	NameTree the_cls_tree;
	NameTree the_fld_meth_tree;
	NameTree the_meth_sig_tree;
} fdcon_globals;

enum {
	INCL_ADD_METH,
	INCL_ADD_FLD,
	INCL_ADD_CLS,
	INCL_ADD_WHOLE_CLS
};

enum {
	VERBOSE_NONE = 0,
	VERBOSE_NORMAL,
	VERBOSE_INFO
};

enum {
	PRUNE_NONE = 0,
	PRUNE_FULL
};

enum {
	FDCON_BIG_ENDIAN = 0,
	FDCON_LITTLE_ENDIAN
};

#ifdef _WIN32
#define CP_SEPARATOR ';'
#else
#define CP_SEPARATOR ':'
#endif

#if defined(_WIN32) || defined(__i386)
#define FD_LITTLE_ENDIAN 1
#define FD_BIG_ENDIAN 0
#else
#define FD_BIG_ENDIAN 1
#define FD_LITTLE_ENDIAN 0
#endif

#ifdef DEFINE_INCL_NAMES

char *base_inclusions[] = {
	"@java/lang/Object",
	"@java/lang/String",
	"@java/lang/Class",
	"+java/lang/Thread.run_stub()V",
	"+java/lang/Thread.<init>()V",
	"@[Z",
	"@[C",
	"@[F",
	"@[D",
	"@[B",
	"@[S",
	"@[I",
	"@[J",
	"@java/lang/Throwable",
	"@java/lang/Exception",
	"@java/lang/Error",
	"@java/lang/RuntimeException",
	"@java/lang/ArithmeticException",
	"@java/lang/IndexOutOfBoundsException",
	"@java/lang/ArrayIndexOutOfBoundsException",
	"@java/lang/NegativeArraySizeException",
	"@java/lang/ArrayStoreException",
	"@java/lang/ClassCastException",
	"@java/lang/StringIndexOutOfBoundsException",
	"@java/lang/NullPointerException",
	"@java/lang/IllegalMonitorStateException",
	"@java/lang/IllegalThreadStateException",
	"@java/lang/IllegalArgumentException",
	"@java/lang/NumberFormatException",
	"@java/util/NoSuchElementException",
	"@java/lang/OutOfMemoryError",
	"@java/lang/VirtualMachineError",
	0
};
#endif
