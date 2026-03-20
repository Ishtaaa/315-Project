@echo off
setlocal

pushd "%~dp0"

call build_tests.bat
if errorlevel 1 (
  echo Tests not run because build failed.
  popd
  endlocal
  exit /b 1
)

echo Running test_inventory.exe...
.\test_inventory.exe
set test_exit=%errorlevel%

popd
endlocal
exit /b %test_exit%

