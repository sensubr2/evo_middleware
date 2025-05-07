#include <stdafx.h>

extern void AMSMain(void *);

int cpp_main(int argc, char * argv[]) {
	bmock::options opts("<put your application name here>");
	opts.add_options() 
		//put your application options here 
		//(see http://www.boost.org/doc/html/program_options.html)
		//for format specification
	;
	opts.parse(argc,argv);
	//run your application here
	 AMSMain(NULL);
	return 0;
}