#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "analytics.h"

void analytics_show_category_chart(const LedgerSystem* sys) {
    char cats[20][32];
    double totals[20] = { 0 };
    int cat_count = 0;
    double grand_total = 0.0;

    for (int i = 0; i < sys->count; i++) {
        const Record* r = &sys->records[i];
        if (r->is_income) continue;
        grand_total += r->amount;
        int found = -1;
        for (int j = 0; j < cat_count; j++) {
            if (strcmp(cats[j], r->category) == 0) {
                found = j;
                break;
            }
        }
        if (found == -1 && cat_count < 20) {
            strcpy(cats[cat_count], r->category);
            totals[cat_count] = r->amount;
            cat_count++;
        }
        else if (found != -1) {
            totals[found] += r->amount;
        }
    }

    printf("\n\033[36m=== 類別支出佔比與長條圖 ===\033[0m\n");
    if (grand_total <= 0.0) {
        printf("目前沒有支出紀錄可供分析。\n");
        return;
    }

    for (int i = 0; i < cat_count; i++) {
        double pct = (totals[i] / grand_total) * 100.0;
        int bars = (int)(pct / 4.0); // 每 4% 畫一格
        printf("%-8s | %8.0f 元 (%5.1f%%) ", cats[i], totals[i], pct);
        printf("\033[34m");
        for (int b = 0; b < bars; b++) printf("#");
        printf("\033[0m\n");
    }
    printf("總支出：%.0f 元\n", grand_total);
}

void analytics_show_top5(const LedgerSystem* sys) {
    Record temp[MAX_RECORDS];
    int n = 0;
    for (int i = 0; i < sys->count; i++) {
        if (!sys->records[i].is_income) {
            temp[n++] = sys->records[i];
        }
    }
    // 氣泡排序 (由大到小)
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (temp[j].amount < temp[j + 1].amount) {
                Record t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    printf("\n\033[36m=== Top 5 最高消費排行榜 ===\033[0m\n");
    int limit = n < 5 ? n : 5;
    if (limit == 0) {
        printf("目前沒有支出紀錄。\n");
        return;
    }
    for (int i = 0; i < limit; i++) {
        printf("No.%d | %s | %-8s | %8.0f 元 | %s\n",
            i + 1, temp[i].date, temp[i].category, temp[i].amount, temp[i].note);
    }
}

void analytics_detect_anomalies(const LedgerSystem* sys) {
    double sum = 0.0;
    int n = 0;
    for (int i = 0; i < sys->count; i++) {
        if (!sys->records[i].is_income) {
            sum += sys->records[i].amount;
            n++;
        }
    }
    printf("\n\033[36m=== 消費波動率 (標準差) 與異常偵測 ===\033[0m\n");
    if (n < 2) {
        printf("支出筆數不足 2 筆，無法計算標準差。\n");
        return;
    }
    double mean = sum / n;
    double var_sum = 0.0;
    for (int i = 0; i < sys->count; i++) {
        if (!sys->records[i].is_income) {
            double diff = sys->records[i].amount - mean;
            var_sum += diff * diff;
        }
    }
    double stddev = sqrt(var_sum / n); // 使用 math.h 的 sqrt()
    double threshold = mean + 1.5 * stddev;

    printf("平均單筆支出：%.1f 元 | 標準差：%.1f 元 | 異常門檻 (>平均+1.5倍標準差)：%.1f 元\n",
        mean, stddev, threshold);

    int found = 0;
    for (int i = 0; i < sys->count; i++) {
        const Record* r = &sys->records[i];
        if (!r->is_income && r->amount > threshold) {
            printf("\033[31m[異常高額]\033[0m %s | %-8s | %.0f 元 | %s\n",
                r->date, r->category, r->amount, r->note);
            found++;
        }
    }
    if (!found) printf("\033[32m未偵測到異常高額消費，支出相當穩定！\033[0m\n");
}

// 遞迴實作複利計算
double analytics_compound_recursive(double principal, double monthly_add, double monthly_rate, int months) {
    if (months <= 0) return principal;
    double next = principal * (1.0 + monthly_rate) + monthly_add;
    return analytics_compound_recursive(next, monthly_add, monthly_rate, months - 1);
}

int analytics_months_to_goal(double current, double monthly_add, double monthly_rate, double goal) {
    if (current >= goal) return 0;
    int months = 0;
    while (current < goal && months < 600) {
        current = current * (1.0 + monthly_rate) + monthly_add;
        months++;
    }
    return months;
}