#include <iostream>
#include <iomanip>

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

        Lex::Analyze(in, lex.lextable, lex.idtable);
        std::cout << "Лексический анализ успешно завершен!\n\n";

        GRB::Greibach grb = GRB::getGreibach();
        MFST::Mfst mfst(lex, grb);

        if (mfst.start())
        {
            mfst.savededucation();
            mfst.printrules();
            std::cout << "\nСинтаксический анализ успешно завершен!" << std::endl;

            Semantic::Analyze(lex);
            std::cout << "Семантический анализ успешно завершен!" << std::endl;

            Polish::ProcessAll(lex);
            std::cout << "Построение обратной польской записи успешно завершено!" << std::endl;

            Log::WriteTables(log, lex.lextable);
            Out::WriteInOut(out, lex.idtable);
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
        std::cout << "Ошибка " << e.id << ": " << e.message << std::endl;
        if (e.inext.line != -1)
        {
            std::cout << "Строка: " << e.inext.line << ", Позиция: " << e.inext.col << std::endl;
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

    return 0;
}
