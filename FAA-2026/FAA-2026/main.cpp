#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <exception>

#include "Error.h"
#include "Parm.h"
#include "Log.h"
#include "In.h"
#include "Out.h"
#include "LT.h"
#include "IT.h"
#include "Lexer.h"
#include "Mfst.h"
#include "Semantic.h"
#include "Polish.h"
#include "CodeGen.h"
#include "VM.h"

namespace
{
    std::vector<std::pair<int, std::string>> CollectLexLines(const LT::LexTable& lt)
    {
        std::vector<std::pair<int, std::string>> lines;
        for (int i = 0; i < lt.size; i++) {
            int sn = lt.table[i].sn;
            char ch = lt.table[i].lexema[0];
            if (lines.empty() || lines.back().first != sn) {
                lines.push_back({ sn, std::string(1, ch) });
            }
            else {
                lines.back().second.push_back(ch);
            }
        }
        return lines;
    }

    void PrintLtCompare(const std::vector<std::pair<int, std::string>>& before,
        const std::vector<std::pair<int, std::string>>& after)
    {
        std::cout << "\nТаблица лексем (до и после ПОЛИЗ):\n";
        std::cout << std::left
            << std::setw(8) << "Строка"
            << std::setw(36) << "До ПОЛИЗ"
            << "После ПОЛИЗ\n";

        size_t count = (before.size() > after.size()) ? before.size() : after.size();
        for (size_t i = 0; i < count; i++) {
            int sn = (i < before.size()) ? before[i].first : after[i].first;
            std::string s_before = (i < before.size()) ? before[i].second : "";
            std::string s_after = (i < after.size()) ? after[i].second : "";

            std::cout << std::left
                << std::setw(8) << sn
                << std::setw(36) << s_before
                << s_after << "\n";
        }
    }

    void PrintIdTable(const IT::IdTable& it)
    {
        std::cout << "\nТаблица идентификаторов:\n";
        std::cout << std::left
            << std::setw(6) << "№"
            << std::setw(18) << "Имя"
            << std::setw(10) << "Тип"
            << std::setw(12) << "Вид"
            << std::setw(8) << "Scope"
            << std::setw(8) << "Лекс."
            << "Значение\n";

        for (int i = 0; i < it.size; i++) {
            const IT::Entry& e = it.table[i];

            const char* dtype = "untype";
            if (e.iddatatype == IT::INT) dtype = e.is_array ? "int[]" : "int";
            else if (e.iddatatype == IT::STR) dtype = e.is_array ? "str[]" : "str";

            const char* idtype = "undef";
            switch (e.idtype) {
            case IT::V: idtype = "var";   break;
            case IT::F: idtype = "func";  break;
            case IT::P: idtype = "param"; break;
            case IT::L: idtype = "lit";   break;
            default:    break;
            }

            std::cout << std::left
                << std::setw(6) << i
                << std::setw(18) << e.id
                << std::setw(10) << dtype
                << std::setw(12) << idtype
                << std::setw(8) << e.scopeId
                << std::setw(8) << e.idxfirstLE;

            if (e.is_array) {
                int sz = (e.iddatatype == IT::INT) ? e.value.varr_int.size : e.value.varr_str.size;
                std::cout << "size=" << sz;
            }
            else if (e.idtype == IT::L || e.idtype == IT::V) {
                if (e.iddatatype == IT::INT) {
                    std::cout << e.value.vint;
                }
                else if (e.iddatatype == IT::STR) {
                    std::cout << "'" << e.value.vstr.str << "'";
                }
            }
            std::cout << "\n";
        }
    }
}

int wmain(int argc, wchar_t* argv[])
{
    setlocale(LC_ALL, "rus");

    Log::LOG log = Log::INITLOG;
    Out::OUT out = Out::INITOUT;
    In::IN in{};
    in.text = nullptr;

    Lex::Lex lex;
    lex.lextable = LT::Create(LT_MAXSIZE);
    lex.idtable = IT::Create(TI_MAXSIZE);

    try
    {
        Parm::PARM parm = Parm::getparm(argc, argv);
        log = Log::getlog(parm.log);
        out = Out::getout(parm.out);

        Log::WriteLog(log);
        Log::WriteParm(log, parm);

        in = In::getin(parm.in);
        Log::WriteIn(log, in);

        std::cout << "Трансляция FAA-2026:\n";

        Lex::Analyze(in, lex.lextable, lex.idtable);
        std::cout << "  1. Лексический анализ выполнен\n";

        GRB::Greibach grb = GRB::getGreibach();
        MFST::Mfst mfst(lex, grb, parm.show_mfst);

        if (mfst.start())
        {
            mfst.savededucation();
            if (parm.show_mfst) {
                std::cout << "\n--- Дерево разбора MFST: ---\n";
                mfst.printrules();
                std::cout << "\n";
            }
            std::cout << "  2. Синтаксический анализ выполнен\n";

            Semantic::Analyze(lex);
            std::cout << "  3. Семантический анализ выполнен\n";

            std::vector<std::pair<int, std::string>> lt_before;
            if (parm.show_lt) {
                lt_before = CollectLexLines(lex.lextable);
            }

            Polish::ProcessAll(lex);
            std::cout << "  4. Построение ПОЛИЗ выполнено\n";

            Log::WriteTables(log, lex.lextable);
            Log::WriteIdTable(log, lex.idtable);
            if (log.stream && log.stream->is_open()) {
                *log.stream << "--- Дерево разбора MFST ---\n";
                mfst.printrules(*log.stream);
                *log.stream << "\n";
            }

            Bytecode::Program prog = CodeGen::Generate(lex);
            std::wstring binPath = std::wstring(parm.out) + L".bin";
            CodeGen::SaveToFile(binPath.c_str(), prog);
            std::cout << "  5. Генерация байт-кода выполнена\n";

            Out::WriteDisasm(out, prog);

            if (parm.show_lt || parm.show_it || parm.show_dis) {
                std::cout << "\n--- Отладочные протоколы ---\n";
                if (parm.show_lt) {
                    PrintLtCompare(lt_before, CollectLexLines(lex.lextable));
                }
                if (parm.show_it) {
                    PrintIdTable(lex.idtable);
                }
                if (parm.show_dis) {
                    std::cout << "\n--- Дизассемблированный листинг байт-кода: ---\n\n";
                    VM::Disassemble(prog, std::cout);
                }
            }

            std::cout << "\n--- Выполнение программы ---\n\n";
            VM::RunFile(binPath.c_str());
            std::cout << "\n--- Выполнение завершено ---\n";
        }
        else
        {
            int errId = 200;
            int errLine = 1;
            if (mfst.diagnosis[0].lenta_position >= 0 && mfst.diagnosis[0].nrule >= 0) {
                errId = grb.getRule(mfst.diagnosis[0].nrule).iderror;
                short pos = mfst.diagnosis[0].lenta_position;
                if (pos < lex.lextable.size) {
                    errLine = lex.lextable.table[pos].sn;
                }
                else if (lex.lextable.size > 0) {
                    errLine = lex.lextable.table[lex.lextable.size - 1].sn;
                }
            }
            throw ERROR_THROW_IN(errId, errLine, 0);
        }

        LT::Delete(lex.lextable);
        IT::Delete(lex.idtable);
        delete[] in.text;
        in.text = nullptr;
        Log::Close(log);
        Out::Close(out);
    }
    catch (Error::ERROR e)
    {
        std::cout << "\nОшибка трансляции " << e.id << ": " << e.message << "\n";
        if (e.inext.line != -1)
        {
            std::cout << "  Строка: " << e.inext.line << ", позиция: " << e.inext.col << "\n";
        }

        Log::WriteError(log, e);
        Out::WriteError(out, e);

        LT::Delete(lex.lextable);
        IT::Delete(lex.idtable);
        delete[] in.text;
        in.text = nullptr;
        Log::Close(log);
        Out::Close(out);
    }
    catch (const std::exception& ex)
    {
        std::cout << "\nСистемное исключение: " << ex.what() << "\n";

        LT::Delete(lex.lextable);
        IT::Delete(lex.idtable);
        delete[] in.text;
        in.text = nullptr;
        Log::Close(log);
        Out::Close(out);
    }

    return 0;
}
