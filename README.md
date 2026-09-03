# Corolla Trip Computer

Computador de bordo OEM+ para Toyota Corolla XEi 2000 (AE112), motor 7A-FE 1.8 16V e câmbio manual.

O projeto usa dois firmwares:
- **ESP32-C3 SuperMini**: simulador de sinais automotivos em bancada.
- **ESP32-S3 N16R8**: computador de bordo principal.

## Stack
- C++17
- PlatformIO
- ESP-IDF
- FreeRTOS
- U8g2
- NVS
- ESP_LOGx
- Unity
- Git

## Leia primeiro
1. `docs/PROJECT_CONTEXT.md`
2. `docs/ARCHITECTURE.md`
3. `docs/SOFTWARE_REQUIREMENTS.md`
4. `docs/AI_GUIDELINES.md`
5. `docs/OPEN_QUESTIONS.md`

## Princípios
- Domain independente do hardware.
- Nenhum valor automotivo não medido é definitivo.
- ISR mínima.
- Evitar estado global mutável e alocação dinâmica recorrente em caminhos críticos.
- Protoboard é somente bancada.
- PCB final terá proteção automotiva adequada.
