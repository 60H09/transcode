#pragma once
#include "db.h"

// Starts ONE encoder worker loop (blocking)
void encoder_worker(Database& db);
