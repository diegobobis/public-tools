#pragma once
static inline float copiesAtFrame(int frame) {
    return frame >= 300 && frame < 600 ? 0.2f : frame >= 600 && frame < 900 ? 0.4f : 0.0f;
}
