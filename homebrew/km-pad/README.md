# Mini PS5 K&M pad
Portable keyboard+mouse -> DualSense mapping core (host-tested) plus a
payload skeleton. Injection/HID seams are labelled in payload_main.c;
full research in docs/ps5/KM-PAD-14.40.md. Existing PS5 Control Hub is
the try-first route for system-wide K&M on 14.40 (claimed, untested).
Build: `make test`; payload: `PS5_PAYLOAD_SDK=... make payload`.
