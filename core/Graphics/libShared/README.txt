LIBJPEG:
The version used is 9A.
In the graphics makefile, we are only doing configure and make.
If you have modified any file in the JPEG library then please 
run the following commands inside jpeg folder:
1. make clean	  - To remove all .o, .a and .so files
2. Make distclean - To remove all .o, .a and .so files and it also
		    removes jconfig.h, Makefile, .deps folder and configure files

LIBPNG:
The version used is 1.6.29
If you have modified any file in the PNG library then please 
run the following commands inside png folder:
1. make clean	  - To remove all .o, .a and .so files


LIBZLIB:
The version used is 1.2.8
If you have modified any file in the ZLIB library then please 
run the following commands inside zlib folder:
1. make clean	  - To remove all .o, .a and .so files

After cleaning the respective library folder, please compile the code once again 
through makefile of Graphics.