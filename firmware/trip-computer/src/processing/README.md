# processing/

Filters, debounce and signal-to-domain conversions (e.g. pulse counts -> speed
via calibration). Pure C++17 where possible; may hold small state per signal.
Consumes input events, produces domain data. No ESP-IDF calls.

Implemented in S3. Empty at bootstrap.