#pragma once
#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "ledger.h"

void analytics_show_category_chart(const LedgerSystem* sys);
void analytics_show_top5(const LedgerSystem* sys);
void analytics_detect_anomalies(const LedgerSystem* sys);
double analytics_compound_recursive(double principal, double monthly_add, double monthly_rate, int months);
int analytics_months_to_goal(double current, double monthly_add, double monthly_rate, double goal);

#endif