# Stage 03b - Sample Window & Filtering

Extract the existing descending in-place sort and trimmed mean into FishHxTrimmedMean10 for Fish ESP8266 only. Preserve integer truncation before precision multiplication, calibration, cadence and native non-Fish code. Six signed 24-bit samples fit in int32_t. No additional persistent storage. Runtime recovery frees Hx and HxInit uses calloc, resetting the sample window. Physical qualification and validation remain open.

Host test: hx_filter_test.cpp. Target build and hardware acceptance pending.
