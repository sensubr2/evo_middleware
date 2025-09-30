This directory contains copy of some header files from middleware which cannot be
accessed from a clean middleware repo. For example, header files auto-generated
during middleware build process.
For header files which are available from repo, we must still prefer to use the
real ones so header doubles should only be used when accessing real headers is
complicated.

* SHIM header files depend upon 'swconfig.h' which is copied by SHIM makefile as
part of its build process. To avoid complication in adding logic to copy project
specific SHIM config, we keep a copy of the default file from below location.
In the future if there are issues because default config is not suitable for our
testing, then we will need to implement mechanism to pick real project config.

      HDI_CDI_SHIM_2_0/config/DEFAULT_CONFIGURATION_ZAPPER/swconfig_profile_DEFAULT.cfg

