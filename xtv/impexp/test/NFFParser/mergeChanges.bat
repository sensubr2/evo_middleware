REM Usage: mergeChanges.bat "impexp working directory"
REM ---------------------


REM index_converter.c
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\index_converter.cpp  %1\src\index_converter\src\converter\src\index_converter.c

REM index_parser.c
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\index_parser.cpp  %1\src\index_converter\src\parsers\src\index_parser.c

REM pmt_parser.c
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\pmt_parser.cpp  %1\src\index_converter\src\parsers\src\pmt_parser.c

REM parser_gen.c
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\parser_gen.cpp  %1\src\index_converter\src\parsers\src\parser_gen.c

REM pmt_parser.h
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\pmt_parser.h  %1\src\index_converter\inc\pmt_parser.h

REM parser_gen.h
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\parser_gen.h  %1\src\index_converter\inc\parser_gen.h

REM index_parser.h
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\index_parser.h  %1\src\index_converter\inc\index_parser.h

REM index_converter_common.h
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\index_converter_common.h  %1\src\index_converter\inc\index_converter_common.h

REM index_converter.h
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" .\NFFParser\index_converter.h  %1\inc\index_converter.h


REM dynamic view merge
"c:\Program Files\Araxis\Araxis Merge v6.5\merge.exe" %1 O:\yadler_impexp_main\XTV_High_Level_VOB\ImpExp_comp