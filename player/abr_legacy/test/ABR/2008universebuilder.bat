echo Visual Studio 2008: for that retro feeling

msbuild Consumer.sln /p:configuration=Debug /verbosity:minimal
msbuild Consumer.sln /p:configuration=DebugStl /verbosity:minimal
msbuild Consumer.sln /p:configuration=DebugBoost /verbosity:minimal
msbuild Consumer.sln /p:configuration=Release /verbosity:minimal
msbuild Consumer.sln /p:configuration=ReleaseStl /verbosity:minimal
msbuild Consumer.sln /p:configuration=ReleaseBoost /verbosity:minimal
