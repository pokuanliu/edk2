# UEFI 變數的那些「屬性」到底是什麼？

> 一份給 BIOS / UEFI 工程師的隨手讀 ——
> 不嚴肅，但盡量把 NV / BS / RT / HER / AUTH / APPEND 講到你看完不用再翻 spec。

---

## 先講結論：屬性是「變數的身分證」

UEFI 變數看起來就是 `(名字, GUID, 資料)`，但其實還藏了一張「**屬性 bitmask**」。每次你 `SetVariable` 的時候，這張 bitmask 會跟資料一起被 firmware 收下，下次 `GetVariable` 它會原封不動還給你。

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

**不設 BS 是什麼意思？**「這顆變數在 BS 階段是隱形的」。你用 Shell 工具、`OemNVRAM.efi read` 全部讀不到，但只要有 RT bit，OS 開機進去之後**讀得到**。

這種「只給 OS 看」的變數通常裝的是平台祕密、機敏 token、或刻意要躲開 Shell 的設定。Demo 的 Case 5 就是示範 — 我寫進去了，但 Shell 端 BS 階段的 `GetVariable` 直接回 `EFI_NOT_FOUND`，要 OS 端的 efivar 介面才看得到。

---

## RT：作業系統看得到嗎？

跟 BS 剛好相反 — 設 RT 是說「`ExitBootServices` 之後 OS 還能讀」。

不設 RT 就代表這個變數**在 OS 開機之後就退役了**，OS 呼叫 GetVariable 通常會 page-fault（因為 firmware 把對應的記憶體映射 unmap 了）。所以你心裡要有一條線：

> 任何要交給 OS 用的變數，**都要帶 RT**。BootOrder、PK/KEK/db、安全啟動資料，全都是 NV+BS+RT 三個 bit 同時開。

順便提一下成本 — RT 變數的 SetVariable 通常要走 SMM handler 進去執行 SPI 操作，速度是 BS 階段的好幾倍。所以 hot-path 設定不要硬湊 RT。

---

## HER：這是給 OS 的硬體錯誤紀錄

這個 bit 比較冷門，但它做的事情很特定：**告訴 OS 這是 Hardware Error Record，請走 WHEA / APEI 路徑讀**。

「HER 不設 = 不是 HER」。HER 跟普通的 NV 變數在儲存上沒差別，差別只在 OS 怎麼讀它。所以：

- 想被 Windows 的 WHEA 或 Linux 的 APEI 收走 → 設 HER。
- 不設 HER → 就算內容是錯誤紀錄，OS 也不會從那邊讀。

實務上 HER 變數被視為「平台擁有」，韌體寫、OS 讀，OS 端通常不會主動去刪。Demo 的 Case 4 寫了一個 'H','E','R' 字串作為示意，實際平台會寫 WHEA 的標準 record 結構。

---

## AUTH：寫入要不要附簽章？

這個是 Secure Boot 那票人最熟的 — PK、KEK、db、dbx 全部都帶 AUTH bit。

設了 AUTH 之後，每次 SetVariable **都必須**在 data 開頭塞一個 `EFI_VARIABLE_AUTHENTICATION_2` header，裡面帶 monotonic counter 跟 PKCS#7 簽章，簽章對應的憑證要落在 db（或更高層）裡。

- header 沒帶、簽章不對、counter 倒退 → 一律 `EFI_SECURITY_VIOLATION`。
- 變數一旦 AUTH bit 被設上去，**之後永遠要帶有效簽章**（除非用「刪除 payload」也帶簽章來刪掉它）。

所以 Demo 的 Case 6 故意沒帶 signature 直接呼叫 — 結果當然失敗，這個失敗本身就是教學重點：**沒簽章就是進不去**。

> 順便講一個容易踩的雷：AUTH bit 是 metadata，**不會自動跟著 Secure Boot 政策變**。也就是說，政策關閉時 PK/KEK/db 還是有 AUTH bit，只是少數實作會在「政策 OFF」時不強制檢查簽章。這是實作慣例，不是 spec 保證。

---

## APPEND：寫入是接在後面還是覆蓋？

APPEND 寫入就是把新資料 **append** 到既有資料尾端，不取代。

- 變數原本不存在 → 寫一次就是普通的 replace。
- 變數已經有資料 → 帶 APPEND bit 寫，size 會累加。
- 帶 APPEND 寫但沒設其它屬性 → 一樣 append，size 累加。

最有名的場景是 Boot Services 在組 `BootOrder`：它不會先 GetVariable 讀舊內容，而是直接 APPEND 一個新的 16-bit entry 到尾端。

> Demo 的 Case 3 寫了兩次：第一次 size=1（`0xAA`），第二次帶 APPEND 寫 2 bytes，**最終 size 變 3**（`AA BB CC`）。SetVariable 之後直接 GetVariable 驗證。

---

## 這六個 bit 怎麼搭配？直接看情境

講那麼多 bit，你實際在 production 看到的組合就那幾種：

| 你想做什麼 | 推薦組合 |
|-----------|---------|
| 一般 OS 設定（BootOrder、語系…） | NV + BS + RT |
| 開機階段暫存，reboot 不要留 | BS（不設 NV） |
| OS-only 的機密 / token | NV + RT（不設 BS） |
| Secure Boot 變數 | NV + BS + RT + AUTH |
| 硬體錯誤紀錄 | NV + BS + HER（OS 走 WHEA/APEI 讀） |
| 累積式 log / 串列 | NV + BS + RT + APPEND |

---

## 怎麼跟現成的 `OemNVRAM.efi` 對照？

`OemNVRAM.c` 那隻工具的 line 93–99 就是把 GetVariable 回傳的 `attrs` 一個一個 bit 拆開印出來：

```
Attr: 0x00000007  [NV BS RT]
```

跑完 `OemNVRAMAttrDemo.efi` 之後，你可以這樣比對：

```
FS0:\> OemNVRAM.efi read DemoAttr_Append C0FFEEDE-1234-5678-9ABC-DEF011223344
```

它會印出 Demo 寫入時送的 attr bitmask，跟原始碼裡 `EFI_VARIABLE_APPEND_WRITE` 預期一致才算數。

`UEFI_VARIABLE_NOT_FOUND` 在 Case 5 / Case 6 是預期行為（BS 階段讀不到 / AUTH 寫入被拒），不是 bug。

---

## 最後幾個容易踩的點

1. **BS = 0 就真的讀不到** — 不要拿 NV+RT 變數期待 Shell 工具看得到。
2. **AUTH 變數一旦存在，刪不掉也要簽章** — 卡住的時候要嘛重簽刪除 payload，要嘛進 Setup 關閉 Secure Boot。
3. **APPEND 不影響既有資料的 attribute** — 你 append 進去的 bytes 跟原本 bytes 共用同一張 attr bitmask。
4. **HER ≠ 加密保護** — HER 只是 OS 的 routing hint，不是機密保護；要保密請用 AUTH + 平台自己的加密。
5. **RT 寫入慢** — 別把熱設定放在 RT 變數。
6. **NV 寫入磨 SPI** — 頻繁改的東西盡量放 volatile，或 batch 寫入。

差不多就這樣。要看程式碼示範直接翻 `OemNVRAMAttrDemo.c`，六個 case 對應到上面六個 bit，自己跑一次最準。
