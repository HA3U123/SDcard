#include "pxt.h"
#include <stdio.h>
#include <string.h>

extern "C" {
#include "ff.h"
#include "diskio.h"
}

// Прототипы из diskio.cpp
extern void sd_set_pins(int mosi_id, int miso_id, int sclk_id, int cs_id);
extern uint8_t sd_get_last_init_error();

static FATFS fs;
static bool is_mounted = false;

namespace sdcard {

// 1. Инициализация и монтирование
//%
int c_init(int mosi, int miso, int sclk, int cs) {
    if (is_mounted) {
        f_mount(NULL, "", 0);
        is_mounted = false;
    }

    sd_set_pins(mosi, miso, sclk, cs);

    // Опция 1: немедленное монтирование (вызывает disk_initialize)
    FRESULT res = f_mount(&fs, "", 1);
    if (res == FR_OK) {
        is_mounted = true;
        return 0; // Успех
    }

    uint8_t drv_err = sd_get_last_init_error();
    if (drv_err != 0) {
        return drv_err; // 1: CMD0, 2: CMD8, 3: ACMD41
    }

    return 4; // Ошибка файловой системы f_mount (например, не FAT32/exFAT)
}

// 2. Безопасное размонтирование
//%
void c_unmount() {
    if (is_mounted) {
        f_mount(NULL, "", 0);
        is_mounted = false;
    }
}

// 3. Свободное место на карте в килобайтах
//%
int c_free_space_kb() {
    if (!is_mounted) return -1;

    FATFS* pfs;
    DWORD fre_clust;
    if (f_getfree("", &fre_clust, &pfs) != FR_OK) {
        return -1;
    }

    // Количество свободных секторов = свободные кластеры * секторов в кластере
    // 1 сектор = 512 байт -> делим на 2 для получения КБ
    uint64_t free_sectors = (uint64_t)fre_clust * pfs->csize;
    return (int)(free_sectors / 2);
}

// 4. Дозапись строки с переносом \n в конец файла
//%
bool c_write_line(String filename, String text) {
    if (!is_mounted || !filename || !text) return false;

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_OPEN_APPEND | FA_WRITE) != FR_OK) {
        return false;
    }

    UINT bw = 0;
    const char* data = text->getUTF8Data();
    size_t len = strlen(data);

    FRESULT r1 = FR_OK;
    if (len > 0) {
        r1 = f_write(&fil, data, len, &bw);
    }
    UINT bw_nl = 0;
    FRESULT r2 = f_write(&fil, "\r\n", 2, &bw_nl);

    f_close(&fil);
    return (r1 == FR_OK && r2 == FR_OK && bw == len && bw_nl == 2);
}

// 5. Полная перезапись файла
//%
bool c_overwrite(String filename, String text) {
    if (!is_mounted || !filename || !text) return false;

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
        return false;
    }

    UINT bw = 0;
    const char* data = text->getUTF8Data();
    size_t len = strlen(data);

    FRESULT res = FR_OK;
    if (len > 0) {
        res = f_write(&fil, data, len, &bw);
    }

    f_close(&fil);
    return (res == FR_OK && bw == len);
}

// 6. Запись строки в формате CSV через точку с запятой
//%
bool c_write_csv(String filename, String col1, String col2, String col3) {
    if (!is_mounted || !filename) return false;

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_OPEN_APPEND | FA_WRITE) != FR_OK) {
        return false;
    }

    const char* s1 = col1 ? col1->getUTF8Data() : "";
    const char* s2 = col2 ? col2->getUTF8Data() : "";
    const char* s3 = col3 ? col3->getUTF8Data() : "";

    UINT bw;
    bool ok = true;
    ok &= (f_write(&fil, s1, strlen(s1), &bw) == FR_OK);
    ok &= (f_write(&fil, ";", 1, &bw) == FR_OK);
    ok &= (f_write(&fil, s2, strlen(s2), &bw) == FR_OK);
    ok &= (f_write(&fil, ";", 1, &bw) == FR_OK);
    ok &= (f_write(&fil, s3, strlen(s3), &bw) == FR_OK);
    ok &= (f_write(&fil, "\r\n", 2, &bw) == FR_OK);

    f_close(&fil);
    return ok;
}

// 7. Чтение всего файла в строку (лимит 2048 байт для защиты RAM)
//%
String c_read_all(String filename) {
    if (!is_mounted || !filename) return mkString("", 0);

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_READ) != FR_OK) {
        return mkString("", 0);
    }

    FSIZE_t fsize = f_size(&fil);
    const UINT MAX_READ = 2048;
    UINT to_read = (fsize > MAX_READ) ? MAX_READ : (UINT)fsize;

    if (to_read == 0) {
        f_close(&fil);
        return mkString("", 0);
    }

    char* buf = (char*)malloc(to_read + 1);
    if (!buf) {
        f_close(&fil);
        return mkString("", 0);
    }

    UINT br = 0;
    FRESULT res = f_read(&fil, buf, to_read, &br);
    f_close(&fil);

    if (res != FR_OK) {
        free(buf);
        return mkString("", 0);
    }

    buf[br] = '\0';
    String out = mkString(buf, br);
    free(buf);
    return out;
}

// 8. Чтение конкретной строки по индексу (0-based)
//%
String c_read_line(String filename, int lineIndex) {
    if (!is_mounted || !filename || lineIndex < 0) return mkString("", 0);

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_READ) != FR_OK) {
        return mkString("", 0);
    }

    const size_t LINE_MAX = 256;
    char* line_buf = (char*)malloc(LINE_MAX);
    if (!line_buf) {
        f_close(&fil);
        return mkString("", 0);
    }

    int current_line = 0;
    size_t pos = 0;
    char ch;
    UINT br;
    bool found = false;

    while (f_read(&fil, &ch, 1, &br) == FR_OK && br == 1) {
        if (ch == '\r') continue;
        if (ch == '\n') {
            if (current_line == lineIndex) {
                found = true;
                break;
            }
            current_line++;
            pos = 0;
        } else {
            if (current_line == lineIndex && pos < (LINE_MAX - 1)) {
                line_buf[pos++] = ch;
            }
        }
    }

    // Если нужная строка была последней и не заканчивалась на \n
    if (!found && current_line == lineIndex && pos > 0) {
        found = true;
    }

    f_close(&fil);

    if (!found) {
        free(line_buf);
        return mkString("", 0);
    }

    line_buf[pos] = '\0';
    String out = mkString(line_buf, pos);
    free(line_buf);
    return out;
}

// 9. Чтение куска файла с указанного смещения
//%
String c_read_bytes(String filename, int offset, int length) {
    if (!is_mounted || !filename || offset < 0 || length <= 0) return mkString("", 0);

    const int MAX_CHUNK = 1024;
    if (length > MAX_CHUNK) length = MAX_CHUNK;

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_READ) != FR_OK) {
        return mkString("", 0);
    }

    if (f_lseek(&fil, (FSIZE_t)offset) != FR_OK) {
        f_close(&fil);
        return mkString("", 0);
    }

    char* buf = (char*)malloc(length + 1);
    if (!buf) {
        f_close(&fil);
        return mkString("", 0);
    }

    UINT br = 0;
    FRESULT res = f_read(&fil, buf, (UINT)length, &br);
    f_close(&fil);

    if (res != FR_OK) {
        free(buf);
        return mkString("", 0);
    }

    buf[br] = '\0';
    String out = mkString(buf, br);
    free(buf);
    return out;
}

// 10. Подсчет количества строк в файле
//%
int c_count_lines(String filename) {
    if (!is_mounted || !filename) return -1;

    FIL fil;
    if (f_open(&fil, filename->getUTF8Data(), FA_READ) != FR_OK) {
        return -1;
    }

    uint8_t chunk[128];
    UINT br = 0;
    int lines = 0;
    bool has_chars = false;
    char last_char = 0;

    while (f_read(&fil, chunk, sizeof(chunk), &br) == FR_OK && br > 0) {
        has_chars = true;
        for (UINT i = 0; i < br; i++) {
            last_char = (char)chunk[i];
            if (last_char == '\n') {
                lines++;
            }
        }
    }

    f_close(&fil);

    if (has_chars && last_char != '\n') {
        lines++;
    }
    return lines;
}

// 11. Размер файла в байтах
//%
int c_file_size(String filename) {
    if (!is_mounted || !filename) return -1;

    FILINFO fno;
    if (f_stat(filename->getUTF8Data(), &fno) != FR_OK) {
        return -1;
    }
    return (int)fno.fsize;
}

// 12. Проверка существования файла или папки
//%
bool c_exists(String filename) {
    if (!is_mounted || !filename) return false;

    const char* path = filename->getUTF8Data();
    if (strlen(path) == 0 || strcmp(path, "/") == 0) return true;

    FILINFO fno;
    return (f_stat(path, &fno) == FR_OK);
}

// 13. Удаление файла или пустой папки
//%
bool c_delete(String filename) {
    if (!is_mounted || !filename) return false;
    return (f_unlink(filename->getUTF8Data()) == FR_OK);
}

// 14. Переименование или перемещение файла/папки
//%
bool c_rename(String oldName, String newName) {
    if (!is_mounted || !oldName || !newName) return false;
    return (f_rename(oldName->getUTF8Data(), newName->getUTF8Data()) == FR_OK);
}

// 15. Создание папки
//%
bool c_mkdir(String dirName) {
    if (!is_mounted || !dirName) return false;
    return (f_mkdir(dirName->getUTF8Data()) == FR_OK);
}

// 16. Получение списка файлов и папок через запятую
//%
String c_list_dir(String dirName) {
    if (!is_mounted || !dirName) return mkString("", 0);

    DIR dir;
    if (f_opendir(&dir, dirName->getUTF8Data()) != FR_OK) {
        return mkString("", 0);
    }

    const size_t OUT_MAX = 1024;
    char* out_buf = (char*)malloc(OUT_MAX);
    if (!out_buf) {
        f_closedir(&dir);
        return mkString("", 0);
    }

    size_t pos = 0;
    out_buf[0] = '\0';
    FILINFO fno;

    while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0) {
        size_t name_len = strlen(fno.fname);
        bool is_dir = (fno.fattrib & AM_DIR) != 0;
        size_t needed = name_len + (is_dir ? 1 : 0) + (pos > 0 ? 1 : 0);

        if (pos + needed >= OUT_MAX - 1) break;

        if (pos > 0) {
            out_buf[pos++] = ',';
        }
        memcpy(out_buf + pos, fno.fname, name_len);
        pos += name_len;
        if (is_dir) {
            out_buf[pos++] = '/';
        }
    }

    f_closedir(&dir);
    out_buf[pos] = '\0';

    String res = mkString(out_buf, pos);
    free(out_buf);
    return res;
}

// 17. Чтение первых 16 байт физического сектора в виде HEX-строки
//%
String c_read_raw_sector(int sectorNumber) {
    if (sectorNumber < 0) return mkString("ERR_ARG", 7);

    // Если карта еще не инициализирована, пробуем инициализировать
    if (disk_status(0) & STA_NOINIT) {
        if (disk_initialize(0) & STA_NOINIT) {
            return mkString("ERR_INIT", 8);
        }
    }

    uint8_t* sector_buf = (uint8_t*)malloc(512);
    if (!sector_buf) return mkString("ERR_MEM", 7);

    DRESULT res = disk_read(0, sector_buf, (LBA_t)sectorNumber, 1);
    if (res != RES_OK) {
        free(sector_buf);
        return mkString("ERR_READ", 8);
    }

    // 16 байт * 3 символа ("XX ") = 48 байт + 1 ' '
    char hex_str[50];
    for (int i = 0; i < 16; i++) {
        sprintf(hex_str + (i * 3), "%02X ", sector_buf[i]);
    }
    hex_str[47] = '\0'; // Убираем последний пробел

    free(sector_buf);
    return mkString(hex_str, 47);
}

} // namespace sdcard
