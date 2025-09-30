#ident  "@(#)templates/Smakefile.tmpl	1.36	2005/11/22 19:16:36"
ifeq	(0,$(MAKELEVEL))
$(MAKECMDGOALS) all :
	@/opt/reuse/.all/Smake/3.40/bin/make --no-print-directory $(filter-out --unix,$(filter-out --no-print-directory,$(MFLAGS))) $@
else
###########################################
# Fichier CREE AUTOMATIQUEMENT par Smake3 #
#	     NE PAS EDITER SVP		     #
###########################################
# commande utilisee :
#		$ Smake3
#
# Identification du builder et de sa version
#
__BUILDER=$(word 1,$(MAKE))
__BUILDERVERSION=$(shell $(__BUILDER) -version | grep version)
#
# Identification indice de mise au point
#
SMAKEVARIANTE:=.1.36[2005/11/22 19:16:36]
__TARGETS =	all \
		cflow check lint report sim verify inspect \
		metrics \
		depend cleandepend \
		proto data \
		install checkinstall uninstall \
		extraction_source clean print Makefiles \
		linkproto \
		$(__USERTARGETS)
#ident	"@(#)templates/architectures.def	1.34	2006/06/19 16:21:00"
ifeq	(,$(UNAME))
UNAME:=	$(shell uname -n -r -m)
MAKE +=	UNAME="$(UNAME)"
endif
UNAME_N := $(word 1,$(UNAME))
UNAME_R := $(word 2,$(UNAME))
UNAME_M := $(word 3,$(UNAME))
ifneq	(,$(SM3ARCH))
CPU_OS :=	$(SM3ARCH)
MAKE += CPU_OS=$(CPU_OS) SM3ARCH=$(SM3ARCH)
endif
ifeq	(,$(CPU_OS))
CPU_OS:=	$(shell	/opt/reuse/.all/Smake/3.40/bin/Sm3Arch)
MAKE += CPU_OS=$(CPU_OS)
endif
ifeq	(,$(HOSTARCH))
REAL_CPU_OS:=	$(shell /opt/reuse/.all/Smake/3.40/bin/Sm3Arch)
HOSTARCH=
ifeq	(LINUX2_2,$(REAL_CPU_OS))
HOSTARCH=	LINUX
endif
ifeq	(SOLARIS2_SPARC,$(REAL_CPU_OS))
HOSTARCH=	SOLARIS
endif
ifeq	(WINNT,$(REAL_CPU_OS))
HOSTARCH=	WINNT
endif
MAKE += HOSTARCH=$(HOSTARCH)
endif
THIS_DIRARCH=	  $(subst A,a,$(subst B,b,$(subst C,c,$(subst D,d,$(subst E,e,$(subst F,f,$(subst G,g,$(subst H,h,$(subst I,i,$(subst J,j,$(subst K,k,$(subst L,l,$(subst M,m,$(subst N,n,$(subst O,o,$(subst P,p,$(subst Q,q,$(subst R,r,$(subst S,s,$(subst T,t,$(subst U,u,$(subst V,v,$(subst W,w,$(subst X,x,$(subst Y,y,$(subst Z,z,$(CPU_OS)))))))))))))))))))))))))))
THIS_OS =
THIS_CPU =
ifeq	(SUNOS4_1,$(CPU_OS))
THIS_OS = SUNOS
THIS_CPU = SPARC
endif
ifeq	(SUNOS4_1,$(CPU_OS))
THIS_DIRARCH=	sunos4_1_sparc
endif
ifeq	(IRIX4_0,$(CPU_OS))
THIS_OS	=	IRIX
THIS_CPU =	RS6000
endif
ifeq	(IRIX5,$(CPU_OS))
THIS_OS	=	IRIX
THIS_CPU =	RS6000
endif
ifeq	(IRIX6,$(CPU_OS))
THIS_OS	=	IRIX
THIS_CPU =	RS6000
endif
ifeq	(SOLARIS2_1,$(CPU_OS))
THIS_OS = SOLARIS
THIS_CPU = SPARC
endif
ifeq	(SOLARIS2_SPARC,$(CPU_OS))
THIS_OS = SOLARIS
THIS_CPU = SPARC
endif
ifeq	(SOLARIS7_SPARC,$(CPU_OS))
THIS_OS = SOLARIS
THIS_CPU = SPARC
endif
ifeq	(SOLARIS2_PC,$(CPU_OS))
THIS_OS = SOLARIS
THIS_CPU = I386
endif
ifeq	(NETBSD,$(CPU_OS))
THIS_OS = BSD
THIS_CPU = I386
endif
ifeq	(FREEBSD,$(CPU_OS))
THIS_OS = BSD
THIS_CPU = I386
endif
ifeq	(HPUX9_700,$(CPU_OS))
THIS_OS = HPUX
THIS_CPU = S700
endif
ifeq	(HPUX10_700,$(CPU_OS))
THIS_OS = HPUX
THIS_CPU = S700
endif
ifeq	(AIX3_370,$(CPU_OS))
THIS_OS = AIX
THIS_CPU = 370
endif
ifeq	(LINUX1_2,$(CPU_OS))
THIS_OS = LINUX
THIS_CPU = I386
endif
    ifeq    (LINUX2_2,$(CPU_OS))
THIS_OS = LINUX
THIS_CPU = I386
 endif
ifeq	(ST40,$(CPU_OS))
THIS_OS=	OS40
THIS_CPU=	ST40
endif
ifeq	(ST40,$(CPU_OS))
THIS_DIRARCH=	st40
endif
ifeq	(OS21,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	OS21
endif
ifeq	(OS21,$(CPU_OS))
THIS_DIRARCH=	os21
endif
ifeq	(ST40_CC1_0_0,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC1_0_0,$(CPU_OS))
THIS_DIRARCH=	st40_cc1_0_0
endif
ifeq	(ST40_CC1_0_1,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC1_0_1,$(CPU_OS))
THIS_DIRARCH=	st40_cc1_0_1
endif
ifeq	(ST40_CC3_0_0,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC3_0_0,$(CPU_OS))
THIS_DIRARCH=	st40_cc3_0_0
endif
ifeq	(ST40_CC3_0_1,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC3_0_1,$(CPU_OS))
THIS_DIRARCH=	st40_cc3_0_1
endif
ifeq	(ST40_CC3_0_3,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC3_0_3,$(CPU_OS))
THIS_DIRARCH=	st40_cc3_0_3
endif
ifeq	(ST40_CC4_0_0,$(CPU_OS))
THIS_OS=	LINUX
THIS_CPU=	SH4
endif
ifeq	(ST40_CC4_0_0,$(CPU_OS))
THIS_DIRARCH=	st40_cc4_0_0
endif
ifeq	(ST40_CC4_1_0,$(CPU_OS))
THIS_OS=	LINUX
THIS_CPU=	SH4
endif
ifeq	(ST40_CC4_1_0,$(CPU_OS))
THIS_DIRARCH=	st40_cc4_0_0
endif
ifeq	(ST40_CC5_0_0,$(CPU_OS))
THIS_OS=	OS21
THIS_CPU=	SH4
endif
ifeq	(ST40_CC5_0_0,$(CPU_OS))
THIS_DIRARCH=	st40_cc5_0_0
endif
ifeq	(SH4LINUX,$(CPU_OS))
THIS_OS=	LINUX
THIS_CPU=	SH4
endif
ifeq	(SH4LINUX,$(CPU_OS))
THIS_DIRARCH=	sh4linux
endif
ifeq	(BCM7038,$(CPU_OS))
THIS_OS=	LINUX
THIS_CPU=	MIPS
endif
ifeq	(BCM7038,$(CPU_OS))
THIS_DIRARCH=	bcm7038
endif
ifeq	(PPC403,$(CPU_OS))
THIS_OS=	VXWORKS
THIS_CPU=	PPC403
endif
ifeq	(PPC403,$(CPU_OS))
THIS_DIRARCH=	ppc403
endif
ifeq	(ST20TP4,$(CPU_OS))
THIS_OS=	OS20
THIS_CPU=	ST20TP4
endif
ifeq	(ST20TP4,$(CPU_OS))
THIS_DIRARCH=	st20tp4
endif
ifeq	(ST20TP4_2X,$(CPU_OS))
THIS_OS=	OS20
THIS_CPU=	ST20TP4_2X
endif
ifeq	(ST20TP4_2X,$(CPU_OS))
THIS_DIRARCH=	st20tp4_2x
endif
ifeq	(ST20TP4_CC2_0_0,$(CPU_OS))
THIS_OS=	OS20
THIS_CPU=	ST20TP4_CC2_0_0
endif
ifeq	(ST20TP4_CC2_0_0,$(CPU_OS))
THIS_DIRARCH=	st20tp4_cc2_0_0
endif
ifeq	(ST20TP4_CC2_4_0,$(CPU_OS))
THIS_OS=	OS20
THIS_CPU=	ST20TP4_CC2_4_0
endif
ifeq	(ST20TP4_CC2_4_0,$(CPU_OS))
THIS_DIRARCH=	st20tp4_cc2_4_0
endif
ifeq	(MULTI405,$(CPU_OS))
THIS_OS=	NUCLEUS
THIS_CPU=	MIPS
endif
ifeq	(MULTI405,$(CPU_OS))
THIS_DIRARCH=	multi405
endif
ifeq	(DCU_1_6,$(CPU_OS))
THIS_OS=	OS20
THIS_CPU=	ST20
endif
ifeq	(DCU_1_6,$(CPU_OS))
THIS_DIRARCH=	dcu_1_6
endif
ifeq	(COLDFIRE,$(CPU_OS))
THIS_OS=	PSOS
THIS_CPU=	COLDFIRE
endif
ifeq	(COLDFIRE,$(CPU_OS))
THIS_DIRARCH=	mcf5407_3g
endif
ifeq	(SC2000_LSI4101,$(CPU_OS))
THIS_OS=	PSOS
THIS_CPU=	SC2000_LSI4101
endif
ifeq	(SC2000_LSI4101,$(CPU_OS))
THIS_DIRARCH=	sc2000_lsi4101_3p5
endif
ifeq	(SC2000_PRISM_1_8_9,$(CPU_OS))
THIS_OS=	VXWORKS
THIS_CPU=	SC2000_PRISM_1_8_9
endif
ifeq	(SC2000_PRISM_1_8_9,$(CPU_OS))
THIS_DIRARCH=	sc2000_prism_1_8_9
endif
ifeq	(ARM920TDMI_ARM25,$(CPU_OS))
THIS_OS=	VXWORKS
THIS_CPU=	ARM920TDMI_ARM25
endif
ifeq	(ARM920TDMI_ARM25,$(CPU_OS))
THIS_DIRARCH=	arm920tdmi_arm25
endif
ifeq	(ARM251,$(CPU_OS))
THIS_OS=	PSOS
THIS_CPU=	ARM251
endif
ifeq	(WINNT,$(CPU_OS))
THIS_OS = WINNT
THIS_CPU = I386
endif
ifeq    (CROSSNT,$(CPU_OS))
THIS_OS=        CROSSNT
THIS_CPU=       I386
endif
ifeq    (CROSSNT,$(CPU_OS))
THIS_DIRARCH=	crossnt
endif
ifeq    (WINNT_MSVC,$(CPU_OS))
THIS_OS=        WINNT_MSVC
THIS_CPU=       I386
endif
ifeq    (WINNT_MSVC,$(CPU_OS))
THIS_DIRARCH=	msvc
endif
ifeq    (WINNT_MSVC,$(CPU_OS))
FOR_WINNT=	1
else
ifeq    (CROSSNT,$(CPU_OS))
FOR_WINNT=	1
endif
endif
IS_R4100=	false
ifeq	(R4100,$(CPU_OS))
THIS_OS=	NUCLEUS
THIS_CPU=	R4100
IS_R4100=	true
endif
ifeq	(R4100,$(CPU_OS))
THIS_DIRARCH=	r4100
endif
ifeq	(R4100_35,$(CPU_OS))
THIS_OS=	NUCLEUS
THIS_CPU=	R4100
IS_R4100=	true
endif
ifeq	(R4100_35,$(CPU_OS))
THIS_DIRARCH=	r4100_35
endif
ifeq	(MIPS_GCC,$(CPU_OS))
THIS_OS=	NUCLEUS
THIS_CPU=	R4100
endif
ifeq	(MIPS_GCC,$(CPU_OS))
THIS_DIRARCH=	mips_gcc
endif
DMTAG_O32= O32
DMTAG_N32= N32
DMATG_64= 64
DMTAG_LIST= $(strip $(DMTAG_O32) $(DMTAG_N32) $(DMATG_64))
DM_USED=
#	Fin	de	architectures.def
SM3OBJEXT=	o
SM3EXEEXT=
SM3LIBEXT=	a
#ident  "@(#)templates/commandes.def	$Revision: 1.40 $	$Date: 2006/06/20 10:49:57 $"
_upperize_=	$(subst a,A,$(subst b,B,$(subst c,C,$(subst d,D,$(subst e,E,$(subst f,F,$(subst g,G,$(subst h,H,$(subst i,I,$(subst j,J,$(subst k,K,$(subst l,L,$(subst m,M,$(subst n,N,$(subst o,O,$(subst p,P,$(subst q,Q,$(subst r,R,$(subst s,S,$(subst t,T,$(subst u,U,$(subst v,V,$(subst w,W,$(subst x,X,$(subst y,Y,$(subst z,Z,$(subst .,_,$(subst -,_,$(1)))))))))))))))))))))))))))))
ifeq	(WINNT,$(CPU_OS))
windowizepath=	$(1)
else
ifeq	(WINNT,$(HOSTARCH))
windowizepath=	$(subst /cygdrive/a/,a:/,$(subst /cygdrive/b/,b:/,$(subst /cygdrive/c/,c:/,$(subst /cygdrive/d/,d:/,$(subst /cygdrive/e/,e:/,$(subst /cygdrive/f/,f:/,$(subst /cygdrive/g/,g:/,$(subst /cygdrive/h/,h:/,$(subst /cygdrive/i/,i:/,$(subst /cygdrive/j/,j:/,$(subst /cygdrive/k/,k:/,$(subst /cygdrive/l/,l:/,$(subst /cygdrive/m/,m:/,$(subst /cygdrive/n/,n:/,$(subst /cygdrive/o/,o:/,$(subst /cygdrive/p/,p:/,$(subst /cygdrive/q/,q:/,$(subst /cygdrive/r/,r:/,$(subst /cygdrive/s/,s:/,$(subst /cygdrive/t/,t:/,$(subst /cygdrive/u/,u:/,$(subst /cygdrive/v/,v:/,$(subst /cygdrive/w/,w:/,$(subst /cygdrive/x/,x:/,$(subst /cygdrive/y/,y:/,$(subst /cygdrive/z/,z:/,$(1)))))))))))))))))))))))))))
else
windowizepath=	$(1)
endif
endif
###############################################################
#                                                             #
#                Commandes speciales Smake                    #
#                                                             #
###############################################################
SM3BASEDIR=/opt/reuse/.all/Smake/3.40
SM3BINDIR=$(SM3BASEDIR)/bin
SM3LIBDIR=$(SM3BASEDIR)/lib
_CCFLAGS=	$(CCFLAGS)
_CCCFLAGS=	$(CCCFLAGS)
XAR = $(AR)
SMKXARFLAGS = x
XARFLAGS = $(SMKXARFLAGS) \
		      $(OTHERXARFLAGS)  $(MYXARFLAGS)
XARGSAR = $(XARGS) $(XARGSFLAGS) $(AR)
SMKXARGSARFLAGS = $(ARFLAGS)
XARGSARFLAGS = $(SMKXARGSARFLAGS) \
		      $(OTHERXARGSARFLAGS)  $(MYXARGSARFLAGS)
ECHO = $(SM3BINDIR)/Sm3echo
SMKECHOFLAGS =
ECHOFLAGS = $(SMKECHOFLAGS) \
		      $(OTHERECHOFLAGS)  $(MYECHOFLAGS)
PRETTY = $(SM3BINDIR)/cpg
SMKPRETTYFLAGS = -w92
PRETTYFLAGS = $(SMKPRETTYFLAGS) \
		      $(OTHERPRETTYFLAGS)  $(MYPRETTYFLAGS)
PARSELIB = $(SM3BINDIR)/ParseLib.sh
SMKPARSELIBFLAGS =
PARSELIBFLAGS = $(SMKPARSELIBFLAGS) \
		      $(OTHERPARSELIBFLAGS)  $(MYPARSELIBFLAGS)
INSTALLER = $(SM3BINDIR)/Sm3Install
SMKINSTALLERFLAGS = -c
INSTALLERFLAGS = $(SMKINSTALLERFLAGS) \
		      $(OTHERINSTALLERFLAGS)  $(MYINSTALLERFLAGS)
SMAKE = /opt/reuse/.all/Smake/3.40/bin/Smake3
SMKSMAKEFLAGS = $(SMAKEGLOBALFLAGS)
SMAKEFLAGS = $(SMKSMAKEFLAGS) \
		      $(OTHERSMAKEFLAGS)  $(MYSMAKEFLAGS)
CCHK = $(SM3BINDIR)/Sm3cchk
SMKCCHKFLAGS = -w
CCHKFLAGS = $(SMKCCHKFLAGS) \
		      $(OTHERCCHKFLAGS)  $(MYCCHKFLAGS)
DATAIZE = $(SM3BINDIR)/cproto
SMKDATAIZEFLAGS = -E '$(_CC) -E -D__DATAIZE__ $(_CCFLAGS)' -X -e -m -v $(CPPFLAGS)
DATAIZEFLAGS = $(SMKDATAIZEFLAGS) \
		      $(OTHERDATAIZEFLAGS)  $(MYDATAIZEFLAGS)
PROTOIZE = $(SM3BINDIR)/cextract
SMKPROTOIZEFLAGS = +C -cpp-program='$(_CC) -E -D__PROTOIZE__ $(_CCFLAGS) $(CPPPROTOIZEFLAGS)' $(CPPFLAGS)
PROTOIZEFLAGS = $(SMKPROTOIZEFLAGS) \
		      $(OTHERPROTOIZEFLAGS)  $(MYPROTOIZEFLAGS)
INSPECT = $(SM3BINDIR)/Sm3inspect
SMKINSPECTFLAGS = $(CPPFLAGS)
INSPECTFLAGS = $(SMKINSPECTFLAGS) \
		      $(OTHERINSPECTFLAGS)  $(MYINSPECTFLAGS)
DEPEND = $(SM3BINDIR)/makedepend
SMKDEPENDFLAGS = $(CPPFLAGS)
DEPENDFLAGS = $(SMKDEPENDFLAGS) \
		      $(OTHERDEPENDFLAGS)  $(MYDEPENDFLAGS)
SIM = $(SM3BINDIR)/Sm3sim
SMKSIMFLAGS =
SIMFLAGS = $(SMKSIMFLAGS) \
		      $(OTHERSIMFLAGS)  $(MYSIMFLAGS)
METRICC = $(SM3BINDIR)/mccabe
SMKMETRICCFLAGS =
METRICCFLAGS = $(SMKMETRICCFLAGS) \
		      $(OTHERMETRICCFLAGS)  $(MYMETRICCFLAGS)
METRICCC =
SMKMETRICCCFLAGS =
METRICCCFLAGS = $(SMKMETRICCCFLAGS) \
		      $(OTHERMETRICCCFLAGS)  $(MYMETRICCCFLAGS)
METRICFC =
SMKMETRICFCFLAGS =
METRICFCFLAGS = $(SMKMETRICFCFLAGS) \
		      $(OTHERMETRICFCFLAGS)  $(MYMETRICFCFLAGS)
SUBDIRSCHECK = /bin/true
SMKSUBDIRSCHECKFLAGS =
SUBDIRSCHECKFLAGS = $(SMKSUBDIRSCHECKFLAGS) \
		      $(OTHERSUBDIRSCHECKFLAGS)  $(MYSUBDIRSCHECKFLAGS)
SM3ARCH = $(SM3BINDIR)/Sm3Arch
SMKSM3ARCHFLAGS =
SM3ARCHFLAGS = $(SMKSM3ARCHFLAGS) \
		      $(OTHERSM3ARCHFLAGS)  $(MYSM3ARCHFLAGS)
XMPARSE=
SM3XMPARSEREF=$(NODEDIR)/$(dir $(CURDIR))/SUNOS4_1
SM3XMPARSE = $(SM3BINDIR)/Sm3fake
SMKSM3XMPARSEFLAGS = XMPARSE $(CURDIR) $(SM3XMPARSEREF)
SM3XMPARSEFLAGS = $(SMKSM3XMPARSEFLAGS) \
		      $(OTHERSM3XMPARSEFLAGS)  $(MYSM3XMPARSEFLAGS)
UIMX=
SM3UIMXREF=$(NODEDIR)/$(dir $(CURDIR))/SUNOS4_1
SM3UIMX = $(SM3BINDIR)/Sm3fake
SMKSM3UIMXFLAGS = UIMX $(CURDIR) $(SM3UIMXREF)
SM3UIMXFLAGS = $(SMKSM3UIMXFLAGS) \
		      $(OTHERSM3UIMXFLAGS)  $(MYSM3UIMXFLAGS)
ifeq		(,$(UNIQUE_ID))
UNIQUE_ID:=	$(UNAME_N)_$(shell $(ECHO) $$$$)
MAKE +=		UNIQUE_ID="$(UNIQUE_ID)"
endif
###############################################################
#                                                             #
#        Commandes Shell dependant de l'architecture          #
#                                                             #
###############################################################
#ident  "@(#)templates/commandesHostSOLARIS.def 1.4	2004/05/19 10:11:06"
ifeq	($(HOSTARCH),SOLARIS)
AWK = /bin/awk
SMKAWKFLAGS =
AWKFLAGS = $(SMKAWKFLAGS) \
		      $(OTHERAWKFLAGS)  $(MYAWKFLAGS)
BASH = /opt/GNU/bin/bash
SMKBASHFLAGS =
BASHFLAGS = $(SMKBASHFLAGS) \
		      $(OTHERBASHFLAGS)  $(MYBASHFLAGS)
CAT = /usr/bin/cat
SMKCATFLAGS =
CATFLAGS = $(SMKCATFLAGS) \
		      $(OTHERCATFLAGS)  $(MYCATFLAGS)
CFLOW =
SMKCFLOWFLAGS =
CFLOWFLAGS = $(SMKCFLOWFLAGS) \
		      $(OTHERCFLOWFLAGS)  $(MYCFLOWFLAGS)
CP = /usr/bin/cp
SMKCPFLAGS =
CPFLAGS = $(SMKCPFLAGS) \
		      $(OTHERCPFLAGS)  $(MYCPFLAGS)
CSH = /usr/bin/csh
SMKCSHFLAGS = -c
CSHFLAGS = $(SMKCSHFLAGS) \
		      $(OTHERCSHFLAGS)  $(MYCSHFLAGS)
FIND = /usr/bin/find
SMKFINDFLAGS =
FINDFLAGS = $(SMKFINDFLAGS) \
		      $(OTHERFINDFLAGS)  $(MYFINDFLAGS)
GREP = /usr/bin/grep
SMKGREPFLAGS =
GREPFLAGS = $(SMKGREPFLAGS) \
		      $(OTHERGREPFLAGS)  $(MYGREPFLAGS)
LN = /usr/bin/ln
SMKLNFLAGS = -sf
LNFLAGS = $(SMKLNFLAGS) \
		      $(OTHERLNFLAGS)  $(MYLNFLAGS)
LS = /usr/ucb/ls
SMKLSFLAGS = -d1
LSFLAGS = $(SMKLSFLAGS) \
		      $(OTHERLSFLAGS)  $(MYLSFLAGS)
MKDIR = /usr/bin/mkdir
SMKMKDIRFLAGS =
MKDIRFLAGS = $(SMKMKDIRFLAGS) \
		      $(OTHERMKDIRFLAGS)  $(MYMKDIRFLAGS)
MKDIRHIER = /usr/openwin/bin/mkdirhier
SMKMKDIRHIERFLAGS =
MKDIRHIERFLAGS = $(SMKMKDIRHIERFLAGS) \
		      $(OTHERMKDIRHIERFLAGS)  $(MYMKDIRHIERFLAGS)
MV = /usr/bin/mv
SMKMVFLAGS =
MVFLAGS = $(SMKMVFLAGS) \
		      $(OTHERMVFLAGS)  $(MYMVFLAGS)
PRINT = /opt/local/bin/psf
SMKPRINTFLAGS = -l66
PRINTFLAGS = $(SMKPRINTFLAGS) \
		      $(OTHERPRINTFLAGS)  $(MYPRINTFLAGS)
RCSCLEAN = /opt/gnu/bin/rcsclean
SMKRCSCLEANFLAGS =
RCSCLEANFLAGS = $(SMKRCSCLEANFLAGS) \
		      $(OTHERRCSCLEANFLAGS)  $(MYRCSCLEANFLAGS)
RCSGET = /opt/gnu/bin/co
SMKRCSGETFLAGS =
RCSGETFLAGS = $(SMKRCSGETFLAGS) \
		      $(OTHERRCSGETFLAGS)  $(MYRCSGETFLAGS)
RCSGETP = /opt/gnu/bin/co
SMKRCSGETPFLAGS = -p
RCSGETPFLAGS = $(SMKRCSGETPFLAGS) \
		      $(OTHERRCSGETPFLAGS)  $(MYRCSGETPFLAGS)
RM = /usr/bin/rm
SMKRMFLAGS = -f
RMFLAGS = $(SMKRMFLAGS) \
		      $(OTHERRMFLAGS)  $(MYRMFLAGS)
ifeq	(SOLARIS7_SPARC,$(CPU_OS))
SCCSCLEAN = /usr/ccs/bin/sccs clean
SMKSCCSCLEANFLAGS =
SCCSCLEANFLAGS = $(SMKSCCSCLEANFLAGS) \
		      $(OTHERSCCSCLEANFLAGS)  $(MYSCCSCLEANFLAGS)
SCCSGET = /usr/ccs/bin/sccs get
SMKSCCSGETFLAGS =
SCCSGETFLAGS = $(SMKSCCSGETFLAGS) \
		      $(OTHERSCCSGETFLAGS)  $(MYSCCSGETFLAGS)
SCCSGETP = /usr/ccs/bin/sccs get
SMKSCCSGETPFLAGS = -p
SCCSGETPFLAGS = $(SMKSCCSGETPFLAGS) \
		      $(OTHERSCCSGETPFLAGS)  $(MYSCCSGETPFLAGS)
else
SCCSCLEAN = /usr/ucb/sccs clean
SMKSCCSCLEANFLAGS =
SCCSCLEANFLAGS = $(SMKSCCSCLEANFLAGS) \
		      $(OTHERSCCSCLEANFLAGS)  $(MYSCCSCLEANFLAGS)
SCCSGET = /usr/ucb/sccs get
SMKSCCSGETFLAGS =
SCCSGETFLAGS = $(SMKSCCSGETFLAGS) \
		      $(OTHERSCCSGETFLAGS)  $(MYSCCSGETFLAGS)
SCCSGETP = /usr/ucb/sccs get
SMKSCCSGETPFLAGS = -p
SCCSGETPFLAGS = $(SMKSCCSGETPFLAGS) \
		      $(OTHERSCCSGETPFLAGS)  $(MYSCCSGETPFLAGS)
endif
SED = /usr/ucb/sed
SMKSEDFLAGS =
SEDFLAGS = $(SMKSEDFLAGS) \
		      $(OTHERSEDFLAGS)  $(MYSEDFLAGS)
SH = /usr/bin/sh
SMKSHFLAGS =
SHFLAGS = $(SMKSHFLAGS) \
		      $(OTHERSHFLAGS)  $(MYSHFLAGS)
SORT = /usr/bin/sort
SMKSORTFLAGS = -u
SORTFLAGS = $(SMKSORTFLAGS) \
		      $(OTHERSORTFLAGS)  $(MYSORTFLAGS)
SPOOL = /usr/ucb/lpr
SMKSPOOLFLAGS =
SPOOLFLAGS = $(SMKSPOOLFLAGS) \
		      $(OTHERSPOOLFLAGS)  $(MYSPOOLFLAGS)
TOUCH = /usr/ucb/touch
SMKTOUCHFLAGS =
TOUCHFLAGS = $(SMKTOUCHFLAGS) \
		      $(OTHERTOUCHFLAGS)  $(MYTOUCHFLAGS)
WHAT = /usr/ccs/bin/what
SMKWHATFLAGS =
WHATFLAGS = $(SMKWHATFLAGS) \
		      $(OTHERWHATFLAGS)  $(MYWHATFLAGS)
XARGS = /usr/bin/xargs
SMKXARGSFLAGS =
XARGSFLAGS = $(SMKXARGSFLAGS) \
		      $(OTHERXARGSFLAGS)  $(MYXARGSFLAGS)
endif
#ident  "@(#)templates/commandesHostLINUX.def 1.7	2006/01/18 17:19:22"
ifeq	($(HOSTARCH),LINUX)
AWK = /bin/awk
SMKAWKFLAGS =
AWKFLAGS = $(SMKAWKFLAGS) \
		      $(OTHERAWKFLAGS)  $(MYAWKFLAGS)
BASH = /bin/bash
SMKBASHFLAGS =
BASHFLAGS = $(SMKBASHFLAGS) \
		      $(OTHERBASHFLAGS)  $(MYBASHFLAGS)
CAT = /bin/cat
SMKCATFLAGS =
CATFLAGS = $(SMKCATFLAGS) \
		      $(OTHERCATFLAGS)  $(MYCATFLAGS)
CFLOW =
SMKCFLOWFLAGS =
CFLOWFLAGS = $(SMKCFLOWFLAGS) \
		      $(OTHERCFLOWFLAGS)  $(MYCFLOWFLAGS)
CP = /bin/cp
SMKCPFLAGS =
CPFLAGS = $(SMKCPFLAGS) \
		      $(OTHERCPFLAGS)  $(MYCPFLAGS)
CSH = /bin/csh
SMKCSHFLAGS = -c
CSHFLAGS = $(SMKCSHFLAGS) \
		      $(OTHERCSHFLAGS)  $(MYCSHFLAGS)
FIND = /usr/bin/find
SMKFINDFLAGS =
FINDFLAGS = $(SMKFINDFLAGS) \
		      $(OTHERFINDFLAGS)  $(MYFINDFLAGS)
GREP = /bin/grep
SMKGREPFLAGS =
GREPFLAGS = $(SMKGREPFLAGS) \
		      $(OTHERGREPFLAGS)  $(MYGREPFLAGS)
LS = /bin/ls
SMKLSFLAGS = -d1
LSFLAGS = $(SMKLSFLAGS) \
		      $(OTHERLSFLAGS)  $(MYLSFLAGS)
LN = /bin/ln
SMKLNFLAGS = -sf
LNFLAGS = $(SMKLNFLAGS) \
		      $(OTHERLNFLAGS)  $(MYLNFLAGS)
MKDIR = /bin/mkdir
SMKMKDIRFLAGS =
MKDIRFLAGS = $(SMKMKDIRFLAGS) \
		      $(OTHERMKDIRFLAGS)  $(MYMKDIRFLAGS)
MKDIRHIER = /bin/mkdir
SMKMKDIRHIERFLAGS = -p
MKDIRHIERFLAGS = $(SMKMKDIRHIERFLAGS) \
		      $(OTHERMKDIRHIERFLAGS)  $(MYMKDIRHIERFLAGS)
MV = /bin/mv
SMKMVFLAGS =
MVFLAGS = $(SMKMVFLAGS) \
		      $(OTHERMVFLAGS)  $(MYMVFLAGS)
PRINT = /usr/local/bin/psf
SMKPRINTFLAGS = -l66
PRINTFLAGS = $(SMKPRINTFLAGS) \
		      $(OTHERPRINTFLAGS)  $(MYPRINTFLAGS)
RCSCLEAN = /usr/bin/rcsclean
SMKRCSCLEANFLAGS =
RCSCLEANFLAGS = $(SMKRCSCLEANFLAGS) \
		      $(OTHERRCSCLEANFLAGS)  $(MYRCSCLEANFLAGS)
RCSGET = /usr/bin/co
SMKRCSGETFLAGS =
RCSGETFLAGS = $(SMKRCSGETFLAGS) \
		      $(OTHERRCSGETFLAGS)  $(MYRCSGETFLAGS)
RCSGETP = /usr/bin/co
SMKRCSGETPFLAGS = -p
RCSGETPFLAGS = $(SMKRCSGETPFLAGS) \
		      $(OTHERRCSGETPFLAGS)  $(MYRCSGETPFLAGS)
RM = /bin/rm
SMKRMFLAGS = -f
RMFLAGS = $(SMKRMFLAGS) \
		      $(OTHERRMFLAGS)  $(MYRMFLAGS)
_LOCALSCCSCLEAN=	/bin/true
ifneq	(,$(wildcard /usr/local/bin/sccs))
_LOCALSCCSCLEAN=	/usr/local/bin/sccs
endif
ifneq	(,$(wildcard /usr/bin/sccs))
_LOCALSCCSCLEAN=	/usr/bin/sccs
endif
SCCSCLEAN = $(_LOCALSCCSCLEAN) clean
SMKSCCSCLEANFLAGS =
SCCSCLEANFLAGS = $(SMKSCCSCLEANFLAGS) \
		      $(OTHERSCCSCLEANFLAGS)  $(MYSCCSCLEANFLAGS)
SCCSGET = $(_LOCALSCCSCLEAN) get
SMKSCCSGETFLAGS =
SCCSGETFLAGS = $(SMKSCCSGETFLAGS) \
		      $(OTHERSCCSGETFLAGS)  $(MYSCCSGETFLAGS)
SCCSGETP = $(_LOCALSCCSCLEAN) get
SMKSCCSGETPFLAGS = -p
SCCSGETPFLAGS = $(SMKSCCSGETPFLAGS) \
		      $(OTHERSCCSGETPFLAGS)  $(MYSCCSGETPFLAGS)
SED = /bin/sed
SMKSEDFLAGS =
SEDFLAGS = $(SMKSEDFLAGS) \
		      $(OTHERSEDFLAGS)  $(MYSEDFLAGS)
SH = /bin/sh
SMKSHFLAGS =
SHFLAGS = $(SMKSHFLAGS) \
		      $(OTHERSHFLAGS)  $(MYSHFLAGS)
SORT = /bin/sort
SMKSORTFLAGS = -u
SORTFLAGS = $(SMKSORTFLAGS) \
		      $(OTHERSORTFLAGS)  $(MYSORTFLAGS)
SPOOL = /usr/bin/lpr
SMKSPOOLFLAGS =
SPOOLFLAGS = $(SMKSPOOLFLAGS) \
		      $(OTHERSPOOLFLAGS)  $(MYSPOOLFLAGS)
TOUCH = /bin/touch
SMKTOUCHFLAGS =
TOUCHFLAGS = $(SMKTOUCHFLAGS) \
		      $(OTHERTOUCHFLAGS)  $(MYTOUCHFLAGS)
WHAT = $(_LOCALSCCSCLEAN) what
SMKWHATFLAGS =
WHATFLAGS = $(SMKWHATFLAGS) \
		      $(OTHERWHATFLAGS)  $(MYWHATFLAGS)
XARGS = /usr/bin/xargs
SMKXARGSFLAGS =
XARGSFLAGS = $(SMKXARGSFLAGS) \
		      $(OTHERXARGSFLAGS)  $(MYXARGSFLAGS)
endif
#ident  "@(#)templates/commandesHostWINNT.def	1.5	2006/01/18 17:19:22"
ifeq	($(HOSTARCH),WINNT)
AWK = /usr/bin/awk
SMKAWKFLAGS =
AWKFLAGS = $(SMKAWKFLAGS) \
		      $(OTHERAWKFLAGS)  $(MYAWKFLAGS)
BASH = /bin/bash
SMKBASHFLAGS =
BASHFLAGS = $(SMKBASHFLAGS) \
		      $(OTHERBASHFLAGS)  $(MYBASHFLAGS)
CAT = /bin/cat
SMKCATFLAGS =
CATFLAGS = $(SMKCATFLAGS) \
		      $(OTHERCATFLAGS)  $(MYCATFLAGS)
CFLOW =
SMKCFLOWFLAGS =
CFLOWFLAGS = $(SMKCFLOWFLAGS) \
		      $(OTHERCFLOWFLAGS)  $(MYCFLOWFLAGS)
CP = /bin/cp
SMKCPFLAGS =
CPFLAGS = $(SMKCPFLAGS) \
		      $(OTHERCPFLAGS)  $(MYCPFLAGS)
CSH =
SMKCSHFLAGS =
CSHFLAGS = $(SMKCSHFLAGS) \
		      $(OTHERCSHFLAGS)  $(MYCSHFLAGS)
FIND = /usr/bin/find
SMKFINDFLAGS =
FINDFLAGS = $(SMKFINDFLAGS) \
		      $(OTHERFINDFLAGS)  $(MYFINDFLAGS)
GREP = /bin/grep
SMKGREPFLAGS =
GREPFLAGS = $(SMKGREPFLAGS) \
		      $(OTHERGREPFLAGS)  $(MYGREPFLAGS)
LN = /bin/ln
SMKLNFLAGS = -sf
LNFLAGS = $(SMKLNFLAGS) \
		      $(OTHERLNFLAGS)  $(MYLNFLAGS)
LS = /bin/ls
SMKLSFLAGS = -d1
LSFLAGS = $(SMKLSFLAGS) \
		      $(OTHERLSFLAGS)  $(MYLSFLAGS)
MKDIR = /bin/mkdir
SMKMKDIRFLAGS =
MKDIRFLAGS = $(SMKMKDIRFLAGS) \
		      $(OTHERMKDIRFLAGS)  $(MYMKDIRFLAGS)
MKDIRHIER = /bin/mkdir
SMKMKDIRHIERFLAGS = -p
MKDIRHIERFLAGS = $(SMKMKDIRHIERFLAGS) \
		      $(OTHERMKDIRHIERFLAGS)  $(MYMKDIRHIERFLAGS)
MV = /bin/mv
SMKMVFLAGS =
MVFLAGS = $(SMKMVFLAGS) \
		      $(OTHERMVFLAGS)  $(MYMVFLAGS)
PRINT =
SMKPRINTFLAGS =
PRINTFLAGS = $(SMKPRINTFLAGS) \
		      $(OTHERPRINTFLAGS)  $(MYPRINTFLAGS)
RCSCLEAN = /usr/bin/rcsclean
SMKRCSCLEANFLAGS =
RCSCLEANFLAGS = $(SMKRCSCLEANFLAGS) \
		      $(OTHERRCSCLEANFLAGS)  $(MYRCSCLEANFLAGS)
RCSGET = /usr/bin/co
SMKRCSGETFLAGS =
RCSGETFLAGS = $(SMKRCSGETFLAGS) \
		      $(OTHERRCSGETFLAGS)  $(MYRCSGETFLAGS)
RCSGETP = /usr/bin/co
SMKRCSGETPFLAGS = -p
RCSGETPFLAGS = $(SMKRCSGETPFLAGS) \
		      $(OTHERRCSGETPFLAGS)  $(MYRCSGETPFLAGS)
RM = /bin/rm
SMKRMFLAGS = -f
RMFLAGS = $(SMKRMFLAGS) \
		      $(OTHERRMFLAGS)  $(MYRMFLAGS)
_LOCALSCCSCLEAN=	/bin/true
ifneq	(,$(wildcard /usr/local/bin/sccs))
_LOCALSCCSCLEAN=	/usr/local/bin/sccs
endif
ifneq	(,$(wildcard /usr/bin/sccs))
_LOCALSCCSCLEAN=	/usr/bin/sccs
endif
SCCSCLEAN = $(_LOCALSCCSCLEAN) clean
SMKSCCSCLEANFLAGS =
SCCSCLEANFLAGS = $(SMKSCCSCLEANFLAGS) \
		      $(OTHERSCCSCLEANFLAGS)  $(MYSCCSCLEANFLAGS)
SCCSGET = $(_LOCALSCCSCLEAN) get
SMKSCCSGETFLAGS =
SCCSGETFLAGS = $(SMKSCCSGETFLAGS) \
		      $(OTHERSCCSGETFLAGS)  $(MYSCCSGETFLAGS)
SCCSGETP = $(_LOCALSCCSCLEAN) get
SMKSCCSGETPFLAGS = -p
SCCSGETPFLAGS = $(SMKSCCSGETPFLAGS) \
		      $(OTHERSCCSGETPFLAGS)  $(MYSCCSGETPFLAGS)
SED = /bin/sed
SMKSEDFLAGS =
SEDFLAGS = $(SMKSEDFLAGS) \
		      $(OTHERSEDFLAGS)  $(MYSEDFLAGS)
SH = /bin/sh
SMKSHFLAGS =
SHFLAGS = $(SMKSHFLAGS) \
		      $(OTHERSHFLAGS)  $(MYSHFLAGS)
SORT = /bin/sort
SMKSORTFLAGS = -u
SORTFLAGS = $(SMKSORTFLAGS) \
		      $(OTHERSORTFLAGS)  $(MYSORTFLAGS)
SPOOL = /usr/bin/lpr
SMKSPOOLFLAGS =
SPOOLFLAGS = $(SMKSPOOLFLAGS) \
		      $(OTHERSPOOLFLAGS)  $(MYSPOOLFLAGS)
TOUCH = /bin/touch
SMKTOUCHFLAGS =
TOUCHFLAGS = $(SMKTOUCHFLAGS) \
		      $(OTHERTOUCHFLAGS)  $(MYTOUCHFLAGS)
WHAT = $(_LOCALSCCSCLEAN) what
SMKWHATFLAGS =
WHATFLAGS = $(SMKWHATFLAGS) \
		      $(OTHERWHATFLAGS)  $(MYWHATFLAGS)
XARGS = /usr/bin/xargs
SMKXARGSFLAGS =
XARGSFLAGS = $(SMKXARGSFLAGS) \
		      $(OTHERXARGSFLAGS)  $(MYXARGSFLAGS)
endif
#ident  "@(#)templates/commandesMakeDepend.def	1.1	2004/05/19 10:17:00"
# Fin de commandesMakeDepend.def
#ident  "@(#)templates/commandesSOLARIS.def	1.7	2003/03/18 18:56:26"
#ident  "@(#)templates/commandesLINUX.def	1.10	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesST40.def	1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesST20TP4_.def	1.11	2005/11/03 11:30:20"
#ident  "@(#)templates/commandesST20TP4_2X.def	1.4	2005/11/03 11:30:20"
#ident  "@(#)templates/commandesST20TP4_CC2_0_0.def	1.2	2005/11/03 11:30:20"
#ident  "@(#)templates/commandesST20TP4_CC2_4_0.def	1.2	2006/03/22 16:13:32"
#ident  "@(#)templates/commandesMULTI405.def	1.1	2005/10/31 17:29:54"
#ident  "@(#)templates/commandesDCU_1_6.def	1.3	2004/11/16 18:11:57"
#ident  "@(#)templates/commandesOS21.def	1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesST40_CC1_0_0.def	1.1	2005/11/22 19:13:12"
#ident  "@(#)templates/commandesST40_CC1_0_1.def	1.1	2005/11/22 19:13:12"
#ident  "@(#)templates/commandesST40_CC3_0_0.def	1.2	2005/11/30 11:37:01"
#ident  "@(#)templates/commandesST40_CC3_0_1.def	1.2	2005/11/30 11:37:01"
#ident  "@(#)templates/commandesST40_CC3_0_3.def	1.1	2006/01/10 13:07:43"
#ident  "@(#)templates/commandesST40_CC4_0_0.def	1.1	2005/11/30 11:37:01"
#ident  "@(#)templates/commandesST40_CC4_1_0.def	1.1	2006/06/19 16:21:00"
#ident  "@(#)templates/commandesST40_CC5_0_0.def	1.1	2006/02/08 16:42:21"
#ident  "@(#)templates/commandesSH4LINUX.def	1.3	2005/04/13 12:13:36"
#ident  "@(#)templates/commandesBCM7038.def	1.4	2006/01/10 13:07:43"
#ident	"@(#)templates/commandesPPC403.def	1.4	2004/11/16 19:21:14"
#ident  "@(#)templates/commandesCOLDFIRE.def	1.9	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesWINNT.def	1.5	2003/03/18 18:56:26"
#ident  "@(#)templates/commandesCROSSNT.def	1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesSC2000_LSI4101.def 1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesSC2000_PRISM_1_8_9.def 1.5	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesARM920TDMI_ARM25.def 1.7	2003/03/17 10:52:49"
#ident  "@(#)templates/commandesARM251.def	1.4	2004/11/16 18:11:57"
#ident  "@(#)templates/commandesWINNT_MSVC.def	1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesR4100.def 1.8	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesR4100_35.def 1.7	2004/05/19 10:11:06"
#ident  "@(#)templates/commandesMIPS_GCC.def	1.4	2004/05/19 10:11:06"
###############################################################
#                                                             #
#                   parametres speciaux                       #
#                                                             #
###############################################################
SM3VERSION = 3.40
ifneq	(,${LOCALROOT})
FULLROOT_0=	${LOCALROOT}
else
FULLROOT_0 = /cygdrive/e/IPStack/NET/MHWNETWORK
endif
ROOT_0 = $(FULLROOT_0)
PWD = h/mhwcore/netinet
TOPCONFIG_0=	$(FULLROOT_0)
FULLPWD = $(TOPCONFIG_0)/h/mhwcore/netinet
CURDIR = netinet
NODEDIR = .
OBJNODEDIR =
ALLOBJDIR = DEBUG/ARM251 DEBUG/CROSSNT DEBUG/LINUX2_2 DEBUG/LINUX2_2/REDUCEDMHOKRANGE DEBUG/MIPS_GCC DEBUG/MULTI405 DEBUG/OS21 DEBUG/PPC403 DEBUG/SH4LINUX DEBUG/SOLARIS2_SPARC DEBUG/ST20TP4 DEBUG/ST20TP4/REDUCEDMHOKRANGE DEBUG/ST20TP4_2X/REDUCEDMHOKRANGE DEBUG/ST20TP4_CC2_0_0 DEBUG/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE DEBUG/ST20TP4_CC2_4_0 DEBUG/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE DEBUG/ST40_CC3_0_3 DEBUG/ST40_CC3_0_3/REDUCEDMHOKRANGE DEBUG/ST40_CC4_1_0 DEBUG/ST40_CC4_1_0/REDUCEDMHOKRANGE DEBUG/ST40_CC5_0_0 DEBUG/ST40_CC5_0_0/REDUCEDMHOKRANGE DEBUG/ST40_CC5_1_0 DEBUG/ST40_CC5_1_0/REDUCEDMHOKRANGE DEBUG/WINNT DEBUG/WINNT_MSVC OPTIMIZE/ARM251 OPTIMIZE/LINUX2_2 OPTIMIZE/LINUX2_2/REDUCEDMHOKRANGE OPTIMIZE/MIPS_GCC OPTIMIZE/MULTI405 OPTIMIZE/OS21 OPTIMIZE/PPC403 OPTIMIZE/SH4LINUX OPTIMIZE/SOLARIS2_SPARC OPTIMIZE/ST20TP4 OPTIMIZE/ST20TP4/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_2X/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_CC2_0_0 OPTIMIZE/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_CC2_4_0 OPTIMIZE/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC3_0_3 OPTIMIZE/ST40_CC3_0_3/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC4_1_0 OPTIMIZE/ST40_CC4_1_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC5_0_0 OPTIMIZE/ST40_CC5_0_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC5_1_0 OPTIMIZE/ST40_CC5_1_0/REDUCEDMHOKRANGE OPTIMIZE/WINNT OPTIMIZE/WINNT_MSVC RELEASE/ARM251 RELEASE/CROSSNT RELEASE/LINUX2_2 RELEASE/LINUX2_2/REDUCEDMHOKRANGE RELEASE/MIPS_GCC RELEASE/MULTI405 RELEASE/OS21 RELEASE/PPC403 RELEASE/SH4LINUX RELEASE/SOLARIS2_SPARC RELEASE/ST20TP4 RELEASE/ST20TP4/REDUCEDMHOKRANGE RELEASE/ST20TP4_2X/REDUCEDMHOKRANGE RELEASE/ST20TP4_CC2_0_0 RELEASE/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE RELEASE/ST20TP4_CC2_4_0 RELEASE/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE RELEASE/ST40_CC3_0_3 RELEASE/ST40_CC3_0_3/REDUCEDMHOKRANGE RELEASE/ST40_CC4_1_0 RELEASE/ST40_CC4_1_0/REDUCEDMHOKRANGE RELEASE/ST40_CC5_0_0 RELEASE/ST40_CC5_0_0/REDUCEDMHOKRANGE RELEASE/ST40_CC5_1_0 RELEASE/ST40_CC5_1_0/REDUCEDMHOKRANGE RELEASE/WINNT RELEASE/WINNT_MSVC
SRCDIR = netinet
SM3DEPOSIT=	.
FULLSM3DEPOSIT=	$(ROOT_0)
ROOTPATH=	$(TOPCONFIG_0)
SMAKEOBJFLAGS=
SMAKEGLOBALFLAGS=
SMAKELOCALFLAGS=
SM3PROJ =
THIS_OPTION =
THIS_ARCH =
SYSINCFLAGS=
HDRFLAGS= $(SYSINCFLAGS) $(OTHERINCFLAGS) $(MYINCFLAGS) -I.
DLLLIBFLAGS=	$(MYDLLLIBFLAGS)
##################################################################
# ajustage des noms de commandes Shell et des flags normalises   #
# avec ceux reellement utilises dans les regles de bases connues #
# par le programme make utilise                                  #
##################################################################
CFLAGS=		$(CCFLAGS)
CXX=		$(CCC)
CXXFLAGS=	$(CCCFLAGS)
YFLAGS=		$(YACCFLAGS)
LFLAGS=		$(LEXFLAGS)
GET=		$(SCCSGET)
GFLAGS=		$(SCCSGETFLAGS)
CO=		$(RCSGET)
COFLAGS=	$(RCSGETFLAGS)
SCCS_OUTPUT_OPTION += $(DESTFL)
COFLAGS += $(DESTFL)
SCCSGETPFLAGS +=  $(DESTFL)
RCSGETPFLAGS +=  $(DESTFL)
# Fin de commandes.def
SM3PATOBJEXT=	%.$(SM3OBJEXT)
$(SM3PATOBJEXT):	%.c
	$(call windowizepath,$(COMPILE.c) $(OUTPUT_OPTION) $<)
$(SM3PATOBJEXT):	%.cc
	$(call windowizepath,$(COMPILE.cc) $(OUTPUT_OPTION) $<)
$(SM3PATOBJEXT):	%.cxx
	$(call windowizepath,$(COMPILE.cc) $(OUTPUT_OPTION) $<)
############################################
#	Variables de compilation utilisees    #
############################################
#
#	NOTA: le caractere '\' en debut de macro est inutile
#
#	( 1 = on, 0= off, autre : non defini )
#
#	Flags utilises en conditionnel
#
#	 \SRC_ONLY  = 0		catalogue source sans generation d'objets
#	 \OBJ_ONLY  = 0		catalogue a generation d'objets mais sans sources
#
#	Nom des fichiers manipules
#
#	 \_MAKEFILE  = GNUmakefile	nom du fichier makefile
#	 \_SMAKEFILE = "Smakefile"	nom du fichier Smakefile
#
#	Valeurs dependant de Smake3 et de sa version REUSE
#
#	 \_SMAKEGLOBALFLAGS= 	flags d'appel de Smake3
#	 \_SMAKELOCALFLAGS= 	flags d'appel de Smake3
#	 \_SMAKEOBJFLAGS= 	flags d'appel de Smake3
#	 \_SMAKEPATH= $(TOPCONFIG_0)/h/mhwcore/netinet	flags d'appel de Smake3 pour les GNUmakefile OBJ
#	 \_SM3BASEDIR= /opt/reuse/.all/Smake/3.40	chemin de la racine Smake3
#	 \_SM3VERSION= 3.40	Version generale de Smake3
#
#	Definition de l'arborescence courante
#
#	 \_PWD	     = h/mhwcore/netinet		chemin du catalogue courant / FULLROOT_0
#	 \_FULLPWD   = $(TOPCONFIG_0)/h/mhwcore/netinet		chemin complet du catalogue courant
#	 \_NODEDIR   = .		nom du catalogue noeud source
#	 \_OBJNODEDIR= 	nom du catalogue noeud objet
#	 \_ALLOBJDIR = DEBUG/ARM251 DEBUG/CROSSNT DEBUG/LINUX2_2 DEBUG/LINUX2_2/REDUCEDMHOKRANGE DEBUG/MIPS_GCC DEBUG/MULTI405 DEBUG/OS21 DEBUG/PPC403 DEBUG/SH4LINUX DEBUG/SOLARIS2_SPARC DEBUG/ST20TP4 DEBUG/ST20TP4/REDUCEDMHOKRANGE DEBUG/ST20TP4_2X/REDUCEDMHOKRANGE DEBUG/ST20TP4_CC2_0_0 DEBUG/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE DEBUG/ST20TP4_CC2_4_0 DEBUG/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE DEBUG/ST40_CC3_0_3 DEBUG/ST40_CC3_0_3/REDUCEDMHOKRANGE DEBUG/ST40_CC4_1_0 DEBUG/ST40_CC4_1_0/REDUCEDMHOKRANGE DEBUG/ST40_CC5_0_0 DEBUG/ST40_CC5_0_0/REDUCEDMHOKRANGE DEBUG/ST40_CC5_1_0 DEBUG/ST40_CC5_1_0/REDUCEDMHOKRANGE DEBUG/WINNT DEBUG/WINNT_MSVC OPTIMIZE/ARM251 OPTIMIZE/LINUX2_2 OPTIMIZE/LINUX2_2/REDUCEDMHOKRANGE OPTIMIZE/MIPS_GCC OPTIMIZE/MULTI405 OPTIMIZE/OS21 OPTIMIZE/PPC403 OPTIMIZE/SH4LINUX OPTIMIZE/SOLARIS2_SPARC OPTIMIZE/ST20TP4 OPTIMIZE/ST20TP4/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_2X/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_CC2_0_0 OPTIMIZE/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE OPTIMIZE/ST20TP4_CC2_4_0 OPTIMIZE/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC3_0_3 OPTIMIZE/ST40_CC3_0_3/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC4_1_0 OPTIMIZE/ST40_CC4_1_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC5_0_0 OPTIMIZE/ST40_CC5_0_0/REDUCEDMHOKRANGE OPTIMIZE/ST40_CC5_1_0 OPTIMIZE/ST40_CC5_1_0/REDUCEDMHOKRANGE OPTIMIZE/WINNT OPTIMIZE/WINNT_MSVC RELEASE/ARM251 RELEASE/CROSSNT RELEASE/LINUX2_2 RELEASE/LINUX2_2/REDUCEDMHOKRANGE RELEASE/MIPS_GCC RELEASE/MULTI405 RELEASE/OS21 RELEASE/PPC403 RELEASE/SH4LINUX RELEASE/SOLARIS2_SPARC RELEASE/ST20TP4 RELEASE/ST20TP4/REDUCEDMHOKRANGE RELEASE/ST20TP4_2X/REDUCEDMHOKRANGE RELEASE/ST20TP4_CC2_0_0 RELEASE/ST20TP4_CC2_0_0/REDUCEDMHOKRANGE RELEASE/ST20TP4_CC2_4_0 RELEASE/ST20TP4_CC2_4_0/REDUCEDMHOKRANGE RELEASE/ST40_CC3_0_3 RELEASE/ST40_CC3_0_3/REDUCEDMHOKRANGE RELEASE/ST40_CC4_1_0 RELEASE/ST40_CC4_1_0/REDUCEDMHOKRANGE RELEASE/ST40_CC5_0_0 RELEASE/ST40_CC5_0_0/REDUCEDMHOKRANGE RELEASE/ST40_CC5_1_0 RELEASE/ST40_CC5_1_0/REDUCEDMHOKRANGE RELEASE/WINNT RELEASE/WINNT_MSVC	liste des catalogue objets
#	 \_OBJDIR    = 		liste des catalogue objets
#	 \_SRCDIR    = netinet		nom du catalogue source / catalogue obj_
#	 \_CURDIR    = netinet		nom du catalogue courant
#
#	Valeurs bricolees par Sm3Cpp
#
#	 \_FULLROOT_0  = /cygdrive/e/IPStack/NET/MHWNETWORK	chemin absolu du catalogue sommet 0
#	 \_FULLROOT_1  = /cygdrive/e/IPStack/NET	chemin absolu du catalogue sommet 1
#	 \_FULLROOT_2  = _FULLROOT_2	chemin absolu du catalogue sommet 2
#	 \_FULLROOT_3  = _FULLROOT_3	chemin absolu du catalogue sommet 3
#	 \_FULLROOT_4  = _FULLROOT_4	chemin absolu du catalogue sommet 4
#	 \_FULLROOT_5  = _FULLROOT_5	chemin absolu du catalogue sommet 5
#	 \_FULLROOT_6  = _FULLROOT_6	chemin absolu du catalogue sommet 6
#	 \_FULLROOT_7  = _FULLROOT_7	chemin absolu du catalogue sommet 7
#	 \_FULLROOT_8  = _FULLROOT_8	chemin absolu du catalogue sommet 8
#	 \_FULLROOT_9  = _FULLROOT_9	chemin absolu du catalogue sommet 9
#
#	 \_TOPCONFIG_0     = $(FULLROOT_0)		chemin relatif du config sommet 0
#	 \_SM3PROJ  = 		nom du projet (s'il y en a un)
##################################
#	Definition preliminaires    #
##################################
SM3OBJDIR=
ifeq (,$(findstring s,$(MYMAKEFLAGS)))
MESSAGE= $(ECHO) $(ECHOFLAGS)
else
MESSAGE= exit 0;
endif
ifneq (,$(findstring d,$(MAKEFLAGS)))
MESSAGE= $(ECHO) $(ECHOFLAGS)
endif
ifeq (,$(findstring i, $(MAKEFLAGS))$(findstring k, $(MAKEFLAGS)))
SHELLSET=
else
SHELLSET=set +e;
endif
__SUBMAKE=$(filter-out DEST=%,$(filter-out MYMAKEFLAGS=%,$(MAKE))) $(filter-out DEST=%,$(filter-out MYMAKEFLAGS=%,$(MFLAGS))) MYMAKEFLAGS="$(subst l,,$(MYMAKEFLAGS))"
ifeq (,$(findstring l, $(MYMAKEFLAGS)))
__LOOPMAKE= $(filter-out MYMAKEFLAGS=%,$(MAKE)) $(filter-out MYMAKEFLAGS=%,$(MFLAGS)) MYMAKEFLAGS="$(MYMAKEFLAGS)l"
else
__LOOPMAKE= exit 0;
endif
#> SmakeTarget(targets)
#> Clean(files)
#> Depend(files)
#> Print(target,files)
#> Check(target,files)
#> 		_Check(target,files)
#> Metrics(files)
#> CheckArchives
__CHECK_ARCHIVES=TRUE
#> NoCheckArchives
#> if_CheckArchives
#> else_CheckArchives
#> endif_CheckArchives
#> if_NoCheckArchives
#> else_NoCheckArchives
#> endif_NoCheckArchives
#> _check_archive(archive)
#> CheckExecs
__CHECK_EXECS=TRUE
#> NoCheckExecs
#> if_CheckExecs
#> else_CheckExecs
#> endif_CheckExecs
#> if_NoCheckExecs
#> else_NoCheckExecs
#> endif_NoCheckExecs
#> _check_exec(exec)
#> CheckInstall
#> NoCheckInstall
#> Install(files,flags,destdir)
#> InstallExec(files)
#> InstallScript(files)
#> InstallLibIn(files,destdir)
#> 		_InstallDllIn(files,destdir)
#> 		_InstallSharedLibIn(files,destdir)
#> 		_InstallNormalLibIn(files,destdir)
#> InstallLib(files)
#> InstallLintLibIn(files,destdir)
#> InstallLintLib(files)
#> InstallManIn(files, ext, destdir)
#> InstallMan(files, ext)
#> InstallHdr(files)
#> SubDirs(dirs) (+$(SM3OBJDIR))
define	subdirs
ifneq (,$(2))
$(eval $(1)= $(2))
$(filter-out Makefiles, $(__TARGETS)) ::
	+@$(SHELLSET) for i in $($(1)) ; \
	do \
	       SUBDIR="$$$$i" $(SUBDIRSCHECK) || continue;\
	       ([ -d $$$$i ] || $(MKDIRHIER) $(MKDIRHIERFLAGS) $$$$i; \
		cd $$$$i; \
		[ -f GNUmakefile ] || $(SMAKE) $(SMAKEFLAGS) $(3); \
	       $(__SUBMAKE) $$@) || exit $$$$?; \
	done
endif
endef
#> Shell(file,oflags)
#> ExecLinker(target,ofiles,libs,oflags,files,linker)
#> Link(target,ofiles,libs,oflags,files) + $(LD.target)
#> Exec(target,ofiles,libs,oflags,files)
#> ExecCC(target,ofiles,libs,oflags,files)
#>	_archive_lint(target,ofiles,oflags,files)
#>	_archive_dll_crossnt(target,ofiles)
#>	_archive_dll_winnt(target,ofiles)
#>	_archive_shared(target,ofiles,oflags,files,ar)
#>	_archive_normal_winnt(target,ofiles,oflags,files,prear,ar,ranlib)
#>	_archive_normal(target,ofiles,oflags,files,prear,ar,ranlib)
#> Archive(target,ofiles,oflags,files) + $(SO.target)
#> ArchiveCC(target,ofiles,oflags,files) + $(SO.target)
#> Source(target,files)
#> DataExport(datafile,files)
#> DataLocal(files)
#> ProtoExport(protofile,files)
#> ProtoLocal(files)
#> ProtoStatic(files)
#> CreationLiens(files,dir)
#> CreationLien(from,to)
#> NoLintLib
#> NoInstall
#> NoVerify
#> UseShared
#> SoLink(suf)
#> UseOldDataLocal
#> UseMakedepend
#> UseRPC
#> UseUil
#> UseXmtree
#> UseUIMX
define target_begin
$(1) :: _Begin
	@$(MESSAGE) making $$@ in $(PWD)
	@$(MESSAGE) ":::::" start of $(PWD) "("Lev. $(MAKELEVEL)") :::::"
endef
define	target_local
$(1) :: before.$(1)
$(1) :: $(1).local
	@$(MESSAGE) "	->" $(1) done
$(1) ::	after.$(1)
description.$(1) after.$(1) before.$(1) ::
	@/bin/true
.PHONY : description.$(1)
.PHONY : before.$(1)
.PHONY : after.$(1)
.PHONY : $(1)
$(1).local ::
.PHONY : $(1).local
endef
#> LocalTarget(target)
################################################
#	Partie preliminaire pour tout makefile	  #
################################################
USING_SMAKE=	TRUE
$(eval $(call target_begin,$(__TARGETS)))
all.local :: ReDo
all.local depend.local cflow.local check.local \
inspect.local lint.local sim.local data.local \
proto.local install.local :: extraction_source.local _link_source
.PHONY :	before_everything
before_everything ::
	@/bin/true
install.local :: _checkfrominstall
%.c : %.l
	$(RM) $(RMFLAGS) $@
	$(LEX) $(LEXFLAGS) -t $< >$@
#ident	"@(#)templates/options.def		1.31	2006/06/19 16:21:00"
#ident	"@(#)MHWNETWORK/config/projet.def	$Revision: 1.38 $	$Date: 2006/12/15 09:33:14 $	Canal+Technologies"
MVMPROJECT_NAME=CompactRef
# Including /cygdrive/e/IPStack/NET/config/projet.def - 1
FULLROOT_1= /cygdrive/e/IPStack/NET
ROOT_1= $(FULLROOT_1)
# Version de Smake utilisee
$(eval $(call target_begin,variables))
$(eval $(call target_local,variables))
__USERTARGETS += variables
MERCURE_ROOT=	$(ROOT_1)
# Compilation de mqp et timer en module noyau (on passe partout)
# Versions
#ident	"@(#)MHEDLI/config/versions.def	$Revision: 1.71 $	$Date: 2004/10/27 16:04:52 $	Canal+Technologies"
# Definitions liees au systeme
#ident	"@(#)templates/install.def		1.21	2004/11/16 18:39:59"
RACINE_INSTALL= /opt
EXTENSION_INSTALL=
MODE_INSTALL=	normal
ifeq	(DEBUG,$(ONLY))
MODE_INSTALL=	debug
endif
ifeq	(DEBUG_SHARED,$(ONLY))
MODE_INSTALL=	debug
endif
ifeq	(DEBUG_STATIC,$(ONLY))
MODE_INSTALL=	debug
endif
ifeq	(NORMAL,$(ONLY))
MODE_INSTALL=	normal
endif
ifeq	(NORMAL_SHARED,$(ONLY))
MODE_INSTALL=	normal
endif
ifeq	(NORMAL_STATIC,$(ONLY))
MODE_INSTALL=	normal
endif
ifeq	(OPTIMIZE,$(ONLY))
MODE_INSTALL=	optimize
endif
ifeq	(OPTIMIZE_SHARED,$(ONLY))
MODE_INSTALL=	optimize
endif
ifeq	(OPTIMIZE_STATIC,$(ONLY))
MODE_INSTALL=	optimize
endif
ifeq	(RELEASE,$(ONLY))
MODE_INSTALL=	release
endif
ifeq	(RELEASE_SHARED,$(ONLY))
MODE_INSTALL=	release
endif
ifeq	(RELEASE_STATIC,$(ONLY))
MODE_INSTALL=	release
endif
TARGETDIR = commun
DIRARCH= $(THIS_DIRARCH)
BASE_INSTALL=	$(RACINE_INSTALL)/$(PRODUIT)_archive/$(NOM_FONCTION)/$(VERSION)
ROOT_INSTALL=	$(BASE_INSTALL)/$(TARGETDIR)
#ident	"@(#)templates/libSysteme.def	1.2	2001/10/19 18:06:21"
ifeq	(LINUX,$(THIS_OS))
endif
ifeq	(SOLARIS,$(THIS_OS))
endif
ifeq	(LINUX,$(THIS_OS))
endif
ifeq	(MODULE,$(ONLY))
MODE_INSTALL=	release
endif
# Fin de systeme.def
# Definitions liees a reuse & CO
#ident	"@(#)MHEDLI/config/reuse.def	$Revision: 1.21 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
# Definitions liees a GTK
#ident	"@(#)MHEDLI/config/gtk.def	$Revision: 1.3 $	$Date: 2003/03/07 14:38:31 $	Canal+Technologies"
# Definitions liees aux différents sous-projets
#ident	"@(#)MHEDLI/config/mhedli.def	$Revision: 1.18 $	$Date: 2004/06/09 13:26:53 $	Canal+Technologies"
#ident	"@(#)./config/cmps-hdvr.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)CMPS/config/cmps-v0-light.def	$Revision: 1.6 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/cmps-v0-full.def	$Revision: 1.6 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/cmpsbsp-v0-light.def	$Revision: 1.4 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/cmpsbsp-v0-full.def	$Revision: 1.4 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/cakernel.def	$Revision: 1.3 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)DLI/config/dli.def	$Revision: 1.5 $	$Date: 2002/03/22 18:52:49 $	Canal+Technologies"
#ident	"@(#)MHDVR/config/mhdvr.def	$Revision: 1.1 $	$Date: 2004/10/27 16:04:14 $	NDS France Technologies"
#ident	"@(#)HDVRBSP/config/hdvrbsp.def	$Revision: 1.11 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)MHADI/config/mhadi.def	$Revision: 1.5 $	$Date: 2003/03/07 14:38:31 $	Canal+Technologies"
#ident	"@(#)MHASA/config/mhasa.def	$Revision: 1.5 $	$Date: 2003/03/07 14:38:31 $	Canal+Technologies"
#ident	"@(#)MHCUNIT/config/mhcunit.def	$Revision: 1.1 $	$Date: 2006/03/28 15:36:10 $	NDS France Technologies"
#ident	"@(#)MHOK/config/mhok.def	$Revision: 1.17 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)config/mhxfs.def	$Revision: 1.22 $	$Date: 2005/01/10 15:41:59 $	Canal+Technologies"
#ident	"@(#)config/mhvfs.def	$Revision: 1.5 $	$Date: 2004/09/10 09:20:13 $	NDS Technologies France"
#ident	"@(#)./config/mhwimgdecoder.def	$Revision: 1.6 $	$Date: 2004/08/30 09:56:16 $	Canal+Technologies"
#ident	"@(#)./config/mhwmemory.def	$Revision: 1.3 $	$Date: 2004/02/18 15:04:45 $	Canal+Technologies"
#ident	"@(#)./config/mhwnetwork.def	$Revision: 1.16 $	$Date: 2006/06/23 08:17:01 $	Canal+Technologies"
#ident	"@(#)./config/mhwdhcp.def	$Revision: 1.1 $	$Date: 2006/06/23 08:16:16 $	NDS France"
#ident	"@(#)config/sid.def	$Revision: 1.10 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)MHEDLI/config/linux.def	$Revision: 1.5 $	$Date: 2003/03/07 14:38:31 $	Canal+Technologies"
#ident	"@(#)MHEDLI/config/stb.def	$Revision: 1.24 $	$Date: 2006/10/17 14:35:12 $	Canal+Technologies"
$(eval $(call target_begin,ram))
$(eval $(call target_local,ram))
__USERTARGETS += ram
description.ram ::
	@$(ECHO) "ram :"
	@$(ECHO) "	generation d'un binaire chargeable en memoire"
	@$(ECHO)
$(eval $(call target_begin,ram.cxx))
$(eval $(call target_local,ram.cxx))
__USERTARGETS += ram.cxx
description.ram.cxx ::
	@$(ECHO) "ram.cxx :"
	@$(ECHO) "	generation C++ d'un binaire chargeable en memoire"
	@$(ECHO)
$(eval $(call target_begin,rom))
$(eval $(call target_local,rom))
__USERTARGETS += rom
description.rom ::
	@$(ECHO) "rom :"
	@$(ECHO) "	generation d'un binaire flashable"
	@$(ECHO)
$(eval $(call target_begin,rom.cxx))
$(eval $(call target_local,rom.cxx))
__USERTARGETS += rom.cxx
description.rom.cxx ::
	@$(ECHO) "rom.cxx :"
	@$(ECHO) "	generation C++ d'un binaire flashable"
	@$(ECHO)
description.variables ::
	@$(ECHO) "Variable DLITYPE :"
	@$(ECHO) "	Pour une target donnée (SM3ARCH), il se peut"
	@$(ECHO) "	que plusieurs constructeurs fournissent une DLI."
	@$(ECHO) "	De plus, pour une target et un constructeur donnés,"
	@$(ECHO) "	il se peut que des DLI pour des profils différents"
	@$(ECHO) "	soient installées. DLITYPE= permet de définir quel"
	@$(ECHO) "	type de DLI prendre."
	@$(ECHO) ""
	@$(ECHO) " Variable DLIVERSION :"
	@$(ECHO) "	Spécifie la version de la DLI à prendre. Le triplet"
	@$(ECHO) "	SM3ARCH/DLITYPE/DLIVERSION identifie la DLI désirée."
	@$(ECHO) ""
	@$(ECHO) " Exemple :"
	@$(ECHO) "	Mediabright a fourni des DLI pour le profil BGCTV"
	@$(ECHO) "	et des DLI pour une plateforme de référence incluant"
	@$(ECHO) "	les dernières évolutions DLI (memory manager, GLI, pas"
	@$(ECHO) "	de GRL, etc.). Ces livraisons sont nommées chez MB"
	@$(ECHO) "	Mango."
	@$(ECHO) "	La ligne de commande sera du type :"
	@$(ECHO) "	gmake SM3ACH=ST20TP4 ONLY=RELEASE DLITYPE=MANGO DLIVERSION=mango-v01 rom"
	@$(ECHO) ""
#ident	"@(#)./config/stbcrossnt.def	$Revision: 1.10 $	$Date: 2005/11/03 16:53:36 $	Canal+Technologies"
# STBCROSSNT.DEF
#ident	"@(#)./config/stbsid.def	$Revision: 1.7 $	$Date: 2006/02/17 15:02:29 $	Canal+Technologies"
# SID.DEF
#ident	"@(#)./config/stbos21.def	$Revision: 1.20 $	$Date: 2006/02/21 16:25:27 $	Canal+Technologies"
# STBOS21.DEF
#ident	"@(#)./config/stbr4100_35.def	$Revision: 1.8 $	$Date: 2004/05/05 09:24:09 $	Canal+Technologies"
# STBR4100_35.DEF
#ident	"@(#)./config/stbst20tp4.def	$Revision: 1.28 $	$Date: 2005/08/12 10:25:07 $	NDS France Technologies"
# STBST20TP4.DEF
$(eval $(call target_begin,lku))
$(eval $(call target_local,lku))
__USERTARGETS += lku
$(eval $(call target_begin,compress.rom))
$(eval $(call target_local,compress.rom))
__USERTARGETS += compress.rom
$(eval $(call target_begin,compress.appli))
$(eval $(call target_local,compress.appli))
__USERTARGETS += compress.appli
description.lku ::
	@$(ECHO) "lku :"
	@$(ECHO) "	generation du binaire lku (st20tp4/arm251)"
	@$(ECHO)
	@$(ECHO) "compress.rom :"
	@$(ECHO) "	compression du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
	@$(ECHO) "compress.appli :"
	@$(ECHO) "	compression d'une partie du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
description.variables ::
	@$(ECHO) "Valeurs DLITYPE aujourd'hui :"
	@$(ECHO) "	DIRECTV"
	@$(ECHO) "		DLI Thomson ST20TP4 pour profil DTV"
	@$(ECHO) "	BGCTV"
	@$(ECHO) "		DLI MB ST20TP4 pour profil Standard/BGCTV"
	@$(ECHO) "	CompactRef"
	@$(ECHO) "		DLI Philips ST20TP4 pour Orbit"
	@$(ECHO) "		DLI Humax ARM251 pour Orbit"
	@$(ECHO) "	ORBIT"
	@$(ECHO) "		DLI Philips ST20TP4 pour Orbit"
	@$(ECHO) "		DLI Humax ARM251 pour Orbit"
	@$(ECHO) "	MANGO"
	@$(ECHO) "		DLI MB ST20TP4 avec nv Memory/GLI/pas GRL"
	@$(ECHO) "	MANGO-DCI1500"
	@$(ECHO) "		DLI MB ST20TP4 avec nv Memory/GLI/pas GRL"
	@$(ECHO) "	PHILIPS-S8"
	@$(ECHO) "		DLI PHILIPS ST20TP4 sur STB S8"
	@$(ECHO) "	PHILIPS-S8-BIGLIB"
	@$(ECHO) "		DLI PHILIPS ST20TP4 sur STB S8 avec grosse lib"
description.variables ::
	@$(ECHO) "ST20TP4_WRAPPER"
	@$(ECHO) "	Chemin vers le wrapper du compilateur ST20TP4."
	@$(ECHO) "	Par défaut :"
	@$(ECHO) "	    $(ST20TP4_WRAPPER)"
	@$(ECHO)
#ident	"@(#)./config/stbst20tp4_2x.def	$Revision: 1.1 $	$Date: 2005/05/09 11:01:11 $	NDS France Technologies"
# STBST20TP4_2X.DEF
$(eval $(call target_begin,lku))
$(eval $(call target_local,lku))
__USERTARGETS += lku
description.lku ::
	@$(ECHO) "lku :"
	@$(ECHO) "	generation du binaire lku (st20tp4/arm251)"
	@$(ECHO)
	@$(ECHO) "compress.rom :"
	@$(ECHO) "	compression du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
	@$(ECHO) "compress.appli :"
	@$(ECHO) "	compression d'une partie du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
description.variables ::
	@$(ECHO) "Valeurs DLITYPE aujourd'hui :"
	@$(ECHO) "	PHILIPS-SOGE"
	@$(ECHO) "		DLI PHILIPS ST20TP4 sur STB SOGECABLE"
description.variables ::
	@$(ECHO) "ST20TP4_2XWRAPPER"
	@$(ECHO) "	Chemin vers le wrapper du compilateur ST20TP4_2X."
	@$(ECHO) "	Par défaut :"
	@$(ECHO) "	    $(ST20TP4_2XWRAPPER)"
	@$(ECHO)
#ident	"@(#)./config/stbst20tp4_cc2_0_0.def	$Revision: 1.2 $	$Date: 2006/05/04 13:10:56 $	NDS France Technologies"
# STBST20TP4_CC2_0_0.DEF
$(eval $(call target_begin,lku))
$(eval $(call target_local,lku))
__USERTARGETS += lku
description.lku ::
	@$(ECHO) "lku :"
	@$(ECHO) "	generation du binaire lku (st20tp4/arm251)"
	@$(ECHO)
	@$(ECHO) "compress.rom :"
	@$(ECHO) "	compression du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
	@$(ECHO) "compress.appli :"
	@$(ECHO) "	compression d'une partie du binaire flashable (st20tp4/PHILIPS)"
	@$(ECHO)
description.variables ::
	@$(ECHO) "Valeurs DLITYPE aujourd'hui :"
	@$(ECHO) "	PHILIPS-SOGE"
	@$(ECHO) "		DLI PHILIPS ST20TP4 sur STB SOGECABLE"
description.variables ::
	@$(ECHO) "ST20TP4_CC2_0_0WRAPPER"
	@$(ECHO) "	Chemin vers le wrapper du compilateur ST20TP4_CC2_0_0."
	@$(ECHO) "	Par défaut :"
	@$(ECHO) "	    $(ST20TP4_CC2_0_0WRAPPER)"
	@$(ECHO)
#ident	"@(#)./config/stbmips_gcc.def	$Revision: 1.5 $	$Date: 2003/03/19 17:01:29 $	Canal+Technologies"
# STBMIPS_GCC.DEF
#ident	"@(#)./config/stbarm251.def	$Revision: 1.12 $	$Date: 2004/05/05 09:24:08 $	Canal+Technologies"
# STBARM251.DEF
$(eval $(call target_begin,bincptech))
$(eval $(call target_local,bincptech))
__USERTARGETS += bincptech
description.bincptech ::
	@$(ECHO) "bincptech :"
	@$(ECHO) "	generation du binaire bincptech (arm251)"
	@$(ECHO)
#ident	"@(#)./config/stbst40_cc3_0_3.def	$Revision: 1.2 $	$Date: 2006/01/23 14:26:57 $	NDS"
# STBST40_CC3_0_3.DEF
#ident	"@(#)./config/stbst40_cc5_0_0.def	$Revision: 1.1 $	$Date: 2006/02/21 16:25:27 $	NDS France Technologies"
-include $(ROOT_1)/config/stbst40_cc5_0_0-$(DLITYPE).def
# STBST40_CC5_0_0.DEF
#ident	"@(#)./config/stbst40_cc5_1_0.def	$Revision: 1.1 $	$Date: 2006/10/17 14:36:03 $	NDS France Technologies"
-include $(ROOT_1)/config/stbst40_cc5_1_0-$(DLITYPE).def
# STBST40_CC5_1_0.DEF
#ident	"@(#)./config/mhwdbug.def	$Revision: 1.5 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/java.def	$Revision: 1.10 $	$Date: 2003/09/22 13:18:22 $	Canal+Technologies"
ifeq	(LINUX,$(HOSTARCH))
JAVACDIR=	/opt/mercure/j2sdk1.3.1/bin/
endif
ifeq	(WINNT,$(HOSTARCH))
JAVACDIR=	/opt/mercure/j2sdk1.3.1/bin/
endif
ifeq	(SOLARIS,$(HOSTARCH))
JAVACDIR=	/opt/softs/tools/others/jdk/1.3.1/bin/
endif
_BOOTCLASSPATH=	$(PROJECTBOOTCLASSPATH) $(MYBOOTCLASSPATH)
_CLASSPATH=	$(PROJECTCLASSPATH) $(MYCLASSPATH)
_SOURCEPATH=	$(PROJECTSOURCEPATH) $(MYSOURCEPATH)
JAVACFLAGS=	$(PROJECTJAVACFLAGS) $(MYJAVACFLAGS)
PROJECTJAVACFLAGS=	-target 1.1 -g
#ident	"@(#)MHEDLI/config/hds.def	$Revision: 1.5 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)MLI/config/mli.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)DSKOS/config/dskos.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)MHWGRL/config/mhwgrl.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/mhwregex.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/mhwnal.def	$Revision: 1.7 $	$Date: 2005/08/12 08:50:54 $	Canal+Technologies"
#ident	"@(#)./config/mhwusb.def	$Revision: 1.1 $	$Date: 2004/08/18 09:59:17 $	NDS Technologies"
#ident	"@(#)./config/vfsal.def	$Revision: 1.1 $	$Date: 2005/02/10 10:54:47 $	NDS France Technologies"
#ident	"@(#)./config/eapg.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/caskpl.def	$Revision: 1.2 $	$Date: 2004/02/05 15:29:47 $	Canal+Technologies"
#ident	"@(#)./config/build-big-lib.def	$Revision: 1.1 $	$Date: 2004/06/09 13:28:31 $	Canal+Technologies"
$(eval $(call target_begin,buildbiglib))
$(eval $(call target_local,buildbiglib))
__USERTARGETS += buildbiglib
# Suppression des librairies lint qui ont un mauvais format
# Suppression des librairies lint qui ont un mauvais format
# Fin de nolint.def
# Les macros specifiques au projet
#ident	"@(#)config/macros.def	$Revision: 1.8 $	$Date: 2003/03/19 17:01:29 $	Canal+Technologies"
$(eval $(call target_local,livraison))
livraison.local::
	$(__LOOPMAKE) install ROOT_INSTALL=$(ROOT_LIVRAISON)
# Installation de scripts. Il se peut que la macro soit déjà définie
# dans les templates de Smake.
# Définition des macros de génération de modules noyau pour LINUX (i386)
# ----------------------------------------------------------------------
#ident	"@(#)config/macros-java.def	$Revision: 1.22 $	$Date: 2005/03/09 09:45:45 $	Canal+Technologies"
$(eval $(call target_begin,cleanclass))
$(eval $(call target_local,cleanclass))
__USERTARGETS += cleanclass
$(eval $(call target_begin,java))
$(eval $(call target_local,java))
__USERTARGETS += java
description.cleanclass ::
	@$(ECHO) "cleanclass :"
	@$(ECHO) "	effacement des .class, des stubs et des VolumeRom"
	@$(ECHO)
description.java ::
	@$(ECHO) "java :"
	@$(ECHO) "	generation des .class a partir des .java"
	@$(ECHO)
local-java ::
	@true
# Quelques modifications temporaires liees aux differentes architectures
ifeq	(LINUX,$(THIS_OS))
LIBTERMLIB=
LIBTERMLIB.LN=
TSORT=	/bin/cat
LORDER=	/bin/echo
TOUCH=	/bin/touch
endif
# Definition des paths de recherche des includes
# On réécrit la macro HDRFLAGS pour inclure (à cause de ST40) les
# d'inclusion système à la fin
# ----------------------------------------------------------------
# Dans le cas de Philips/MHOK, on modifie le chemin du compilateur
# ----------------------------------------------------------------
ifneq	(,$(ST20TP4PHILIPS))
ST20TP4ROOT=	/opt/mercure/stm/ST20R1.9.6-P6-MHOK-P6
ST20TP4_ROOT=	$(ST20TP4ROOT)
endif
# Inclusion et définitions de ce qui va bien pour les differents projets
# CUSTOM _DOIT_ être écrasée par les différents fichiers de projets
CUSTOM=	generic
ifneq	(,$(SM3PROJ))
PROJ=	$(SM3PROJ)
endif
#ident       "@(#)MHEDLI/config/DIRECTV.def  $Revision: 1.4 $        $Date: 2004/01/23 15:58:12 $    Canal+Technologies"
ifneq   (,$(filter DIRECTV,$(SM3PROJ)))
CUSTOM= directv
_DIRECTV=	1
PROJECTCPPFLAGS+=       -DSM3PROJ=DIRECTV -DDIRECTV=1
endif
#ident       "@(#)./config/G2NG.def	$Revision: 1.1 $	$Date: 2004/02/05 15:27:31 $	NDS"
ifneq   (,$(filter G2NG,$(SM3PROJ)))
CUSTOM= g2ng
_G2NG=	1
PROJECTCPPFLAGS+=       -DSM3PROJ=G2NG -DG2NG=1
endif
#ident	"@(#)MHEDLI/config/REDUCEDMHOKRANGE.def	$Revision: 1.1 $	$Date: 2005/06/24 10:00:05 $	NDS France Technologies"
ifneq	(,$(filter REDUCEDMHOKRANGE,$(SM3PROJ)))
CUSTOM=	reducedmhokrange
_REDUCEDMHOKRANGE=	1
PROJECTCPPFLAGS+=	-DSM3PROJ=REDUCEDMHOKRANGE -DREDUCEDMHOKRANGE=1
PROJECTCPPFLAGS+=	-DDIRECTV=1
endif
#ident       "@(#)MHEDLI/config/CMA.def  $Revision: 1.2 $        $Date: 2005/01/21 16:09:30 $    Canal+Technologies"
ifneq   (,$(filter CMA,$(SM3PROJ)))
CUSTOM= cma
_CMA=1
PROJECTCPPFLAGS+=       -DSM3PROJ=CMA -DCMA=1
endif
#ident       "@(#)MHEDLI/config/DCS.def  $Revision: 1.1 $        $Date: 2005/01/21 16:09:30 $    Canal+Technologies"
ifneq   (,$(filter DCS,$(SM3PROJ)))
CUSTOM= dcs
_DCS=1
PROJECTCPPFLAGS+=       -DSM3PROJ=DCS -DDCS=1
endif
#ident       "@(#)MHEDLI/config/DCSST.def  $Revision: 1.1 $        $Date: 2006/01/09 15:13:31 $    Canal+Technologies"
ifneq   (,$(filter DCSST,$(SM3PROJ)))
CUSTOM= dcs_st
_DCSST=1
PROJECTCPPFLAGS+=       -DSM3PROJ=DCSST -DDCSST=1
endif
#ident       "@(#)MHEDLI/config/CMA.def  $Revision: 1.1 $        $Date: 2006/01/09 15:13:31 $    Canal+Technologies"
ifneq   (,$(filter MHPST,$(SM3PROJ)))
CUSTOM= mhpst
_MHPST=1
PROJECTCPPFLAGS+=       -DSM3PROJ=MHPST -DMHPST=1
endif
#ident       "@(#)MHEDLI/config/CMA.def  $Revision: 1.1 $        $Date: 2006/01/12 17:41:28 $    Canal+Technologies"
ifneq   (,$(filter COMBO,$(SM3PROJ)))
CUSTOM= combo
_COMBO=1
PROJECTCPPFLAGS+=       -DSM3PROJ=COMBO -DCOMBO=1
endif
#ident       "@(#)MHEDLI/config/OCAP.def  $Revision: 1.1 $        $Date: 2006/01/12 17:41:28 $    Canal+Technologies"
ifneq   (,$(filter OCAP,$(SM3PROJ)))
CUSTOM= ocap
_OCAP=1
PROJECTCPPFLAGS+=       -DSM3PROJ=OCAP -DOCAP=1
endif
#ident       "@(#)MHEDLI/config/CMA.def  $Revision: 1.1 $        $Date: 2006/02/23 16:52:23 $    Canal+Technologies"
ifneq   (,$(filter ASTRO,$(SM3PROJ)))
CUSTOM= astro
_ASTRO=1
PROJECTCPPFLAGS+=       -DSM3PROJ=ASTRO -DASTRO=1
endif
#ident       "@(#)MHEDLI/config/ASTRODCS.def  $Revision: 1.1 $        $Date: 2006/02/23 16:52:23 $    Canal+Technologies"
ifneq   (,$(filter ASTRODCS,$(SM3PROJ)))
CUSTOM= astrodcs
_ASTRODCS=1
PROJECTCPPFLAGS+=       -DSM3PROJ=ASTRODCS -DASTRODCS=1
endif
ifneq   (,$(filter CMPS,$(SM3PROJ)))
CUSTOM= cmps
_CMPS=	1
PROJECTCPPFLAGS+=       -DSM3PROJ=CMPS -DCRYPTO_CMPS=1
endif
#ident       "@(#)config/FAKE.def  $Revision: 1.1 $        $Date: 2006/03/06 14:58:40 $    Canal+Technologies"
ifneq   (,$(filter FAKE,$(SM3PROJ)))
CUSTOM= fake
_FAKE=1
PROJECTCPPFLAGS+=       -DSM3PROJ=FAKE -DFAKE=1
endif
CPPFLAGS+=      $(PROJECTCPPFLAGS)
CUSTOM_INSTALL=	$(CUSTOM)
# les flags d'installation pour les installations
INSTALL_GROUP=		-g mercadm
INST_OBJFLAGS=		$(INSTALL_GROUP) -m 755
INST_SCRIPTSFLAGS=	$(INSTALL_GROUP) -m 755
INST_BINFLAGS=		$(INSTALL_GROUP) -m 755
INST_SCRIPTFLAGS=	$(INSTALL_GROUP) -m 755
INST_LIBFLAGS=		$(INSTALL_GROUP) -m 644
INST_INCFLAGS=		$(INSTALL_GROUP) -m 644
INST_LINTLIBFLAGS=	$(INSTALL_GROUP) -m 644
INST_MANFLAGS=		$(INSTALL_GROUP) -m 644
# Definitions relatives a l'installation

ifeq (,$(__NOINSTALL))
__CHECKINSTALL=	1
endif
TOPROOT=	$(ROOT_1)
ROOT_LIVRAISON=   $(RACINE_INSTALL)/mercure$(EXTENSION_INSTALL)/mhedli/$(VERSION)/$(DIRARCH)/$(CUSTOM)
ROOT_INTEGRATION=   $(TOPROOT)/installation/$(CURDIR)
ROOT_INSTALL=	$(ROOT_LIVRAISON)
BINDIR= 		$(ROOT_INSTALL)/bin
OTHERSDIR=		$(ROOT_INSTALL)/others
SCRIPTSDIR=		$(ROOT_INSTALL)/scripts
ETCDIR= 		$(ROOT_INSTALL)/etc
LIBDIR= 		$(ROOT_INSTALL)/lib
LINTLIBDIR=		$(ROOT_INSTALL)/lib/lint
MANDIR= 		$(ROOT_INSTALL)/man
INCLUDEDIR=		$(ROOT_INSTALL)/h
DOCDIR= 		$(ROOT_INSTALL)/doc
APPDEFAULTS=		$(ROOT_INSTALL)/app-defaults
PRIVATE_TEMPLATES=	$(ROOT_INSTALL)/private/templates
PRIVATE_EXAMPLES=	$(ROOT_INSTALL)/private/examples
PRIVATE_SCRIPTS=	$(ROOT_INSTALL)/private/scripts
# La customisation par defaut est faite pour generic
#		Pour generer une application dediee a un autre client :
#		gmake xxx CUSTOM=<client> [g2, jupiter, etc.]
# CUSTOM=		generic
# Fin de projet.def
# End /cygdrive/e/IPStack/NET/config/projet.def - 1
# Variable définissant la racine MHWNETWORK
ROOT_MHWNETWORK=	$(ROOT_0)
#ident	"@(#)MHWNETWORK/config/mhwnetwork-versions.def	$Revision: 1.54 $	$Date: 2006/12/15 10:55:39 $	Canal+Technologies"
VERSION_MHWNETWORK=	3.6.0
VERSIONmhok=		2.1.4
VERSIONmhedli=		2.0.7
VERSIONmhwmemory=	1.0.13
VERSIONdbug=		1.29
MODEmhedli      = release
MODEmhok        = release
MODEmhwmemory   = debug
MODEmhwdhcp   = debug
CUSTOMmhwmemory=directv
CUSTOMmhedli   =directv
CUSTOMmhok     =generic
CUSTOMdbug     =generic
ifeq	(OS21,$(CPU_OS))
CUSTOMmhedli=generic
CUSTOMmhwmemory=generic
endif
_STBSLISTEEXPORTS=	$(_STBSLISTEEXPORTS_DTV)
VERSIONstbs=	4.0.0
VERSION_LIVRAISON_TMM=TMM146
VERSION_LIVRAISON_DLI_PHILIPS=MHPTF3-V5.4
VERSION_LIVRAISON_DLI_THOMSON=
VERSION_LIVRAISON_DLI_HUMAX=
VERSION_LIVRAISON_DLI_Orbit=
VERSION_LIVRAISON_DLI_BGCTV=
VERSION_LIVRAISON_DLI_THOMSON-SOGE=THOMSON-SOGE-V5.51
ifeq	(ST20TP4_CC2_0_0,$(CPU_OS))
VERSION_LIVRAISON_DLI_MANGO=mango_Topaz712
endif
ifeq	(ST20TP4,$(CPU_OS))
VERSION_LIVRAISON_DLI_MANGO=mango-thomson-PARISv6.5-NTSC
endif
#ident	"@(#)MHWNETWORK/config/mhwnetwork-local.def	$Revision: 1.16 $	$Date: 2006/08/22 16:43:24 $	NDS France"
VERSIONLIBMHWNETWORK=		$(VERSION_MHWNETWORK)
ROOT_MHWNETWORK=	$(ROOT_0)
DIRMHWNETWORK=	$(ROOT_MHWNETWORK)
DIRLIBMHWNET=           $(DIRMHWNETWORK)/librairies/mhwcore/net/$(CURDIR)
LIBMHWNET=              $(STATIC) -L$(DIRLIBMHWNET) -lmhwnet
LIBMHWNET.LN=           $(DIRLIBMHWNET)/llib-lmhwnet.ln
PROTOMHWNET=            $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnet.h
DATAMHWNET=             $(DIRMHWNETWORK)/$(CURDIR)/datamhwnet.h
SO.mhwnet=              $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETINET=       $(DIRMHWNETWORK)/librairies/mhwcore/netinet/$(CURDIR)
LIBMHWNETINET=          $(STATIC) -L$(DIRLIBMHWNETINET) -lmhwnetinet
LIBMHWNETINET.LN=       $(DIRLIBMHWNET)/llib-lmhwnet.ln
PROTOMHWNETINET=        $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetinet.h
DATAMHWNETINET=         $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetinet.h
SO.mhwnetinet=          $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETMHWCORE=		$(DIRMHWNETWORK)/librairies/mhwcore/$(CURDIR)
LIBMHWNETMHWCORE=			$(STATIC) -L$(DIRLIBMHWNETMHWCORE) -lmhwnetmhwcore
LIBMHWNETMHWCORE.LN=		$(DIRLIBMHWNETMHWCORE)/llib-lmhwnetmhwcore.ln
PROTOMHWNETMHWCORE=			$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetmhwcore.h
DATAMHWNETMHWCORE=			$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetmhwcore.h
SO.mhwnetmhwcore=			$(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETINIT=       $(DIRMHWNETWORK)/librairies/netinit/$(CURDIR)
LIBMHWNETINIT=          $(STATIC) -L$(DIRLIBMHWNETINIT) -lmhwnetinit
LIBMHWNETINIT.LN=       $(DIRLIBMHWNETINIT)/llib-lmhwnetinit.ln
PROTOMHWNETINIT=        $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetinit.h
DATAMHWNETINIT=         $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetinit.h
SO.mhwnetutilnet=       $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETPORT=          $(DIRMHWNETWORK)/librairies/port/$(CURDIR)
LIBMHWNETPORT=             $(STATIC) -L$(DIRLIBMHWNETPORT) -lmhwnetport
LIBMHWNETPORT.LN=          $(DIRLIBMHWNETPORT)/llib-lmhwnetport.ln
PROTOMHWPORT=           $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetport.h
DATAMHWPORT=            $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetport.h
SO.mhwnetport=          $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETPORTMHW=			$(DIRMHWNETWORK)/librairies/port/mhw/$(CURDIR)
LIBMHWNETPORTMHW_COMMON=		$(STATIC) -L$(DIRLIBMHWNETPORTMHW) -lmhwnetportmhw_common
LIBMHWNETPORTMHW_COMMON.LN=		$(DIRLIBMHWNETPORTMHW)/llib-lmhwnetportmhw_common.ln
PROTOMHWPORTMHW_COMMON=			$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportmhw_common.h
DATAMHWPORTMHW_COMMON=			$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportmhw_common.h
SO.mhwnetportmhw_common=		$(VERSIONLIBMHWNETWORK)
LIBMHWNETPORTMHW_MDM=			$(STATIC) -L$(DIRLIBMHWNETPORTMHW) -lmhwnetportmhw_mdm
LIBMHWNETPORTMHW_MDM.LN=		$(DIRLIBMHWNETPORTMHW)/llib-lmhwnetportmhw_mdm.ln
PROTOMHWPORTMHW_MDM=			$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportmhw_mdm.h
DATAMHWPORTMHW_MDM=				$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportmhw_mdm.h
SO.mhwnetportmhw_mdm=			$(VERSIONLIBMHWNETWORK)
LIBMHWNETPORTMHW_NOMDM=			$(STATIC) -L$(DIRLIBMHWNETPORTMHW) -lmhwnetportmhw_nomdm
LIBMHWNETPORTMHW_NOMDM.LN=		$(DIRLIBMHWNETPORTMHW)/llib-lmhwnetportmhw_nomdm.ln
PROTOMHWPORTMHW_NOMDM=			$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportmhw_nomdm.h
DATAMHWPORTMHW_NOMDM=			$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportmhw_nomdm.h
SO.mhwnetportmhw_nomdm=			$(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETPORTLINUX=     $(DIRMHWNETWORK)/librairies/port/linux/$(CURDIR)
LIBMHWNETPORTLINUX=        $(STATIC) -L$(DIRLIBMHWNETPORTLINUX) -lmhwnetportlinux
LIBMHWNETPORTLINUX.LN=     $(DIRLIBMHWNETPORTLINUX)/llib-lmhwnetportlinux.ln
PROTOMHWPORTLINUX=      $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportlinux.h
DATAMHWPORTLINUX=       $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportlinux.h
SO.mhwnetportlinux=     $(VERSIONLIBMHWNETWORK)
LIBMHWNETPORTLINUX_NOMDM=			$(STATIC) -L$(DIRLIBMHWNETPORTLINUX) -lmhwnetportlinux_nomdm
LIBMHWNETPORTLINUX_NOMDM.LN=		$(DIRLIBMHWNETPORTLINUX)/llib-lmhwnetportlinux_nomdm.ln
PROTOMHWPORTLINUX=				$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportlinux.h
DATAMHWPORTLINUX=				$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportlinux.h
SO.mhwnetportlinux_nomdm=		$(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETUTIL=          $(DIRMHWNETWORK)/librairies/util/$(CURDIR)
LIBMHWNETUTIL=             $(STATIC) -L$(DIRLIBMHWNETUTIL) -lmhwnetutil
LIBMHWNETUTIL.LN=          $(DIRLIBMHWNETUTIL)/llib-lmhwnetutil.ln
PROTOMHWUTIL=           $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetutil.h
DATAMHWUTIL=            $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetutil.h
SO.mhwnetutil=          $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETUTILNET=       $(DIRMHWNETWORK)/librairies/util/net/$(CURDIR)
LIBMHWNETUTILNET=          $(STATIC) -L$(DIRLIBMHWNETUTILNET) -lmhwnetutilnet
LIBMHWNETUTILNET.LN=       $(DIRLIBMHWNETUTILNET)/llib-lmhwnetutilnet.ln
PROTOMHWUTILNET=        $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetutilnet.h
DATAMHWUTILNET=         $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetutilnet.h
SO.mhwnetutilnet=       $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETUTILHASH=    $(DIRMHWNETWORK)/librairies/util/hash/$(CURDIR)
LIBMHWNETUTILHASH=       $(STATIC) -L$(DIRLIBMHWNETUTILHASH) -lmhwnetutilhash
LIBMHWNETUTILHASH.LN=    $(DIRLIBMHWNETUTILHASH)/llib-lmhwnetutilhash.ln
PROTOMHWUTILHASH=        $(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetutilhash.h
DATAMHWUTILHASH=         $(DIRMHWNETWORK)/$(CURDIR)/datamhwnetutilhash.h
SO.mhwnetutilhash=       $(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETPPPD=		$(DIRMHWNETWORK)/librairies/pppd/$(CURDIR)
LIBMHWNETPPPD=		$(STATIC) -L$(DIRLIBMHWNETPPPD) -lmhwnetpppd
LIBMHWNETPPPD.LN=		$(DIRLIBMHWNETPPPD)/llib-lmhwnetpppd.ln
PROTOMHWPPPD=		$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetpppd.h
DATAMHWPPPD=		$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetpppd.h
SO.mhwnetpppd=		$(VERSIONLIBMHWNETWORK)
DIRLIBMHWNETETHERNET=		$(DIRMHWNETWORK)/librairies/port/mhw/$(CURDIR)
LIBMHWNETETHERNET=			$(STATIC) -L$(DIRLIBMHWNETETHERNET) -lmhwnetportmhw_ethernet
LIBMHWNETETHERNET.LN=		$(DIRLIBMHWNETETHERNET)/llib-lmhwnetportmhw_ethernet.ln
PROTOMHWETHERNET=			$(DIRMHWNETWORK)/$(CURDIR)/protofmhwnetportmhw_ethernet.h
DATAMHWETHERNET=			$(DIRMHWNETWORK)/$(CURDIR)/datamhwnetportmhw_ethernet.h
SO.mhwnetportmhw_ethernet=	$(VERSIONLIBMHWNETWORK)
DIRLIBMHWDRVETHERNET=		$(DIRMHWNETWORK)/librairies/port/eth_smc91093/$(CURDIR)
LIBMHWDRVETHERNET=		$(STATIC) -L$(DIRLIBMHWDRVETHERNET) -ldrv_eth_smc91093
LIBMHWDRVETHERNET.LN=		$(DIRLIBMHWDRVETHERNET)/llib-ldrv_eth_smc91093.ln
PROTOMHWDRVETHERNET=		$(DIRMHWNETWORK)/$(CURDIR)/protofdrv_eth_smc91093.h
DATAMHWDRVETHERNET=			$(DIRMHWNETWORK)/$(CURDIR)/datadrv_eth_smc91093.h
SO.drv_eth_smc91093=		$(VERSIONLIBMHWNETWORK)
DIRLIBMHWZAPPER=       $(DIRMHWNETWORK)/librairies/zappeur/$(CURDIR)
LIBMHWZAPPER=          $(STATIC) -L$(DIRLIBMHWZAPPER) -lmhw_zapper
LIBMHWZAPPER.LN=       $(DIRLIBMHWNET)/llib-lmhw_zapper.ln
PROTOMHWZAPPER=        $(DIRMHWNETWORK)/$(CURDIR)/protofmhw_zapper.h
DATAMHWZAPPER=         $(DIRMHWNETWORK)/$(CURDIR)/datamhw_zapper.h
SO.mhw_zapper=          $(VERSIONLIBMHWNETWORK)
LIBMHWNETWORK=					\
	$(LIBMHWNETINIT)			\
	$(LIBMHWNETINET)			\
	$(LIBMHWNET)				\
	$(LIBMHWNETPORT)			\
	$(LIBMHWNETPORTMHW_COMMON)	\
	$(LIBMHWNETMHWCORE)			\
	$(LIBMHWNETUTILNET)			\
	$(LIBMHWNETUTIL)			\
	$(LIBMHWNETUTILHASH)
VERSION=$(VERSION_MHWNETWORK)
# Les chemins d'inclusion
INC_ROOT_MHWNETWORK=	-I$(ROOT_MHWNETWORK)/h -I$(ROOT_MHWNETWORK)/$(CURDIR)
INC_ROOT=		          $(INC_ROOT_MHWNETWORK)
# Pour le Preprocesseur
# le mode strict de gcc
GCC_STRICT_FLAGS=-Wall -Wmissing-prototypes -Wshadow -Wpointer-arith
# -Wall -Wmissing-prototypes -Wshadow -Wpointer-arith -Wcast-qual -Wcast-align -Wconversion
CC_STRICT_FLAGS=	$(GCC_STRICT_FLAGS)
ifeq	(ST20TP4,$(CPU_OS))
CC_STRICT_FLAGS=
endif
ifeq (ST20TP4_CC2_0_0,$(CPU_OS))
CC_STRICT_FLAGS=
LIBPTHREAD=
ST20TP4_WRAPPER=
ST20TP4_CC2_0_0_WRAPPER=
ST20TP4_ROOT=/opt/softs/compilers/st/st20/dcu2.1.2.p2.mhok
ST20TP4_CC2_0_0_ROOT=/opt/softs/compilers/st/st20/dcu2.1.2.p2.mhok
ST20TP4_ROOT=/opt/softs/compilers/st/st20/dcu2.1.2.1
ST20TP4_CC2_0_0_ROOT=/opt/softs/compilers/st/st20/dcu2.1.2.1
COMMON_DEFS+=	\
	-falign 1 -Os -fspace -ftime
endif
ifeq (ST20TP4_CC2_4_0,$(CPU_OS))
CC_STRICT_FLAGS=
endif
ifeq     (SOLARIS2_SPARC,$(CPU_OS))
CC=/opt/softs/workshop/1.1/bin/gcc
endif
NOSTDINC=
COMMON_DEFS= 					\
	-DWIN_PPP 					\
	-DUSE_MHEDLI_TIMEOUT		\
	-DTEST_TRACES				\
	-DMBUF_PREMIERE_LOOP		\
	-DOPTIMIZED_MEMCPY=1		\
	-DNEW_CHUNK_API=1			\
	-DCHUNK_CALLBACK=1			\
	-DUSE_TCPIP_STACK=1			\
      -DICMPPRINTFS \
	-DNET_DEBUG
ifeq	(LINUX,$(THIS_OS))
COMMON_DEFS+=					\
	-DWITHOUT_MEMORY_MANAGER	\
	-DLINUX_PORT
MYCCFLAGS+=	\
	$(NOSTDINC)
endif
ifeq	(OS21,$(CPU_OS))
COMMON_DEFS+= \
	-DWITHOUT_MEMORY_MANAGER
MYCCFLAGS+=	\
	$(NOSTDINC)
endif
ifeq    (CROSSNT,$(CPU_OS))
MYCCFLAGS+= \
	-DBREAKPOINT
endif
ifeq	(ST20TP4,$(CPU_OS))
COMMON_DEFS+=	\
	-falign 1
endif
ifeq	(ST20TP4_CC2_0_0,$(CPU_OS))
COMMON_DEFS+=	\
	-falign 1
endif
MYCPPFLAGS+=	        \
	$(COMMON_DEFS)      \
	-D__STDC__        \
	-D_GENERE_MHWNETWORK\
	-D_KERNEL		    \
	-D__BSD_VISIBLE		\
	-DINET			    \
	-D__FreeBSD__=4		\
	-D_MHW_MAXFILES=64	\
	-DNO_AUTH_FILES		\
	-DROUTING_TABLE		\
	-DPORTABLE_CKSUM=1
# Definitions relatives a l'installation
TOPROOT=        $(ROOT_0)
ROOT_LIVRAISON=   $(RACINE_INSTALL)/mercure$(EXTENSION_INSTALL)/mhwnetwork/$(VERSION)/$(DIRARCH)/$(CUSTOM)/$(MODE_INSTALL)
ROOT_INSTALL=   $(ROOT_LIVRAISON)
# Fin de projet.def
##########################################
#	 Partie cree a partir du fichier    #
#		Smakefile local 	    #
##########################################
__IGNORE_SMAKEFILE=0
ifneq (1,$(__IGNORE_SMAKEFILE))
#
#ident      "@(#)MHWNETWORK/h/netinet/h/mhwcore/netinet/Smakefile	$Revision: 1.2 $	$Date: 2006/07/03 13:25:40 $	Canal+Technologies"
#
SFI=				\
	if_atm.h 		\
	if_ether.h 		\
	if_fddi.h 		\
	in.h 			\
	in_systm.h 		\
	in_var.h 		\
	ip_dummynet.h 	\
	ip_fw.h 		\
	ip.h 			\
	ip_mroute.h 	\
	tcp.h			\
	icmp_var.h		\
	igmp.h			\
	igmp_var.h		\
	ip_icmp.h
SFL=	\
	in_hostcache.h	\
	in_pcb.h	\
	ip_encap.h	\
	ip_flow.h	\
	ipprotosw.h	\
	ip_var.h	\
	tcp_debug.h	\
	tcp_fsm.h	\
	tcpip.h		\
	tcp_seq.h	\
	tcp_timer.h	\
	tcp_var.h	\
	udp.h		\
	udp_var.h

ifeq (,$(__NOINSTALL))
ifneq (,$(strip $(SFI)))
checkinstall.local :: $(SFI)
	@$(MESSAGE) Verification lettres cles dans $(SFI)
	@$(WHAT) $(SFI) >install.report 2>&1; true
	@{\
	        $(GREP) '%[A-Z]%' install.report >/dev/null 2>&1 ||\
	        $(GREP) '\$$[A-Za-z][A-Za-z]*\$$' install.report >/dev/null 2>&1;\
	} &&\
	{ $(MESSAGE) "---" lettres cles de $(SFI) incorrectes; exit 1; } ||\
	exit 0

install.local :: $(SFI)
	$(MKDIRHIER) $(MKDIRHIERFLAGS) $(INCLUDEDIR)/mhwcore/netinet 2>/dev/null; true
	$(INSTALLER) $(INSTALLERFLAGS) $(INST_INCFLAGS) $^ $(INCLUDEDIR)/mhwcore/netinet

uninstall.local ::
	$(RM) $(RMFLAGS) $(foreach f,$(SFI),$(INCLUDEDIR)/mhwcore/netinet/$(notdir $(f)))
endif
endif

all.local :: $(SFI) $(SFL)

extraction_source.local :: $(SFI) $(SFL)


print.local :: h.print

h.print :: $(SFI) $(SFL)
ifneq (,$(filter-out %.c,$(SFI) $(SFL)))
	$(PRINT) $(PRINTFLAGS) $(filter-out %.c,$(^)) /dev/null \
	 | $(SPOOL) $(SPOOLFLAGS)
endif
ifneq (,$(filter %.c,$(SFI) $(SFL)))
	$(PRETTY) $(PRETTYFLAGS) $(filter %.c,$(^)) /dev/null \
	 | $(PRINT) $(PRINTFLAGS) \
	 | $(SPOOL) $(SPOOLFLAGS)
endif
	@$(TOUCH) $(TOUCHFLAGS) h.print
endif
##########################################
#	Partie finale pour tout makefile    #
##########################################
verify :: lint.local cflow.local check.local inspect.local sim.local
	@$(MESSAGE) "	->" verify done
description.verify ::
	@/bin/true
.PHONY : verify
Makefiles :: Makefiles.local
	@$(MESSAGE) "	->" Makefiles done
description.Makefiles ::
	@$(ECHO) "Makefiles :"
	@$(ECHO) "	lance le regeneration des GNUmakefiles en evitant une regeneration"
	@$(ECHO) "	complete ulterieure des produits de generation"
	@$(ECHO)
.PHONY : Makefiles
Makefiles.local :: Makefile
.PHONY : Makefiles.local
GNUmakefile ::		\
	$(SM3LIBDIR)/Smakefile.tmpl	\
	$(SM3LIBDIR)/architectures.def	\
	$(SM3LIBDIR)/commandes.def	\
	$(SM3LIBDIR)/commandesHostSOLARIS.def	\
	$(SM3LIBDIR)/commandesHostLINUX.def	\
	$(SM3LIBDIR)/commandesHostWINNT.def	\
	$(SM3LIBDIR)/commandesMakeDepend.def	\
	$(SM3LIBDIR)/commandesSOLARIS.def	\
	$(SM3LIBDIR)/commandesLINUX.def	\
	$(SM3LIBDIR)/commandesST40.def	\
	$(SM3LIBDIR)/commandesST20TP4.def	\
	$(SM3LIBDIR)/commandesST20TP4_2X.def	\
	$(SM3LIBDIR)/commandesST20TP4_CC2_0_0.def	\
	$(SM3LIBDIR)/commandesST20TP4_CC2_4_0.def	\
	$(SM3LIBDIR)/commandesMULTI405.def	\
	$(SM3LIBDIR)/commandesDCU_1_6.def	\
	$(SM3LIBDIR)/commandesOS21.def	\
	$(SM3LIBDIR)/commandesST40_CC1_0_0.def	\
	$(SM3LIBDIR)/commandesST40_CC1_0_1.def	\
	$(SM3LIBDIR)/commandesST40_CC3_0_0.def	\
	$(SM3LIBDIR)/commandesST40_CC3_0_1.def	\
	$(SM3LIBDIR)/commandesST40_CC3_0_3.def	\
	$(SM3LIBDIR)/commandesST40_CC4_0_0.def	\
	$(SM3LIBDIR)/commandesST40_CC4_1_0.def	\
	$(SM3LIBDIR)/commandesST40_CC5_0_0.def	\
	$(SM3LIBDIR)/commandesSH4LINUX.def	\
	$(SM3LIBDIR)/commandesBCM7038.def	\
	$(SM3LIBDIR)/commandesPPC403.def	\
	$(SM3LIBDIR)/commandesCOLDFIRE.def	\
	$(SM3LIBDIR)/commandesWINNT.def	\
	$(SM3LIBDIR)/commandesCROSSNT.def	\
	$(SM3LIBDIR)/commandesSC2000_LSI4101.def	\
	$(SM3LIBDIR)/commandesSC2000_PRISM_1_8_9.def	\
	$(SM3LIBDIR)/commandesARM920TDMI_ARM25.def	\
	$(SM3LIBDIR)/commandesARM251.def	\
	$(SM3LIBDIR)/commandesWINNT_MSVC.def	\
	$(SM3LIBDIR)/commandesR4100.def	\
	$(SM3LIBDIR)/commandesR4100_35.def	\
	$(SM3LIBDIR)/commandesMIPS_GCC.def	\
	$(SM3LIBDIR)/options.def	\
	$(TOPCONFIG_0)/config/projet.def	\
	$(FULLROOT_1)/config/projet.def	\
	$(FULLROOT_1)/config/versions.def	\
	$(SM3LIBDIR)/install.def	\
	$(SM3LIBDIR)/libSysteme.def	\
	$(FULLROOT_1)/config/systeme.def	\
	$(FULLROOT_1)/config/reuse.def	\
	$(FULLROOT_1)/config/gtk.def	\
	$(FULLROOT_1)/config/mhedli.def	\
	$(FULLROOT_1)/config/cmps-hdvr.def	\
	$(FULLROOT_1)/config/cmps-v0-light.def	\
	$(FULLROOT_1)/config/cmps-v0-full.def	\
	$(FULLROOT_1)/config/cmpsbsp-v0-light.def	\
	$(FULLROOT_1)/config/cmpsbsp-v0-full.def	\
	$(FULLROOT_1)/config/cakernel.def	\
	$(FULLROOT_1)/config/dli.def	\
	$(FULLROOT_1)/config/mhdvr.def	\
	$(FULLROOT_1)/config/hdvrbsp.def	\
	$(FULLROOT_1)/config/mhadi.def	\
	$(FULLROOT_1)/config/mhasa.def	\
	$(FULLROOT_1)/config/mhcunit.def	\
	$(FULLROOT_1)/config/mhok.def	\
	$(FULLROOT_1)/config/mhxfs.def	\
	$(FULLROOT_1)/config/mhvfs.def	\
	$(FULLROOT_1)/config/mhwimgdecoder.def	\
	$(FULLROOT_1)/config/mhwmemory.def	\
	$(FULLROOT_1)/config/mhwnetwork.def	\
	$(FULLROOT_1)/config/mhwdhcp.def	\
	$(FULLROOT_1)/config/sid.def	\
	$(FULLROOT_1)/config/linux.def	\
	$(FULLROOT_1)/config/stb.def	\
	$(FULLROOT_1)/config/stbcrossnt.def	\
	$(FULLROOT_1)/config/stbsid.def	\
	$(FULLROOT_1)/config/stbos21.def	\
	$(FULLROOT_1)/config/stbr4100_35.def	\
	$(FULLROOT_1)/config/stbst20tp4.def	\
	$(FULLROOT_1)/config/stbst20tp4_2x.def	\
	$(FULLROOT_1)/config/stbst20tp4_cc2_0_0.def	\
	$(FULLROOT_1)/config/stbmips_gcc.def	\
	$(FULLROOT_1)/config/stbarm251.def	\
	$(FULLROOT_1)/config/stdst40_cc3_0_3.def	\
	$(FULLROOT_1)/config/stbst40_cc5_0_0.def	\
	$(FULLROOT_1)/config/stbst40_cc5_1_0.def	\
	$(FULLROOT_1)/config/mhwdbug.def	\
	$(FULLROOT_1)/config/java.def	\
	$(FULLROOT_1)/config/hds.def	\
	$(FULLROOT_1)/config/mli.def	\
	$(FULLROOT_1)/config/dskos.def	\
	$(FULLROOT_1)/config/mhwgrl.def	\
	$(FULLROOT_1)/config/mhwregex.def	\
	$(FULLROOT_1)/config/mhwnal.def	\
	$(FULLROOT_1)/config/mhwusb.def	\
	$(FULLROOT_1)/config/vfsal.def	\
	$(FULLROOT_1)/config/eapg.def	\
	$(FULLROOT_1)/config/caskpl.def	\
	$(FULLROOT_1)/config/build-big-lib.def	\
	$(FULLROOT_1)/config/nolint.def	\
	$(FULLROOT_1)/config/macros.def	\
	$(FULLROOT_1)/config/macros-java.def	\
	$(FULLROOT_1)/config/DIRECTV.def	\
	$(FULLROOT_1)/config/G2NG.def	\
	$(FULLROOT_1)/config/REDUCEDMHOKRANGE.def	\
	$(FULLROOT_1)/config/CMA.def	\
	$(FULLROOT_1)/config/DCS.def	\
	$(FULLROOT_1)/config/DCSST.def	\
	$(FULLROOT_1)/config/MHPST.def	\
	$(FULLROOT_1)/config/COMBO.def	\
	$(FULLROOT_1)/config/OCAP.def	\
	$(FULLROOT_1)/config/ASTRO.def	\
	$(FULLROOT_1)/config/ASTRODCS.def	\
	$(FULLROOT_1)/config/CMPS.def	\
	$(FULLROOT_1)/config/FAKE.def	\
	$(TOPCONFIG_0)/config/mhwnetwork-versions.def	\
	$(TOPCONFIG_0)/config/mhwnetwork-local.def	\
	$(TOPCONFIG_0)/h/mhwcore/netinet/Smakefile
	@$(SMAKE) $(SMAKEFLAGS) $(SMAKELOCALFLAGS)
	@-$(RM) $(RMFLAGS) ReDo
.PRECIOUS : GNUmakefile
ifneq (Makefile,GNUmakefile)
Makefile :: GNUmakefile
	@$(MESSAGE) Creation du Makefile
	@$(ECHO) $(ECHOFLAGS) $(__TARGETS) $(patsubst %,%.local,$(__TARGETS)) \
	Makefile GNUmakefile ":__FORCE__\n\t@$(ECHO) $(ECHOFLAGS)" \
	"\">>> utilisez \\\`$(word 1,$(MAKE)) \$$@\\\` la prochaine fois !!! <<<\"\n\t"\
	"@[ -f " GNUmakefile " ] && $(word 1,$(MAKE)) \$$(MFLAGS) \$$@ || $(ECHO) $(ECHOFLAGS) " GNUmakefile " inexistant !!!\n\n__FORCE__:\n"\
	> Makefile
.PRECIOUS : Makefile
endif
clean.local ::
	-$(RM) $(RMFLAGS) *~ *.$(SM3OBJEXT) *.bak core a.out ReDo *.lint *.cflow *.check *.inspect *.sim *.print *.report *.ln Make.depend Make.lint.depend
$(eval $(call target_local,clean))
description.clean ::
	@$(ECHO) "clean :"
	@$(ECHO) "	efface tous les produits de generation sauf ceux lies au java"
	@$(ECHO)
Makefiles.local ::
	@$(TOUCH) $(TOUCHFLAGS) ReDo
$(eval $(call target_local,depend))
description.depend ::
	@$(ECHO) "depend :"
	@$(ECHO) "	generation des dependances (sources C, C++, Fortran)"
	@$(ECHO)
$(eval $(call target_local,all))
description.all ::
	@$(ECHO) "all :"
	@$(ECHO) "	target par defaut a laquelle sont rattachees quelques autres targets"
	@$(ECHO)
$(eval $(call target_local,cleandepend))
description.cleandepend ::
	@$(ECHO) "cleandepend :"
	@$(ECHO) "	effacement des fichiers indiquant les dependances"
	@$(ECHO)
$(eval $(call target_local,cflow))
description.cflow ::
	@$(ECHO) "cflow :"
	@$(ECHO) "	generation du fichier des references croisees d'un ensemble de sources"
	@$(ECHO) "	C. Il faut pour cela que l'outil cflow soit installe"
	@$(ECHO)
$(eval $(call target_local,check))
$(eval $(call target_local,checkinstall))
ifneq (,$(__CHECKINSTALL))
_checkfrominstall : checkinstall.local
else
_checkfrominstall :
endif
$(eval $(call target_local,inspect))
description.inspect ::
	@$(ECHO) "inspect :"
	@$(ECHO) "	outil de mesure de qualite de code. Il faut pour cela que inspect soit"
	@$(ECHO) "	installé"
	@$(ECHO)
$(eval $(call target_local,metrics))
description.metrics ::
	@$(ECHO) "metrics :"
	@$(ECHO) "	outil de mesure de qualite de code. Il faut pour cela que maccabe soit"
	@$(ECHO) "	installé"
	@$(ECHO)
$(eval $(call target_local,install))
description.install ::
	@$(ECHO) "install :"
	@$(ECHO) "	cible regroupant toutes les demandes d'installation. Ces dernieres"
	@$(ECHO) "	apparaissent generalement a travers les appels aux macros de la"
	@$(ECHO) "	famille InstallXXX() dans les Smakefile"
	@$(ECHO)
$(eval $(call target_local,uninstall))
description.uninstall ::
	@$(ECHO) "uninstall :"
	@$(ECHO) "	cible permettant de supprimer au mieux les fichiers installes par"
	@$(ECHO) "	la target install"
	@$(ECHO)
$(eval $(call target_local,lint))
description.lint ::
	@$(ECHO) "lint :"
	@$(ECHO) "	cible permettant de generer les librairies lint. Il faut pour cela"
	@$(ECHO) "	que l'outil lint soit installe."
	@$(ECHO)
$(eval $(call target_local,print))
$(eval $(call target_local,report))
$(eval $(call target_local,sim))
description.sim ::
	@$(ECHO) "sim :"
	@$(ECHO) "	permet de generer un listing de similitudes entre fichiers. Cela permet"
	@$(ECHO) "	notamment de detecter les fichiers ayant ete coupes/copies et ayant"
	@$(ECHO) "	subi des renommages de variables et des reorganisations legeres."
	@$(ECHO) "	Il faut que l'outil sim soit installe"
	@$(ECHO)
$(eval $(call target_local,data))
description.data ::
	@$(ECHO) "data :"
	@$(ECHO) "	permet de generer les fichiers de prototypes des donnees. La generation"
	@$(ECHO) "	de tels fichiers est provoquee par la presences des macros"
	@$(ECHO) "	DataLocal() et DataExport() dans le Smakefile."
	@$(ECHO)
$(eval $(call target_local,proto))
description.proto ::
	@$(ECHO) "proto :"
	@$(ECHO) "	permet de generer les fichiers de prototypes des fonctions, aussi"
	@$(ECHO) "	bien statiques qu'externes. La generation de tels fichiers est"
	@$(ECHO) "	est provoquee par la presences des macros ProtoLocal(), ProtoExport(),"
	@$(ECHO) "	ProtoStatic() dans le Smakefile."
	@$(ECHO)
$(eval $(call target_local,extraction_source))
$(eval $(call target_local,linkproto))
_link_source ::
_Begin : before_everything
ifeq (1,$(MAKELEVEL))
	@$(MESSAGE) "##"
	@$(MESSAGE) "## LANCEMENT DE $(__BUILDERVERSION)"
	@$(MESSAGE) "## SMAKE VERSION: $(SM3VERSION)$(SMAKEVARIANTE)"
	@$(MESSAGE) "##-------------------------------"
	@$(MESSAGE) "## IDENTIFICATION DES TEMPLATES :"
	@$(MESSAGE) "##-------------------------------"
	@$(MESSAGE) "##"
	@$(WHAT) GNUmakefile | $(GREP) -v  GNUmakefile 2>/dev/null  \
\
		| $(SED) -e '/Smakefile[^.]/d' -e '/config/d' | \
\
		while read INFO ;                               \
\
		do		                                \
\
		  $(MESSAGE) "##  $$INFO";                      \
\
		done
	@$(MESSAGE) "##"
	@$(MESSAGE) "##-------------------------------"
	@$(MESSAGE) "##"
	@$(MESSAGE) "## DATE DEBUT	: $(shell date)"
	@$(MESSAGE) "## NOM MACHINE	: $(UNAME_N)"
	@$(MESSAGE) "## TYPE MACHINE	: $(UNAME_M)"
	@$(MESSAGE) "## ARCHITECTURE	: $(CPU_OS)"
	@$(MESSAGE) "## PROCESSEUR	: $(THIS_CPU)"
	@$(MESSAGE) "## FAMILLE OS	: $(THIS_OS)"
	@$(MESSAGE) "## SYST. EXPL.	: $(UNAME_R)"
	@$(MESSAGE) "##"
ifneq (,$(ONLY))
	@$(MESSAGE) "#### ONLY = $(ONLY)"
endif
	@$(MESSAGE) "##"
endif
.PHONY : _Begin
ReDo :	GNUmakefile
	+@$(__LOOPMAKE) clean.local
	@$(TOUCH) $(TOUCHFLAGS) $@
	@$(MESSAGE) ">>>" EXECUTION FORCED in $(PWD) "<<<"
	+@$(__LOOPMAKE) all.local
.PHONY : _End
$(__TARGETS) :: _End
_End :
	@$(MESSAGE) ":::::"  end of $(PWD) "("Lev. $(MAKELEVEL)") :::::"
ifeq (1,$(MAKELEVEL))
	@$(MESSAGE) "##"
	@$(MESSAGE) "## FIN DU LANCEMENT DE GMAKE"
	@$(MESSAGE) "##"
	@$(MESSAGE) "## DATE de FIN	: $(shell date)"
	@$(MESSAGE) "##"
endif
################################################################
#   dependances generees automatiquement par "make depend"	###
################################################################
endif
# NE PAS DETRUIRE CETTE LIGNE NI AJOUTER DE TEXTE EN DESSOUS
