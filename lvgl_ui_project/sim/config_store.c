/**
 * @file config_store.c
 */

#include "config_store.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
static CRITICAL_SECTION lock;
#define LOCK()   EnterCriticalSection(&lock)
#define UNLOCK() LeaveCriticalSection(&lock)
#else
#include <pthread.h>
#include <sys/stat.h>
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
#define LOCK()   pthread_mutex_lock(&lock)
#define UNLOCK() pthread_mutex_unlock(&lock)
#endif

#define MAX_FILE_SIZE 8192

static app_config_t current;
static unsigned version = 1;
static char path[512];
static char temp_path[520];

static void find_path(void)
{
    /* Tests point this at a scratch file so they never touch the user's settings. */
    const char * override = getenv("SMART_CHRONOMETER_CONFIG");
    if(override && override[0]) {
        snprintf(path, sizeof path, "%s", override);
        snprintf(temp_path, sizeof temp_path, "%s.tmp", path);
        return;
    }

#ifdef _WIN32
    const char * base = getenv("APPDATA");
    if(base && base[0]) {
        char dir[480];
        snprintf(dir, sizeof dir, "%s\\SmartChronometer", base);
        CreateDirectoryA(dir, NULL);     /* fine if it already exists */
        snprintf(path, sizeof path, "%s\\config.json", dir);
    } else {
        snprintf(path, sizeof path, "smart_chronometer_config.json");
    }
#else
    const char * base = getenv("HOME");
    if(base && base[0]) {
        char dir[480];
        snprintf(dir, sizeof dir, "%s/.smart_chronometer", base);
        mkdir(dir, 0700);
        snprintf(path, sizeof path, "%s/config.json", dir);
    } else {
        snprintf(path, sizeof path, "smart_chronometer_config.json");
    }
#endif
    snprintf(temp_path, sizeof temp_path, "%s.tmp", path);
}

static char * read_file(const char * file)
{
    FILE * f = fopen(file, "rb");
    if(f == NULL) return NULL;
    char * buf = malloc(MAX_FILE_SIZE + 1);
    size_t n = buf ? fread(buf, 1, MAX_FILE_SIZE + 1, f) : 0;
    fclose(f);
    if(buf == NULL || n > MAX_FILE_SIZE) {
        free(buf);
        return NULL;
    }
    buf[n] = '\0';
    return buf;
}

/* Written to a temporary file and then moved over the old one, so a crash
 * mid-write never leaves a half-written settings file. */
static bool save(const app_config_t * cfg)
{
    char * json = config_to_json(cfg, true);
    if(json == NULL) return false;

    bool ok = false;
    FILE * f = fopen(temp_path, "wb");
    if(f) {
        size_t len = strlen(json);
        ok = fwrite(json, 1, len, f) == len;
        ok = (fclose(f) == 0) && ok;
    }
    config_json_free(json);
    if(!ok) return false;

#ifdef _WIN32
    return MoveFileExA(temp_path, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temp_path, path) == 0;
#endif
}

void config_store_init(void)
{
#ifdef _WIN32
    InitializeCriticalSection(&lock);
#endif
    find_path();
    config_set_defaults(&current);

    char * json = read_file(path);
    if(json == NULL) {
        printf("Config: no saved settings at %s, using defaults\n", path);
        return;
    }

    char err[160];
    app_config_t loaded = current;
    if(config_apply_json(&loaded, json, err, sizeof err)) {
        current = loaded;
        printf("Config: loaded %s\n", path);
    } else {
        printf("Config: ignoring %s (%s), using defaults\n", path, err);
    }
    free(json);
}

void config_store_get(app_config_t * out)
{
    LOCK();
    *out = current;
    UNLOCK();
}

unsigned config_store_version(void)
{
    LOCK();
    unsigned v = version;
    UNLOCK();
    return v;
}

bool config_store_update(const char * json, char * err, size_t err_cap)
{
    LOCK();
    app_config_t next = current;
    bool ok = config_apply_json(&next, json, err, err_cap);
    if(ok) {
        ok = save(&next);
        if(ok) {
            current = next;
            version++;
        } else if(err && err_cap) {
            snprintf(err, err_cap, "Could not save the settings file");
        }
    }
    UNLOCK();
    return ok;
}

const char * config_store_path(void)
{
    return path;
}
