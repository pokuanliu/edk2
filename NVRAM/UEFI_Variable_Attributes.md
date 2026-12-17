# UEFI Variable Attributes — 屬性比較

> 對象：UEFI/BIOS 工程師、Platform Owner、Shell 工具維護者
> 範圍：`EFI_VARIABLE_*` 屬性位元（bit field）的**實際用途、運作行為、差異**
> 對應程式碼：`OemNVRAMAttrDemo.c`（本資料夾新建立）+ 既有的 `OemNVRAM.c`

---

## 1. UEFI Variable 架構簡介

每個 UEFI 變數由四個維度共同描述：

| 維度 | 內容 | 範例 |
|------|------|------|
| **Name** | CHAR16 字串 | `L"BootOrder"` |
| **Vendor GUID** | 128-bit 命名空間 | `EFI_GLOBAL_VARIABLE` = `8BE4DF61-93CA-11d2-AA0D-00E098032B8C` |
| **Attributes** | UINT32 bitmap（這份報告的重點） | `NV \| BS \| RT` |
| **Data** | 任意 binary blob | `00 01 02 ...` |

**SetVariable** 永遠是「(Name, GUID) 完全匹配」才覆寫；名稱相同但 GUID 不同就是兩個變數。**Attribute bitmap 不是變數內容的一部分**，它是 firmware 在你 SetVariable 時順便記下的 metadata，之後 GetVariable 會原樣回傳。

> 與「CMOS 暫存器」的差別：CMOS 是板級 256-byte RAM，address 是固定 offset；UEFI variable 是 NVRAM 裡的動態 key-value 儲存，attribute 隨每筆資料走。兩者在 firmware 內部其實常共用同一個底層 SPI 空間。

---

## 2. 屬性位元總表

| Bit | Mask 名稱 | 縮寫 | Header 定義 |
|----:|-----------|------|-------------|
| 0 | `EFI_VARIABLE_NON_VOLATILE` | `NV` | `MdePkg/Include/Uefi/UefiSpec.h` |
| 1 | `EFI_VARIABLE_BOOTSERVICE_ACCESS` | `BS` | 同上 |
| 2 | `EFI_VARIABLE_RUNTIME_ACCESS` | `RT` | 同上 |
| 3 | `EFI_VARIABLE_HARDWARE_ERROR_RECORD` | `HER` | 同上 |
| 4 | `EFI_VARIABLE_AUTHENTICATED_WRITE_ACCESS` | — | 已棄用，由 bit 5 取代 |
| 5 | `EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS` | `AUTH` | 同上 |
| 6 | `EFI_VARIABLE_APPEND_WRITE` | `APPEND` | 同上 |
| 31 | `EFI_VARIABLE_ENHANCED_AUTHENTICATED_ACCESS` | — | 已棄用，內部用 |

---

## 3. 各屬性逐一說明

### 3.1 `EFI_VARIABLE_NON_VOLATILE` (NV, bit 0)

**實際用途**
- 讓變數寫進 SPI flash / NV-storage 而非純 RAM。
- 凡是「必須 survive reboot 的設定」都需要這個 bit：BootOrder、PlatformLang、db/dbx、安全啟動資料…。

**運作行為**
- 寫入時 firmware 會：
  1. 把舊值標記為 garbage（erase-pending）
  2. 在 NVRAM 找一個新 slot 寫新值
  3. 更新索引（variable store header）指向新 slot
- 讀取時 firmware 走索引 → 找到 latest valid copy。
- 不設定 NV = 純 volatile。少數平台（如某些 embedded shell）會把 volatile 變數和 NV 變數放在不同的 cache。

**差異關鍵**
- **沒有 NV**：reboot 即消失，**不會磨損 SPI**。
- **有 NV**：每次 SetVariable 都是一次 SPI erase+program，會消耗 NVRAM endurance（典型 SPI NOR 10⁵ cycles）。

---

### 3.2 `EFI_VARIABLE_BOOTSERVICE_ACCESS` (BS, bit 1)

**實際用途**
- 允許 Boot Services 階段（`ExitBootServices` 之前）讀寫。
- 這是**絕大多數 UEFI 變數的預設**。

**運作行為**
- BS bit = 0 時：
  - `gRT->GetVariable()` 在 BS 階段會回 `EFI_NOT_FOUND`（即便 RT bit = 1）。
  - 連帶影響：Shell 工具（執行於 BS 階段）**看不到**這個變數。
- BS bit = 1 時：
  - BS 與 RT 階段都能讀；寫入仍受限於其它 bit（AUTH / APPEND 等）。

**差異關鍵**
- BS = 0、RT = 1 → 「**只有 OS runtime 看得到**」。用於不該被 firmware / Shell 看到的密鑰、Secure Boot 變數演化型。

---

### 3.3 `EFI_VARIABLE_RUNTIME_ACCESS` (RT, bit 2)

**實際用途**
- 讓 OS 在 `ExitBootServices` 之後仍能讀（必要時也能寫，視其它 bit）。
- 凡是要被 OS 監控 / 控制的變數都要這個 bit：BootOrder、PK/KEK/db、EFIVariable 介面公開的任何東西。

**運作行為**
- RT bit = 0 時：
  - `ExitBootServices` 之後 firmware 把變數視為「已退役」，之後 OS 對它的 GetVariable 會回 `EFI_NOT_FOUND` 或直接 page-fault（取決於 firmware 怎麼 unmapping）。
- RT bit = 1 時：
  - SetVariable 必須能在 SMM 之外被 OS 呼叫，firmware 通常需要 SMM handler 來做真正的 SPI 操作（VariableSmm runtime）。

**差異關鍵**
- **效能成本**：RT 變數的每一次寫入都要 SMM entry，極慢（數百 μs 級）。
- **記憶體保護**：RT 變數的記憶體映射在 runtime 仍要保留，否則 OS 端 page-fault。

---

### 3.4 `EFI_VARIABLE_HARDWARE_ERROR_RECORD` (HER, bit 3)

**實際用途**
- 變數內容代表「硬體錯誤紀錄」(Hardware Error Record)。
- **平台擁有**：firmware / BMC 寫，OS 透過 WHEA (Windows) / APEI (Linux) 讀。

**運作行為**
- 寫入端只能是 platform firmware（PEI / DXE driver），Shell 一般無法成功 SetVariable（除非 OS 已被關閉）。
- 讀取端由 OS 的 HEST / APEI table 找到這個變數。
- 多半伴隨「一旦設定就**禁止 delete 或修改**」的實作慣例（policy）；HER bit = 1 通常也代表 storage 是受保護的 partition。

**差異關鍵**
- 跟普通 NV 變數的差別在**語意**而非儲存方式；bit 本身只告訴 OS「這是錯誤紀錄，用 HEST path 讀」。

---

### 3.5 `EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS` (AUTH, bit 5)

**實際用途**
- Secure Boot 變數（PK、KEK、db、dbx）寫入時必須帶 AUTH。
- 任何 SetVariable 的 data 開頭都要接 `EFI_VARIABLE_AUTHENTICATION_2` header，內含 monotonic counter 與 PKCS#7 簽章，簽章對應的憑證必須在 db（或更高層）內。

**運作行為**
- SetVariable 收到 AUTH 寫入：
  1. 解 `EFI_VARIABLE_AUTHENTICATION_2` header
  2. 檢查 monotonic counter ≥ stored
  3. 用對應憑證公鑰驗 PKCS#7 簽章
  4. 任一步失敗 → `EFI_SECURITY_VIOLATION` / `EFI_NOT_FOUND`
- 沒帶 AUTH header 但帶 AUTH bit → 失敗。
- 帶 AUTH header 但 bit 沒設 → 成功（firmware 不會主動檢查，但變數仍可被任意覆寫）。

**差異關鍵**
- AUTH 變數的**屬性本身在第一次成功寫入後就鎖死**：AUTH bit 一旦設上去，後續 SetVariable **永遠**要帶有效簽章（除非用 delete-via-auth 把變數刪掉）。
- Secure Boot 開啟時 PK/KEK/db 自動帶 AUTH；關閉時仍然帶 AUTH（因為屬性是變數 metadata，不會跟著 policy 自動改）。

> Demo 裡 Case 6 故意不帶 signature payload，就是為了展示「少了這個 wrapper 就會被拒」的行為。

---

### 3.6 `EFI_VARIABLE_APPEND_WRITE` (APPEND, bit 6)

**實際用途**
- 增量寫入：把新 data **接在**舊 data 後面，不取代。
- Boot Services 把多個 `Boot####` entry 接成 `BootOrder` 串列時會用到。

**運作行為**
- 第一次 SetVariable：APPEND 行為等同 replace。
- 後續 SetVariable with APPEND：
  - 舊 data 仍存在
  - 新 data append 在尾端
  - 最終 DataSize = 累積長度
- **注意**：第一次寫入後如果用「非 APPEND」的 SetVariable，整個變數會被 replace 掉（APPEND bit 不影響既有資料，只影響「這次寫入要不要保留既有」）。
- APPEND 寫到**不存在的變數**：等同 replace。

**差異關鍵**
- 與 replace 的差別：呼叫端不用先 GetVariable 讀舊值。
- 與 AUTH 的互動：AUTH 變數也支援 APPEND，但每次 APPEND 都要簽章。
- 與 NV 的關係：APPEND 通常用在 NV 變數，但 RT-only 或 volatile 也合法。

---

## 4. 常見組合對照表

| 場景 | Attribute | 範例變數 |
|------|-----------|----------|
| 一般 OS 設定 | `NV \| BS \| RT` | `BootOrder`, `Boot####`, `PlatformLang` |
| Shell 暫存 | `BS`（無 NV） | DXE driver 暫存計算結果 |
| OS-only secret | `NV \| RT`（無 BS） | 部分平台開機階段不可見的 token |
| Secure Boot | `NV \| BS \| RT \| AUTH` | `PK`, `KEK`, `db`, `dbx` |
| Hardware Error | `NV \| BS \| HER` | BER / Hardware Error Record |
| Incremental log | `NV \| BS \| RT \| APPEND` | 累積式 BootOrder 變化 |

---

## 5. Demo 程式碼（`OemNVRAMAttrDemo.c`）對照

| Case | 屬性設定 | 預期 SetVariable 結果 | 預期 GetVariable 結果 |
|------|----------|----------------------|----------------------|
| 1 | NV+BS+RT | 成功 | BS 階段讀得到，size=4，attr 回 NV+BS+RT |
| 2 | BS only | 成功 | BS 階段讀得到，size=3；**reboot 後變數消失** |
| 3 | NV+BS+RT + APPEND | 兩次寫入皆成功 | size=3（1+2 bytes），attr 含 APPEND |
| 4 | NV+BS+HER | 成功 | attr 含 HER；OS 透過 HEST/APEI 讀取 |
| 5 | NV+RT（無 BS） | 成功 | BS 階段 GetVariable → `EFI_NOT_FOUND` |
| 6 | AUTH（無 signature） | `EFI_SECURITY_VIOLATION` | `EFI_NOT_FOUND`（payload 從未持久化） |

> Case 5 在 BS 階段看不到，但 reboot 後用 OS 的 `GetVariable`（efivar 介面）讀得到。這正是 BS bit 與 RT bit 分離的具體展現。

---

## 6. 與 `OemNVRAM.c` 既有的「NV」輸出對照

`OemNVRAM.c` 的 line 93–99 是把 GetVariable 回傳的 `attrs` 拆成 token 印出來：

```c
Print(L"Attr: 0x%08x  [", attrs);
if (attrs & EFI_VARIABLE_NON_VOLATILE) Print(L"NV ");
if (attrs & EFI_VARIABLE_BOOTSERVICE_ACCESS) Print(L"BS ");
if (attrs & EFI_VARIABLE_RUNTIME_ACCESS) Print(L"RT ");
...
```

你在 Shell 看到的 `[NV BS RT]` 就是這個 line 印的。Demo 模組用**同一套 token 名稱**，所以你可以直接：

```shell
FS0:\> OemNVRAM.efi read DemoAttr_Append  C0FFEEDE-1234-5678-9ABC-DEF011223344
```

去比對 demo 寫入後、firmware 實際存下的 attr bitmap 是否如你預期。

---

## 7. 觀察要點 / 常見誤區

1. **BS 不設 = 真的看不到**：不要用「NV+RT」存取 boot-time 設定；Shell 工具讀不到。
2. **AUTH 一旦設，刪不掉也要簽章**：Secure Boot 流程卡住時，要嘛用 platform key 重簽一個刪除 payload，要嘛進 Setup 關閉 Secure Boot。
3. **APPEND 不影響已有資料**：replace 後再 APPEND 仍會 reset。
4. **HER 不是「加密保護」**：HER bit 只是 OS-side routing hint，不等於機密保護；真正的機密靠 AUTH 或外部加密。
5. **AUTH bit = 0 但實際仍走認證流程**：少數實作會忽略 AUTH metadata，這時要靠 payload 內容的 signer chain 自行驗證，不是 bit-field 能表達的。
6. **RT 寫入慢**：別把 hot-path 設定放 RT 變數；boot-time 設定走 BS 階段。
7. **NV 寫入會磨 NVRAM**：頻繁 SetVariable 要嗎走 volatile，要嗎走 RAM mirror + 一次性 batch 寫入。
