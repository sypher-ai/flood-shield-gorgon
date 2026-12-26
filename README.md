# Flood Shield — Server Flood Simulation & Zero-Trust Integrity Shield
**[▶ Launch Interactive Live Demo](https://sypher-ai.github.io/flood-shield-gorgon/)**

A real-time 2D computer graphics application built in **C++17** using the **Gorgon Graphics Framework**. It visualizes how a request flood impacts a bounded FIFO server queue and how simple perimeter defences mitigate the overload.

## Features
- **Custom Rasterization Pipeline:** Alpha blending, Bresenham lines, Midpoint circles, anti-aliased discs, gradients, a 5×7 bitmap font, and a gravity-based particle system drawn directly to an RGBA bitmap (880×720).
- **Fixed-Timestep Animation:** Runs at 30 simulation ticks/second independently of frame rate via `BeforeFrameEvent`.
- **Integrity Shield (FNV-1a):** Verifies packet signatures (`secret + nonce + payload`) without inspecting ground-truth bot flags.
- **Per-Source Rate Limiter:** Limits each source to 12 requests per 1-second window.
- **Bidirectional Auto-Scale:** Dynamically scales server capacity between 50 and 300 req/s based on load and queue depth.
- **Hash-Chained Audit Ledger:** Appends a linked block every 25 blocked packets.

## Results (after 10 simulated seconds)
| Case | Load | Queue | Latency | Legit OK / dropped | Blocked | Legit served |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| Normal traffic | 36% | 0 | 20 ms | 152/0 | 0 | 100% |
| Flood, no defence | 430% | 98 | 1960 ms | 105/16 | 0 | 87% |
| Flood + shield | 40% | 0 | 20 ms | 152/0 | 1725 | 100% |
| Flood + rate limiter | 142% | 96 | 1920 ms | 116/6 | 1242 | 95% |
| Flood + auto-scale | 73% | 0 | 20 ms | 152/0 | 0 | 100% |

## Controls
- **Play / Pause** and **Step +10**
- **Bot Flood: ON / OFF**, **Bots ±50**, **Cap ±15**
- **Shield**, **Rate Limit**, **Auto-Scale**, **Reset All**

## Note
This is an educational simulation and does not generate real network traffic. `FNV-1a` is used for clarity; production systems should use cryptographic MACs such as `HMAC-SHA-256`.
