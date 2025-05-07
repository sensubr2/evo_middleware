PROJ_NAME_4_AMS := kuku

ifeq ($(BOXTYPE),dbox)
	PROJ_NAME_4_AMS := $(PROJ_NAME)
else
	# foxtel
	ifneq (,$(filter $(NDS_PLATFORM),fsop fb2op)) 
		PROJ_NAME_4_AMS := foxtel
	else 
		ifeq ($(NDS_PLATFORM),fbop)
			ifeq ($(FXSNT),_foxtel)
				PROJ_NAME_4_AMS := foxtel
			else
				PROJ_NAME_4_AMS := sky_nz
			endif
		else
			ifeq ($(NDS_PLATFORM),zsop)
				PROJ_NAME_4_AMS := sky_nz
			else
				PROJ_NAME_4_AMS := $(PROJ_NAME)
			endif
		endif
	endif
endif

ifeq ($(PROJ_NAME),mor)
	PROJ_NAME_4_AMS := $(CUSTOMER)
	ifneq (,$(filter $(CUSTOMER), DBSZapper DBSPVR  DBSSDPVR))
	    PROJ_NAME_4_AMS := DBS
	endif
	ifeq ($(TARGET), vtppb1)
		PROJ_NAME_4_AMS := ViasatPVR
	endif
	ifneq (,$(filter $(CUSTOMER),AstroDMT AstroHDDVR))
		PROJ_NAME_4_AMS := Astro
	endif
	ifneq (,$(filter $(CUSTOMER),TataSkyZapper TSkyHDPVR TSkyHDZapper))
		PROJ_NAME_4_AMS := TataSky
	endif
	ifneq (,$(filter $(CUSTOMER),ViasatPVR ViasatZapper))
		PROJ_NAME_4_AMS := ViasatPVR
	endif
endif

ifneq (,$(filter $(CUSTOMER),Wenzhou WenzhouZapper WENZHOU))
		PROJ_NAME_4_AMS := Wenzhou
		PROJ_NAME := mor
endif
	
SSF_VERSION := ssf_kuku
# old ssfmngr
ifneq (,$(filter $(PROJ_NAME_4_AMS),DBS DoganXTV BhartiPVR Bharti NewCo directv dogan RomtelZapper hot yes ComcorZapper Astro TataSky Wenzhou ODMZAPPER TrueVision EVOLUTION videocon AJS IB))
	SSF_VERSION :=
endif
# Ghost File like sssmngr
ifneq (,$(filter $(PROJ_NAME_4_AMS),sky_nz foxtel)) 
	SSF_VERSION := ssf_2/
endif
# Permanent solution sssmngr
ifneq (,$(filter $(PROJ_NAME_4_AMS), ViasatPVR all_new_projects)) 
	SSF_VERSION :=
endif
# projects without ssf
ifeq ($(PROJ_NAME_4_AMS), skyit)
	SSF_VERSION :=
endif
### check ssf version ##########################################################
ifeq ($(SSF_VERSION), ssf_kuku)
  $(error you must specify SSF_VERSION:=<ssf_2|nothing, if Permanent solution>)
endif

