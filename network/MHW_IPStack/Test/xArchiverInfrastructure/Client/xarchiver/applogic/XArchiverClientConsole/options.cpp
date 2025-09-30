#include <stdafx.h>
using namespace boost;
using namespace program_options;

static options_description options("Valid options");
static variables_map       var_map;

static void add_options() {
	options.add_options()
		("no_prompt","do not use prompt for interactive bmock")
		//more your program options definitions here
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

void set_options(int argc, char * argv[]) {
	parse_options(argc,argv);
	set_prompt_mode();
	//more your progra, options handling here
}
