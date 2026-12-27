-- IF NOT EXISTS adopts databases created before migrations were tracked.
CREATE TABLE IF NOT EXISTS games(
  app_id TEXT PRIMARY KEY NOT NULL,
  name TEXT NOT NULL,
  is_game INTEGER NOT NULL CHECK(is_game IN (0, 1))
);
