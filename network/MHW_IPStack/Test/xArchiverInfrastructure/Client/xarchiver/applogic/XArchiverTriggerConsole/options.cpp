#include <stdafx.h>
using namespace boost;
using namespace program_options;

static options_description options("Valid options");
static variables_map       var_map;

XBOOL       doBackup = XTRUE;
XCATHANDLE  hCatalog = NULL;
XPROGHANDLE hProgram = 11;

static void add_options() {
	options.add_options()
		("no_prompt","do not use prompt for interactive bmock")
		//more your program options definitions here
		("hCatalog",value<int>(),"PSC Catalog Handle")
		("hProgram",value<XPROGHANDLE>(),"Program Handle")
		("download","issue download command instead of upload")
	;
}

static void parse_options(int argc, char * argv[]) {
	add_options();
	store(parse_command_line(argc,argv,options),var_map);
	notify(var_map);
}

static void set_prompt_mode() {
	static bmock::control bmock_ctl; //TODO: proper singleton for bmock::control instances
	if(!var_map.count("no_prompt")) return;
	bmock_ctl.no_prompt();
	isTraceOn_ = false;
}

static void setOperation() {
	if(var_map.count("download")) doBackup = XFALSE;
}

static void setCatalogHandle() {
	if(var_map.count("hCatalog")) hCatalog = (XCATHANDLE)var_map["hCatalog"].as<int>();
}

static void setProgramHandle() {
	if(var_map.count("hProgram")) hProgram = var_map["hProgram"].as<XPROGHANDLE>();
}


void set_options(int argc, char * argv[]) {
	parse_options(argc,argv);
	set_prompt_mode();
	setOperation();
	setCatalogHandle();
	setProgramHandle();
}
