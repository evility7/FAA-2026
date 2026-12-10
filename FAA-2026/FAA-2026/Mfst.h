#pragma once
#include <iostream>
#include <iomanip>
#include <stack>
#include <string>
#include <cstdio>
#include "GRB.h"
#include "Lexer.h"
#include "Error.h"

#define MFST_DIAGN_MAXSIZE (2*ERROR_MAXSIZE_MESSAGE)
#define MFST_DIAGN_NUMBER 3

extern int FST_TRACE_n;
extern char rbuf[205], sbuf[1024], lbuf[1024];

#define MFST_TRACE_START if (trace_on) { std::cout << std::setw(4) << std::left << "Шаг" << ": " \
    << std::setw(20) << std::left << "Правило" \
    << std::setw(30) << std::left << "Входная лента" \
    << std::setw(20) << std::left << "Стек" << std::endl; }

#define MFST_TRACE1  if (trace_on) { std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " \
                     << std::setw(20) << std::left << rule.getCRule(rbuf, nrulechain) \
                     << std::setw(30) << std::left << getCLenta(lbuf, lenta_position) \
                     << std::setw(20) << std::left << getCSt(sbuf) \
                     << std::endl; }
#define MFST_TRACE2  if (trace_on) { std::cout << std::setw(4) << std::left << FST_TRACE_n << ": " \
                     << std::setw(20) << std::left << " " \
                     << std::setw(30) << std::left << getCLenta(lbuf, lenta_position) \
                     << std::setw(20) << std::left << getCSt(sbuf) \
                     << std::endl; }
#define MFST_TRACE3  if (trace_on) { std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " \
                     << std::setw(20) << std::left << " " \
                     << std::setw(30) << std::left << getCLenta(lbuf, lenta_position) \
                     << std::setw(20) << std::left << getCSt(sbuf) \
                     << std::endl; }
#define MFST_TRACE4(c) if (trace_on) { std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << std::setw(20) << std::left << c << std::endl; }
#define MFST_TRACE5(c) if (trace_on) { std::cout << std::setw(4) << std::left << FST_TRACE_n << ": " << std::setw(20) << std::left << c << std::endl; }
#define MFST_TRACE6(c,k) if (trace_on) { std::cout << std::setw(4) << std::left << FST_TRACE_n << ": " << std::setw(20) << std::left << c << k << std::endl; }
#define MFST_TRACE7  if (trace_on) { std::cout << std::setw(4) << std::left << state.lenta_position << ": " \
                     << std::setw(20) << std::left << rule.getCRule(rbuf, state.nrulechain) \
                     << std::endl; }

typedef std::stack<short> MFSTSTSTACK;

namespace MFST
{
    struct MfstState
    {
        short lenta_position;
        short nrule;
        short nrulechain;
        MFSTSTSTACK st;
        MfstState();
        MfstState(
            short pposition,
            MFSTSTSTACK pst,
            short pnrulechain
        );
        MfstState(
            short pposition,
            MFSTSTSTACK pst,
            short pnrule,
            short pnrulechain
        );
    };

    class MFSTSTATE : public std::stack<MfstState>
    {
    public:
        using std::stack<MfstState>::c;
    };

    struct Mfst
    {
        enum RC_STEP {                      // код возврата функции step
            NS_OK,                          // найдено правило и цепочка, цепочка записана в стек
            NS_NORULE,                      // не найдено правило грамматики (ошибка в исходном коде)
            NS_NORULECHAIN,                 // не найдена подходящая цепочка правила (ошибка в исходном коде)
            NS_ERROR,                       // неизвестный нетерминальный символ грамматики
            TS_OK,                          // тек. символ ленты == вершине стека, продвинулась лента, pop стека
            TS_NOK,                         // тек. символ ленты != вершине стека, восстановлено состояние
            LENTA_END,                      // текущая позиция ленты >= lenta_size
            SURPRISE                        // неожиданный код возврата (ошибка в step)
        };

        struct MfstDiagnosis
        {
            short lenta_position;
            RC_STEP rc_step;
            short nrule;
            short nrule_chain;
            MfstDiagnosis();
            MfstDiagnosis(
                short plenta_position,
                RC_STEP prc_step,
                short pnrule,
                short pnrule_chain
            );
        } diagnosis[MFST_DIAGN_NUMBER];

        GRBALPHABET* lenta;
        short lenta_position;
        short nrule;
        short nrulechain;
        short lenta_size;
        GRB::Greibach grebach;
        Lex::Lex lex;
        MFSTSTSTACK st;
        MFSTSTATE storestate;
        bool trace_on;

        Mfst();
        Mfst(
            Lex::Lex plex,
            GRB::Greibach pgrebach,
            bool ptrace_on = false
        );

        ~Mfst();

        char* getCSt(char* buf);
        char* getCLenta(char* buf, short pos, short n = 25);
        char* getDiagnosis(short n, char* buf);
        bool savestate();
        bool reststate();
        bool push_chain(
            GRB::Rule::Chain chain
        );
        RC_STEP step();
        bool start();
        bool savediagnosis(
            RC_STEP pprc_step
        );
        void printdiagnosis();
        void printrules();
        void printrules(std::ostream& out);

        struct Deducation
        {
            short size;
            short* nrules;
            short* nrulechains;
            Deducation() { size = 0; nrules = 0; nrulechains = 0; }
        } deducation;

        bool savededucation();
    };
};
