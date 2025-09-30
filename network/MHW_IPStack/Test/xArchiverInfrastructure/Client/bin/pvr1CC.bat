echo on
ccommip.exe %~1 %~2 %~3 -sym=%~6/%~4.dbo -inf=%~6/%~4.inf %~5\%~4.c tmp.s
asmips.exe -elf -b1 %~3 -IC:\Green\mips_16 -r4100 -source=%~5\%~4.c -o %~6/%~4.o tmp.s