@echo off
echo pushd "%~1"
echo "%~2" --gtest_filter="*"
echo popd