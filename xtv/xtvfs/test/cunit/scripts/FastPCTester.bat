@echo off
REM File: FastPCTester.bat   
REM Module: XTVFS testing
REM Assumes you have the original tests.cfg
REM This script runs fast test with various configurations:
REM 	disk based 512
REM 	disk based 4k
REM 	partition based 512
REM If code supports 3 TB:partition based 512
REM 	cluster based with 3 TB disk (emulated)
REM 	cluster based with 3 TB disk (emulated), plus disk filled with 2+ TB of data so tests run with addresses bigger than 2^32.


REM Start by checking if the code supports disks > 2 TB
REM assuming the text is "xsector size [8|4]
REM then the size column is 4. The script would be as follows:
set xsectorSize=0
call run_tests.bat groups/development.grp > 1.log
findstr /I "xsector" 1.log > 2.log
REM change the number after tokens if needed
for /f "tokens=3" %%a in ('findstr /I /V "wrn" 2.log') do set xsectorSize=%%a
echo xsector size=%xsectorSize%
if %xsectorSize% ==  8 (
	echo ====================
	echo 3 TB support enabled
	echo ====================
) else (
	echo =====================
	echo 3 TB support disabled
	echo =====================
)
del 1.log
del 2.log

REM run the test with various configurations
echo test disk-based 512 configuration
call run_tests.bat groups/FastMor1_DiskBased_500Gb.grp > FastPC1_DiskBased.log
copy /y output\xtvfs-Results.xml output\xtvfs-Results_FastPC_1.xml 1>nul
echo test disk-based 4k
call run_tests.bat groups/FastMor2_DiskBased4K_500Gb.grp > FastPC2_DiskBased4K.log
copy /y output\xtvfs-Results.xml output\xtvfs-Results_FastPC_2.xml 1>nul

echo test partion-based 4k
call run_tests.bat groups/FastMor3_PartitionBased_1TB.grp > FastPC3_PartBased.log
copy /y output\xtvfs-Results.xml output\xtvfs-Results_FastPC_3.xml 1>nul
REM run 3 TB tests only if code was compiled properly
if %xsectorSize% ==  8 (
	echo test 3 TB configuration
	call run_tests.bat groups/FastMor4_PartitionBased3TB.grp > FastPC4_3TB.log
	copy /y output\xtvfs-Results.xml output\xtvfs-Results_FastPC_4.xml 1>nul
	echo test 3 TB configuration with 2TB fill
	call run_tests.bat groups/FastMor5_PartitionBased3TB_fill.grp > FastPC5_3TBfill.log
	copy /y output\xtvfs-Results.xml output\xtvfs-Results_FastPC_5.xml 1>nul
)


