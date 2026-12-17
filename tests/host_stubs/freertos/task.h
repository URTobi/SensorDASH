#pragma once
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,unsigned,void*,int,void*,int){return pdPASS;}
inline void vTaskDelay(unsigned){}

inline void vTaskDelete(void*){}
