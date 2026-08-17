-- Record Management System - the table the records live in.
--
-- The program makes this table itself the first time it opens a database, so
-- this file is here for the times that is not wanted: setting the database up
-- beforehand, giving a user only the rights they need, or reading what the
-- columns are without starting the program.
--
--     mysql -u root -p < sql/schema.sql
--     ./bin/rms --mysql root@localhost/library

CREATE DATABASE IF NOT EXISTS library
    DEFAULT CHARACTER SET utf8mb4
    DEFAULT COLLATE utf8mb4_unicode_ci;

USE library;

CREATE TABLE IF NOT EXISTS records (
    -- The ID is chosen by the user, not by the server, so that the number on
    -- the screen is the number in the table and a record keeps its ID when the
    -- records are moved from the file store into MySQL.
    id        INT          NOT NULL,
    title     VARCHAR(120) NOT NULL,
    author    VARCHAR(80)  NOT NULL,
    year      SMALLINT     NOT NULL,
    genre     VARCHAR(40)  NOT NULL DEFAULT '',
    available BOOLEAN      NOT NULL DEFAULT TRUE,

    PRIMARY KEY (id),

    -- The same rules the Validator applies before a record is ever sent here.
    -- They are written twice on purpose: the program keeps bad values out, and
    -- the server keeps them out even when something other than this program is
    -- writing to the table.
    CONSTRAINT records_year_is_sensible CHECK (year BETWEEN 1450 AND 2200),
    CONSTRAINT records_title_not_blank  CHECK (CHAR_LENGTH(TRIM(title)) > 0),
    CONSTRAINT records_author_not_blank CHECK (CHAR_LENGTH(TRIM(author)) > 0)
) ENGINE = InnoDB
  DEFAULT CHARSET = utf8mb4;

-- Searching by title or author is what the menu does most often, and without
-- these the server has to read the whole table every time.
CREATE INDEX records_by_title  ON records (title);
CREATE INDEX records_by_author ON records (author);
