#############################################################################
#  Copyright (c)  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/freetype/3rdparty/code.mk
#  Version      :
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling graphics
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/autofit/autofit.c
 	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftbase.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftbbox.c  
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftpfr.c  
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftsynth.c  
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/fttype1.c  
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftwinfnt.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftbitmap.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftdebug.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftfstype.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftgasp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftglyph.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftmm.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftinit.c  	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftstroke.c  	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftsystem.c  


#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftbdf.c  	
 	 	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftcid.c  	 	
 COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftgxval.c  	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftlcdfil.c  	  	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftotval.c  	 	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftpatent.c  	
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/base/ftxf86.c  	


COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/cache/ftcache.c  	


COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/gxvalid/gxvalid.c  	


#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/pshinter/pshinter.c


COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/psnames/psnames.c

	
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/sfnt/sfnt.c  	  	

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/smooth/smooth.c  

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/truetype/truetype.c  	

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/3rdparty/src/cff/cff.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/freetype/code/freetypefontengine.c 

 

###################
# End of Makefile #
###################

