# storage/

Persistence via NVS: CalibrationConfig, settings and the last trip, using
controlled checkpoints. No high-frequency writes; no NVS calls from ISR.

Implemented in S6. Empty at bootstrap (only nvs_flash_init in main.cpp).