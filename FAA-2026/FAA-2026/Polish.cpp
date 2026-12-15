#include "Polish.h"

namespace Polish {

    int GetPriority(const LT::Entry& lex) {
        char c = lex.lexema[0];

        if (c == LEX_LEFTHESIS || c == LEX_LEFTBRACKET) {
            return 0;
        }

        if (c == LEX_CMP) {
            return 1;
        }

        if (c == LEX_PLUS || c == LEX_MINUS) {
            if (lex.op == '~') {
                return 4;
            }

            if (lex.op == '+' || lex.op == '-') {
                return 2;
            }

            if (lex.op == '*' || lex.op == '/' || lex.op == '%') {
                return 3;
            }
        }

        return -1;
    }

    bool IsUnaryMinus(char prev_lex) {
        switch (prev_lex) {
        case '\0':
        case LEX_ASSIGN:
        case LEX_LEFTHESIS:
        case LEX_LEFTBRACKET:
        case LEX_COMMA:
        case LEX_CMP:
        case LEX_PLUS:
        case LEX_MINUS:
        case LEX_THEN:
        case LEX_ELSE: {
            return true;
        }

        default: {
            return false;
        }
        }
    }

    bool IsStatementStart(const LT::LexTable& lextable, int pos) {
        int k = pos - 1;

        while (k >= 0 && lextable.table[k].lexema[0] == '#') {
            k--;
        }

        return k < 0 ||
            lextable.table[k].lexema[0] == LEX_SEMICOLON ||
            lextable.table[k].lexema[0] == LEX_COLON;
    }

    bool BuildBranch(int start_pos, char stop_lexema, LT::LexTable& lextable,
        IT::IdTable& idtable, std::vector<LT::Entry>& out, int& out_end_pos) {

        if (start_pos >= lextable.size) {
            return false;
        }

        char first = lextable.table[start_pos].lexema[0];

        switch (first) {
        case LEX_SET: {
            int p = start_pos;
            out.push_back(lextable.table[p++]); // 's'

            if (p >= lextable.size) {
                return false;
            }

            out.push_back(lextable.table[p++]); // 'i'

            if (p < lextable.size && lextable.table[p].lexema[0] == LEX_LEFTBRACKET) {
                out.push_back(lextable.table[p++]); // '['
                int idx_end = p;

                if (!BuildPolishNotation(p, LEX_RIGHTBRACKET, lextable, idtable, out, idx_end)) {
                    return false;
                }

                out.push_back(lextable.table[idx_end]); // ']'
                p = idx_end + 1;
            }

            if (p >= lextable.size || lextable.table[p].lexema[0] != LEX_ASSIGN) {
                return false;
            }

            out.push_back(lextable.table[p++]); // '='

            return BuildPolishNotation(p, stop_lexema, lextable, idtable, out, out_end_pos);
        }

        case LEX_PRINT:
        case LEX_RETURN: {
            out.push_back(lextable.table[start_pos]); // 'p' / 'r'

            return BuildPolishNotation(start_pos + 1, stop_lexema, lextable, idtable, out, out_end_pos);
        }

        case LEX_INPUT: {
            if (start_pos + 1 >= lextable.size) {
                return false;
            }

            out.push_back(lextable.table[start_pos]);     // 'q'
            out.push_back(lextable.table[start_pos + 1]); // 'i'
            out_end_pos = start_pos + 2;

            return true;
        }

        default: {
            return BuildPolishNotation(start_pos, stop_lexema, lextable, idtable, out, out_end_pos);
        }
        }
    }

    bool BuildPolishNotation(int start_pos, char stop_lexema, LT::LexTable& lextable, IT::IdTable& idtable,
        std::vector<LT::Entry>& out, int& out_end_pos) {

        std::stack<LT::Entry> st;
        std::stack<FuncCall> f_st;
        char prev_lex = '\0';
        int paren_depth = 0;
        int bracket_depth = 0;

        int pos = start_pos;

        while (pos < lextable.size) {
            LT::Entry lex_row = lextable.table[pos];
            char token = lex_row.lexema[0];

            if (paren_depth == 0 && bracket_depth == 0 && token == stop_lexema) {
                break;
            }

            if (stop_lexema == LEX_SEMICOLON && paren_depth == 0 && bracket_depth == 0 &&
                (token == LEX_COMMA || token == LEX_RIGHTTHESIS)) {
                break;
            }

            if (stop_lexema == LEX_RIGHTTHESIS && paren_depth == 0 && bracket_depth == 0 && token == LEX_COMMA) {
                break;
            }

            switch (token) {
            case LEX_IF: {
                int line = lex_row.sn;
                int cond_end = pos + 2;

                if (!BuildPolishNotation(pos + 2, LEX_RIGHTTHESIS, lextable, idtable, out, cond_end)) {
                    return false;
                }

                out.push_back(LT::Entry('?', line, LT_TI_NULLIDX, '?'));

                int then_start = cond_end + 2; // ')' и 'h'
                int else_pos = then_start;

                if (!BuildBranch(then_start, LEX_ELSE, lextable, idtable, out, else_pos)) {
                    return false;
                }

                out.push_back(LT::Entry(':', line, LT_TI_NULLIDX, ':'));

                bool wrapped_in_parens = (!st.empty() && st.top().lexema[0] == LEX_LEFTHESIS);
                char branch_stop = wrapped_in_parens ? LEX_RIGHTTHESIS : stop_lexema;

                int else_start = else_pos + 1; // 'e'
                int else_end = else_start;

                if (!BuildBranch(else_start, branch_stop, lextable, idtable, out, else_end)) {
                    return false;
                }

                out.push_back(LT::Entry('!', line, LT_TI_NULLIDX, '!'));

                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().has_arg_tokens = true;
                }

                pos = else_end;
                prev_lex = LEX_ID;
                continue;
            }

            case LEX_ID: {
                IT::Entry id_row = IT::GetEntry(idtable, lex_row.idxTI);

                if (id_row.idtype == IT::F ||
                    (pos + 1 < lextable.size && lextable.table[pos + 1].lexema[0] == LEX_LEFTHESIS)) {
                    FuncCall call;
                    call.func_entry = lex_row;
                    f_st.push(call);
                }
                else {
                    out.push_back(lex_row);

                    if (!f_st.empty() && f_st.top().depth >= 1) {
                        f_st.top().has_arg_tokens = true;
                    }
                }

                break;
            }

            case LEX_LITERAL: {
                out.push_back(lex_row);

                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().has_arg_tokens = true;
                }

                break;
            }

            case LEX_LEFTHESIS: {
                paren_depth++;
                st.push(lex_row);

                if (!f_st.empty()) {
                    f_st.top().depth++;
                }

                break;
            }

            case LEX_RIGHTTHESIS: {
                paren_depth--;

                while (!st.empty() && st.top().lexema[0] != LEX_LEFTHESIS) {
                    out.push_back(st.top());
                    st.pop();
                }

                if (st.empty()) {
                    throw ERROR_THROW_IN(413, lex_row.sn, 0); // Ошибка 413: Ошибка построения ПОЛИЗ: нарушен баланс скобок или аргументов функции
                }

                st.pop();

                if (!f_st.empty()) {
                    f_st.top().depth--;

                    if (f_st.top().depth == 0) {
                        if (f_st.top().has_arg_tokens) {
                            f_st.top().arg_count++;
                        }

                        LT::Entry func_param('@', lex_row.sn, LT_TI_NULLIDX, (unsigned char)(f_st.top().arg_count));
                        out.push_back(func_param);
                        out.push_back(f_st.top().func_entry);
                        f_st.pop();
                    }

                    if (!f_st.empty() && f_st.top().depth >= 1) {
                        f_st.top().has_arg_tokens = true;
                    }
                }

                break;
            }
            case LEX_LEFTBRACKET: {
                bracket_depth++;
                st.push(lex_row);

                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().has_arg_tokens = true;
                }

                break;
            }

            case LEX_RIGHTBRACKET: {
                bracket_depth--;

                while (!st.empty() && st.top().lexema[0] != LEX_LEFTBRACKET) {
                    out.push_back(st.top());
                    st.pop();
                }

                if (st.empty()) {
                    throw ERROR_THROW_IN(413, lex_row.sn, 0); // Ошибка 413: Ошибка построения ПОЛИЗ: нарушен баланс скобок или аргументов функции
                }

                st.pop();

                LT::Entry arr_op(LEX_RIGHTBRACKET, lex_row.sn, LT_TI_NULLIDX, ']');
                out.push_back(arr_op);

                break;
            }

            case LEX_COMMA: {
                while (!st.empty() && st.top().lexema[0] != LEX_LEFTHESIS) {
                    out.push_back(st.top());
                    st.pop();
                }

                if (st.empty() || f_st.empty()) {
                    throw ERROR_THROW_IN(413, lex_row.sn, 0); // Ошибка 413: Ошибка построения ПОЛИЗ: нарушен баланс скобок или аргументов функции
                }

                if (f_st.top().depth == 1) {
                    if (f_st.top().has_arg_tokens) {
                        f_st.top().arg_count++;
                    }

                    f_st.top().has_arg_tokens = false;
                }

                break;
            }

            case LEX_PLUS:
            case LEX_MINUS:
            case LEX_CMP: {
                if (token == LEX_MINUS && IsUnaryMinus(prev_lex)) {
                    lex_row.op = '~';
                }

                while (!st.empty() &&
                    st.top().lexema[0] != LEX_LEFTHESIS &&
                    st.top().lexema[0] != LEX_LEFTBRACKET) {
                    int p_cur = GetPriority(lex_row);
                    int p_top = GetPriority(st.top());
                    bool should_pop = (lex_row.op == '~') ? (p_cur < p_top) : (p_cur <= p_top);

                    if (!should_pop) {
                        break;
                    }

                    out.push_back(st.top());
                    st.pop();
                }

                st.push(lex_row);

                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().has_arg_tokens = true;
                }

                break;
            }

            default: {
                break;
            }
            }

            prev_lex = token;
            pos++;
        }

        if (pos >= lextable.size || !f_st.empty()) {
            int err_line = (pos < lextable.size) ? lextable.table[pos].sn : lextable.table[start_pos].sn;
            throw ERROR_THROW_IN(413, err_line, 0); // Ошибка 413: Ошибка построения ПОЛИЗ: нарушен баланс скобок или аргументов функции
        }

        while (!st.empty()) {
            if (st.top().lexema[0] == LEX_LEFTHESIS || st.top().lexema[0] == LEX_LEFTBRACKET) {
                throw ERROR_THROW_IN(413, st.top().sn, 0); // Ошибка 413: Ошибка построения ПОЛИЗ: нарушен баланс скобок или аргументов функции
            }

            out.push_back(st.top());
            st.pop();
        }

        out_end_pos = pos;

        return true;
    }

    void ReplaceInTable(LT::LexTable& lextable, int start_pos, int end_pos, const std::vector<LT::Entry>& out) {
        int line_sn = lextable.table[end_pos].sn;
        int new_length = (int)out.size();

        for (int i = 0; i < new_length; i++) {
            lextable.table[start_pos + i] = out[i];
            lextable.table[start_pos + i].sn = line_sn;
        }

        lextable.table[start_pos + new_length] = lextable.table[end_pos];
        lextable.table[start_pos + new_length].sn = line_sn;

        for (int i = start_pos + new_length + 1; i <= end_pos; i++) {
            lextable.table[i].lexema[0] = '#';
            lextable.table[i].idxTI = LT_TI_NULLIDX;
            lextable.table[i].op = '\0';
            lextable.table[i].sn = line_sn;
        }
    }

    void ProcessAll(Lex::Lex& lex) {
        for (int i = 0; i < lex.lextable.size; i++) {
            char token = lex.lextable.table[i].lexema[0];
            int line = lex.lextable.table[i].sn;

            switch (token) {
            case LEX_ASSIGN:
            case LEX_PRINT:
            case LEX_RETURN: {
                std::vector<LT::Entry> out;
                int end_pos = i + 1;

                if (!BuildPolishNotation(i + 1, LEX_SEMICOLON, lex.lextable, lex.idtable, out, end_pos)) {
                    throw ERROR_THROW_IN(410, line, 0); // Ошибка 410: Ошибка построения ОПЗ: некорректное арифметическое или логическое выражение
                }

                ReplaceInTable(lex.lextable, i + 1, end_pos, out);
                i += (int)out.size();

                break;
            }

            case LEX_SET: {
                if (i + 2 < lex.lextable.size &&
                    lex.lextable.table[i + 1].lexema[0] == LEX_ID &&
                    lex.lextable.table[i + 2].lexema[0] == LEX_LEFTBRACKET) {
                    std::vector<LT::Entry> out;
                    int end_pos = i + 3;

                    if (!BuildPolishNotation(i + 3, LEX_RIGHTBRACKET, lex.lextable, lex.idtable, out, end_pos)) {
                        throw ERROR_THROW_IN(411, line, 0); // Ошибка 411: Ошибка построения ОПЗ: некорректное индексное выражение массива
                    }

                    ReplaceInTable(lex.lextable, i + 3, end_pos, out);
                    i += 2 + (int)out.size();
                }

                break;
            }

            case LEX_LOOP: {
                std::vector<LT::Entry> out;
                int end_pos = i + 1;

                if (!BuildPolishNotation(i + 1, LEX_COLON, lex.lextable, lex.idtable, out, end_pos)) {
                    throw ERROR_THROW_IN(412, line, 0); // Ошибка 412: Ошибка построения ОПЗ: некорректное условие в операторе if или loop
                }

                ReplaceInTable(lex.lextable, i + 1, end_pos, out);
                i += (int)out.size();

                break;
            }

            case LEX_IF: {
                if (IsStatementStart(lex.lextable, i)) {
                    int scan = i + 1;

                    while (scan < lex.lextable.size &&
                        lex.lextable.table[scan].lexema[0] != LEX_SEMICOLON &&
                        lex.lextable.table[scan].lexema[0] != LEX_COLON) {
                        scan++;
                    }

                    std::vector<LT::Entry> out;
                    int end_pos = i;

                    if (scan < lex.lextable.size && lex.lextable.table[scan].lexema[0] == LEX_SEMICOLON) {
                        if (!BuildPolishNotation(i, LEX_SEMICOLON, lex.lextable, lex.idtable, out, end_pos)) {
                            throw ERROR_THROW_IN(412, line, 0); // Ошибка 412: Ошибка построения ОПЗ: некорректное условие в операторе if или loop
                        }

                        ReplaceInTable(lex.lextable, i, end_pos, out);
                        i += (int)out.size() - 1;
                    }
                    else {
                        if (!BuildPolishNotation(i + 1, LEX_COLON, lex.lextable, lex.idtable, out, end_pos)) {
                            throw ERROR_THROW_IN(412, line, 0); // Ошибка 412: Ошибка построения ОПЗ: некорректное условие в операторе if или loop
                        }

                        ReplaceInTable(lex.lextable, i + 1, end_pos, out);
                        i += (int)out.size();
                    }
                }

                break;
            }

            case LEX_ID: {
                if (IsStatementStart(lex.lextable, i)) {
                    std::vector<LT::Entry> out;
                    int end_pos = i;

                    if (!BuildPolishNotation(i, LEX_SEMICOLON, lex.lextable, lex.idtable, out, end_pos)) {
                        throw ERROR_THROW_IN(410, line, 0); // Ошибка 410: Ошибка построения ПОЛИЗ: некорректное арифметическое или логическое выражение
                    }

                    ReplaceInTable(lex.lextable, i, end_pos, out);
                    i += (int)out.size() - 1;
                }

                break;
            }

            default: {
                break;
            }
            }
        }
    }

}
