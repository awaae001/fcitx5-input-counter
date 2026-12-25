CREATE TABLE IF NOT EXISTS stats(
  hour INTEGER PRIMARY KEY,
  chars INTEGER NOT NULL CHECK(chars >= 0)
);

PRAGMA user_version = 1;
