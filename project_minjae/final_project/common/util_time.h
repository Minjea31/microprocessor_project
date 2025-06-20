#ifndef UTIL_TIME_H
#define UTIL_TIME_H

void format_elapsed(int total_seconds, char* buffer, size_t size);
void get_date_display(char* buffer, size_t size);
void save_log(int total_seconds);

#endif // UTIL_TIME_H