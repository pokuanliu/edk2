# UcodeRevCsv.c 簡化流程圖

```mermaid
flowchart TD
    A(["開始"]) --> B{"有 MP Services<br/>Protocol？"}
    B -- "沒有" --> C["只讀目前這顆 CPU 並印出"]
    B -- "有" --> D["取得 CPU 總數與 BSP 編號<br/>（失敗就報錯結束）"]
    D --> E["BSP 讀取自己的<br/>microcode 版本並印出"]
    E --> F["逐一叫每顆已啟用的 AP<br/>讀取自己的版本並印出"]
    C --> G(["結束"])
    F --> G

    classDef read fill:#dbe9fb,stroke:#2f63a8,color:#123
    class C,E,F read
```
