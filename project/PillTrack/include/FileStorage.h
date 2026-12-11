// FileStorage.h — хранение данных в локальных файлах CSV (UTF-8 с BOM) с атомарной записью.
// Решение о формате хранения — ADR-0002.
#pragma once

#include "PillRepository.h"

#include <string>

class FileStorage {
public:
    explicit FileStorage(std::wstring dir) : dir_(std::move(dir)) {}

    // Папка данных по умолчанию: %LOCALAPPDATA%\PillTrack (REQ-SEC-001).
    static std::wstring defaultDir();

    // Загрузка всех файлов; false — если данных нет или файл повреждён.
    bool load(PillRepository& repo) const;
    // Сохранение: каждый файл пишется во временный и атомарно заменяет старый (REQ-REL-001).
    bool save(const PillRepository& repo) const;
    bool exists() const;
    const std::wstring& dir() const { return dir_; }

    // Демонстрационные данные для первого запуска.
    static void fillDemo(PillRepository& repo, const Date& today);

    // Разбор и формирование строки CSV с разделителем «;».
    static std::vector<std::wstring> split(const std::wstring& line);

private:
    bool writeFile(const std::wstring& name, const std::wstring& text) const;
    bool readFile(const std::wstring& name, std::vector<std::wstring>& lines) const;
    std::wstring dir_;
};
