/*
 * Rosalina background music player - settings.
 * GPLv3, see LICENSE.
 */

#include <3ds.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ifile.h"
#include "music_internal.h"

static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;

    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1]))
        *--end = 0;

    return s;
}

static bool parseBool(const char *s)
{
    if (s[0] == '1' || s[0] == 't' || s[0] == 'T' || s[0] == 'y' || s[0] == 'Y')
        return true;
    if ((s[0] == 'o' || s[0] == 'O') && (s[1] == 'n' || s[1] == 'N'))
        return true;
    return false;
}

void MusicConfig_SetDefaults(MusicConfig *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    strcpy(cfg->folder, MUSIC_DEFAULT_FOLDER);
    cfg->volume = 80;
    cfg->shuffle = true;
}

void MusicConfig_SanitizeFolder(const char *in, char *out, u32 outSize)
{
    char tmp[MUSIC_FOLDER_MAX];
    size_t len = 0;

    if (outSize == 0)
        return;

    if (in != NULL)
    {
        const char *src = in;
        if (strncmp(src, "sdmc:", 5) == 0)
            src += 5;

        while (*src && isspace((unsigned char)*src))
            src++;

        len = strlen(src);
        while (len > 0 && (src[len - 1] == '\n' || src[len - 1] == '\r' || src[len - 1] == ' ' || src[len - 1] == '\t'))
            len--;

        if (len == 0 || len >= sizeof(tmp) - 1)
        {
            strcpy(tmp, MUSIC_DEFAULT_FOLDER);
        }
        else
        {
            memcpy(tmp, src, len);
            tmp[len] = 0;
        }
    }
    else
    {
        strcpy(tmp, MUSIC_DEFAULT_FOLDER);
    }

    len = strlen(tmp);
    if (tmp[0] != '/')
    {
        if (len + 2 >= sizeof(tmp))
        {
            strcpy(tmp, MUSIC_DEFAULT_FOLDER);
        }
        else
        {
            memmove(tmp + 1, tmp, len + 1);
            tmp[0] = '/';
            len++;
        }
    }

    while (len > 1 && tmp[len - 1] == '/')
        tmp[--len] = 0;

    if (outSize - 1 < len)
    {
        strncpy(out, MUSIC_DEFAULT_FOLDER, outSize - 1);
        out[outSize - 1] = 0;
    }
    else
    {
        memcpy(out, tmp, len + 1);
    }
}

void MusicConfig_Load(MusicConfig *cfg)
{
    MusicConfig_SetDefaults(cfg);

    IFile file;
    if (R_FAILED(IFile_Open(&file, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, MUSIC_CONFIG_PATH), FS_OPEN_READ)))
        return;

    char buf[1024];
    u64 total = 0;
    IFile_Read(&file, &total, buf, sizeof(buf) - 1);
    IFile_Close(&file);
    if (total >= sizeof(buf))
        total = sizeof(buf) - 1;
    buf[total] = 0;

    char *p = buf;
    while (*p)
    {
        char *line = p;
        char *nl = strchr(p, '\n');
        if (nl != NULL)
        {
            *nl = 0;
            p = nl + 1;
        }
        else
        {
            p += strlen(p);
        }

        line = trim(line);
        if (*line == 0 || *line == '#' || *line == ';')
            continue;

        char *eq = strchr(line, '=');
        if (eq == NULL)
            continue;

        *eq = 0;
        char *key = trim(line);
        char *val = trim(eq + 1);

        if (strcmp(key, "folder") == 0)
        {
            MusicConfig_SanitizeFolder(val, cfg->folder, sizeof(cfg->folder));
        }
        else if (strcmp(key, "volume") == 0)
        {
            long v = strtol(val, NULL, 10);
            if (v < 0)
                v = 0;
            if (v > 100)
                v = 100;
            cfg->volume = (u8)v;
        }
        else if (strcmp(key, "shuffle") == 0)
        {
            cfg->shuffle = parseBool(val);
        }
    }
}

void MusicConfig_Save(const MusicConfig *cfg)
{
    char buf[512];
    int len = snprintf(buf, sizeof(buf), "folder=%s\nvolume=%u\nshuffle=%u\n",
                       cfg->folder, (unsigned)cfg->volume, cfg->shuffle ? 1u : 0u);
    if (len <= 0)
        return;
    if ((size_t)len >= sizeof(buf))
        len = (int)sizeof(buf) - 1;

    IFile file;
    if (R_FAILED(IFile_Open(&file, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, MUSIC_CONFIG_PATH),
                            FS_OPEN_CREATE | FS_OPEN_WRITE)))
        return;

    IFile_SetSize(&file, 0);
    u64 total = 0;
    IFile_Write(&file, &total, buf, (u32)len, 0);
    IFile_Close(&file);
}
