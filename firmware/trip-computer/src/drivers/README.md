# drivers/

Device/peripheral drivers layered on top of hal/ (e.g. U8g2 display session,
pulse counters, ADC channel). Drivers know how to talk to a device, never what
the data means.

Implemented in S2/S5. Empty at bootstrap.