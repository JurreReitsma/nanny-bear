# Ege - wifi / cloud part

my files:
- `src/ege_cloud.cpp` + `src/ege_cloud.h` : wifi, mqtt over tls to azure iot hub, active buzzer, rgb eyes
- `src/ege_secrets.h` : wifi + sas token, NOT on github (only on my laptop)
- `dashboard/` : the website (streamlit), runs on render: https://guardian-bear-dashboard.onrender.com

my code does not change other files. it gets the co2 value from `get_CO2_level()` (teammate).
to run it, main.cpp needs 3 lines:
```cpp
#include "ege_cloud.h"      // top
ege_setup();                // end of setup()
ege_loop(co2_ppmValue);     // end of loop(), after get_CO2_level()
```

pins: buzzer 19, left eye 25/26/27, right eye 32/33/23.
cloud: telemetry every 15s (+ right away on co2 alarm). dashboard buttons = direct methods
buzz / stopBuzz / identify / getStatus, mode via device twin. sas token expires 25 Dec 2026.
