#ifndef _FFEXTRACT_H_
#define _FFEXTRACT_H_

#define RAISE_REPORT_ABORT      goto report_handler_label
#define REPORT_HANDLER 			report_handler_label:(void)0


int ffextract(int argc, char **argv);


#endif
