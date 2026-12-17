@echo off
rem 启动一个聊天室客户端（可双击多次，开 2~4 个窗口）
set PATH=D:\QT\6.11.2\mingw_64\bin;D:\QT\Tools\mingw1310_64\bin;%PATH%
start "" "%~dp0build\Desktop_Qt_6_11_2_MinGW_64_bit_Debug\ChatClient\debug\ChatClient.exe"
