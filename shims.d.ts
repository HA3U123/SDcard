// Auto-generated / manual C++ shims declarations

declare namespace sdcard {
    //% shim=sdcard::c_init
    function c_init(mosi: number, miso: number, sclk: number, cs: number): number;

    //% shim=sdcard::c_unmount
    function c_unmount(): void;

    //% shim=sdcard::c_free_space_kb
    function c_free_space_kb(): number;

    //% shim=sdcard::c_write_line
    function c_write_line(filename: string, text: string): boolean;

    //% shim=sdcard::c_overwrite
    function c_overwrite(filename: string, text: string): boolean;

    //% shim=sdcard::c_write_csv
    function c_write_csv(filename: string, col1: string, col2: string, col3: string): boolean;

    //% shim=sdcard::c_read_all
    function c_read_all(filename: string): string;

    //% shim=sdcard::c_read_line
    function c_read_line(filename: string, lineIndex: number): string;

    //% shim=sdcard::c_read_bytes
    function c_read_bytes(filename: string, offset: number, length: number): string;

    //% shim=sdcard::c_count_lines
    function c_count_lines(filename: string): number;

    //% shim=sdcard::c_file_size
    function c_file_size(filename: string): number;

    //% shim=sdcard::c_exists
    function c_exists(filename: string): boolean;

    //% shim=sdcard::c_delete
    function c_delete(filename: string): boolean;

    //% shim=sdcard::c_rename
    function c_rename(oldName: string, newName: string): boolean;

    //% shim=sdcard::c_mkdir
    function c_mkdir(dirName: string): boolean;

    //% shim=sdcard::c_list_dir
    function c_list_dir(dirName: string): string;

    //% shim=sdcard::c_read_raw_sector
    function c_read_raw_sector(sectorNumber: number): string;
}
