#pragma once
#include "GraphSettings.h"

// Versionierter NVS-Blob. Nur bei bewussten UI-Aenderungen schreiben.
class SettingsStore {
public:
    bool load(GraphSettings& settings);
    bool save(const GraphSettings& settings);
};
