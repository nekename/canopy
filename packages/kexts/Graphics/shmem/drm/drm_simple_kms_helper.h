#pragma once

#include <drm/drm_encoder.h>

int drm_simple_encoder_init(struct drm_device *dev, struct drm_encoder *encoder, int type);
