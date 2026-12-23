#include <stdlib.h>
#include "days_unit_tests.h"
#include "parse_unit_tests.h"

/**
 * Run every unit test.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  int failures = run_parse_unit_tests();
  failures += run_days_unit_tests();
  if (failures != 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
