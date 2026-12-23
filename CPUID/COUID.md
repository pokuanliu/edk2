# CPUID 說明與 EDK2 整合修改紀錄

> 檔名依需求指定為 `COUID.md`（原應為 `CPUID.md`）。
> 日期：2026-12-21　作業系統：Windows + VS2019 + QEMU (q35)

---

## 一、什麼是 CPUID？

`CPUID` 是 x86 的一條 CPU 指令（指令碼 `0FAH`），用來讓軟體「自我辨識」這顆 CPU。
它由 CPU 硬體直接回應，OS、BIOS、Hyper-V/VMware/QEMU 等軟體都靠它來判斷
CPU 廠商、世代與支援的功能。

### 1. 呼叫方式

```asm
mov  eax, <leaf>      ; 輸入：主要編號 (leaf)
mov  ecx, <sub-leaf>  ; 輸入：次編號 (sub-leaf)，部分 leaf 才用到
cpuid                 ; 執行
; 輸出：eax / ebx / ecx / edx 各 32-bit，含義由 leaf 決定
```

在 EDK2 裡對應的函式是 `BaseLib` 的：

- `AsmCpuid (Leaf, &Eax, &Ebx, &Ecx, &Edx)`
- `AsmCpuidEx (Leaf, SubLeaf, &Eax, &Ebx, &Ecx, &Edx)`

### 2. 重要 Leaf 對照表

| Leaf | 名稱 | 用途 |
|---|---|---|
| `0x00000000` | CPUID_SIGNATURE | EAX = 最大基本 leaf；EBX/ECX/EDX = 廠商字串（Intel 為 `GenuineIntel`） |
| `0x00000001` | CPUID_VERSION_INFO | Family/Model/Stepping、Cache line size、APIC ID，以及 SSE/AVX/XSAVE 等特徵 bit |
| `0x00000002` | CPUID_CACHE_INFO | 舊式 cache/TLB 描述字元（現多被 leaf 4 取代） |
| `0x00000004` | CPUID_CACHE_PARAMS | 依 sub-leaf 逐一列出每層 cache 的型別、容量、associativity |
| `0x00000007` | CPUID_STRUCTURED_EXTENDED_FEATURE_FLAGS | AVX2、BMI、SGX、AVX-512 等較新特徵 |
| `0x0000000B` | CPUID_EXTENDED_TOPOLOGY | core / SMT thread / package 的拓扑與 APIC ID 結構 |
| `0x0000000D` | CPUID_EXTENDED_STATE | XSAVE 狀態大小 |
| `0x80000000` | (extended 最大編號) | 最高 bit 1 表示有 extended leaf |
| `0x80000001` | CPUID_EXTENDED_CPU_SIG | NX (PAE-NX)、SVM (AMD-V)、SYSCALL 等 |
| `0x80000002`~`04` | CPUID_BRAND_STRING | 48 字元 CPU 品牌字串（QEMU 裡是 `"QEMU Virtual CPU version x.x"`） |
| `0x80000008` | (address size) | EAX[7:0]=實體位址位元數、EAX[15:8]=線性位址位元數 |

> 參考文件：CPUID 資料夾內的 `Doc/253666-sdm-vol-2a.pdf`（Intel SDM Vol.2，
> 第 3.2 章 "CPUID"）。

### 3. 為什麼 QEMU 裡的數值和實體機不同？

QEMU 預設提供一顆虛擬 CPU（brand string = `QEMU Virtual CPU version ...`）。
本次實測（`-machine q35 -smp 4`）抓到的值：

- Leaf `0x80000001`: `EAX:000060FB  EBX:00000000  ECX:00000007  EDX:2193FBFF`
  （EDX bit15 NX=1、bit11 SYSCALL=1、bit29 LM=1，是典型的 x86-64 QEMU 虛擬 CPU）
- Leaf `0x80000002~04`: 解出字串 `QEMU Virtual CPU version ...`
- Leaf `0x80000008`: 實體位址 28-bit、線性位址 30-bit
- Leaf `0x80000006`: 2 級 cache 描述 `ECX:02008140`

所以這個 app 在 QEMU 跑出來的「Feature 清單」代表的是 **QEMU 模擬的 CPU**，
拿到實體機上跑才會看到該機器真正的 CPU 特徵。

---

## 二、CPUID 資料夾是什麼？

`C:\edk2space\edk2\CPUID\` 是一個 **UEFI 應用程式**（`MODULE_TYPE = UEFI_APPLICATION`），
源自 Intel 提供的 `UefiCpuPkg` CpuidApp：

| 檔案 | 說明 |
|---|---|
| `Cpuid.c` | 主程式；逐一呼叫每個 leaf/sub-leaf，用 `Print()` 打出 EAX/EBX/ECX/EDX 與各 bit-field |
| `Cpuid.inf` | 模組描述檔；依賴 `MdePkg/MdePkg.dec`、`UefiCpuPkg/UefiCpuPkg.dec` 與 `UefiApplicationEntryPoint`、`BaseLib`、`UefiLib` |
| `Cpuid.uni` / `CpuidExtra.uni` | 模組說明字串 |
| `note.txt` | mentor 註記：「Just compiler on edk2 directly on UefiCpuPkg package.」（直接掛進 EDK2 workspace 編譯即可） |
| `Doc/253666-sdm-vol-2a.pdf` | Intel SDM Vol.2（CPUID 規格參考） |

它「不是」要改動 OVMF 的啟動流程，只是多一個可執行檔 `Cpuid.efi`，
放到 FAT 磁碟上，在 UEFI Shell 裡手動執行 `Cpuid.efi` 即可看到輸出。

---

## 三、本次擬修改（實際已改）的內容

只動了 **2 個檔案**（都是「把現成模組接進既有 build 流程」的最小修改，
`CPUID\` 資料夾本身完全沒改）：

### 1. `OvmfPkg/OvmfPkgX64.dsc`

在 `[Components]` 段、`OemNVRAMAttrDemo` 之後新增：

```diff
   #
   # OemNVRAMAttrDemo Module
   #
   NVRAM/OemNVRAMAttrDemo.inf

+  #
+  # CPUID Application Module
+  #
+  CPUID/Cpuid.inf
+
   #
   # SEC Phase modules
   #
```

> 說明：這個 DSC 沒有 `[Packages]` 段（build tool 會自動從 workspace 找
> `UefiCpuPkg/UefiCpuPkg.dec` 等 .dec），所以不需要另外加 package。

### 2. `rebuildedk2.bat`

依照既有格式加了 3 行：

```diff
 call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m NVRAM\OemNVRAMAttrDemo.inf > OemNVRAMAttrDemo_build.log 2>&1
+call build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m CPUID\Cpuid.inf > Cpuid_build.log 2>&1

 if errorlevel 1 (
     echo BUILD FAILED
     ...
     findstr /n /i /c:"error C" /c:"warning C" OemNVRAMAttrDemo_build.log
+    findstr /n /i /c:"error C" /c:"warning C" Cpuid_build.log
     pause
     exit /b 1
 )
 ...
 copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\OemNVRAMAttrDemo.efi" "C:\QEMU\Test\"
+copy /Y "C:\edk2space\edk2\Build\OvmfX64\DEBUG_VS2019\X64\Cpuid.efi" "C:\QEMU\Test\"
```

### 3. （驗證用、已還原）`C:\QEMU\Test\startup.nsh`

為了無頭（headless）驗證，曾暫時改成自動執行 `Cpuid.efi`，
驗證完成後已還原回原本的 `ls` + `OemNVRAMAttrDemo.efi`。

---

## 四、Build 與 QEMU 驗證結果

### Build

```
build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t VS2019 -m CPUID\Cpuid.inf
```

- 結果：**成功**（`Cpuid_build.log` 結尾 `- Done -`）
- 產物：`Build\OvmfX64\DEBUG_VS2019\X64\Cpuid.efi`（44,832 bytes）
- 已 copy 到 `C:\QEMU\Test\Cpuid.efi`

### QEMU 執行驗證

用 `runedk2test.bat` 的參數開 QEMU（`-bios OVMF.fd -hda fat:rw:C:\QEMU\Test
-net none -machine q35 -smp 4`），透過 QEMU monitor 截螢幕 + OCR 確認：

- `Cpuid.efi` 正常執行完，畫面出現完整的 CPUID leaf 輸出，最後回到
  UEFI Shell 的 `FS0:` prompt
- 輸出內容包含（擷取重點）：

```
Eax    MaximumExtendedFunction: 80000000
CPUID_EXTENDED_CPU_SIG    (Leaf 80000001)
  EAX:000060FB  EBX:00000000  ECX:00000007  EDX:2193FBFF
CPUID_BRAND_STRING1    (Leaf 80000002)
  EAX:554D4551  EBX:72695620  ECX:6C617574  EDX:55504320   ; "QEMU Virtual CPU"
CPUID_BRAND_STRING2    (Leaf 80000003)
  EAX:72657620  EBX:6E6B9733  ...                          ; " version ..."
CPUID_EXTENDED_CACHE_INFD    (Leaf 80000006)
  EAX:00000000  EBX:00000000  ECX:02008140  EDX:00000000
CPUID_EXTENDED_TIME_STAMP_COUNTER    (Leaf 80000007)
CPUID_UTR_PHY_ADDRESS_SIZE    (Leaf 80000008)
  EAX:00003028 ...  ; PhysicalAddressBits: 28, LinearAddressBits: 30
FS0:
```

  → 證明 app 完整跑過所有 basic + extended leaf 且正常回傳 shell。
- 驗證截圖保留在 `C:\QEMU\shot1.png`、`C:\QEMU\shot2.png` 可查。

---

## 五、之後如何使用

1. 直接跑 `rebuildedk2.bat`（會連 Cpuid.efi 一起 build 並 copy 到 `C:\QEMU\Test\`）。
2. 在 UEFI Shell（QEMU 視窗）裡輸入：

   ```
   FS0:
   Cpuid.efi
   ```

   即可看到完整 CPUID 輸出；要回到 shell 輸入 `exit` 或直接再按 Enter 重跑。
