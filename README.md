# Record Management System

A C++ program that keeps records of the books on a library shelf. Records are
added, listed, searched, changed and deleted from a menu in the terminal, and
they are kept in a plain text file that the program writes and reads itself.
The same records can be kept in MySQL instead, without a line of the rest of
the program changing.

![The menu](docs/screenshots/cli_menu.png)

## Features

- Add, list, search, update and delete records, all from one menu.
- A record is a book: ID, title, author, year, genre, and whether it is on the
  shelf or out on loan.
- Search by ID, or by any words in the title, the author or the genre.
- The list can be shown in order of ID, title, author or year, either way round.
- Export to a CSV file that a spreadsheet opens correctly, commas and all.
- Every field is checked as it is typed, and a question that was answered
  wrongly is simply asked again.
- A line of the data file that has been damaged is reported and skipped; the
  other records are still there.
- Updating and deleting write through a temporary file, so a crash halfway
  through cannot leave a half written data file.
- The records can be kept in MySQL instead of a file, chosen on the command line.

## Requirements

A C++17 compiler and make. Nothing else: the program uses only the standard
library.

It was built and tested with GCC 16.1 (MinGW-w64) on Windows 11. GCC 9 or
newer, Clang 10 or newer, and MSVC 2019 or newer all have what it needs.

MySQL is optional and is not needed to build, run or test anything below.

## How to build and run

```
git clone https://github.com/AndreiDonea04/Record-Management-System.git
cd Record-Management-System
make
./bin/rms
```

On Windows the make that comes with MinGW is called `mingw32-make`, and the
program is `bin\rms.exe`.

To work on a different file:

```
./bin/rms --file shelf.rms
```

`--help` lists the options.

## Using the menu

```
  [1]  Add a record
  [2]  Show all records
  [3]  Search for a record by ID
  [4]  Search by title, author or genre
  [5]  Update a record
  [6]  Delete a record

  [7]  Show the records in order
  [8]  Export to a CSV file

  [q]  Quit
```

**Adding.** The ID is offered ready made, one higher than the highest in use,
and pressing Enter takes it. The genre may be left empty; nothing else may.

**Showing.** The columns are only as wide as the records need, and a title too
long for the screen ends in `...`. The file itself always holds the whole title.

![All the records](docs/screenshots/all_records.png)

**Searching.** By ID, or by words. A search by words looks through the title,
the author and the genre at once and does not care about capital letters, so
`guin` finds Ursula K. Le Guin. An ID that no record has is answered with a
sentence, not an error.

![Searching by ID](docs/screenshots/search.png)

**Updating.** The record is shown first, then each field is offered with what
it holds now in square brackets. Pressing Enter keeps it, so changing one field
of six means typing once and pressing Enter five times.

**Deleting.** The record is shown and the question is asked again. The answer
that does nothing is the one that needs no thought: plain Enter cancels.

**In order.** Choose ID, title, author or year, and whether the smallest comes
first. Titles and authors are ordered without regard to capital letters, so
`dune` sits with `Dune` and not away at the end.

![The records in order](docs/screenshots/sorted.png)

Note that the author is ordered as it was typed, not by surname: `Frank
Herbert` files under F. There is no honest way to pick the surname out of a
free line of text, so anyone wanting shelf order should type `Herbert, Frank`.

Sorting changes only what is on the screen. The file is left as it is.

## What is checked

Every field is checked in one place, and the same rule is applied whether the
value was typed at the keyboard or read back out of the file.

| Field | What is allowed |
|---|---|
| ID | a whole number from 1 to 999999 |
| Title | 1 to 120 characters |
| Author | 1 to 80 characters |
| Year | 1450 up to next year |
| Genre | up to 40 characters, may be left empty |

Nothing may hold a control character, because a stray line break would break
both the table and a line of the data file. Accented letters are fine.

![Input being checked](docs/screenshots/validation.png)

## The data file

The records live in `data/records.rms`, one to a line:

```
# Record Management System data file - format 1
1|Dune|Frank Herbert|1965|Science fiction|1
2|The Left Hand of Darkness|Ursula K. Le Guin|1969|Science fiction|0
6|Either\pOr|Soren Kierkegaard|1843|Philosophy|1
```

The fields are held apart by `|`. A `|` typed by the user is written as `\p`
and a backslash as two, which is why *Either|Or* on line three comes back
exactly as it went in. The last field is 1 for a book on the shelf and 0 for
one on loan.

This is deliberately not CSV. The CSV file is something the user asks for and
may want to change to suit a spreadsheet; this file belongs to the program.

Nothing is held in memory between two operations. Every one of them opens the
file, does its work and closes it again, so the file on the disk is always the
truth and there is no cache to go stale. Adding appends one line. Updating and
deleting have to write the file again, and that goes to `records.rms.tmp`
first, which is renamed over the real file only once it is complete.

## Export to CSV

Menu entry 8 writes `exports/records.csv`, or any other path that is typed.
The rules are the ones in RFC 4180, which is what a spreadsheet expects:

```
ID,Title,Author,Year,Genre,Status
1,Dune,Frank Herbert,1965,Science fiction,Available
3,"Emma, or the Orphan",Jane Austen,1815,Classic,Available
```

*Emma, or the Orphan* holds a comma, so it is wrapped in quotation marks.
Without that it would become two columns and every column after it in that row
would be one place out. A quotation mark inside such a field is written twice.

## Keeping the records in MySQL

The program can keep the records in a MySQL table instead. It has to be built
with the connector for that:

```
make MYSQL=1
./bin/rms --mysql root:secret@localhost:3306/library
```

The user, the password and the port may be left out, and then stand at `root`,
nothing and 3306, so `--mysql localhost/library` is enough for a database on
the machine it is run on. The table is made on the first connection;
`sql/schema.sql` is there for setting the database up beforehand.

Every value the user has any hand in travels as a `?` parameter of a prepared
statement, so a title made of SQL is stored and handed back as those characters
and nothing more. The one piece that cannot be a parameter is the name of the
database, and that is checked against letters, digits and underscores before it
is used.

A build without `MYSQL=1` needs no MySQL library at all, and `--mysql` then
says so rather than quietly doing nothing.

**What has and has not been run.** Everything else in this README was run and
checked. The MySQL store has not been: it needs MySQL Connector/C++, which
Oracle ships built with MSVC and which therefore cannot be linked against the
MinGW build used here. The connection string and the SQL are covered by the
tests, but the code that calls the connector has never been compiled. On Linux
with `libmysqlcppconn-dev`, or on Windows with MSVC, `make MYSQL=1` is what it
is meant to be built with.

## Project structure

```
main.cpp                     reads the command line, opens a store, starts the menu
src/
    domain/
        Book.h .cpp          one record, and the setters that guard it
        Validator.h .cpp     what each field is allowed to hold
        Errors.h             the exceptions
    storage/
        RecordStore.h        what any place that keeps records has to do
        FileRecordStore      the text file
        RecordCodec          one record to one line and back
        MySqlRecordStore     the MySQL table (optional)
        MySqlSettings        the connection string
        StoreFactory         builds the store that was asked for
    service/
        RecordService        the rules, over any RecordStore
        RecordSorter         the orderings, and Descending
    export/
        CsvExporter          RFC 4180
    cli/
        Application          what each entry of the menu does
        Menu                 the menu and its loop
        InputReader          asks until the answer can be used
        TablePrinter         the table
sql/schema.sql               the MySQL table
tests/                       the unit tests
```

`RecordStore` is the hinge. It is an abstract class with six functions, and
nothing above it knows whether the records are in a file or in a database. That
is what lets `RecordService`, the menu, the sorting and the CSV export all work
unchanged over either one, and it is what lets the tests run the service
against a store that keeps everything in a vector.

`RecordComparator` is the same idea for ordering: one small class per ordering,
and `Descending` wraps any of them and turns its answer round, so eight
orderings come out of five classes rather than eight.

`Menu` holds a list of entries, each a key, a label and something to do. A new
entry is one call to `add()`, not another branch of a switch. Every entry runs
inside one try, so an error is printed under the menu and the loop carries on.

## Error handling

| Situation | Result |
|---|---|
| A field is typed wrongly | The reason is printed and the question is asked again |
| An ID that no record has | "There is no record with ID 99." and back to the menu |
| An ID that is already taken | Refused before the title and the author are asked for |
| A line of the data file is damaged | The line and the reason are named, that line is skipped, the rest are used |
| The data file cannot be opened | The program says so and stops, rather than starting with nothing |
| The program is killed while writing | The old file is whole; the half written one was the temporary |
| The CSV file cannot be written | The reason is printed and the menu comes back |
| A mistyped MySQL connection | Which part is wrong, before anything is opened |
| MySQL asked for in a build without it | How to build it, rather than an option that does nothing |
| The input ends (Ctrl+Z, or a script) | The program leaves quietly; the records are already on the disk |

## Tests

```
make test
```

137 tests over the record and its rules, the line format and its escaping, the
file store, the service, the four orderings, the CSV quoting and the MySQL
connection string. They need nothing installed: the small framework in
`tests/TestFramework.h` is about a hundred lines.

Every test that touches a file works in a temporary folder of its own and takes
it away again afterwards, so no test can reach a real data file.

```
Running 137 tests

  Validator             9 ok
  Sorter                17 ok
  Service               19 ok
  MySqlSettings         16 ok
  FileStore             23 ok
  Csv                   17 ok
  Codec                 17 ok
  Book                  19 ok

137 tests, 137 ok, 0 failed.
```
