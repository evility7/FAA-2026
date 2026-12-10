#include "Log.h"

#include <cstdarg>
#include <iomanip>
#include <ctime>

namespace Log
{
    void WriteCharRow(std::ofstream& stream, const wchar_t* wstr) {
        if (!wstr || wstr[0] == '\0') return;

        char buf[1024] = "";
        size_t bytes_counter = 0;
        wcstombs_s(&bytes_counter, buf, sizeof(buf), wstr, _TRUNCATE);
        stream << buf;
    }

    LOG getlog(wchar_t logfile[])
    {
        LOG log = INITLOG;
        if (logfile == nullptr || logfile[0] == L'\0')
        {
            return log;
        }

        wcscpy_s(log.logfile, logfile);
        log.stream = new std::ofstream();
        log.stream->open(logfile);

        if (!log.stream->is_open())
        {
            delete log.stream;
            log.stream = nullptr;
        }

        return log;
    }

    void WriteLine(LOG log, char* c, ...)
    {
        if (log.stream && log.stream->is_open())
        {
            char buffer[4096] = "";
            if (c != nullptr)
            {
                strcat_s(buffer, sizeof(buffer), c);
            }

            va_list args;
            va_start(args, c);

            while (true) {
                char* next_str = va_arg(args, char*);

                if (next_str == nullptr || next_str[0] == '\0') {
                    break;
                }

                strcat_s(buffer, sizeof(buffer), next_str);
            }
            va_end(args);

            *(log.stream) << buffer;
        }
    }

    void WriteLine(LOG log, wchar_t* c, ...) {
        if (log.stream == nullptr || !log.stream->is_open()) return;

        char main_buffer[4096] = "";
        size_t converted = 0;

        if (c != nullptr) {
            char first_part[512] = "";
            wcstombs_s(&converted, first_part, sizeof(first_part), c, _TRUNCATE);
            strcat_s(main_buffer, sizeof(main_buffer), first_part);
        }

        va_list args;
        va_start(args, c);
        while (true) {
            wchar_t* next_wstr = va_arg(args, wchar_t*);
            if (next_wstr == nullptr || next_wstr[0] == L'\0') {
                break;
            }

            char next_part[512] = "";
            wcstombs_s(&converted, next_part, sizeof(next_part), next_wstr, _TRUNCATE);
            strcat_s(main_buffer, next_part);
        }

        va_end(args);
        (*log.stream) << main_buffer;
    }

    void WriteLog(LOG log)
    {
        if (log.stream && log.stream->is_open())
        {
            std::time_t t = std::time(nullptr);
            std::tm now;
            localtime_s(&now, &t);

            char time_str[100];
            std::strftime(time_str, sizeof(time_str), "%d.%m.%Y %H:%M:%S", &now);

            *(log.stream) << "---- Протокол ------ " << time_str << " -----\n";
        }
    }

    void WriteTables(LOG log, LT::LexTable& lextable)
    {
        if (!log.stream || !log.stream->is_open()) return;

        *(log.stream) << "---- Таблица лексем (после ОПЗ) ------";
        int currentLine = -1;
        for (int i = 0; i < lextable.size; i++)
        {
            if (lextable.table[i].sn != currentLine)
            {
                currentLine = lextable.table[i].sn;
                *(log.stream) << "\n" << std::setw(3) << std::setfill(' ') << currentLine << ": ";
            }
            *(log.stream) << lextable.table[i].lexema[0];

            if (lextable.table[i].lexema[0] == '@')
            {
                *(log.stream) << (int)lextable.table[i].op;
            }
        }
        *(log.stream) << "\n\n";
    }

    void WriteIdTable(LOG log, IT::IdTable& idtable)
    {
        if (!log.stream || !log.stream->is_open()) return;

        *(log.stream) << "---- Таблица идентификаторов ------\n";
        *(log.stream) << std::left
            << std::setw(5) << "№"
            << std::setw(18) << "Идентификатор"
            << std::setw(10) << "Тип"
            << std::setw(10) << "Вид"
            << std::setw(10) << "Область"
            << std::setw(12) << "Индекс ТЛ"
            << "Значение\n";

        for (int i = 0; i < idtable.size; i++)
        {
            const char* data_type_str = "UNTYPE";
            switch (idtable.table[i].iddatatype) {
            case IT::INT:    data_type_str = "INT"; break;
            case IT::STR:    data_type_str = "STR"; break;
            default:         data_type_str = "UNTYPE"; break;
            }

            const char* id_type_str = "UNDEF";
            switch (idtable.table[i].idtype) {
            case IT::V:     id_type_str = "VAR"; break;
            case IT::F:     id_type_str = "FUNC"; break;
            case IT::P:     id_type_str = "PAR"; break;
            case IT::L:     id_type_str = "LIT"; break;
            default:        id_type_str = "UNDEF"; break;
            }

            *(log.stream) << std::left
                << std::setw(5) << i
                << std::setw(18) << idtable.table[i].id
                << std::setw(10) << data_type_str
                << std::setw(10) << id_type_str
                << std::setw(10) << idtable.table[i].scopeId
                << std::setw(12) << idtable.table[i].idxfirstLE;

            if (idtable.table[i].is_array)
            {
                int arr_size = (idtable.table[i].iddatatype == IT::INT)
                    ? idtable.table[i].value.varr_int.size
                    : idtable.table[i].value.varr_str.size;
                *(log.stream) << "[" << arr_size << "]";
            }
            else if (idtable.table[i].iddatatype == IT::INT)
            {
                if (idtable.table[i].idtype == IT::L || idtable.table[i].idtype == IT::V)
                    *(log.stream) << idtable.table[i].value.vint;
                else
                    *(log.stream) << "-";
            }
            else if (idtable.table[i].iddatatype == IT::STR)
            {
                if (idtable.table[i].idtype == IT::L || idtable.table[i].idtype == IT::V)
                {
                    if (idtable.table[i].value.vstr.str[0] != '\0')
                        *(log.stream) << "\"" << idtable.table[i].value.vstr.str << "\"";
                    else
                        *(log.stream) << "''";
                }
                else
                {
                    *(log.stream) << "-";
                }
            }
            else
            {
                *(log.stream) << "-";
            }

            *(log.stream) << "\n";
        }
        *(log.stream) << "\n";
    }

    void WriteParm(LOG log, Parm::PARM parm)
    {
        if (log.stream && log.stream->is_open())
        {
            *(log.stream) << "---- Параметры ------\n";
            *(log.stream) << "-log: ";
            WriteCharRow(*(log.stream), parm.log);
            *(log.stream) << "\n-out: ";
            WriteCharRow(*(log.stream), parm.out);
            *(log.stream) << "\n-in:  ";
            WriteCharRow(*(log.stream), parm.in);
            *(log.stream) << "\n\n";
        }
    }

    void WriteIn(LOG log, In::IN in)
    {
        if (log.stream && log.stream->is_open())
        {
            *(log.stream) << "---- Исходные данные ------\n";
            *(log.stream) << "Всего символов : " << in.size << "\n";
            *(log.stream) << "Всего строк    : " << in.lines << "\n";
            *(log.stream) << "Пропущено      : " << in.ignor << "\n\n";
        }
    }

    void WriteError(LOG log, Error::ERROR error)
    {
        if (log.stream && log.stream->is_open())
        {
            *(log.stream) << "Ошибка " << error.id << ": " << error.message << ", ";
            *(log.stream) << "строка " << error.inext.line << ", ";
            *(log.stream) << "позиция " << error.inext.col << "\n";
        }
    }

    void Close(LOG& log)
    {
        if (log.stream)
        {
            if (log.stream->is_open())
            {
                log.stream->close();
            }
            delete log.stream;
            log.stream = nullptr;
        }
    }
}
