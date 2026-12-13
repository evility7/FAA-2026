#pragma once
#include "In.h"
#include "LT.h"
#include "IT.h"

namespace Lex
{
    struct Lex
    {
        LT::LexTable lextable;
        IT::IdTable idtable;
    };

    void SkipComment(const In::IN& in, int& i, int& line, int& col);

    int ProcessIdentifier(
        const char* token, 
        LT::LexTable& lextable, 
        IT::IdTable& idtable,
        IT::IDDATATYPE current_type, 
        IT::IDTYPE current_idtype,
        bool is_array, 
        int array_size, 
        bool is_declaration
    );

    int ProcessNumericLiteral(
        const char* token, 
        int line, int col,
        LT::LexTable& lextable, 
        IT::IdTable& idtable
    );

    void ProcessStringLiteral(
        In::IN& in, 
        int& i, 
        int current_line, 
        int& start_col,
        LT::LexTable& lextable, 
        IT::IdTable& idtable);

    LT::Entry AnalyzeToken(
        const char* token, 
        int current_line, 
        int current_col,
        LT::LexTable& lextable, 
        IT::IdTable& idtable, 
        IT::IDDATATYPE current_type,
        IT::IDTYPE current_idtype, 
        bool is_array, 
        int array_size, 
        bool is_declaration
    );

    void FlushTokenBuffer(
        char* token, 
        int& token_idx, 
        int current_line, 
        int current_col,
        LT::LexTable& lextable, 
        IT::IdTable& idtable, 
        IT::IDDATATYPE& current_type,
        bool& is_function,
        bool& is_parameters, 
        int& param_paren_depth, 
        bool& is_array,
        int& array_size, 
        bool& is_declaration, 
        IT::IDTYPE& current_idtype
    );

    void Analyze(In::IN& in, LT::LexTable& lextable, IT::IdTable& idtable);
}
