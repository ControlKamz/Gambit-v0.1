#include "frame_stats.h"

void gambit_frame_stats_reset(GambitFrameStats *s) {
    if (!s) return;
    s->elapsed_seconds = 0.0;
    s->fps = 0.0;
    s->frame_time_ms = 0.0;
    s->total_frames = 0;
}

void gambit_frame_stats_update(GambitFrameStats *s, double dt) {
    if (!s || dt <= 0.0) return;
    s->elapsed_seconds += dt;
    s->frame_time_ms = dt * 1000.0;
    s->total_frames++;
    s->fps = 1.0 / dt;
}
