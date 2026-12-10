#include "Out.h"

#include <iostream>
#include <iomanip>

namespace Out
{
    OUT getout(wchar_t outfile[])
    {
        OUT out = INITOUT;
        if (outfile == nullptr || outfile[0] == L'\0')
        {
            return out;
        }

        wcscpy_s(out.outfile, PARM_MAX_SIZE, outfile);
        out.stream = new std::ofstream();
        out.stream->open(outfile);

        if (!out.stream->is_open())
        {
            delete out.stream;
            out.stream = nullptr;
        }

        return out;
    }

    void WriteDisasm(OUT out, const Bytecode::Program& prog)
    {
        if (out.stream && out.stream->is_open())
        {
            *(out.stream) << "Дизассемблированный листинг байт-кода:\n\n";
            VM::Disassemble(prog, *(out.stream));
        }
    }

    void WriteError(OUT out, Error::ERROR error)
    {
        if (out.stream && out.stream->is_open())
        {
            *(out.stream) << "Ошибка " << error.id << ": " << error.message << ", ";
            *(out.stream) << "строка " << error.inext.line << ", ";
            *(out.stream) << "позиция " << error.inext.col << "\n";
        }
    }

    void Close(OUT& out)
    {
        if (out.stream)
        {
            if (out.stream->is_open())
            {
                out.stream->close();
            }
            delete out.stream;
            out.stream = nullptr;
        }
    }
}
