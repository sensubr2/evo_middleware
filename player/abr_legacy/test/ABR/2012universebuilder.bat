echo Visual Studio 2012 ... cutting edge stuff.

msbuild Consumer_vs12.sln /p:configuration=Debug /verbosity:minimal
msbuild Consumer_vs12.sln /p:configuration=DebugStl /verbosity:minimal
msbuild Consumer_vs12.sln /p:configuration=DebugBoost /verbosity:minimal
msbuild Consumer_vs12.sln /p:configuration=Release /verbosity:minimal
msbuild Consumer_vs12.sln /p:configuration=ReleaseStl /verbosity:minimal
msbuild Consumer_vs12.sln /p:configuration=ReleaseBoost /verbosity:minimal
