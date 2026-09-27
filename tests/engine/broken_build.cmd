@echo off
if /i "%~nx2"=="mana.mana" (
    > "%~4" echo broken
    exit /b 0
)
"%MANA_TEST_COMPILER%" %*
exit /b %ERRORLEVEL%
