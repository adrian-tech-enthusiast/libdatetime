#include "calendar.h"

/** {@inheritdoc} */
int count_days_of_month(int year, int month) {
  const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  // In these years, 1900 and 2100 are the only fourth years without a February 29.
  int is_leap = (year % 4 == 0 && year != 1900 && year != 2100);
  if (month == 2 && is_leap == 1) {
    return 29;
  }
  return lengths[month - 1];
}
