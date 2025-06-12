@echo off
REM run this from the directory above UnitTests and ComponentTests
REM try to find the right directory
if exist UnitTests goto InTestDir
if exist test\UnitTests cd test && goto InTestDir
if exist ..\test\UnitTests cd ..\test && goto InTestDir
if exist ..\..\test\UnitTests cd ..\..\test && goto InTestDir
REM should be in test directory now
:InTestDir

REM tell the tests we are doing a soak test and they shouldn't ask for input
set SOAK_TEST=1

if not exist UnitTests goto MissingUnitTests
if not exist ComponentTests goto MissingComponentTests

REM set the path to the test executables here
set ExePath=%CD%\..\vs\DebugBoost\11.0

if not exist "%ExePath%\UnitTests.exe" goto MissingUnitTestsExecutable
if not exist "%ExePath%\ComponentTests.exe" goto MissingComponentTestsExecutable

echo Running Soak tests in "%CD%" with executables in "%ExePath%"
for /l %%i in (0, 1, 1000) do (
  echo Round %%i
  pushd UnitTests
    echo Unit Tests
    "%ExePath%\UnitTests.exe" --gtest_output=xml:xml_log%%i > test_log%%i 2>&1 || echo Test failed
  popd
  pushd ComponentTests
    echo Component Tests
    "%ExePath%\ComponentTests.exe" --gtest_output=xml:xml_log%%i > test_log%%i 2>&1 || echo Test failed
  popd
)

goto End

:MissingUnitTests
echo Can't find UnitTests directory
goto End

:MissingComponentTests
echo Can't find ComponentTests directory
goto End

:MissingUnitTestsExecutable
echo Can't find UnitTests.exe in "%ExePath%"
echo Try compiling the VS solution
goto End

:MissingComponentTestsExecutable
echo Can't find ComponentTests.exe in "%ExePath%"
echo Try compiling the VS solution
goto End

:End
