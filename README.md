# libdatetime

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdatetime/actions/workflows/unit-tests.yml) |

A small, safe C library that reads dates and times and counts the days between them. It reads one
form of [ISO 8601](https://www.iso.org/standard/70907.html), and counts the days with
[Howard Hinnant's algorithm](https://howardhinnant.github.io/date_algorithms.html). A wrong date is
refused, and your program learns what is wrong with it.

## Features

- **One form:** `datetime_parse()` reads `2026-12-23T09:05`, and nothing else. It is one form of
  ISO 8601, without seconds and without a time zone.
- **Real days only:** February 30 is refused, and so is February 29 in a year that isn't a leap
  year.
- **Two kinds of mistake:** a text of another form, and a day or time that doesn't exist. So your
  program can tell its user which one it is, and each answer has a sentence for that.
- **Nothing old after a mistake:** the days become NaN, the minutes 0, and a date gets the month 0,
  which every function refuses. So no program goes on with the result from before.
- **Out of a longer line:** you give the length, so the text needs no zero byte at its end.
- **Days as a number:** `datetime_to_days()` counts from 1970-01-01, with the time as a fraction of
  the day. It knows no time zone, so the same date gives the same number wherever the computer is.
- **Back again:** `datetime_from_days()` turns a number of days back into a date and time, rounded
  to the nearest minute.
- **Whole minutes:** `datetime_minutes_between()` counts the minutes between two dates and times,
  and `datetime_add_minutes()` gives the one that is some minutes later. Both are exact.
- **As a text:** `datetime_format()` writes a date and time as `2026-12-23T09:05`, the form that
  `datetime_parse()` reads.
- **The time now:** `datetime_write_now()` writes it in UTC with seconds, as `2026-12-31 14:30:05`,
  for the lines of a log. It doesn't use `gmtime()`, which isn't safe with several threads.
  `datetime_write_log_time()` is the same for a logger that asks for a yes or no.
- **A stopwatch:** `datetime_start_stopwatch()` and `datetime_elapsed_seconds()` measure how long
  something took. Nobody can set their clock, so a change of the computer's time does no harm.
- **Nothing hidden:** the library asks for no memory, prints nothing, and doesn't look at the
  computer's time zone or language. Only `datetime_clock.h` looks at its clock. The library keeps
  nothing between two calls, so several threads can use it at the same time.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| ISO 8601-1:2019, [Date and time: Representations for information interchange, Part 1: Basic rules](https://www.iso.org/standard/70907.html) | the form `2026-12-23T09:05` | `datetime_parse()` |
| Howard Hinnant, [chrono-Compatible Low-Level Date Algorithms](https://howardhinnant.github.io/date_algorithms.html), `days_from_civil` | the days since 1970-01-01, in cycles of 400 years | `datetime_to_days()` |
| Howard Hinnant, [chrono-Compatible Low-Level Date Algorithms](https://howardhinnant.github.io/date_algorithms.html), `civil_from_days` | a date from the days since 1970-01-01, in cycles of 400 years | `datetime_from_days()` |

What is different:

- **One form only:** ISO 8601 has many more, such as dates without hyphens, weeks and periods. The
  library refuses all of them, and also `24:00` for the end of a day.
- **No timestamp of the internet:**
  [RFC 3339](https://www.rfc-editor.org/rfc/rfc3339.html#section-5.6) asks for the seconds and the
  time zone, and this form has neither. The text of `datetime_write_now()` has the seconds, and
  `datetime_parse()` doesn't read it.
- **The years 0000 to 9999:** Hinnant's algorithm goes further in both directions.
- **The Gregorian calendar in all years,** as in ISO 8601: a day before October 15, 1582 has another
  date in most history books, because they use the Julian calendar for it.

## Requirements

You need a C compiler, such as `gcc` or `clang`, and a system with POSIX, such as Linux, macOS or a
BSD: C11 has no clock that nobody can set, and the stopwatch needs one. The library uses nothing but
C's own library.

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program
that uses libdatetime doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | tells whether a number is between two others |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdatetime/releases). These commands
install version 2.0.1:

1. Download the library and its four headers:

   ```bash
   VERSION=v2.0.1
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdatetime/releases/download/$VERSION/libdatetime.so.2 -o /usr/local/lib/libdatetime.so.2
   sudo ln -sf libdatetime.so.2 /usr/local/lib/libdatetime.so
   for header in datetime datetime_status_codes datetime_clock datetime_logger; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libdatetime/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libdatetime.so
   ```

To put the library into your program instead, link `libdatetime.a` from the same release:

```bash
gcc -o my_program my_program.c libdatetime.a -lm
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`. It
compiles with `-ffp-contract=off`, so a number next to half a minute is rounded to the same minute
with every instruction set of a 64-bit x86 machine.

## Usage

### Example: the time between two dates

```c
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <datetime.h>

/**
 * Read a date and time, and say what is wrong with it.
 *
 * @param const char *text
 *   The date and time.
 * @param struct datetime *datetime_out
 *   Receives it.
 *
 * @return enum datetime_status
 *   DATETIME_OK, or what is wrong with the text.
 */
static enum datetime_status read_date(const char *text, struct datetime *datetime_out) {
  size_t length = strlen(text);
  enum datetime_status status = datetime_parse(text, length, datetime_out);
  if (status != DATETIME_OK) {
    const char *reason = datetime_status_text(status);
    fprintf(stderr, "Error: \"%s\": %s\n", text, reason);
  }
  return status;
}

int main(void) {
  struct datetime start;
  struct datetime end;
  if (read_date("2024-02-28T18:00", &start) != DATETIME_OK || read_date("2024-03-01T06:00", &end) != DATETIME_OK) {
    return EXIT_FAILURE;
  }
  int64_t minutes;
  enum datetime_status status = datetime_minutes_between(&start, &end, &minutes);
  if (status != DATETIME_OK) {
    const char *reason = datetime_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("%" PRId64 " hours lie between them.\n", minutes / 60);
  return EXIT_SUCCESS;
}
```

It prints:

```text
36 hours lie between them.
```

With `2024-02-30T06:00` in it, the program says that there is no such day, and ends with an error.

### Example: three days later

```c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <datetime.h>

int main(void) {
  struct datetime start = {.year = 2026, .month = 2, .day = 28, .hour = 9, .minute = 5};
  int64_t three_days = 3 * 24 * 60;
  struct datetime later;
  enum datetime_status status = datetime_add_minutes(&start, three_days, &later);
  if (status != DATETIME_OK) {
    const char *reason = datetime_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  char text[DATETIME_TEXT_SIZE];
  status = datetime_format(&later, text, sizeof(text));
  if (status != DATETIME_OK) {
    const char *reason = datetime_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("Three days later: %s.\n", text);
  return EXIT_SUCCESS;
}
```

It prints:

```text
Three days later: 2026-03-03T09:05.
```

### Example: a line of a log, and how long something took

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <datetime_clock.h>

int main(void) {
  struct datetime_stopwatch stopwatch = datetime_start_stopwatch();
  double sum = 0.0;
  for (int i = 1; i <= 10000000; i++) {
    sum += 1.0 / i;
  }
  double seconds = datetime_elapsed_seconds(&stopwatch);
  char now[DATETIME_NOW_SIZE];
  enum datetime_status status = datetime_write_now(now, sizeof(now));
  if (status != DATETIME_OK || isnan(seconds)) {
    fprintf(stderr, "Error: this computer has no clock.\n");
    return EXIT_FAILURE;
  }
  printf("%s the sum is %.6f, after %.3f seconds\n", now, sum, seconds);
  return EXIT_SUCCESS;
}
```

It prints the time in UTC, and the seconds that your computer needs:

```text
2026-12-31 14:30:05 the sum is 16.695311, after 0.021 seconds
```

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -ldatetime
```

A program that compares two differences takes `datetime_minutes_between()`, which is exact. The days
of `datetime_to_days()` aren't, because most times are no exact fraction of a day.

## API

Each function is described in its header. The ones of [`include/datetime.h`](include/datetime.h):

| Function | What it does |
|---|---|
| `enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out)` | reads a date and time from a text, or says what is wrong with it |
| `enum datetime_status datetime_to_days(const struct datetime *datetime, double *days_out)` | counts the days from 1970-01-01 to a date and time |
| `enum datetime_status datetime_text_to_days(const char *text, size_t length, double *days_out)` | does both in one call |
| `enum datetime_status datetime_from_days(double days, struct datetime *datetime_out)` | turns days since 1970-01-01 back into a date and time |
| `enum datetime_status datetime_minutes_between(const struct datetime *start, const struct datetime *end, int64_t *minutes_out)` | counts the minutes from one date and time to another one |
| `enum datetime_status datetime_add_minutes(const struct datetime *datetime, int64_t minutes, struct datetime *datetime_out)` | gives the date and time that is some minutes later |
| `enum datetime_status datetime_format(const struct datetime *datetime, char *text_out, size_t size)` | writes a date and time as a text that `datetime_parse()` reads |

The ones of [`include/datetime_clock.h`](include/datetime_clock.h):

| Function | What it does |
|---|---|
| `enum datetime_status datetime_write_now(char *text_out, size_t size)` | writes the time now in UTC, such as `2026-12-31 14:30:05` |
| `struct datetime_stopwatch datetime_start_stopwatch(void)` | starts a stopwatch, which no change of the computer's time disturbs |
| `double datetime_elapsed_seconds(const struct datetime_stopwatch *stopwatch)` | the seconds since then; NaN for a stopwatch that nobody has started |

The one of [`include/datetime_logger.h`](include/datetime_logger.h), for a logger that asks for the
time, such as [liblogger](https://github.com/adrian-tech-enthusiast/liblogger). A program calls
`logger_set_time(datetime_write_log_time)` once, and neither library has to know the other:

| Function | What it does |
|---|---|
| `bool datetime_write_log_time(char *text_out, size_t size)` | writes the time as `datetime_write_now()` does, and says whether it is there |

[`include/datetime_status_codes.h`](include/datetime_status_codes.h) has every answer, and
`datetime_status_text()`, which gives the sentence for one.

## How it is built

The library has five parts, one file each in `src/`:

| File | Its part |
|---|---|
| `datetime_calendar.c` | which days and times there are: the leap years, and the length of each month |
| `datetime_text.c` | a date and time as a text, and back: `datetime_parse()` and `datetime_format()` |
| `datetime_days.c` | a date and time as minutes and as days since 1970-01-01, and back: `datetime_to_days()`, `datetime_from_days()`, and the functions for whole minutes |
| `datetime_clock.c` | the time now, and the stopwatch |
| `datetime_status_codes.c` | the sentence for each answer |

This is the way of `datetime_parse()`:

1. It compares each character of the text with the form `0000-00-00T00:00`, in which a 0 stands for
   any digit.
2. It reads the five numbers.
3. It asks `datetime_calendar.c` whether there is such a day and such a time.

Every other function that gets a date asks the same question before it uses it.
`datetime_from_days()` needs no answer, because it makes the date itself.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 1.4.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libdatetime by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libdatetime

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
