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
- **Nothing old after a mistake:** the days become NaN, and a date gets the month 0, which every
  function refuses. So no program goes on with the result from before.
- **Out of a longer line:** you give the length, so the text needs no zero byte at its end.
- **Days as a number:** `datetime_to_days()` counts from 1970-01-01, with the time as a fraction of
  the day. It knows no time zone, so the same date gives the same number wherever the computer is.
- **Back again:** `datetime_from_days()` turns a number of days back into a date and time, rounded
  to the nearest minute, so three days later is `datetime_to_days()`, `+ 3`, `datetime_from_days()`.
- **As a text:** `datetime_format()` writes a date and time as `2026-12-23T09:05`, the form that
  `datetime_parse()` reads.
- **Nothing hidden:** the library asks for no memory, prints nothing, and doesn't look at the
  computer's clock, time zone or language. It keeps nothing between two calls, so several threads
  can use it at the same time.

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
  time zone, and this form has neither.
- **The years 0000 to 9999:** Hinnant's algorithm goes further in both directions.
- **The Gregorian calendar in all years,** as in ISO 8601: a day before October 15, 1582 has another
  date in most history books, because they use the Julian calendar for it.

## Requirements

You need a C compiler, such as `gcc` or `clang`. The library uses nothing but C's own library.

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program
that uses libdatetime doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.11.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.11.0) or later | tells whether a number is between two others |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdatetime/releases). These commands
install version 1.4.0:

1. Download the library and its two headers:

   ```bash
   VERSION=v1.4.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdatetime/releases/download/$VERSION/libdatetime.so -o /usr/local/lib/libdatetime.so
   for header in datetime datetime_status_codes; do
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <datetime.h>

/**
 * Read a date and time, and count its days.
 *
 * @param const char *text
 *   The date and time.
 * @param double *days_out
 *   Receives the days.
 *
 * @return enum datetime_status
 *   DATETIME_OK, or what is wrong with the text.
 */
static enum datetime_status read_days(const char *text, double *days_out) {
  size_t length = strlen(text);
  struct datetime datetime;
  enum datetime_status status = datetime_parse(text, length, &datetime);
  if (status != DATETIME_OK) {
    const char *reason = datetime_status_text(status);
    fprintf(stderr, "Error: \"%s\": %s\n", text, reason);
    return status;
  }
  return datetime_to_days(&datetime, days_out);
}

int main(void) {
  double start;
  double end;
  if (read_days("2024-02-28T18:00", &start) != DATETIME_OK || read_days("2024-03-01T06:00", &end) != DATETIME_OK) {
    return EXIT_FAILURE;
  }
  printf("%.2f days lie between them.\n", end - start);
  return EXIT_SUCCESS;
}
```

It prints:

```text
1.50 days lie between them.
```

With `2024-02-30T06:00` in it, the program says that there is no such day, and ends with an error.

### Example: three days later

```c
#include <stdio.h>
#include <stdlib.h>
#include <datetime.h>

int main(void) {
  struct datetime start = {.year = 2026, .month = 2, .day = 28, .hour = 9, .minute = 5};
  double days;
  enum datetime_status status = datetime_to_days(&start, &days);
  if (status != DATETIME_OK) {
    return EXIT_FAILURE;
  }
  double later_days = days + 3.0;
  struct datetime later;
  status = datetime_from_days(later_days, &later);
  if (status != DATETIME_OK) {
    return EXIT_FAILURE;
  }
  char text[DATETIME_TEXT_SIZE];
  status = datetime_format(&later, text, sizeof(text));
  if (status != DATETIME_OK) {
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

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -ldatetime
```

A program that compares differences of days turns them into whole minutes first, with
`lround(1440 * difference)`, because most times are no exact fraction of a day. `lround()` is a
function of the mathematical library, so such a program needs `-lm` at the end of this command.

## API

Each function is described in its header. The ones of [`include/datetime.h`](include/datetime.h):

| Function | What it does |
|---|---|
| `enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out)` | reads a date and time from a text, or says what is wrong with it |
| `enum datetime_status datetime_to_days(const struct datetime *datetime, double *days_out)` | counts the days from 1970-01-01 to a date and time |
| `enum datetime_status datetime_from_days(double days, struct datetime *datetime_out)` | turns days since 1970-01-01 back into a date and time |
| `enum datetime_status datetime_format(const struct datetime *datetime, char *text_out, size_t size)` | writes a date and time as a text that `datetime_parse()` reads |

[`include/datetime_status_codes.h`](include/datetime_status_codes.h) has every answer, and
`datetime_status_text()`, which gives the sentence for one.

## How it is built

The library has four parts, one file each in `src/`:

| File | Its part |
|---|---|
| `datetime_calendar.c` | which days and times there are: the leap years, and the length of each month |
| `datetime_text.c` | a date and time as a text, and back: `datetime_parse()` and `datetime_format()` |
| `datetime_days.c` | a date and time as days since 1970-01-01, and back: `datetime_to_days()` and `datetime_from_days()` |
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
