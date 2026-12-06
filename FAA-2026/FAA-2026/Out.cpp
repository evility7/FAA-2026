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

    void WriteInOut(OUT out, IT::IdTable& idtable)
    {
        if (out.stream && out.stream->is_open())
        {
            *(out.stream) << "\nÒÀÁËÈÖÀ ÈÄÅÍÒÈÔÈÊÀÒÎÐÎÂ\n\n";

            *(out.stream) << std::left
                << std::setw(5) << "¹"
                << std::setw(16) << "Èäåíòèôèêàòîð"
                << std::setw(8) << "Òèï"
                << std::setw(8) << "Âèä"
                << std::setw(8) << "Îáëàñòü"
                << std::setw(12) << "Èíäåêñ ÒË"
                << "Çíà÷åíèå\n";

            for (int i = 0; i < idtable.size; i++)
            {
                const char* dataTypeStr = "UNTYPE";
                switch (idtable.table[i].iddatatype) {
                case IT::INT:    dataTypeStr = "INT"; break;
                case IT::STR:    dataTypeStr = "STR"; break;
                default:         dataTypeStr = "UNTYPE"; break;
                }

                const char* idTypeStr = "UNDEF";
                switch (idtable.table[i].idtype) {
                case IT::V:     idTypeStr = "VAR"; break;
                case IT::F:     idTypeStr = "FUNC"; break;
                case IT::P:     idTypeStr = "PAR"; break;
                case IT::L:     idTypeStr = "LIT"; break;
                default:        idTypeStr = "UNDEF"; break;
                }

                *(out.stream) << std::left
                    << std::setw(5) << i
                    << std::setw(16) << idtable.table[i].id
                    << std::setw(8) << dataTypeStr
                    << std::setw(8) << idTypeStr
                    << std::setw(8) << idtable.table[i].scopeId
                    << std::setw(12) << idtable.table[i].idxfirstLE;

                if (idtable.table[i].is_array)
                {
                    int arrSize = (idtable.table[i].iddatatype == IT::INT)
                        ? idtable.table[i].value.varr_int.size
                        : idtable.table[i].value.varr_str.size;
                    *(out.stream) << "[" << arrSize << "]";
                }
                else if (idtable.table[i].iddatatype == IT::INT)
                {
                    if (idtable.table[i].idtype == IT::L || idtable.table[i].idtype == IT::V)
                        *(out.stream) << idtable.table[i].value.vint;
                    else
                        *(out.stream) << "-";
                }
                else if (idtable.table[i].iddatatype == IT::STR)
                {
                    if (idtable.table[i].idtype == IT::L || idtable.table[i].idtype == IT::V)
                    {
                        if (idtable.table[i].value.vstr.str[0] != '\0')
                            *(out.stream) << "\"" << idtable.table[i].value.vstr.str << "\"";
                        else
                            *(out.stream) << "''";
                    }
                    else
                    {
                        *(out.stream) << "-";
                    }
                }
                else
                {
                    *(out.stream) << "-";
                }

                *(out.stream) << "\n";
            }
            *(out.stream) << "\n";
        }
    }

    void WriteError(OUT out, Error::ERROR error)
    {
        if (out.stream && out.stream->is_open())
        {
            *(out.stream) << "Îøèáêà " << error.id << ": " << error.message << ", ";
            *(out.stream) << "còðîêà " << error.inext.line << ", ";
            *(out.stream) << "ïîçèöèÿ " << error.inext.col << "\n";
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
