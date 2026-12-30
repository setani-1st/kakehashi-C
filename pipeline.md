# Kakehashi-C
 
A personal tool that translates a text-based PDF into a chosen language and produces a clean, reflowed PDF.

## Tech stack
```mermaid
flowchart TB
    subgraph DEV["Development tools"]
        direction LR
        cm["CMake"] ~~~ cc["GCC or Clang"] ~~~ ct["CTest and sanitizers"] ~~~ git["Git"]
    end
 
    subgraph APP["Kakehashi-C application (C17)"]
        direction LR
        mu["MuPDF<br/>PDF extraction"]
        cj["cJSON<br/>JSON handling"]
        cu["libcurl<br/>HTTPS requests"]
        ts["Tesseract<br/>OCR (later)"]
    end
 
    subgraph DATA["Local data"]
        js[("JSONL files")]
    end
 
    subgraph OUT["PDF output"]
        direction LR
        html["HTML and CSS"] --> wp["WeasyPrint"]
        noto["Noto fonts"] --> wp
    end
 
    subgraph NET["Online service"]
        ds["DeepSeek API<br/>translation"]
    end
 
    DEV -- builds and tests --> APP
    APP <--> DATA
    APP <--> NET
    APP --> OUT
```

## Workflow
 
```mermaid
flowchart TD
    A["Input: PDF and target language"] --> B["Extract with MuPDF"]
    B --> C{"Usable text?"}
    C -- No --> X["Flag page for review or later OCR"]
    C -- Yes --> D["Structure: clean, order, merge, classify"]
    D --> E["Assign IDs and save units.jsonl"]
    E --> F["Build and review glossary"]
    F --> G["Make chunks of untranslated units"]
    G --> H["Call DeepSeek API"]
    H --> I{"Response valid?"}
    I -- "No, retries left" --> H
    I -- "No, retries used up" --> J["Mark units as failed"]
    I -- Yes --> K["Append to translated.jsonl"]
    J --> L{"More chunks?"}
    K --> L
    L -- Yes --> G
    L -- No --> M["Build HTML from template"]
    M --> N["Render with WeasyPrint"]
    N --> O["Output: translated PDF"]
    X --> R["Review report"]
    J --> R
```
 
## Code structure (MVC)
 
```mermaid
flowchart TD
    main["main.c"] --> C
 
    subgraph C["Controller"]
        pipe["pipeline.c"]
    end
 
    subgraph V["View"]
        cli["cli_view.c"]
        pdf["pdf_view.c"]
        rep["report_view.c"]
    end
 
    subgraph M["Model"]
        doc["document.c"]
        ext["extract.c"]
        str["structure.c"]
        gls["glossary.c"]
        tra["translate.c"]
        val["validate.c"]
        api["api.c"]
        sto["store.c"]
    end
 
    C -- "runs stages, updates" --> M
    C -- "passes data to show" --> V
    V -- "reads only" --> M
```

```
kakehashi-c/
├── CMakeLists.txt
├── config/
├── templates/
├── tests/
├── work/
├── include/
│   ├── common/       kh_error.h
│   ├── controller/   pipeline.h
│   ├── model/        document.h, extract.h, structure.h, glossary.h,
│   │                 translate.h, validate.h, api.h, store.h
│   └── view/         cli_view.h, pdf_view.h, report_view.h
└── src/
    ├── main.c
    ├── controller/   pipeline.c
    ├── model/        document.c, extract.c, structure.c, glossary.c,
    │                 translate.c, validate.c, api.c, store.c
    └── view/         cli_view.c, pdf_view.c, report_view.c
```