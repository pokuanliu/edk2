@echo off
cd /d C:\edk2space\edk2
call edksetup.bat rebuild

echo ===== START BUILD =====

call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m OemPcie/OemPcie.inf > OemPcie_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m PciBrowser\PciBrowser.inf > PciBrowser_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m CMOS\OemCmos.inf > OemCmos_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m NVRAM\OemNVRAM.inf > OemNVRAM_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m MicroCode\UcodeRevCsv.inf > UcodeRevCsv_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m GPIOtool\UefiGpioUty\Applications\UefiGpioUty.inf > UefiGpioUty_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m NVRAM\OemNVRAMAttrDemo.inf > OemNVRAMAttrDemo_build.log 2>&1
call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m CPUID\Cpuid.inf > Cpuid_build.log 2>&1

if errorlevel 1 (
    echo BUILD FAILED
    findstr /n /i /c:"error C" /c:"warning C" OemPcie_build.log
    findstr /n /i /c:"error C" /c:"warning C" PciBrowser_build.log
    findstr /n /i /c:"error C" /c:"warning C" OemCmos_build.log
    findstr /n /i /c:"error C" /c:"warning C" OemNVRAM_build.log
    findstr /n /i /c:"error C" /c:"warning C" UcodeRevCsv_build.log
    findstr /n /i /c:"error C" /c:"warning C" UefiGpioUty_build.log
    findstr /n /i /c:"error C" /c:"warning C" OemNVRAMAttrDemo_build.log
    findstr /n /i /c:"error C" /c:"warning C" Cpuid_build.log
    pause
    exit /b 1
)

echo ===== BUILD SUCCESS =====
echo ===== START COPY =====

copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\OemPcie.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\PciBrowser.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\OemCmos.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\OemNVRAM.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\UcodeRevCsv.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\UefiGpioUty.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\OemNVRAMAttrDemo.efi" "C:\QEMU\Test\"
copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\Cpuid.efi" "C:\QEMU\Test\"

if errorlevel 1 (
    echo COPY FAILED
) else (
    echo COPY SUCCESS
)

cd C:\QEMU

call runedk2test.bat

cd /d C:\edk2space\edk2

pause