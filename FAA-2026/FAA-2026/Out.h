#pragma once
#include "In.h"
#include "Parm.h"
#include "Error.h"
#include "IT.h"

#include <fstream>

namespace Out                     // Выходной файл
{
    struct OUT                    // протокол
    {
        wchar_t outfile[PARM_MAX_SIZE]; // имя файла вывода
        std::ofstream* stream;          // выходной поток
    };

    static const OUT INITOUT{ L"", NULL };   // структура для начальной инициализации OUT
    OUT getout(wchar_t outfile[]);            // сформировать структуру OUT
    void WriteInOut(OUT out, IT::IdTable& idtable);         // вывести в протокол информацию о входном потоке
    void WriteError(OUT out, Error::ERROR error);  // вывести в протокол информацию об ошибке
    void Close(OUT& out);
};