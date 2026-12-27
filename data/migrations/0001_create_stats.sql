-- hour is a Unix timestamp truncated to the start of its hour.
-- IF NOT EXISTS adopts databases created before migrations were tracked.
CREATE TABLE IF NOT EXISTS stats(
  hour INTEGER PRIMARY KEY,
  chars INTEGER NOT NULL CHECK(chars >= 0)
);
