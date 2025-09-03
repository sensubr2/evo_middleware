#  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com

UW_VER=$(shell cat ../VERSION)

archconfig: $(DIST).cfg config.mak config.h
	@echo DIST=$(DIST) > .archconfig

config.h: FRC
	@echo "/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */" > $@
	@echo "#ifndef __CONFIG_H__" >> $@
	@echo "#define __CONFIG_H__" >> $@
	@cat $(DIST).cfg  | awk ' BEGIN { FS = "=" } \
	    { gsub("\r", "") ; if ($$1 !~ "^#") print "#define " $$1 " " $$2 }' >> $@
	@echo "#define UWVER_STR \"$(UW_VER)\"" >> $@
	@echo "#endif" >> $@

config.mak: FRC
	@cp $(DIST).cfg $@

FRC:

$(DIST).cfg:
	@echo usage: DIST=\<dist\> make archconfig 
	@echo avaliable \<dist\>s: 
	@for xx in `ls *.cfg` ; do echo `basename $$xx .cfg`; done
	@exit -1;

clean:
	rm -f config.mak config.h .archconfig

