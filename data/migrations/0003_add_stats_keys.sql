-- keys counts key presses, including the ones an input method consumes.
ALTER TABLE stats ADD COLUMN keys INTEGER NOT NULL DEFAULT 0 CHECK(keys >= 0);
