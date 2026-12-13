# HMAC-SHA256 Authenticated Messaging (Python + ESP32)

Client-server prototype authenticating messages between a Python client and an ESP32 over HTTP using **HMAC-SHA256**.

## Files
- `client.py` — Sends a message + HMAC-SHA256 signature via HTTP POST.
- `esp32_hmac_server.ino` — Verifies the incoming HMAC-SHA256 digest on the ESP32 using `mbedtls`.

## Setup
1. Update `ssid`, `password`, and `SECRET_KEY` in `esp32_hmac_server.ino` before flashing.
2. Flash the ESP32 and check its IP address on the Serial Monitor (`115200` baud).
3. Run `python client.py` with the matching secret key.
