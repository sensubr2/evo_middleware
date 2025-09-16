:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                                                                 :
: (C) 2005 NDS Technologies -- a subsidiary of News Corporation   :
:                                                                 :
: file name: XRPCGEN_config.cmd                                   :
: author:    Dooby Harvey                                         :
: purpose:   Configure the variables needed by XRPC Generator     :
:                                                                 :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

:
: Name:    XRPC_PROJECTS_TO_GENERATE
: Purpose: Specifies which XRPC projects you want to generate.
:
: For all projects:  
:	SET XRPC_PROJECTS_TO_GENERATE=all
: For some projects: 
:	SET XRPC_PROJECTS_TO_GENERATE=proj1,proj2,...,projx
:
: Note: Project name (e.g. "proj1") must be compatible with the 
:	input text file. For example, if in the input directory 
:	your file is called "mike.txt", then your project name is 
:	"mike".
SET TEST_TOOL=xapp
SET XRPC_PROJECTS_TO_GENERATE=%TEST_TOOL%_%1

