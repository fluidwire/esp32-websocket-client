# ESP32-WEBSOCKET-CLIENT — stream sensor data over a WebSocket

IoT example by [Fluidwire](https://fluidwire.com/).

Opens a persistent WebSocket connection to a server and streams sensor readings as JSON frames every few seconds, auto-reconnecting if the link drops. This is the live-dashboard counterpart to MQTT: one always-on socket your browser can read in real time, no broker required. The demo uses the ESP32's built-in temperature and hall sensors so it runs with zero extra hardware.

## What it does

- Connects to WiFi using credentials in `config.h`
- Opens a WebSocket to your server (`WS_HOST:WS_PORT WS_PATH`)
- Every 3 s, sends JSON: `{"device":"fluidwire-esp32-demo","temp_c":53.3,"hall":-12,"uptime_s":9}`
- Prints anything the server sends back
- Auto-reconnects every 5 s if the socket or WiFi drops

## Required hardware

- 1x ESP32 dev board (DevKitC, NodeMCU-32, WROOM — anything with WiFi)
- Nothing else for the demo (built-in sensors). Swap `readSensors()` for a real sensor when you're ready.

## Required libraries

Install via the Arduino IDE Library Manager (**Sketch → Include Library → Manage Libraries…**):

- **WebSockets** by Markus Sattler (shows as *arduinoWebSockets*)
- **ArduinoJson** by Benoit Blanchon (v7+)

You also need the ESP32 core installed via **Boards Manager**: search for `esp32` by Espressif Systems.

## Setup

1. Copy `config.h.example` to `config.h`.
2. Edit `config.h` with your WiFi SSID/password and the WebSocket server's host, port, and path.
3. Stand up a server to receive frames. Quick Node.js test server:
   ```
   npm i ws
   node -e "const {WebSocketServer}=require('ws'); new WebSocketServer({port:8080}).on('connection',s=>s.on('message',m=>console.log(''+m)));"
   ```
   Set `WS_HOST` to your PC's LAN IP, `WS_PORT` to `8080`, `WS_PATH` to `/`.
4. Select **Tools → Board → ESP32 Dev Module** and the correct COM port, then **Upload**.

## Expected output

Open **Tools → Serial Monitor**, baud rate **115200**:

```
WiFi: connecting to your-wifi-ssid .... OK, ip=192.168.1.42
WS: connected to 192.168.1.50:8080/
WS send -> {"device":"fluidwire-esp32-demo","temp_c":53.3,"hall":-12,"uptime_s":3}
WS send -> {"device":"fluidwire-esp32-demo","temp_c":53.1,"hall":-9,"uptime_s":6}
```

Your test server prints each frame as it arrives.

## Troubleshooting

- **`WS: disconnected` repeating** — server unreachable. Confirm the server is running, `WS_HOST` is your PC's LAN IP (not `localhost`), and your firewall allows the port.
- **Connects then immediately drops** — wrong `WS_PATH`. Many servers expect a specific path; match what the server registers.
- **Nothing prints on the server** — the ESP32 and server are on different subnets/VLANs, or a router is isolating clients. Put both on the same WiFi.
- **`temp_c` looks too high** — the ESP32 internal sensor reads the die temperature, which runs warm. It's only here so the demo needs no wiring; replace `readSensors()` with your real sensor.
- **WiFi connect spins forever** — `WIFI_SSID` wrong, or a 5 GHz-only network. ESP32 (non-S3) is 2.4 GHz only.

## Security note

Don't commit `config.h`. The `.gitignore` already excludes it; only `config.h.example` is tracked. For anything beyond a LAN demo, use a TLS WebSocket (`wss://`, `beginSSL()`) and authenticate the device to your server.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — we ship IoT building blocks and are happy to help.
