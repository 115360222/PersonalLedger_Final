#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "ledger.h"
#include "analytics.h"
#include "ui.h"

int main(void) {
    ui_setup_console();
    LedgerSystem sys;
    ledger_init(&sys);
    ledger_load(&sys, DATA_FILE);

    int choice;
    while (1) {
        ui_clear_screen();
        ui_show_banner(&sys);
        printf("  [1] 新增收支紀錄          [6] 類別佔比長條圖\n");
        printf("  [2] 查看所有帳目          [7] Top 5 最高消費與異常偵測\n");
        printf("  [3] 修改 / 刪除帳目       [8] 複利儲蓄目標試算 (遞迴)\n");
        printf("  [4] 關鍵字模糊搜尋        [9] 匯出 CSV 報表 (Win32視窗)\n");
        printf("  [5] 設定月預算上限        [10] 一鍵生成 Demo 測試資料\n");
        printf("  [0] 儲存並離開系統\n");
        printf("\n請輸入功能編號: ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {
        case 1: {
            char date[16], cat[32], note[MAX_STR];
            int is_inc;
            double amt;
            printf("日期 (YYYY-MM-DD): "); scanf("%15s", date);
            printf("類型 (1=收入, 0=支出): "); scanf("%d", &is_inc);
            printf("類別 (飲食/交通/娛樂/購物/薪資/其他): "); scanf("%31s", cat);
            printf("金額: "); scanf("%lf", &amt);
            printf("備註 (不含空白): "); scanf("%63s", note);
            int id = ledger_add(&sys, date, is_inc, cat, amt, note);
            ledger_save(&sys, DATA_FILE);
            printf("\033[32m新增成功！ID = %d\033[0m\n", id);
            if (!is_inc) ui_check_budget_alert(&sys, date);
            ui_pause();
            break;
        }
        case 2:
            ledger_list_all(&sys);
            ui_pause();
            break;
        case 3: {
            ledger_list_all(&sys);
            int sub, id;
            printf("\n1=修改, 2=刪除, 0=取消: ");
            scanf("%d", &sub);
            if (sub == 2) {
                printf("輸入要刪除的 ID: "); scanf("%d", &id);
                if (ledger_delete(&sys, id)) {
                    ledger_save(&sys, DATA_FILE);
                    printf("\033[32m刪除成功！\033[0m\n");
                }
                else printf("\033[31m找不到該 ID。\033[0m\n");
            }
            else if (sub == 1) {
                char date[16], cat[32], note[MAX_STR];
                int is_inc;
                double amt;
                printf("輸入要修改的 ID: "); scanf("%d", &id);
                printf("新日期 (YYYY-MM-DD): "); scanf("%15s", date);
                printf("新類型 (1=收入, 0=支出): "); scanf("%d", &is_inc);
                printf("新類別: "); scanf("%31s", cat);
                printf("新金額: "); scanf("%lf", &amt);
                printf("新備註: "); scanf("%63s", note);
                if (ledger_update(&sys, id, date, is_inc, cat, amt, note)) {
                    ledger_save(&sys, DATA_FILE);
                    printf("\033[32m修改成功！\033[0m\n");
                }
                else printf("\033[31m找不到該 ID。\033[0m\n");
            }
            ui_pause();
            break;
        }
        case 4: {
            char kw[MAX_STR];
            printf("請輸入關鍵字 (備註或類別): ");
            scanf("%63s", kw);
            ledger_search_keyword(&sys, kw);
            ui_pause();
            break;
        }
        case 5: {
            printf("目前月預算上限: %.0f，請輸入新上限: ", sys.monthly_budget);
            scanf("%lf", &sys.monthly_budget);
            ledger_save(&sys, DATA_FILE);
            printf("\033[32m已更新月預算上限！\033[0m\n");
            ui_pause();
            break;
        }
        case 6:
            analytics_show_category_chart(&sys);
            ui_pause();
            break;
        case 7:
            analytics_show_top5(&sys);
            analytics_detect_anomalies(&sys);
            ui_pause();
            break;
        case 8: {
            double principal, add, rate_year, goal;
            int months;
            printf("初始本金: "); scanf("%lf", &principal);
            printf("每月定額存入: "); scanf("%lf", &add);
            printf("預估年化報酬率 (%%，例如 5): "); scanf("%lf", &rate_year);
            printf("試算月數: "); scanf("%d", &months);
            double monthly_rate = (rate_year / 100.0) / 12.0;
            double final_amt = analytics_compound_recursive(principal, add, monthly_rate, months);
            printf("\n\033[32m經過 %d 個月後，預估累積金額為: %.0f 元\033[0m\n", months, final_amt);
            printf("若想倒推達標時間，請輸入儲蓄目標金額 (輸入0略過): ");
            scanf("%lf", &goal);
            if (goal > 0) {
                int need = analytics_months_to_goal(principal, add, monthly_rate, goal);
                printf("達成 %.0f 元目標預估還需要 \033[33m%d 個月\033[0m。\n", goal, need);
            }
            ui_pause();
            break;
        }
        case 9:
            ui_export_csv_dialog(&sys);
            ui_pause();
            break;
        case 10:
            ui_generate_demo_data(&sys);
            ui_pause();
            break;
        case 0:
            ledger_save(&sys, DATA_FILE);
            printf("資料已儲存，感謝使用！\n");
            return 0;
        default:
            printf("無效的選項。\n");
            ui_pause();
            break;
        }
    }
    return 0;
}