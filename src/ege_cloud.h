// ege_cloud.h - Ege (wifi + cloud + buzzer + eyes)
#ifndef EGE_CLOUD_H
#define EGE_CLOUD_H

void ege_setup();           // call once in setup()
void ege_loop(int co2);     // call every loop(), give the value from get_CO2_level()

#endif
