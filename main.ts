/**
 * Работа с внешней microSD-картой (FAT32 / SDHC) по аппаратному SPI
 */
//% weight=100 color=#1E88E5 icon="\uf07c" block="SD-карта"
//% groups=['Система', 'Запись', 'Чтение', 'Файлы и папки', 'Отладка']
namespace sdcard {

    /**
     * Инициализировать SD-карту и смонтировать файловую систему FAT32.
     * Возвращает 0 при успехе, или код ошибки (1: нет ответа CMD0, 2: ошибка CMD8, 3: таймаут ACMD41, 4: ошибка FAT32).
     * @param mosi пин MOSI, eg: DigitalPin.P15
     * @param miso пин MISO, eg: DigitalPin.P14
     * @param sclk пин SCLK, eg: DigitalPin.P13
     * @param cs пин CS, eg: DigitalPin.P16
     */
    //% blockId=sd_init
    //% block="подключить SD-карту MOSI %mosi MISO %miso SCLK %sclk CS %cs"
    //% group="Система"
    //% weight=100
    //% inlineInputMode=inline
    export function init(
        mosi: DigitalPin = DigitalPin.P15,
        miso: DigitalPin = DigitalPin.P14,
        sclk: DigitalPin = DigitalPin.P13,
        cs: DigitalPin = DigitalPin.P16
    ): number {
        return c_init(mosi, miso, sclk, cs);
    }

    /**
     * Безопасно размонтировать SD-карту перед её извлечением.
     */
    //% blockId=sd_unmount
    //% block="безопасно извлечь SD-карту"
    //% group="Система"
    //% weight=90
    export function unmount(): void {
        c_unmount();
    }

    /**
     * Получить объем свободного места на SD-карте в килобайтах (КБ).
     */
    //% blockId=sd_free_space
    //% block="свободное место на SD (КБ)"
    //% group="Система"
    //% weight=80
    export function freeSpaceKB(): number {
        return c_free_space_kb();
    }

    /**
     * Дописать строку текста с переносом строки в конец файла.
     * @param filename имя или путь файла, eg: "log.txt"
     * @param text текст для записи, eg: "Привет, мир!"
     */
    //% blockId=sd_write_line
    //% block="дописать в файл %filename строку %text"
    //% group="Запись"
    //% weight=100
    export function writeLine(filename: string, text: string): boolean {
        return c_write_line(filename, text);
    }

    /**
     * Перезаписать файл целиком (создаст новый файл или очистит существующий).
     * @param filename имя или путь файла, eg: "data.txt"
     * @param text текст для записи, eg: "Новые данные"
     */
    //% blockId=sd_overwrite
    //% block="перезаписать файл %filename текстом %text"
    //% group="Запись"
    //% weight=90
    export function overwrite(filename: string, text: string): boolean {
        return c_overwrite(filename, text);
    }

    /**
     * Записать строку из трех столбцов в CSV-файл (разделитель — точка с запятой).
     * @param filename имя CSV-файла, eg: "sensors.csv"
     * @param col1 первый столбец, eg: "Время"
     * @param col2 второй столбец, eg: "Температура"
     * @param col3 третий столбец, eg: "Свет"
     */
    //% blockId=sd_write_csv
    //% block="записать CSV в %filename | %col1 ; %col2 ; %col3"
    //% group="Запись"
    //% weight=80
    //% inlineInputMode=inline
    export function writeCSV(filename: string, col1: string, col2: string, col3: string): boolean {
        return c_write_csv(filename, col1, col2, col3);
    }

    /**
     * Прочитать весь файл целиком в строку (ограничение до 2048 байт для защиты памяти).
     * @param filename имя или путь файла, eg: "log.txt"
     */
    //% blockId=sd_read_all
    //% block="прочитать весь файл %filename"
    //% group="Чтение"
    //% weight=100
    export function readAll(filename: string): string {
        return c_read_all(filename);
    }

    /**
     * Прочитать конкретную строку из файла по её индексу (нумерация с 0).
     * @param filename имя или путь файла, eg: "log.txt"
     * @param lineIndex номер строки (с 0), eg: 0
     */
    //% blockId=sd_read_line
    //% block="прочитать из %filename строку № %lineIndex"
    //% group="Чтение"
    //% weight=90
    export function readLine(filename: string, lineIndex: number): string {
        return c_read_line(filename, lineIndex);
    }

    /**
     * Прочитать фрагмент файла начиная с указанного смещения в байтах.
     * @param filename имя или путь файла, eg: "log.txt"
     * @param offset смещение в байтах от начала, eg: 0
     * @param length количество байт для чтения (макс. 1024), eg: 64
     */
    //% blockId=sd_read_bytes
    //% block="прочитать из %filename с байта %offset длину %length"
    //% group="Чтение"
    //% weight=80
    //% inlineInputMode=inline
    export function readBytes(filename: string, offset: number, length: number): string {
        return c_read_bytes(filename, offset, length);
    }

    /**
     * Подсчитать общее количество строк в файле.
     * @param filename имя или путь файла, eg: "log.txt"
     */
    //% blockId=sd_count_lines
    //% block="количество строк в файле %filename"
    //% group="Чтение"
    //% weight=70
    export function countLines(filename: string): number {
        return c_count_lines(filename);
    }

    /**
     * Узнать размер файла в байтах (вернет -1, если файл не найден).
     * @param filename имя или путь файла, eg: "log.txt"
     */
    //% blockId=sd_file_size
    //% block="размер файла %filename (байт)"
    //% group="Чтение"
    //% weight=60
    export function fileSize(filename: string): number {
        return c_file_size(filename);
    }

    /**
     * Проверить, существует ли указанный файл или папка.
     * @param filename имя или путь, eg: "log.txt"
     */
    //% blockId=sd_exists
    //% block="существует файл или папка %filename"
    //% group="Файлы и папки"
    //% weight=100
    export function exists(filename: string): boolean {
        return c_exists(filename);
    }

    /**
     * Удалить файл или пустую папку с SD-карты.
     * @param filename имя или путь, eg: "old.txt"
     */
    //% blockId=sd_delete
    //% block="удалить %filename"
    //% group="Файлы и папки"
    //% weight=90
    export function remove(filename: string): boolean {
        return c_delete(filename);
    }

    /**
     * Переименовать или переместить файл или папку.
     * @param oldName текущее имя, eg: "log.txt"
     * @param newName новое имя, eg: "archive.txt"
     */
    //% blockId=sd_rename
    //% block="переименовать %oldName в %newName"
    //% group="Файлы и папки"
    //% weight=80
    export function rename(oldName: string, newName: string): boolean {
        return c_rename(oldName, newName);
    }

    /**
     * Создать новую папку на SD-карте.
     * @param dirName имя или путь папки, eg: "logs"
     */
    //% blockId=sd_mkdir
    //% block="создать папку %dirName"
    //% group="Файлы и папки"
    //% weight=70
    export function mkdir(dirName: string): boolean {
        return c_mkdir(dirName);
    }

    /**
     * Получить список файлов и папок в указанной директории через запятую.
     * @param dirName путь к папке (пустая строка или "/" — корень), eg: "/"
     */
    //% blockId=sd_list_dir
    //% block="список файлов в папке %dirName"
    //% group="Файлы и папки"
    //% weight=60
    export function listDir(dirName: string): string {
        return c_list_dir(dirName);
    }

    /**
     * Прочитать первые 16 байт физического сектора напрямую (в виде HEX-строки) для отладки.
     * @param sectorNumber номер сектора (например, 0 для MBR), eg: 0
     */
    //% blockId=sd_read_raw_sector
    //% block="HEX-дамп сектора № %sectorNumber"
    //% group="Отладка"
    //% weight=50
    export function readRawSector(sectorNumber: number): string {
        return c_read_raw_sector(sectorNumber);
    }
}
