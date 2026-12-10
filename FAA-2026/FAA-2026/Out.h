#pragma once
#include "In.h"
#include "Parm.h"
#include "Error.h"
#include "Bytecode.h"
#include "VM.h"

#include <fstream>

namespace Out                     // Выходной файл
{
    struct OUT                    // структура выходного файла
    {
        wchar_t outfile[PARM_MAX_SIZE]; // имя файла вывода
        std::ofstream* stream;          // выходной поток
    };

    static const OUT INITOUT{ L"", NULL };                      // начальная инициализация OUT
    OUT getout(wchar_t outfile[]);                              // сформировать структуру OUT
    void WriteDisasm(OUT out, const Bytecode::Program& prog);   // вывести дизассемблированный байт-код в .out
    void WriteError(OUT out, Error::ERROR error);               // вывести информацию об ошибке в .out
    void Close(OUT& out);
};
