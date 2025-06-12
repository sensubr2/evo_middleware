#!/bin/sh

echo "Copying files from target/failsafe-reports to target/surefire-reports"
cp --verbose --target-directory=target/surefire-reports target/failsafe-reports/*
exit 0
