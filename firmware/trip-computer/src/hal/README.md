# hal/

Thin, low-level ESP-IDF wrappers around board hardware (GPIO, ADC, SPI, timers,
ISR registration, button reads, display pins). No business logic here.

Ownership: callers own instances; HAL types never allocate or cache policy.
Concurrency: guarded by the task that owns them; ISRs only toggle a queue/handler
provided by the caller.

Implemented in S2/S3. Empty at bootstrap.