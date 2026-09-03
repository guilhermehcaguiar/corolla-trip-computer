# application/

Orchestration: owns the few FreeRTOS tasks (Input/Processing, Application, UI,
Storage), wires layers together via DI and manages the snapshot pipeline.
Never contains domain math or device code.

Implemented in S2. Empty at bootstrap.