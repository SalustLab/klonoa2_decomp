#include "common.h"
#include "kazuya/mcard.h"
#include <string.h>

enum {
    MCARD_SUCCESS = 1,
    MCARD_CONTINUE = 0,
    MCARD_TIMEOUT = -1,
    MCARD_ERROR = -2,
    MCARD_FULL = -4,
    MCARD_NOTEMPTY = -6,
    MCARD_NOFILE = -7
};

enum {
    MCARD_STAT_FORMATTED = -1,
    MCARD_STAT_UNFORMAT = -2,
    MCARD_STAT_FULL = -3,
    MCARD_STAT_UNKNOWN = -5,
    MCARD_STAT_UNLOAD = -11
};

extern s32 sceMcInit(void);
extern s32 sceMcGetInfo(s32 port, s32 slot, s32 *type, s32 *free, s32 *format);
extern s32 sceMcSync(s32 mode, s32 *command, s32 *result);
extern s32 sceMcGetDir(s32 port, s32 slot, const char *path, s32 mode, s32 max, MC_ENTRY *table);
extern s32 sceMcOpen(s32 port, s32 slot, const char *fname, s32 mode);
extern s32 sceMcRead(s32 fd, void *buf, s32 size);
extern s32 sceMcWrite(s32 fd, const void *buf, s32 size);
extern s32 sceMcFlush(s32 fd);
extern s32 sceMcClose(s32 fd);
extern s32 sceMcFormat(s32 port, s32 slot);
extern s32 sceMcMkdir(s32 port, s32 slot, const char *path);
extern s32 sceMcDelete(s32 port, s32 slot, const char *fname);

static s32 D_3FC3E0; // result of sceMcGetInfo
static s32 D_3FC3E4; // completed command

void mcard_init(void) {
    sceMcInit();
}

void mcparam_init(MCARD_STAT *pmc, s32 port, s32 slot, char *path) {
    s32 i;
    s32 j;

    pmc->port = port;
    pmc->slot = slot;
    pmc->status = MCARD_STAT_UNLOAD;
    pmc->type = 0;
    pmc->ent = 0;
    pmc->size = 0;
    strcpy(pmc->path, "/");
    strcat(pmc->path, path);
    for (i = 0; i < 10; i++) {
        pmc->entries[i].create.year = 0;
        pmc->entries[i].create.month = 0;
        pmc->entries[i].create.day = 0;
        pmc->entries[i].create.hour = 0;
        pmc->entries[i].create.minute = 0;
        pmc->entries[i].create.second = 0;
        pmc->entries[i].modify.year = 0;
        pmc->entries[i].modify.month = 0;
        pmc->entries[i].modify.day = 0;
        pmc->entries[i].modify.hour = 0;
        pmc->entries[i].modify.minute = 0;
        pmc->entries[i].modify.second = 0;
        pmc->entries[i].attr = 0;
        pmc->entries[i].size = 0;
        for (j = 0; j < 32; j++) {
            pmc->entries[i].name[j] = 0;
        }
    }
}

s32 mcard_stat(MCARD_STAT *pmc) {
    static s32 mode = 1;
    static s32 timeout;
    static s32 stable;
    static s32 status;
    static s32 type;
    static s32 last_type;
    static s32 free;
    static s32 last_free;
    static s32 format;
    static s32 last_format;

    switch (mode) {
        case 0:
            status = 10;
            last_format = 10;
            stable = 0;
            type = last_type = pmc->type;
            free = last_free = pmc->free;
            mode = 1;
            // fall through
        case 1:
            timeout = 0;
            if (sceMcGetInfo(pmc->port, pmc->slot, &type, &free, &format)) {
                pmc->ent = 0;
                return MCARD_ERROR;
            }
            mode = 2;
            break;
        case 2:
            if (sceMcSync(1, &D_3FC3E4, &D_3FC3E0) == 1) {
                if ((status == D_3FC3E0 || (status == MCARD_STAT_FORMATTED && D_3FC3E0 == 0) || (status == MCARD_STAT_UNFORMAT && D_3FC3E0 == 0)) &&
                    last_type == type && last_free == free && last_format == format) {
                    if (++stable > 3) {
                        if (D_3FC3E0 < -10) {
                            pmc->ent = 0;
                        }
                        pmc->status = status;
                        if (!status && !last_format) {
                            pmc->status = MCARD_STAT_UNFORMAT;
                        }
                        pmc->type = last_type;
                        pmc->free = last_free;
                        mode = 0;
                        return MCARD_SUCCESS;
                    }
                } else {
                    status = D_3FC3E0;
                    last_type = type;
                    last_free = free;
                    last_format = format;
                    stable = 0;
                }
                mode = 1;
            } else if (++timeout > 180) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                pmc->ent = 0;
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_files(MCARD_STAT *pmc) {
    static s32 mode = 0;
    static s32 timeout;
    char path[100];
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            strcpy(path, pmc->path);
            if (sceMcGetDir(pmc->port, pmc->slot, path, 0, 10, pmc->entries)) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                pmc->ent = 0;
                return MCARD_ERROR;
            }
            mode = 1;
            // fall through
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (result >= 0) {
                    pmc->ent = result;
                    mode = 0;
                    return MCARD_SUCCESS;
                }
                pmc->status = result;
                pmc->ent = 0;
                mode = 0;
                return MCARD_ERROR;
            } else if (++timeout > 180) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                pmc->ent = 0;
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_check(MCARD_STAT *pmc) {
    static s32 mode = 0;

    if (mode != 1) {
        switch (mcard_stat(pmc)) {
            case MCARD_SUCCESS:
                if (pmc->status >= -1) {
                    mode = 1;
                } else if (pmc->status == -2 || pmc->status < -10) {
                    mode = 0;
                    return MCARD_SUCCESS;
                }
                break;
            case MCARD_ERROR:
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                pmc->ent = 0;
                mode = 0;
                return MCARD_ERROR;
            case MCARD_TIMEOUT:
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                pmc->ent = 0;
                mode = 0;
                return MCARD_TIMEOUT;
        }
    }
    if (mode == 1) {
        switch (mcard_files(pmc)) {
            case MCARD_SUCCESS:
                if (pmc->status < -10) {
                    mode = 0;
                } else {
                    mode = 2;
                }
                return MCARD_SUCCESS;
            case MCARD_ERROR:
                pmc->ent = 0;
                mode = 0;
                return MCARD_ERROR;
            case MCARD_TIMEOUT:
                pmc->ent = 0;
                mode = 0;
                return MCARD_TIMEOUT;
        }
    }
    return MCARD_CONTINUE;
}

s32 mcard_read(MCARD_STAT *pmc, void *pbuf, char *fname, s32 size) {
    static s32 mode = 0;
    static s32 timeout;
    static s32 fd;
    static s32 error;
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            error = 0;
            if (sceMcOpen(pmc->port, pmc->slot, fname, 1)) {
                return MCARD_ERROR;
            }
            mode = 1;
            break;
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (result >= 0) {
                    fd = result;
                    mode = 2;
                } else {
                    pmc->ent = 0;
                    if (result < -10 || result == -2) {
                        pmc->status = result;
                    }
                    mode = 0;
                    return MCARD_ERROR;
                }
            } else if (++timeout > 180) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                timeout = 0;
                mode = 4;
                error = MCARD_TIMEOUT;
            }
            break;
        case 2:
            timeout = 0;
            if (sceMcRead(fd, pbuf, size)) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                mode = 4;
                error = MCARD_ERROR;
                break;
            }
            mode = 3;
            break;
        case 3:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (result >= 0) {
                    if (result != size) {
                        mode = 4;
                        error = MCARD_ERROR;
                        break;
                    }
                    pmc->size = result;
                    mode = 4;
                } else {
                    pmc->ent = 0;
                    if (result < -10 || result == -2) {
                        pmc->status = result;
                    }
                    mode = 0;
                    return MCARD_ERROR;
                }
            } else if (++timeout > 180) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                timeout = 0;
                mode = 4;
                error = MCARD_TIMEOUT;
            }
            break;
        case 4:
            timeout = 0;
            if (sceMcClose(fd)) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                mode = 0;
                return MCARD_ERROR;
            }
            mode = 5;
            break;
        case 5:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (!result) {
                    mode = 0;
                    if (error) {
                        return error;
                    }
                    return MCARD_SUCCESS;
                }
                pmc->ent = 0;
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                if (result < -10 || result == -2 || result == -1 || result == -4) {
                    pmc->status = result;
                }
                mode = 0;
                return MCARD_ERROR;
            } else if (++timeout > 180) {
                pmc->status = MCARD_STAT_UNKNOWN;
                pmc->type = -1;
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_format(MCARD_STAT *pmc) {
    static s32 mode = 0;
    static s32 timeout;
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            if (sceMcFormat(pmc->port, pmc->slot)) {
                return MCARD_ERROR;
            }
            mode = 1;
            break;
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                pmc->ent = 0;
                mode = 0;
                return result == 0 ? MCARD_SUCCESS : MCARD_ERROR;
            } else if (++timeout > 300) {
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_mkdir(MCARD_STAT *pmc, char *path) {
    static s32 mode = 0;
    static s32 timeout;
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            if (sceMcMkdir(pmc->port, pmc->slot, path)) {
                return MCARD_ERROR;
            }
            mode = 1;
            // fall through
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (!result) {
                    pmc->ent = 0;
                    mode = 0;
                    return MCARD_SUCCESS;
                }
                pmc->ent = 0;
                mode = 0;
                if (result == -3) {
                    pmc->status = MCARD_STAT_FULL;
                    return MCARD_FULL;
                }
                if (result < -10) {
                    pmc->status = MCARD_STAT_UNLOAD;
                }
                return MCARD_ERROR;
            } else if (++timeout > 180) {
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_write(MCARD_STAT *pmc, void *pbuf, char *fname, s32 size) {
    static s32 mode = 0;
    static s32 timeout;
    static s32 fd;
    static s32 error;
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            error = 0;
            if (sceMcOpen(pmc->port, pmc->slot, fname, 0x202)) {
                return MCARD_ERROR;
            }
            mode = 1;
            // fall through
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (result >= 0) {
                    fd = result;
                    mode = 2;
                } else {
                    pmc->ent = 0;
                    mode = 0;
                    if (result < -10 || result == -2) {
                        pmc->status = result;
                    }
                    if (result == -3) {
                        pmc->status = MCARD_STAT_FULL;
                        return MCARD_FULL;
                    }
                    return MCARD_ERROR;
                }
            } else if (++timeout > 180) {
                timeout = 0;
                mode = 6;
                error = MCARD_TIMEOUT;
            }
            break;
        case 2:
            timeout = 0;
            if (sceMcWrite(fd, pbuf, size)) {
                mode = 6;
                error = MCARD_ERROR;
                break;
            }
            mode = 3;
            // fall through
        case 3:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (result >= 0) {
                    if (result != size) {
                        mode = 6;
                        error = MCARD_ERROR;
                        break;
                    }
                    pmc->size = result;
                    mode = 4;
                } else {
                    pmc->ent = 0;
                    mode = 0;
                    if (result < -10 || result == -2) {
                        pmc->status = result;
                    }
                    if (result == -3) {
                        pmc->status = MCARD_STAT_FULL;
                        return MCARD_FULL;
                    }
                    return MCARD_ERROR;
                }
            } else if (++timeout > 180) {
                timeout = 0;
                mode = 6;
                error = MCARD_TIMEOUT;
            }
            break;
        case 4:
            timeout = 0;
            if (sceMcFlush(fd)) {
                mode = 6;
                error = MCARD_ERROR;
                break;
            }
            mode = 5;
            // fall through
        case 5:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (!result) {
                    mode = 6;
                } else {
                    pmc->ent = 0;
                    if (result < -10 || result == -2 || result == -1 || result == -4) {
                        pmc->status = result;
                    }
                    mode = 0;
                    return MCARD_ERROR;
                }
            } else {
                if (++timeout > 180) {
                    timeout = 0;
                    mode = 6;
                    error = MCARD_TIMEOUT;
                }
                break;
            }
        case 6:
            timeout = 0;
            if (sceMcClose(fd)) {
                mode = 0;
                return MCARD_ERROR;
            }
            mode = 7;
            // fall through
        case 7:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (!result) {
                    mode = 0;
                    if (error) {
                        return error;
                    }
                    return MCARD_SUCCESS;
                }
                pmc->ent = 0;
                if (result < -10 || result == -2 || result == -1 || result == -4) {
                    pmc->status = result;
                }
                mode = 0;
                return MCARD_ERROR;
            } else if (++timeout > 180) {
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}

s32 mcard_delete(MCARD_STAT *pmc, char *fname) {
    static s32 mode = 0;
    static s32 timeout;
    s32 result;

    switch (mode) {
        case 0:
            timeout = 0;
            if (sceMcDelete(pmc->port, pmc->slot, fname)) {
                return MCARD_ERROR;
            }
            mode = 1;
            // fall through
        case 1:
            if (sceMcSync(1, &D_3FC3E4, &result) == 1) {
                if (!result) {
                    mode = 0;
                    return MCARD_SUCCESS;
                }
                mode = 0;
                if (result == -4) {
                    return MCARD_NOFILE;
                }
                if (result == -6) {
                    return MCARD_NOTEMPTY;
                }
                if (result < -10) {
                    pmc->status = MCARD_STAT_UNLOAD;
                }
                return MCARD_ERROR;
            } else if (++timeout > 180) {
                timeout = 0;
                mode = 0;
                return MCARD_TIMEOUT;
            }
            break;
    }
    return MCARD_CONTINUE;
}
