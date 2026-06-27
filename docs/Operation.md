# 🕹️ Operational Logic

### Main Execution (`loop`)
The `loop()` function executes a periodic task every 1000ms:
1. Synchronizes sensor acquisition.
2. Updates internal variables (`temperature`, `humidity`, `internalTemperature`).
3. Refreshes the display and serial output.

### Finite State Machine (FSM)
The system supports multiple display modes, cycled via the 'Mode' button:
* **AUTO**: Automatic rotation (1 sec) between all measured values.
* **FIXED**: Static display of a single selected metric.
