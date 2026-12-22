@echo off
setlocal
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 1
if not exist build\v4\version.dll call build.bat
if not exist build\v4\version.dll exit /b 1
cl /nologo /W3 /EHsc /std:c++20 /MT /Fobuild\v4\host.obj /Febuild\v4\host.exe tests\host.cpp || exit /b 1
cl /nologo /W3 /EHsc /std:c++20 /MT /Fobuild\v4\catalog.obj /Febuild\v4\catalog.exe tests\catalog.cpp || exit /b 1
build\v4\catalog.exe || exit /b 1
cl /nologo /O2 /Gy /MT /EHsc /std:c++20 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Fobuild\v4\local_board.obj /Febuild\v4\local_board.exe tests\local_board.cpp /link /OPT:REF || exit /b 1
build\v4\local_board.exe || exit /b 1
cl /nologo /O2 /Gy /MT /EHsc /std:c++20 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Fobuild\v4\saved.obj /Febuild\v4\saved.exe tests\saved.cpp /link /OPT:REF || exit /b 1
build\v4\saved.exe || exit /b 1
cl /nologo /W3 /EHsc /std:c++20 /MT /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /Fobuild\v4\callbacks.obj /Febuild\v4\callbacks.exe tests\callbacks.cpp /link build\v4\loader.obj build\v4\manifest.obj build\v4\kit.obj build\v4\kit_bring.obj build\v4\kit_light.obj build\v4\kit_spawner.obj build\v4\mod_config.obj build\v4\mod_dirs.obj build\v4\official.obj build\v4\kit_notice.obj build\v4\luau_bridge.obj build\v4\inspector.obj build\v4\kit_thunks.obj build\v4\imgui\imgui.obj build\v4\imgui\imgui_draw.obj build\v4\imgui\imgui_tables.obj build\v4\imgui\imgui_widgets.obj user32.lib bcrypt.lib || exit /b 1
build\v4\callbacks.exe || exit /b 1
cl /nologo /W3 /EHsc /std:c++20 /MT /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /Fobuild\v4\menu.obj /Febuild\v4\menu.exe /Ithird_party\imgui-1.92.9-docking /DIMGUI_USER_CONFIG="\"../../src/loader_imconfig.h\"" tests\menu.cpp /link build\v4\loader.obj build\v4\manifest.obj build\v4\kit.obj build\v4\kit_bring.obj build\v4\kit_light.obj build\v4\ml_api.obj build\v4\mod_config.obj build\v4\mod_dirs.obj build\v4\official.obj build\v4\kit_notice.obj build\v4\luau_bridge.obj build\v4\inspector.obj build\v4\kit_thunks.obj build\v4\imgui\imgui.obj build\v4\imgui\imgui_draw.obj build\v4\imgui\imgui_tables.obj build\v4\imgui\imgui_widgets.obj user32.lib bcrypt.lib || exit /b 1
build\v4\menu.exe || exit /b 1
python -B tests\checker.py || exit /b 1
python -B tests\integration.py %*
exit /b %errorlevel%
