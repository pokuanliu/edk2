Build 與使用

將 PciBrowser.c 與 PciBrowser.inf 放入 edk2/App/PciBrowser/ 之類的新目錄。

在你的 .dsc 專案加入：

[Components]
  App/PciBrowser/PciBrowser.inf


建置：

build -p YourPlatform.dsc -m App/PciBrowser/PciBrowser.inf -a X64 -t <TOOLCHAIN>


在 UEFI Shell 執行產生的 PciBrowser.efi：

Shell> PciBrowser.efi


PciBrowser.c (UEFI App)
功能鍵說明（進入程式後有提示）
•	↑/↓：移動選取
•	PgUp/PgDn：分頁
•	Home/End：跳到第一/最後
•	D：Dump 選取裝置的 PCI Config 空間
•	R：讀單一暫存器（Config/IO/MMIO）
•	W：寫單一暫存器（Config/IO/MMIO）
•	Q：離開

Read single PCIe / Read PCIe space

DoConfigReadWrite()：讀/寫單一 Config 暫存器

DumpConfig()：一次 dump 256B（若平台支援 ext config，可自行改成 4096B 迴圈讀）

Show PCIe device name

以 VendorId:DeviceId 與 Class/SubClass 的名稱（ClassName()）顯示。若要顯示完整廠商/裝置字串，可加載 pci.ids 對照表或自建查表。

Scan all PCIe device

EnumeratePci() 透過 EFI_PCI_IO_PROTOCOL 掃描並排序。

Page up/down 顯示全部

DrawList() + PageUp/PageDown/上下鍵控制。

Highlight 選取的裝置

以 SetAttribute 設定反白背景顯示當前選取列。

Read/Write 每個裝置空間暫存器

Config：PciIo->Pci.Read/Write

IO：PciIo->Io.Read/Write（需輸入 BarIndex 與 offset）

MMIO：PciIo->Mem.Read/Write（需輸入 BarIndex 與 offset）