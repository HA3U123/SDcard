// Базовый тест для проверки компиляции всех 17 функций расширения
let status = sdcard.init(DigitalPin.P15, DigitalPin.P14, DigitalPin.P13, DigitalPin.P16)
basic.showNumber(status)

if (status == 0) {
    let freeKb = sdcard.freeSpaceKB()
    sdcard.mkdir("logs")
    sdcard.overwrite("logs/test.txt", "Header")
    sdcard.writeLine("logs/test.txt", "Line 1")
    sdcard.writeCSV("logs/data.csv", "100", "24.5", "512")

    if (sdcard.exists("logs/test.txt")) {
        let sz = sdcard.fileSize("logs/test.txt")
        let cnt = sdcard.countLines("logs/test.txt")
        let all = sdcard.readAll("logs/test.txt")
        let line1 = sdcard.readLine("logs/test.txt", 1)
        let part = sdcard.readBytes("logs/test.txt", 0, 6)
        let list = sdcard.listDir("logs")
        sdcard.rename("logs/test.txt", "logs/test_old.txt")
        sdcard.remove("logs/test_old.txt")
    }

    let rawHex = sdcard.readRawSector(0)
    sdcard.unmount()
}
