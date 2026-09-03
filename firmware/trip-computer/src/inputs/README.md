# inputs/

Signal acquisition and event publishing: converts raw edges/levels from drivers
into typed input events (pulses, levels, button presses) pushed into queues/ring
buffers for processing. No domain math here.

Implemented in S3. Empty at bootstrap.