// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_MIGRATIONS_H
#define FCITX5_INPUT_COUNTER_IC_MIGRATIONS_H

#include "addon/core/database/ic_db.h"

namespace inputcounter {
Database openStatsDatabase(const std::string &path);
}

#endif
