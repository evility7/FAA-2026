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

            *(log.stream) << "---- Протокол ------ " << time_str << "-----\n";
        }
    }
    void WriteTables(LOG log, LT::LexTable& lextable)
    {
        if (!log.stream || !log.stream->is_open()) return;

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

    void WriteParm(LOG log, Parm::PARM parm)
    {
        if (log.stream && log.stream->is_open())
        {
            *(log.stream) << "---- Параметры ------\n";
            *(log.stream) << "-log: ";

            WriteCharRow(*(log.stream), parm.log);

            *(log.stream) << "\n";
            *(log.stream) << "-out: ";

            WriteCharRow(*(log.stream), parm.out);

            *(log.stream) << "\n";
            *(log.stream) << "-in:  ";

            WriteCharRow(*(log.stream), parm.in);

            *(log.stream) << "\n";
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
            *(log.stream) << "cтрока " << error.inext.line << ", ";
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