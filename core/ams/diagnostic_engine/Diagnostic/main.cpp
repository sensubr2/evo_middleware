#include <stdafx.h>
#include "diagnostic.h"

int cpp_main(int argc, char * argv[]) {
	bmock::options opts("<put your application name here>");
	opts.add_options() 
		//put your application options here 
		//(see http://www.boost.org/doc/html/program_options.html)
		//for format specification
		;
	opts.parse(argc,argv);
	Diagnostic::DiagnosticMain(NULL);
	//run your application here
	return 0;
}