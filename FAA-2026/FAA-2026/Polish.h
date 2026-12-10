#pragma once
#include <stack>
#include <vector>
#include "LT.h"
#include "IT.h"
#include "Lexer.h"
#include "Error.h"

namespace Polish
{
    struct FuncCall {
        LT::Entry func_entry;
        int depth = 0;
        int arg_count = 0;
        bool has_arg_tokens = false;
    };

    int GetPriority(const LT::Entry& lex);

    bool IsUnaryMinus(char prev_lex);

    bool BuildPolishNotation(
        int start_pos,
        char stop_lexema,
        LT::LexTable& lextable,
        IT::IdTable& idtable,
        std::vector<LT::Entry>& out,
        int& out_end_pos
    );

    void ProcessAll(Lex::Lex& lex);
}