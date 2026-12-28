#define MINIMP3_IMPLEMENTATION
#define MINIMP3_FLOAT_OUTPUT
#include "vendor/minimp3_ex.h"
#include "shim.h"

struct mp3_file {
    mp3dec_ex_t dec;
};

mp3_file *blood_mp3_open(const char *path, mp3_info *info) {
    mp3_file *file = calloc(1, sizeof *file);
    if (!file) return NULL;
    if (mp3dec_ex_open(&file->dec, path, MP3D_SEEK_TO_SAMPLE)) {
        free(file);
        return NULL;
    }
    if (file->dec.info.hz <= 0 || file->dec.info.channels <= 0 || !file->dec.samples) {
        blood_mp3_close(file);
        return NULL;
    }
    info->sample_rate = (uint32_t)file->dec.info.hz;
    info->channels = (uint32_t)file->dec.info.channels;
    info->frames = file->dec.samples / info->channels;
    return file;
}

uint64_t blood_mp3_read(mp3_file *file, float *into, uint64_t count) {
    return mp3dec_ex_read(&file->dec, into, count);
}

int32_t blood_mp3_seek(mp3_file *file, uint64_t frame) {
    return mp3dec_ex_seek(&file->dec, frame * (uint64_t)file->dec.info.channels);
}

int32_t blood_mp3_error(const mp3_file *file) { return file->dec.last_error; }

void blood_mp3_close(mp3_file *file) {
    mp3dec_ex_close(&file->dec);
    free(file);
}
