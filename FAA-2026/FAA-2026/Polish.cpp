#include "Polish.h"

namespace Polish
{
    int GetPriority(const LT::Entry& lex) {
        char c = lex.lexema[0];
        if (c == LEX_LEFTHESIS || c == LEX_LEFTBRACKET) return 0;
        if (c == LEX_CMP) return 1;
        if (c == LEX_PLUS || c == LEX_MINUS) {
            if (lex.op == '~') return 4;
            if (lex.op == '+' || lex.op == '-') return 2;
            if (lex.op == '*' || lex.op == '/' || lex.op == '%') return 3;
        }
        return -1;
    }

    bool IsUnaryMinus(char prevLex) {
        switch (prevLex) {
        case '\0':
        case LEX_ASSIGN:
        case LEX_LEFTHESIS:
        case LEX_LEFTBRACKET:
        case LEX_COMMA:
        case LEX_CMP:
        case LEX_PLUS:
        case LEX_MINUS:
        case LEX_THEN:
        case LEX_ELSE:
            return true;
        default:
            return false;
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
        if (start_pos >= lextable.size) return false;

        if (lextable.table[start_pos].lexema[0] == LEX_SET) {
            int p = start_pos;
            out.push_back(lextable.table[p++]); // 's'

            if (p >= lextable.size) return false;
            out.push_back(lextable.table[p++]); // 'i'

            if (p < lextable.size && lextable.table[p].lexema[0] == LEX_LEFTBRACKET) {
                out.push_back(lextable.table[p++]); // '['
                int idxEnd = p;
                if (!BuildPolishNotation(p, LEX_RIGHTBRACKET, lextable, idtable, out, idxEnd)) {
                    return false;
                }
                out.push_back(lextable.table[idxEnd]); // ']'
                p = idxEnd + 1;
            }

            if (p >= lextable.size || lextable.table[p].lexema[0] != LEX_ASSIGN) return false;
            out.push_back(lextable.table[p++]); // '='

            return BuildPolishNotation(p, stop_lexema, lextable, idtable, out, out_end_pos);
        }

        return BuildPolishNotation(start_pos, stop_lexema, lextable, idtable, out, out_end_pos);
    }

    bool BuildPolishNotation(int start_pos, char stop_lexema, LT::LexTable& lextable, IT::IdTable& idtable,
        std::vector<LT::Entry>& out, int& out_end_pos) {
        std::stack<LT::Entry> st;
        std::stack<FuncCall> f_st;
        char prevLex = '\0';
        int parenDepth = 0;
        int bracketDepth = 0;

        int pos = start_pos;
        while (pos < lextable.size) {
            LT::Entry lex_row = lextable.table[pos];
            char tok = lex_row.lexema[0];

            if (parenDepth == 0 && bracketDepth == 0 && tok == stop_lexema) {
                break;
            }

            if (stop_lexema == LEX_SEMICOLON && parenDepth == 0 && bracketDepth == 0 &&
                (tok == LEX_COMMA || tok == LEX_RIGHTTHESIS)) {
                break;
            }

            switch (tok) {
            case LEX_IF: {
                int line = lex_row.sn;
                int condEnd = pos + 2;
                if (!BuildPolishNotation(pos + 2, LEX_RIGHTTHESIS, lextable, idtable, out, condEnd)) {
                    return false;
                }
                out.push_back(LT::Entry('?', line, LT_TI_NULLIDX, '?'));

                int thenStart = condEnd + 2; // пропускаем ')' и 'h'
                int elsePos = thenStart;
                if (!BuildBranch(thenStart, LEX_ELSE, lextable, idtable, out, elsePos)) {
                    return false;
                }
                out.push_back(LT::Entry(':', line, LT_TI_NULLIDX, ':'));

                int elseStart = elsePos + 1; // пропускаем 'e'
                int elseEnd = elseStart;
                if (!BuildBranch(elseStart, stop_lexema, lextable, idtable, out, elseEnd)) {
                    return false;
                }
                out.push_back(LT::Entry('!', line, LT_TI_NULLIDX, '!'));

                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().hasArgTokens = true;
                }

                pos = elseEnd;
                prevLex = LEX_ID;
                continue;
            }

            case LEX_ID: {
                IT::Entry id_row = IT::GetEntry(idtable, lex_row.idxTI);
                if (id_row.idtype == IT::F ||
                    (pos + 1 < lextable.size && lextable.table[pos + 1].lexema[0] == LEX_LEFTHESIS)) {
                    FuncCall call;
                    call.funcEntry = lex_row;
                    f_st.push(call);
                }
                else {
                    out.push_back(lex_row);
                    if (!f_st.empty() && f_st.top().depth >= 1) {
                        f_st.top().hasArgTokens = true;
                    }
                }
                break;
            }

            case LEX_LITERAL:
                out.push_back(lex_row);
                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().hasArgTokens = true;
                }
                break;

            case LEX_LEFTHESIS:
                parenDepth++;
                st.push(lex_row);
                if (!f_st.empty()) f_st.top().depth++;
                break;

            case LEX_RIGHTTHESIS: {
                parenDepth--;
                while (!st.empty() && st.top().lexema[0] != LEX_LEFTHESIS) {
                    out.push_back(st.top());
                    st.pop();
                }
                if (st.empty()) return false;
                st.pop();

                if (!f_st.empty()) {
                    f_st.top().depth--;
                    if (f_st.top().depth == 0) {
                        if (f_st.top().hasArgTokens) {
                            f_st.top().argCount++;
                        }
                        LT::Entry funcParam('@', lex_row.sn, LT_TI_NULLIDX, static_cast<char>(f_st.top().argCount));
                        out.push_back(funcParam);
                        out.push_back(f_st.top().funcEntry);
                        f_st.pop();
                    }
                    if (!f_st.empty() && f_st.top().depth >= 1) {
                        f_st.top().hasArgTokens = true;
                    }
                }
                break;
            }

            case LEX_LEFTBRACKET:
                bracketDepth++;
                st.push(lex_row);
                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().hasArgTokens = true;
                }
                break;

            case LEX_RIGHTBRACKET: {
                bracketDepth--;
                while (!st.empty() && st.top().lexema[0] != LEX_LEFTBRACKET) {
                    out.push_back(st.top());
                    st.pop();
                }
                if (st.empty()) return false;
                st.pop();

                LT::Entry arrOp(LEX_RIGHTBRACKET, lex_row.sn, LT_TI_NULLIDX, ']');
                out.push_back(arrOp);
                break;
            }

            case LEX_COMMA:
                while (!st.empty() && st.top().lexema[0] != LEX_LEFTHESIS) {
                    out.push_back(st.top());
                    st.pop();
                }
                if (st.empty() || f_st.empty()) return false;

                if (f_st.top().depth == 1) {
                    if (f_st.top().hasArgTokens) {
                        f_st.top().argCount++;
                    }
                    f_st.top().hasArgTokens = false;
                }
                break;

            case LEX_PLUS:
            case LEX_MINUS:
            case LEX_CMP: {
                if (tok == LEX_MINUS && IsUnaryMinus(prevLex)) {
                    lex_row.op = '~';
                }

                while (!st.empty() &&
                    st.top().lexema[0] != LEX_LEFTHESIS &&
                    st.top().lexema[0] != LEX_LEFTBRACKET) {
                    int pCur = GetPriority(lex_row);
                    int pTop = GetPriority(st.top());
                    bool shouldPop = (lex_row.op == '~') ? (pCur < pTop) : (pCur <= pTop);
                    if (!shouldPop) break;

                    out.push_back(st.top());
                    st.pop();
                }

                st.push(lex_row);
                if (!f_st.empty() && f_st.top().depth >= 1) {
                    f_st.top().hasArgTokens = true;
                }
                break;
            }

            default:
                break;
            }

            prevLex = tok;
            pos++;
        }

        if (pos >= lextable.size || !f_st.empty()) return false;

        while (!st.empty()) {
            if (st.top().lexema[0] == LEX_LEFTHESIS || st.top().lexema[0] == LEX_LEFTBRACKET) {
                return false;
            }
            out.push_back(st.top());
            st.pop();
        }

        out_end_pos = pos;
        return true;
    }

    void ReplaceInTable(LT::LexTable& lextable, int start_pos, int end_pos, const std::vector<LT::Entry>& out) {
        int lineSn = lextable.table[end_pos].sn;
        int newLength = (int)out.size();
        for (int i = 0; i < newLength; i++) {
            lextable.table[start_pos + i] = out[i];
            lextable.table[start_pos + i].sn = lineSn;
        }

        lextable.table[start_pos + newLength] = lextable.table[end_pos];
        lextable.table[start_pos + newLength].sn = lineSn;

        for (int i = start_pos + newLength + 1; i <= end_pos; i++) {
            lextable.table[i].lexema[0] = '#';
            lextable.table[i].idxTI = LT_TI_NULLIDX;
            lextable.table[i].op = '\0';
            lextable.table[i].sn = lineSn;
        }
    }
    void ProcessAll(Lex::Lex& lex) {
        for (int i = 0; i < lex.lextable.size; i++) {
            char tok = lex.lextable.table[i].lexema[0];
            int line = lex.lextable.table[i].sn;
            switch (tok) {
            case LEX_ASSIGN:
            case LEX_PRINT:
            case LEX_RETURN: {
                std::vector<LT::Entry> out;
                int end_pos = i + 1;
                if (!BuildPolishNotation(i + 1, LEX_SEMICOLON, lex.lextable, lex.idtable, out, end_pos)) {
                    throw ERROR_THROW_IN(405, line, 0);
                }
                ReplaceInTable(lex.lextable, i + 1, end_pos, out);
                break;
            }
            case LEX_SET:
                if (i + 2 < lex.lextable.size &&
                    lex.lextable.table[i + 1].lexema[0] == LEX_ID &&
                    lex.lextable.table[i + 2].lexema[0] == LEX_LEFTBRACKET) {
                    std::vector<LT::Entry> out;
                    int end_pos = i + 3;
                    if (!BuildPolishNotation(i + 3, LEX_RIGHTBRACKET, lex.lextable, lex.idtable, out, end_pos)) {
                        throw ERROR_THROW_IN(405, line, 0);
                    }
                    ReplaceInTable(lex.lextable, i + 3, end_pos, out);
                }
                break;
            case LEX_LOOP:
            case LEX_IF:
                if (tok == LEX_LOOP || IsStatementStart(lex.lextable, i)) {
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
                            throw ERROR_THROW_IN(405, line, 0);
                        }
                        ReplaceInTable(lex.lextable, i, end_pos, out);
                    }
                    else {
                        if (!BuildPolishNotation(i + 1, LEX_COLON, lex.lextable, lex.idtable, out, end_pos)) {
                            throw ERROR_THROW_IN(405, line, 0);
                        }
                        ReplaceInTable(lex.lextable, i + 1, end_pos, out);
                    }
                }
                break;
            case LEX_ID:
                if (IsStatementStart(lex.lextable, i)) {
                    std::vector<LT::Entry> out;
                    int end_pos = i;
                    if (!BuildPolishNotation(i, LEX_SEMICOLON, lex.lextable, lex.idtable, out, end_pos)) {
                        throw ERROR_THROW_IN(405, line, 0);
                    }
                    ReplaceInTable(lex.lextable, i, end_pos, out);
                }
                break;
            default:
                break;
            }
        }
    }
}