#ifndef GAMBIT_FRAME_STATS_H
#define GAMBIT_FRAME_STATS_H

typedef struct {
    double elapsed_seconds;
    double fps;
    double frame_time_ms;
    unsigned long total_frames;
} GambitFrameStats;

void gambit_frame_stats_reset(GambitFrameStats *stats);
void gambit_frame_stats_update(GambitFrameStats *stats, double delta_seconds);

#endif
