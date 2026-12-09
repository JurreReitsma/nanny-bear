# Guardian Bear dashboard

Operations console for the Guardian Bear (smart teddy bear, ESP32, Group 2 THUAS ACS Q2).

- `dashboard.py` - Streamlit console: live values, charts, device-twin mode switch, direct methods
- `bridge.py` - reads Azure IoT Hub telemetry (Event Hub-compatible endpoint), stores it, sends ntfy phone alerts, offline watchdog
- Live on Render (free web service): the bridge runs inside the dashboard (`conf.py`). Keys are Render **Environment** variables, never in Git.
- Offline demo with fake data: `GB_DEMO=1 streamlit run dashboard.py`
