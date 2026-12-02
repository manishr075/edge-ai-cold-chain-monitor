# Edge-AI Predictive Cold-Chain Monitor (ESP32 + Bidirectional GBDT v8)

An autonomous, low-cost **ESP32-WROOM-32** vaccine cold-chain monitor that runs **bidirectional on-device machine learning** (predicting both **`>= 8°C` heat breaches** and **`<= 2°C` freeze breaches** up to 60 minutes in advance), **WHO Arrhenius VVM7 thermal physics**, **Ubidots MQTT/TLS telemetry**, and **LittleFS offline store-and-forward buffering**.

![v7 vs v8 Held-Out Benchmark](ml/fig_v7_vs_v8_benchmark.png)

## Key Capabilities (v2.0 Upgrade)
- **Bidirectional Edge-AI v8 (`edge_ml_model_v8.h`):** Pure-C 20-tree Gradient Boosted Decision Tree (GBDT) ensembles for **both** Heat (`>= 8°C`) and Freeze (`<= 2°C`) prediction—zero cloud ML dependency, sub-millisecond ESP32 inference.
- **Live Real-Time Mode 2 ML:** Physical SHT30-DIS readings accumulate into real sliding buckets (10-min field mode or 10-sec bench ice-pack test mode via `T`), running bidirectional Edge-AI v8 + Arrhenius VVM7 + freeze exposure tracking live.
- **Zero-Loss LittleFS Offline Buffer:** Automatically saves unsent JSON payloads to `/ubidots_offline.log` (200 KB ring cap) during Wi-Fi/TLS outages and drains them in order upon reconnect.
- **Production Hardening:** Credentials separated into gitignored `config.h` (`config.example.h` template provided), ESP32 hardware task watchdog (`esp_task_wdt`), and local LED/buzzer alert pin hooks.

## Held-Out Benchmark (53 Unseen Nepal Vaccine-Carrier Files, n = 15,601 Windows)
Trained on **215 inside-carrier LogTag TRIX-8 CSVs** (`71,770` operational `[2°C, 8°C)` windows) and evaluated on **53 strictly unseen held-out files** (`15,601` windows) from the [Mendeley Data Nepal Thermal Dataset](https://data.mendeley.com/datasets/j277dvs69g/1) ([Kumar et al., *Vaccine: X*, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8867128/)).

| Model | Target (60-min Horizon) | Held-Out ROC-AUC | Precision | Recall | F1 Score | False Positive Rate |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| Warming-Rate Baseline | Heat (`>= 8°C`) | `0.7256` | — | — | — | — |
| Decision Tree v7 (Legacy) | Heat (`>= 8°C`) | `0.8497` | `50.1%` | `62.8%` | `55.7%` | `3.04%` |
| **GBDT v8 (New)** | **Heat (`>= 8°C`)** | **`0.8833`** | **`71.6%`** | **`55.6%`** | **`62.6%`** | **`1.07%`** |
| **GBDT v8 (New)** | **Freeze (`<= 2°C`)** | **`0.9495`** | **`61.4%`** | **`80.3%`** | **`69.5%`** | **`3.07%`** |

## Hardware Prototype & Single-Side ESP32 Pinout
All 7 active jumpers sit cleanly on the **left pin column** of the ESP32-WROOM-32 DevKit:

| Component | Module Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **SHT30-DIS** (I2C, `0x44`) | `VCC` / `GND` | `3V3` / `GND` | Dedicated short jumpers |
| **SHT30-DIS** (I2C, `0x44`) | `SDA` / `SCL` | `GPIO 26` / `GPIO 25` | Single-side I2C bus |
| **GY-NEO6MV2 GPS** | `VCC` / `GND` | `VIN (5V)` / `GND` | Isolated 5 V feed for onboard 3.3 V LDO |
| **GY-NEO6MV2 GPS** | `TX` / `RX` | `GPIO 33` / `GPIO 32` | UART2 @ `9,600` baud + ceramic patch antenna |

![Physical Hardware Prototype](docs/assets/hardware_prototype.jpg)

## Quickstart
1. Open `firmware/ColdChain_EdgeAI_v2/ColdChain_EdgeAI_v2.ino` in Arduino IDE (ESP32 Board Package).
2. Copy `config.example.h` to `config.h` and fill in your 2.4 GHz `WIFI_SSID`, `WIFI_PASSWORD`, and `UBIDOTS_TOKEN`.
3. Install `Adafruit SHT31`, `PubSubClient`, and `TinyGPSPlus`, then flash to ESP32.
4. Open Serial Monitor at **`115200` baud** and send `1` (Nepal Heat replay), `F` (Nepal Freeze replay), `2` (live SHT30 + real-time v8 ML), `T` (10 s bench vs. 10 min field buckets), `B` (LittleFS), `G` (GPS), or `S` (system info).

## Repository Layout
- `firmware/ColdChain_EdgeAI_v2/` — Upgraded v2.0 bidirectional firmware + `edge_ml_model_v8.h` + `config.example.h`
- `firmware/legacy_see_demo/` — Original CS2404 SEE-evaluated two-mode demo sketch (`edge_ml_tree_v7.h`)
- `ml/` — Reproducible pure-NumPy GBDT training & C-export script (`train_edge_ml_v8.py`), benchmark JSON, and chart
- `tests/` — Native C++ verification suite (`test_edge_ml_v8.cpp`: 250k fuzz vectors + NaN guards + held-out replay traces)
- `docs/` — CS2404 Final Report, IEEE Paper, SEE Presentation, and prototype photos

## Authors & References
- **Authors:** Manish Reddy (`1RUA25CSE0247`), M. Likith (`1RUA25CSE0236`), Hemanth D (`1RUA25CSE0189`), Hitesh. R (`1RUA25CSE0192`) — School of Computer Science and Engineering, RV University, Bengaluru.
- **Dataset:** A. Sibole, S. Diesburg, and S. Kumar (2021), *Mendeley Data*, DOI: [`10.17632/j277dvs69g.1`](https://data.mendeley.com/datasets/j277dvs69g/1).
- **Study:** S. Kumar et al. (2022), *Vaccine: X*, vol. 10, p. 100146 ([PMC8867128](https://pmc.ncbi.nlm.nih.gov/articles/PMC8867128/)).
