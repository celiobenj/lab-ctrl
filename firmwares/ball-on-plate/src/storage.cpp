// ============================================================
/// @file storage.cpp
/// @brief Implementacao da persistencia em memoria Flash NVS (Preferences).
// ============================================================

#include "storage.h"
#include <Preferences.h>

static const char* NVS_NAMESPACE = "bop_cfg";

void storage_load(PersistedCalibration& out) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) {
        out = PersistedCalibration{};
        return;
    }

    out.trimDegX     = prefs.getFloat("trim_x", 0.0f);
    out.trimDegY     = prefs.getFloat("trim_y", 0.0f);
    out.calib.custom = prefs.getBool("cal_custom", false);

    if (out.calib.custom) {
        out.calib.scaleX = prefs.getFloat("scale_x", DEFAULT_TOUCH_SCALE_X);
        out.calib.biasX  = prefs.getFloat("bias_x",  DEFAULT_TOUCH_BIAS_X);
        out.calib.scaleY = prefs.getFloat("scale_y", DEFAULT_TOUCH_SCALE_Y);
        out.calib.biasY  = prefs.getFloat("bias_y",  DEFAULT_TOUCH_BIAS_Y);
    } else {
        out.calib.scaleX = DEFAULT_TOUCH_SCALE_X;
        out.calib.biasX  = DEFAULT_TOUCH_BIAS_X;
        out.calib.scaleY = DEFAULT_TOUCH_SCALE_Y;
        out.calib.biasY  = DEFAULT_TOUCH_BIAS_Y;
    }

    prefs.end();
}

void storage_save_trim(float trimDegX, float trimDegY) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putFloat("trim_x", trimDegX);
    prefs.putFloat("trim_y", trimDegY);
    prefs.end();
}

void storage_save_calib(const TouchCalibration& calib) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putBool("cal_custom", calib.custom);
    prefs.putFloat("scale_x", calib.scaleX);
    prefs.putFloat("bias_x",  calib.biasX);
    prefs.putFloat("scale_y", calib.scaleY);
    prefs.putFloat("bias_y",  calib.biasY);
    prefs.end();
}

void storage_reset_defaults(PersistedCalibration& out) {
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.clear();
        prefs.end();
    }
    out = PersistedCalibration{};
}
