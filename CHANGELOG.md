# Changelog

## v2.0.0 — Post-SEE Autonomous Engineering Upgrade
- Added Bidirectional Edge-AI v8 (`edge_ml_model_v8.h`): 20-tree GBDT for Heat (`>= 8°C`) and 20-tree GBDT for Freeze (`<= 2°C`) trained on 215 inside-carrier Nepal files (`71,770` windows) and evaluated on 53 unseen files (`15,601` windows).
- Improved held-out Heat ROC-AUC from `0.8497` (v7) to `0.8833` (v8) and cut false positive rate nearly 3x (`3.04% -> 1.07%`).
- Added Freeze early-warning prediction (`0.9495` held-out ROC-AUC, `80.3%` recall) plus real held-out Nepal freeze replay (`1000821008 DHADA04LS`, Mode `F`).
- Upgraded Mode 2 (live SHT30) to run real-time sliding-window bucketing, bidirectional Edge-AI v8, Arrhenius VVM7 heat exposure, and cumulative freeze-exposure tracking.
- Isolated secrets into gitignored `config.h` (`config.example.h`), added ESP32 hardware task watchdog (`esp_task_wdt`), local LED/buzzer hooks, and native C++ verification suite (`tests/test_edge_ml_v8.cpp`).
- Preserved CS2404 SEE-evaluated firmware under `firmware/legacy_see_demo/`.
