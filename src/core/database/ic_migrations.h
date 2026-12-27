// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_MIGRATIONS_H
#define FCITX5_INPUT_COUNTER_IC_MIGRATIONS_H

namespace inputcounter {

class Database;

/// Applies the files in data/migrations that database has not seen yet, each
/// in its own transaction. If this throws, close database to roll back the
/// migration that failed.
void migrate(Database &database);

}

#endif
