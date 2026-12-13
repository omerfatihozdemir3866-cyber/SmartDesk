@echo off
chcp 65001 >nul
rem SmartDesk'i bilgisayardaki Android emulatorunde acar.
rem Her acilista bu klasordeki SmartDesk.apk'yi kurar/gunceller (ayarlar silinmez).
setlocal
set "SDK=%USERPROFILE%\AndroidEmulator"
set "ANDROID_SDK_ROOT=%SDK%"
set "ANDROID_HOME=%SDK%"
set "ADB=%SDK%\platform-tools\adb.exe"
set "APK=%~dp0SmartDesk.apk"

if not exist "%SDK%\emulator\emulator.exe" (
  echo HATA: Emulator bulunamadi: %SDK%\emulator\emulator.exe
  pause & exit /b 1
)

rem 1) Emulator zaten acik degilse baslat
"%ADB%" get-state >nul 2>&1
if errorlevel 1 (
  pushd "%SDK%\emulator"
  start "Android Emulator" /min emulator.exe -avd DenemeSonuclari -no-boot-anim -memory 2048 -gpu auto -no-audio
  popd
  echo Emulator aciliyor ^(1-2 dakika surebilir^)...
)

"%ADB%" wait-for-device
:bekle
set "HAZIR="
for /f "delims=" %%a in ('"%ADB%" shell getprop sys.boot_completed 2^>nul') do set "HAZIR=%%a"
if not "%HAZIR%"=="1" (timeout /t 2 /nobreak >nul & goto bekle)

rem 2) En yeni SmartDesk.apk'yi kur
if exist "%APK%" (
  echo SmartDesk guncelleniyor...
  "%ADB%" install -r "%APK%"
) else (
  echo UYARI: SmartDesk.apk bulunamadi: %APK%
)

rem 3) Uygulamayi ac
"%ADB%" shell monkey -p com.nebula.smartdesk -c android.intent.category.LAUNCHER 1 >nul 2>&1
echo Hazir. Bu pencereyi kapatabilirsin.
timeout /t 5 >nul
endlocal
