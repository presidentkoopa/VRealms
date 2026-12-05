@echo off
rem REMAROTH 1205 DOORS -- branch vr-restart at 000f24e, the build on your PC (build-dxr\RelWithDebInfo).
rem New in this build: the doors are the original's own door code (roth_doors), not Hexen's polyobject door.
rem   - a door swings, stands open 600 ticks and closes by itself, as in the original;
rem   - it will not move while you stand in its swing (the original's 26-unit box), and carries on when you step out;
rem   - clicking an OPEN door's leaf turns it round (opening -> closing, closing -> opening);
rem   - a shut door whose wall has no trigger does nothing when clicked (the old build swung it anyway);
rem   - double doors open both leaves together;
rem   - doors are shut again after loading a save, as in the original.
rem Starts on STUDY1. Your own doomxr.ini. The log goes to build-dxr\RelWithDebInfo\log-doors_test.txt.
cd /d "E:\DOOMWork\REMAROTH\build-dxr\RelWithDebInfo"
start "" "doomxr.exe" -iwad vrealms.pk3 -rothpath "D:\SteamLibrary\steamapps\Common\Realms of the Haunting\DATA" ^
 +vr_mode 15 +vid_preferbackend 1 +logfile doors_test ^
 +map STUDY1
