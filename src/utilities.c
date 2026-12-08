#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "miniz.h"

static bool safeZipPath(const char* filename) {
    if (!filename || !*filename)
        return false;

    // Reject absolute paths
    if (filename[0] == '/' || filename[0] == '\\')
        return false;

    // Reject Windows drive paths
    if (filename[1] == ':')
        return false;

    // Reject path traversal
    const char* p = filename;

    while (*p) {
        const char* end = strpbrk(p, "/\\");

        size_t len = end ? (size_t)(end - p) : strlen(p);

        if (len == 2 && p[0] == '.' && p[1] == '.')
            return false;

        // Windows alternate data streams
        if (memchr(p, ':', len))
            return false;

        if (!end) break;
        p = end + 1;
    }

    return true;
}

static void createParents(char* path) {
    for (char* p = path; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char old = *p;
            *p = '\0';

            MakeDirectory(path);

            *p = old;
        }
    }
}

bool ExtractZip(const char* zipPath, const char* outputDir) {
    mz_zip_archive zip = {0};

    if (!mz_zip_reader_init_file(&zip, zipPath, 0))
        return false;

    MakeDirectory(outputDir);

    mz_uint count = mz_zip_reader_get_num_files(&zip);
    bool success = true;

    for (mz_uint i = 0; i < count; ++i) {
        char filename[4096];

        if (!mz_zip_reader_get_filename(&zip, i, filename, sizeof(filename))) {
            success = false;
            continue;
        }

        if (!safeZipPath(filename)) {
            success = false;
            continue;
        }

        size_t pathLen = strlen(outputDir) + strlen(filename) + 2;
        char* path = malloc(pathLen);

        if (!path) {
            success = false;
            break;
        }

        snprintf(path, pathLen, "%s/%s", outputDir, filename);

        bool isDirectory = mz_zip_reader_is_file_a_directory(&zip, i);

        if (isDirectory) {
            MakeDirectory(path);
        }
        else {
            createParents(path);

            if (!mz_zip_reader_extract_to_file(&zip, i, path, 0)) {
                TraceLog(LOG_WARNING, "Failed to extract: %s", filename);
                success = false;
            }
        }

        free(path);
    }

    mz_zip_reader_end(&zip);

    return success;
}
