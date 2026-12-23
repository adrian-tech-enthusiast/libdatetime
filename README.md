# libdatetime

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdatetime/actions/workflows/unit-tests.yml) |

A small, safe C library that reads dates and times. A wrong date is refused, and your program learns
what is wrong with it.

## Features

- **One form:** `datetime_parse()` reads `2026-12-23T09:05`, the short form of ISO 8601, and nothing
  else.
- **Real days only:** February 30 is refused, and so is February 29 in a year that isn't a leap year.
- **Two kinds of mistake:** a text of another form, and a day or time that doesn't exist. So your
  program can tell its user which one it is.
- **Out of a longer line:** you give the length, so the text needs no zero byte at its end.
- **Nothing hidden:** the library asks for no memory, prints nothing, and doesn't look at the
  computer's clock, time zone or language.

## Requirements

You need a C compiler, such as `gcc` or `clang`. The library uses nothing but C's own library.

## API

Each function is described in [`include/datetime.h`](include/datetime.h):

| Function | What it does |
|---|---|
| `datetime_parse()` | reads a date and time from a text, or says what is wrong with it |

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
