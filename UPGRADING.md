# Upgrading libdatetime

What a program has to change for each new major version of libdatetime, with the newest first.

## From version 1 to version 2

**Look at each comparison with 1 first.** `datetime_to_days()`, `datetime_from_days()` and
`datetime_format()` gave 1 for every mistake. Now they say what is wrong, as `datetime_parse()`
does, so `status == 1` finds only some of the mistakes. A comparison with 0 is still right, because
`DATETIME_OK` is 0.

| Version 1 | Version 2 |
|---|---|
| `if (datetime_to_days(&datetime, &days) != 0)` | `if (datetime_to_days(&datetime, &days) != DATETIME_OK)`, and the same for the other two |
| `DATETIME_BAD_FORMAT` | `DATETIME_WRONG_FORM`, and `DATETIME_BAD_ARGUMENT` for a pointer that is NULL |
| `DATETIME_BAD_VALUE` | `DATETIME_NO_SUCH_TIME` |
| `lround(1440 * (end_days - start_days))` | `datetime_minutes_between(&start, &end, &minutes)` |
| `datetime_parse()`, and then `datetime_to_days()` | `datetime_text_to_days(text, length, &days)`, when only the days are needed |
| `datetime_to_days()`, a sum, and `datetime_from_days()` | `datetime_add_minutes(&datetime, minutes, &later)` |
| a function of your own that writes the time for `logger_set_time()` of liblogger | `datetime_write_log_time`, as it is, with `#include <datetime_logger.h>` |

The new functions in the last four rows are an offer: the old way works as before.

**After a mistake, the result has changed.** In version 1, it was what the program had put there.
Now the days are NaN, and a date and time has the month 0, which every function refuses. A program
that sets a value for a wrong text before the call sets it after the call now. A text still stays as
it was.

The library has four headers now. Install all of them. Every result has the same bits as before.

The file of the library has its main version in its name now: `libdatetime.so.2`, with
`libdatetime.so` as a link to it. The README has both commands. A program that is linked again
looks for `libdatetime.so.2` then, and never starts with another main version.
