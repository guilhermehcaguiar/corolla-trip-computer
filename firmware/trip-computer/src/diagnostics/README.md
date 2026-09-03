# diagnostics/

Fault detection, watchdog, self-test and health reporting. Fault taxonomy lives
in shared/models/FaultCode.h; this layer decides when a fault occurs and how to
surface it (log, snapshot, storage).

Implemented in S7. Empty at bootstrap.