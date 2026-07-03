// OptionsDialog.h
#pragma once
#include "framework.h"
#include "Settings.h"

// Modal options dialog. Mutates cfg and persists on OK. Returns true if accepted.
bool ShowOptions(HWND parent, Settings& cfg);
