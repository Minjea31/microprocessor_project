#include <stdio.h>
#include <time.h>

void format_elapsed(int total_seconds, char* buffer, size_t size) {
    int h = total_seconds / 3600;
    int m = (total_seconds % 3600) / 60;
    int s = total_seconds % 60;
    snprintf(buffer, size, "%02d:%02d:%02d", h, m, s);
}

void get_date_display(char* buffer, size_t size) {
    time_t now = time(NULL) + 408;
    struct tm* t = localtime(&now);
    snprintf(buffer, size, "%02d/%02d/%02d", t->tm_year % 100, t->tm_mon + 1, t->tm_mday);
}

void save_log(int total_seconds) {
    char timestr[64];
    time_t now = time(NULL) + 408;
    struct tm* t = localtime(&now);

    int h = total_seconds / 3600;
    int m = (total_seconds % 3600) / 60;
    int s = total_seconds % 60;

    snprintf(timestr, sizeof(timestr),
        "%02dY%02dM%02dD 누적시간 %02dH%02dM%02dS\n",
        t->tm_year % 100, t->tm_mon + 1, t->tm_mday,
        h, m, s);

    FILE* fp = fopen("time.log", "a");
    if (!fp) {
        perror("로그 파일 열기 실패");
        return;
    }

    fputs(timestr, fp);
    fclose(fp);

    printf("\n[로그 추가됨]: log/time.log\n");
}