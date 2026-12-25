#pragma once
#include <string>

#include "deal.h"

bool store_begin();
bool feed_load_cached(fdb::Feed& out);
// Writes a temporary file, reads it back and parses it, and only then replaces the cached copy.
bool feed_save_atomic(const std::string& json);
