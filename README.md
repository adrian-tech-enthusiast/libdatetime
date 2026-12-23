# libdatetime

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdatetime/actions/workflows/unit-tests.yml) |

A small, safe C library that reads dates and times and counts the days between them. A wrong date is
refused, and your program learns what is wrong with it.

## Features

- **One form:** `datetime_parse()` reads `2026-12-23T09:05`, the short form of ISO 8601, and nothing
  else.
- **Real days only:** February 30 is refused, and so is February 29 in a year that isn't a leap year.
- **Two kinds of mistake:** a text of another form, and a day or time that doesn't exist. So your
  program can tell its user which one it is.
- **Out of a longer line:** you give the length, so the text needs no zero byte at its end.
- **Days as a number:** `datetime_to_days()` counts from 1970-01-01, with the time as a fraction of the
  day. It knows no time zone, so the same date gives the same number on every computer.
- **Nothing hidden:** the library asks for no memory, prints nothing, and doesn't look at the
  computer's clock, time zone or language.

## Requirements

You need a C compiler, such as `gcc` or `clang`. The library uses nothing but C's own library.

## Installation

The newest version is on the [releases page](https://github.com/adrian-tech-enthusiast/libdatetime/releases).
These commands install version 1.0.0:

1. Download the library and its header:

   ```bash
   VERSION=v1.0.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdatetime/releases/download/$VERSION/libdatetime.so -o /usr/local/lib/libdatetime.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libdatetime/$VERSION/include/datetime.h -o /usr/local/include/datetime.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libdatetime.so
   ```

To put the library into your program instead, link `libdatetime.a` from the same release. To build
both yourself, clone the repository, run `.github/build.sh`, and then `sudo .github/build.sh install`,
which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example: the time between two dates

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <datetime.h>

/**
 * Reads a date and time, and counts its days. Gives 1 when it is wrong.
 */
static int read_days(const char *text, double *days_out) {
  struct datetime datetime;
  enum datetime_status status = datetime_parse(text, strlen(text), &datetime);
  if (status == DATETIME_BAD_FORMAT) {
    fprintf(stderr, "Error: write \"%s\" as 2026-12-23T09:05.\n", text);
    return 1;
  }
  if (status == DATETIME_BAD_VALUE) {
    fprintf(stderr, "Error: there is no such day or time as \"%s\".\n", text);
    return 1;
  }
  return datetime_to_days(&datetime, days_out);
}

int main(void) {
  double start = 0.0;
  double end = 0.0;
  if (read_days("2024-02-28T18:00", &start) != 0 || read_days("2024-03-01T06:00", &end) != 0) {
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

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -ldatetime
```

## API

Each function is described in [`include/datetime.h`](include/datetime.h):

| Function | What it does |
|---|---|
| `datetime_parse()` | reads a date and time from a text, or says what is wrong with it |
| `datetime_to_days()` | counts the days from 1970-01-01 to a date and time |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
