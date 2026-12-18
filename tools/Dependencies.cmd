@echo off
setlocal
set "mpeg=57a679f1e252b2c1f97e32dcdea968837b68aa73"
set "audio=b0fc07e0acf674f38d3d90accd1089c6b19b5e32"
call "%~dp0Fetch.cmd" "%~1\libmpeg2" "%mpeg%" https://github.com/ittiam-systems/libmpeg2.git ittiam || exit /b 1
call "%~dp0Fetch.cmd" "%~1\codec-ac3" "%audio%" https://github.com/pschatzmann/codec-ac3.git ac3 || exit /b 1
exit /b 0
