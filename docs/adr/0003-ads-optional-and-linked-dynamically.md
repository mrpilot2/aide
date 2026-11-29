# ADS is an optional build component and is always linked dynamically

Qt-Advanced-Docking-System is LGPL-2.1, while aIDE is MIT and is often built statically. Tool Windows are therefore a separate build component, so consumers who do not use them never pull in ADS. When the component is on, the build refuses a static ADS unless the consumer explicitly opts in. This mirrors `AIDE_ALLOW_STATIC_QT`, so that no consumer takes on LGPL relinking obligations by accident.

ADS never appears in a public aIDE header. The tool-window model (placement, activation, layout serialization) lives in `core/` without ADS, and only a `gui/` adapter talks to ADS, so the LGPL dependency can be replaced without breaking consumers.
