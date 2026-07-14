#ifndef __NONGLI_H__
#define __NONGLI_H__

#include <Arduino.h>

extern const char* nl_jq_text[24];
extern const char* nl_tg_text[10];
extern const char* nl_dz_text[12];
extern const char* nl_sx_text[12];

void nl_month_days(int year, int month, int lunarDates[31]);
void nl_year_jq(int year, int jqAccDate[24]);
int nl_tg(int year);
int nl_dz(int year);

#endif
