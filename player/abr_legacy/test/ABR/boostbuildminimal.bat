echo A %3 version of boost is being compiled in %1
echo The version of the Visual Studio compiler is %2
if EXIST "%1" (
  pushd "%1"

  set BOOST_ROOT="%1"

  if NOT EXIST b2.exe (
    call bootstrap.bat
  )

  b2 link=static threading=multi variant=%3 runtime-link=static toolset=msvc-%2 --with-thread --with-date_time --stagedir="%1"

  popd
) else (
  echo boostbuildminimal.bat : warning : Boost compilation skipped, directory %1 is missing, download and extract boost to %1 to enable automatic boost compilation
)