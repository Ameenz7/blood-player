// The whole C surface of the `mp3` package: minimp3 behind five functions.
#pragma once
#include <stdint.h>

typedef struct mp3_file mp3_file;

typedef struct {
    uint32_t sample_rate;
    uint32_t channels;
    uint64_t frames;
} mp3_info;

// NULL if the file cannot be read or holds no MP3 audio.
mp3_file *blood_mp3_open(const char *path, mp3_info *info);
// Decodes up to `count` interleaved samples. Fewer means the end, or an error in blood_mp3_error.
uint64_t blood_mp3_read(mp3_file *file, float *into, uint64_t count);
// Moves to an exact frame. 0 on success.
int32_t blood_mp3_seek(mp3_file *file, uint64_t frame);
// The last decoding error, 0 for none.
int32_t blood_mp3_error(const mp3_file *file);
void blood_mp3_close(mp3_file *file);
