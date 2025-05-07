@echo off

echo Renaming all the files.
echo.

ren events-segment0*.zlib events-segment0.zlib
ren events-segment1*.zlib events-segment1.zlib
ren events-segment2*.zlib events-segment2.zlib
ren events-segment3*.zlib events-segment3.zlib

ren eng-strings-segment0*.zlib eng-strings-segment0.zlib
ren eng-strings-segment1*.zlib eng-strings-segment1.zlib
ren eng-strings-segment2*.zlib eng-strings-segment2.zlib
ren eng-strings-segment3*.zlib eng-strings-segment3.zlib

ren hin-strings-segment0*.zlib hin-strings-segment0.zlib
ren hin-strings-segment1*.zlib hin-strings-segment1.zlib
ren hin-strings-segment2*.zlib hin-strings-segment2.zlib
ren hin-strings-segment3*.zlib hin-strings-segment3.zlib

echo Decompressing all the files.
echo.

compress -d events-segment0.zlib events-segment0.db
compress -d events-segment1.zlib events-segment1.db
compress -d events-segment2.zlib events-segment2.db
compress -d events-segment3.zlib events-segment3.db

compress -d eng-strings-segment0.zlib eng-strings-segment0.db
compress -d eng-strings-segment1.zlib eng-strings-segment1.db
compress -d eng-strings-segment2.zlib eng-strings-segment2.db
compress -d eng-strings-segment3.zlib eng-strings-segment3.db

compress -d hin-strings-segment0.zlib hin-strings-segment0.db
compress -d hin-strings-segment1.zlib hin-strings-segment1.db
compress -d hin-strings-segment2.zlib hin-strings-segment2.db
compress -d hin-strings-segment3.zlib hin-strings-segment3.db

echo Number of services present in first event database segment

sqlite3 events-segment0.db "select distinct (e_handle>>19) from Event"
echo.
@sqlite3 events-segment0.db "select count(distinct (e_handle>>19)) from Event"

echo.
echo Number of events present in each event database segment

sqlite3 events-segment0.db "select count(*) from Event"
sqlite3 events-segment1.db "select count(*) from Event"
sqlite3 events-segment2.db "select count(*) from Event"
sqlite3 events-segment3.db "select count(*) from Event"

echo.
echo Number of English Name strings present in each string segment

sqlite3 eng-strings-segment0.db "select count(*) from string where string_type = 1"
sqlite3 eng-strings-segment1.db "select count(*) from string where string_type = 1"
sqlite3 eng-strings-segment2.db "select count(*) from string where string_type = 1"
sqlite3 eng-strings-segment3.db "select count(*) from string where string_type = 1"

echo.
echo English Name strings average length

sqlite3 eng-strings-segment0.db "select avg(length(string)) from string where string_type = 1"
sqlite3 eng-strings-segment1.db "select avg(length(string)) from string where string_type = 1"
sqlite3 eng-strings-segment2.db "select avg(length(string)) from string where string_type = 1"
sqlite3 eng-strings-segment3.db "select avg(length(string)) from string where string_type = 1"

echo.
echo Number of English Synopsis strings present in each string segment

sqlite3 eng-strings-segment0.db "select count(*) from string where string_type = 2"
sqlite3 eng-strings-segment1.db "select count(*) from string where string_type = 2"
sqlite3 eng-strings-segment2.db "select count(*) from string where string_type = 2"
sqlite3 eng-strings-segment3.db "select count(*) from string where string_type = 2"

echo.
echo English Synopsis strings average length

sqlite3 eng-strings-segment0.db "select avg(length(string)) from string where string_type = 2"
sqlite3 eng-strings-segment1.db "select avg(length(string)) from string where string_type = 2"
sqlite3 eng-strings-segment2.db "select avg(length(string)) from string where string_type = 2"
sqlite3 eng-strings-segment3.db "select avg(length(string)) from string where string_type = 2"

echo.
echo Number of Hindi Name strings present in each string segment

sqlite3 hin-strings-segment0.db "select count(*) from string where string_type = 1"
sqlite3 hin-strings-segment1.db "select count(*) from string where string_type = 1"
sqlite3 hin-strings-segment2.db "select count(*) from string where string_type = 1"
sqlite3 hin-strings-segment3.db "select count(*) from string where string_type = 1"

echo.
echo Hindi Name strings average length

sqlite3 hin-strings-segment0.db "select avg(length(string)) from string where string_type = 1"
sqlite3 hin-strings-segment1.db "select avg(length(string)) from string where string_type = 1"
sqlite3 hin-strings-segment2.db "select avg(length(string)) from string where string_type = 1"
sqlite3 hin-strings-segment3.db "select avg(length(string)) from string where string_type = 1"

echo.
echo Number of Hindi Synopsis strings present in each string segment

sqlite3 hin-strings-segment0.db "select count(*) from string where string_type = 2"
sqlite3 hin-strings-segment1.db "select count(*) from string where string_type = 2"
sqlite3 hin-strings-segment2.db "select count(*) from string where string_type = 2"
sqlite3 hin-strings-segment3.db "select count(*) from string where string_type = 2"

echo.
echo Hindi Synopsis strings average length

sqlite3 hin-strings-segment0.db "select avg(length(string)) from string where string_type = 2"
sqlite3 hin-strings-segment1.db "select avg(length(string)) from string where string_type = 2"
sqlite3 hin-strings-segment2.db "select avg(length(string)) from string where string_type = 2"
sqlite3 hin-strings-segment3.db "select avg(length(string)) from string where string_type = 2"