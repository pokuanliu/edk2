# UcodeRevCsv.c 流程圖

用途：列出每顆已啟用 CPU 的 microcode 版本，每行格式為 `CpuIndex,CpuSignature,UcodeRevision`。

## 1. 主流程 UefiMain

藍色：讀取 microcode；綠色：正常結束；紅色：錯誤結束。

```mermaid
flowchart TD
    A(["UefiMain 開始"]) --> B["LocateProtocol<br/>尋找 MP Services Protocol"]
    B --> C{"找到了嗎？"}

    C -- "否" --> D["只讀目前的 CPU（BSP）<br/>ReadUcodeOnThisCpu"]
    D --> E[/"印出一行 CSV<br/>CpuIndex 固定為 0"/]
    E --> S1(["return EFI_SUCCESS"])

    C -- "是" --> F["GetNumberOfProcessors<br/>取得 ProcessorCount"]
    F --> G{"呼叫失敗？"}
    G -- "是" --> G1[/"印出錯誤訊息"/] --> R1(["return Status"])
    G -- "否" --> H{"ProcessorCount == 0？"}
    H -- "是" --> H1[/"印出 No processors reported"/] --> R2(["return EFI_DEVICE_ERROR"])
    H -- "否" --> I["WhoAmI<br/>取得 BspIndex"]
    I --> J{"呼叫失敗？"}
    J -- "是" --> J1[/"印出錯誤訊息"/] --> R3(["return Status"])

    J -- "否" --> K["BSP 直接執行<br/>ReadUcodeOnThisCpu"]
    K --> L[/"印出 BSP 的 CSV"/]
    L --> M["i = 0"]
    M --> N{"i < ProcessorCount？"}
    N -- "否" --> S2(["return EFI_SUCCESS"])
    N -- "是" --> O{"i == BspIndex？"}
    O -- "是，跳過 BSP" --> Z["i++"]
    O -- "否" --> P["GetProcessorInfo(i)"]
    P --> Q{"成功且<br/>處理器已啟用？"}
    Q -- "否，跳過" --> Z
    Q -- "是" --> T["StartupThisAP<br/>在 AP i 執行 ReadUcodeOnThisCpu<br/>BSP 等待 AP 完成"]
    T --> U{"成功？"}
    U -- "否，跳過" --> Z
    U -- "是" --> V[/"印出 AP i 的 CSV"/]
    V --> Z
    Z --> N

    classDef ok fill:#d9f2e3,stroke:#2e7d4f,color:#123
    classDef err fill:#fbdcdc,stroke:#b33a3a,color:#311
    classDef read fill:#dbe9fb,stroke:#2f63a8,color:#123
    class S1,S2 ok
    class G1,H1,J1,R1,R2,R3 err
    class D,K,T read
```

## 2. 子流程 ReadUcodeOnThisCpu

BSP 直接呼叫；AP 則透過 StartupThisAP 執行同一個函式。

```mermaid
flowchart TD
    A(["ReadUcodeOnThisCpu(Buffer)"]) --> B["Buffer 轉型為 CPU_UCODE_INFO*"]
    B --> C["AsmWriteMsr64(0x8B, 0)<br/>先將 MSR 清為 0"]
    C --> D["AsmCpuid(1)<br/>CPU 將 microcode 版本載入 MSR 0x8B"]
    D --> E["AsmReadMsr64(0x8B)<br/>讀回 64-bit 值"]
    E --> F["CpuSig = EAX"]
    F --> G["UcodeRev = MSR 的高 32 bits"]
    G --> H(["返回，結果存於 Buffer"])
```
