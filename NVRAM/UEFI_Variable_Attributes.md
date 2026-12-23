# UEFI 變數的那些「屬性」到底是什麼？

> 一份給 BIOS / UEFI 工程師的隨手讀 ——
> 不嚴肅，但盡量把 NV / BS / RT / HER / AUTH / APPEND 講到你看完不用再翻 spec。

---

## 先講結論：屬性是「變數的身分證」

UEFI 變數看起來就是 `(名字, GUID, 資料)`，但其實還藏了一張「**屬性 bitmask**」。每次你 `SetVariable` 的時候，這張 bitmask 會跟資料一起被 firmware 收下，下次 `GetVariable` 會還給你（唯一例外是 APPEND：它只是「這次怎麼寫」的指令，不會被存下來）。

所以你今天在 Shell 看到那個 `[NV]` 不是變數內容的一部分，而是 metadata — 它告訴你「這顆變數是怎麼被保存、什麼人能讀、誰能寫」。

那張 bitmask 有幾個常見的位元，看起來很抽象，但講白了就是六個問題：

| 問題 | 對應的位元 |
|------|-----------|
| 1. 重開機之後還在嗎？ | NV |
| 2. 開機階段能讀寫嗎？ | BS |
| 3. 作業系統進去之後還能讀寫嗎？ | RT |
| 4. 這是硬體錯誤紀錄嗎？ | HER |
| 5. 寫入要不要附簽章？ | AUTH |
| 6. 寫入是覆蓋還是接在後面？ | APPEND |

下面一個一個聊。

---

## NV：要不要留下來？

最直覺的就是這個 — **設 NV 就存進 SPI flash，沒設就放 RAM**。

不放 NV 的變數 reboot 就沒了。這聽起來像缺點，但有時候是優點：

- 開機過程中暫存的計算結果，本來就不該跨 reboot 留下。
- 一直反覆改的 hot-path 設定，**每次 SetVariable 都會磨一次 SPI flash**。SPI NOR 一般只能撐十萬次 erase cycle，激烈一點的平台半年就打穿了。所以這些熱設定很多人會刻意不設 NV，留在 RAM 即可。

> Demo 的 Case 2（`BS only`）就是這種 volatile 變數。跑完 reboot 就蒸發。

---

## BS：開機階段能不能碰？

Boot Services 階段基本上就是 firmware 還在跑、Shell 還能用的時候。設了 BS = 這個階段的 `GetVariable` / `SetVariable` 都能用。

**可以不設 BS、只設 RT 嗎？不行。** UEFI spec 規定：設了 RT 就必須同時設 BS。只給 `NV+RT` 的話，`SetVariable` 會直接回 `EFI_INVALID_PARAMETER`，變數根本不會建立。

所以**沒有「只給 OS 看、Shell 看不到」的變數**。只要 OS 讀得到，Shell 階段也讀得到，別拿 UEFI 變數藏機密。

反過來，只設 BS、不設 RT 是合法的：開機階段看得到，進 OS 後看不到。Demo 的 Case 2 就是這種。

---

## RT：作業系統看得到嗎？

RT 是在 BS 之上再多開一段 — 設 RT 是說「`ExitBootServices` 之後 OS 還能讀」。

不設 RT 就代表這個變數**在 OS 開機之後就退役了**，OS 呼叫 `GetVariable` 會拿到 `EFI_NOT_FOUND`，就像它不存在一樣。所以你心裡要有一條線：

> 任何要交給 OS 用的變數，**都要帶 RT**。BootOrder、PK/KEK/db、安全啟動資料，全都是 NV+BS+RT 三個 bit 同時開。

還有一個限制：進 OS 之後，**只有帶 NV 的 RT 變數能寫入**；沒有 NV 的 RT 變數只能讀。

順便提一下成本 — 寫入慢主要是因為 **NV 要寫 flash**，不是因為 RT bit。很多平台的變數寫入還會經過 SMM，也會多一點成本。

---

## HER：這是給 OS 的硬體錯誤紀錄

這個 bit 比較冷門，它標記的是 **Hardware Error Record**：硬體出錯時，把錯誤紀錄存進 NVRAM，重開機後還能讀出來分析。

- 必須搭配 **NV + BS + RT** 一起設，少一個都會被拒絕。
- 變數名稱固定是 `HwErrRec####`（#### 是 16 進位編號），並使用專屬的 `EFI_HARDWARE_ERROR_VARIABLE` GUID。
- 平台會替它保留一塊專用的儲存空間，跟一般變數分開計算。
- 內容是標準的錯誤紀錄格式（CPER），不是隨便一串 bytes。
- OS 可以讀取、寫入，處理完也可以刪除，不是韌體專屬。

平台不支援時，`SetVariable` 會回 `EFI_INVALID_PARAMETER`。Demo 沒有示範這個 bit，原因寫在 `OemNVRAMAttrDemo.c` 開頭的註解。

---

## AUTH：寫入要不要附簽章？

這個是 Secure Boot 那票人最熟的 — PK、KEK、db、dbx 全部都帶 AUTH bit。

設了 AUTH 之後，每次 SetVariable **都必須**在 data 開頭塞一個 `EFI_VARIABLE_AUTHENTICATION_2` header，裡面帶**時間戳記**跟 PKCS#7 簽章。該用誰的金鑰簽，要看是哪個變數：

| 要寫的變數 | 用誰的金鑰簽 |
|-----------|-------------|
| PK、KEK | PK |
| db、dbx | KEK 或 PK |
| 自訂的 AUTH 變數 | 第一次建立時用的那把 |

簽章檢查的規則：

- header 沒帶、簽章不對、時間戳記沒有比舊的新 → `EFI_SECURITY_VIOLATION`（APPEND 寫入時不要求時間戳記比較新）。
- 變數一旦 AUTH bit 被設上去，**之後永遠要帶有效簽章**，連刪除也一樣。

Demo 沒有示範 AUTH：依 `OemNVRAMAttrDemo.c` 開頭的註解，這個組合在作者用的 OVMF 上會回 `EFI_INVALID_PARAMETER`。

> 順便講一個容易踩的雷：能不能免簽章寫 PK/KEK/db/dbx，看的是平台是不是在 **Setup Mode**（還沒裝 PK），不是 Secure Boot 有沒有開。只把 Secure Boot 關掉，PK 還在，就還是要簽章。

---

## APPEND：寫入是接在後面還是覆蓋？

APPEND 寫入就是把新資料 **append** 到既有資料尾端，不取代。

- 變數原本不存在 → 等於普通的建立。
- 變數已經有資料 → 帶 APPEND bit 寫，size 會累加。
- 其它屬性必須跟原本的變數一致（例如 `NV+BS+RT+APPEND`），只給 APPEND 會失敗。

最有名的場景是更新 Secure Boot 的 `dbx`（撤銷清單）：OS 直接把新的項目 APPEND 上去，不用先讀出整份舊清單。`BootOrder` 則通常是讀出來、改好順序、再整份寫回去，因為新項目不一定要排在最後。

> Demo 的 Case 3 寫了兩次：第一次 size=1（`0xAA`），第二次帶 APPEND 寫 2 bytes，**最終 size 變 3**（`AA BB CC`）。SetVariable 之後直接 GetVariable 驗證。

---

## 這六個 bit 怎麼搭配？直接看情境

講那麼多 bit，你實際在 production 看到的組合就那幾種：

| 你想做什麼 | 推薦組合 |
|-----------|---------|
| 一般 OS 設定（BootOrder、語系…） | NV + BS + RT |
| 開機階段暫存，reboot 不要留 | BS（不設 NV） |
| Secure Boot 變數 | NV + BS + RT + AUTH |
| 硬體錯誤紀錄 | NV + BS + RT + HER |
| 累積式 log / 串列 | NV + BS + RT（追加時那次寫入再加 APPEND） |

---

## 怎麼跟現成的 `OemNVRAM.efi` 對照？

`OemNVRAM.c` 那隻工具的 `ReadVar()` 就是把 GetVariable 回傳的 `attrs` 一個一個 bit 拆開印出來：

```
Attr: 0x00000007  [NV BS RT]
```

跑完 `OemNVRAMAttrDemo.efi` 之後，你可以這樣比對：

```
FS0:\> OemNVRAM.efi read DemoAttr_Append C0FFEEDE-1234-5678-9ABC-DEF011223344
```

預期會看到：

```
Size: 3 bytes
Attr: 0x00000007  [NV BS RT ]
Data:
0000: aa bb cc
```

（Data 那行右邊還會有一欄可顯示字元，這裡省略。）

**看不到 APPEND 是正常的**，因為它不會被存下來。要確認 APPEND 有沒有生效，看的是 size 從 1 變成 3。

`DemoAttr_Volatile_BS` 在重開機後讀到 `[NOT FOUND]` 也是正常的，因為它沒有 NV。

---

## 最後幾個容易踩的點

1. **設 RT 就一定要設 BS** — 只給 NV+RT 會被 `EFI_INVALID_PARAMETER` 擋下來。
2. **AUTH 變數連刪除都要簽章** — Secure Boot 的金鑰通常可以從 BIOS Setup 清除，但單純關閉 Secure Boot 沒有用。
3. **變數建立後不能直接換屬性** — 要先刪除，再用新的屬性重建。APPEND 例外，它不算變數本身的屬性。
4. **HER ≠ 加密保護** — AUTH 也不是，它只管誰能寫，任何人還是讀得到。要保密就得自己先加密。
5. **進 OS 後只能寫 NV 變數** — 沒有 NV 的 RT 變數在 OS 裡是唯讀的。
6. **NV 寫入磨 SPI** — 頻繁改的東西盡量放 volatile，或 batch 寫入。

差不多就這樣。要看程式碼示範直接翻 `OemNVRAMAttrDemo.c`，三個 case 示範了 NV、BS、RT、APPEND 這四個 bit（HER 和 AUTH 沒有示範），自己跑一次最準。
