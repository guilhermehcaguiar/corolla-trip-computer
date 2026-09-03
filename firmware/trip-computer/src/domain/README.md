# domain/

Pure domain logic, fully independent of ESP-IDF/FreeRTOS/hardware: engines
(TripEngine, ConsumptionEngine, RangeEngine), CalibrationConfig, validation and
rules. Everything here is unit-testable on the host without hardware.

Engines land in S4. CalibrationConfig already exists in this directory.