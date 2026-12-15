#include "Semantic.h"
#include <cstring>

namespace Semantic {

    void RegisterBuiltins(SemanticContext& ctx) {
        auto add_builtin = [&](const char* name, IT::IDDATATYPE ret_type, std::vector<IT::IDDATATYPE> params) {
            int idx = IT::IsId(ctx.lex->idtable, name, 0);

            if (idx == TI_NULLIDX) {
                IT::Entry entry;
                std::memset(&entry, 0, sizeof(entry));
                strncpy_s(entry.id, name, ID_MAXSIZE - 1);
                entry.iddatatype = ret_type;
                entry.idtype = IT::F;
                entry.scopeId = 0;
                entry.idxfirstLE = -1;

                IT::Add(ctx.lex->idtable, entry);
                idx = ctx.lex->idtable.size - 1;
            }
            else {
                ctx.lex->idtable.table[idx].iddatatype = ret_type;
                ctx.lex->idtable.table[idx].idtype = IT::F;
                ctx.lex->idtable.table[idx].scopeId = 0;
            }

            FuncSignature sig;
            sig.return_type = { ret_type, false };

            for (IT::IDDATATYPE p : params) {
                sig.param_types.push_back({ p, false });
            }

            ctx.signatures[idx] = sig;
            };

        add_builtin("copy", IT::STR, { IT::STR, IT::INT, IT::INT });
        add_builtin("to_int", IT::INT, { IT::STR });
        add_builtin("to_str", IT::STR, { IT::INT });
        add_builtin("pow", IT::INT, { IT::INT, IT::INT });
    }

    int DeclareIdentifier(
        SemanticContext& ctx,
        int lex_row_idx,
        int current_scope) {

        LT::Entry& entry_lex = ctx.lex->lextable.table[lex_row_idx];
        int target_idx = entry_lex.idxTI;
        IT::Entry& entry_it = ctx.lex->idtable.table[target_idx];

        if (std::strcmp(entry_it.id, "copy") == 0 ||
            std::strcmp(entry_it.id, "to_int") == 0 ||
            std::strcmp(entry_it.id, "to_str") == 0 ||
            std::strcmp(entry_it.id, "pow") == 0) {
            throw ERROR_THROW_IN(321, entry_lex.sn, 0); // Ошибка 321: Имя идентификатора конфликтует с именем встроенной библиотечной функции
        }

        int existing = IT::IsId(ctx.lex->idtable, entry_it.id, current_scope);

        if (existing != TI_NULLIDX && existing != target_idx && ctx.lex->idtable.table[existing].idtype != IT::UNDEF) {
            throw ERROR_THROW_IN(300, entry_lex.sn, 0); // Ошибка 300: Повторное объявление идентификатора в одной области видимости
        }

        entry_it.scopeId = current_scope;
        entry_it.idxfirstLE = lex_row_idx;

        return target_idx;
    }

    int ResolveVariableOrFunc(SemanticContext& ctx, int lex_row_idx) {
        LT::Entry& entry_lex = ctx.lex->lextable.table[lex_row_idx];
        const char* name = ctx.lex->idtable.table[entry_lex.idxTI].id;
        int found_idx = IT::FindInScopes(ctx.lex->idtable, name, ctx.scope_stack);

        if (found_idx == TI_NULLIDX || ctx.lex->idtable.table[found_idx].idtype == IT::UNDEF) {
            throw ERROR_THROW_IN(301, entry_lex.sn, 0); // Ошибка 301: Использование необъявленного идентификатора
        }

        entry_lex.idxTI = found_idx;

        return found_idx;
    }

    void CheckCondition(SemanticContext& ctx, int& pos, int line) {
        ExprType left = EvaluateExpression(ctx, pos);
        char cmp_op = ctx.lex->lextable.table[pos].op;
        pos++; // 'c'
        ExprType right = EvaluateExpression(ctx, pos);

        if (left != right) {
            throw ERROR_THROW_IN(305, line, 0); // Ошибка 305: Несовпадение типов операндов в условии
        }

        if (left.is_array) {
            throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
        }

        if (left.data_type == IT::STR && cmp_op != '=' && cmp_op != '!') {
            throw ERROR_THROW_IN(303, line, 0); // Ошибка 303: Недопустимая операция для строкового типа
        }
    }

    ExprType EvaluateFunctionCall(SemanticContext& ctx, int funcItIdx, int& pos, int line) {
        IT::Entry& entry_it = ctx.lex->idtable.table[funcItIdx];

        if (entry_it.idtype != IT::F) {
            throw ERROR_THROW_IN(306, line, 0); // Ошибка 306: Попытка вызвать переменную как функцию
        }

        pos++; // '('

        std::vector<ExprType> arg_types;

        if (ctx.lex->lextable.table[pos].lexema[0] != LEX_RIGHTTHESIS) {
            while (true) {
                arg_types.push_back(EvaluateExpression(ctx, pos));

                if (ctx.lex->lextable.table[pos].lexema[0] == LEX_COMMA) {
                    pos++;
                }
                else {
                    break;
                }
            }
        }

        pos++; // ')'

        const auto& sig = ctx.signatures.at(funcItIdx);

        if (arg_types.size() != sig.param_types.size()) {
            throw ERROR_THROW_IN(308, line, 0); // Ошибка 308: Неверное количество аргументов при вызове функции
        }

        for (size_t k = 0; k < arg_types.size(); k++) {
            if (arg_types[k] != sig.param_types[k]) {
                throw ERROR_THROW_IN(309, line, 0); // Ошибка 309: Несовпадение типов фактического и формального параметров функции
            }
        }

        return sig.return_type;
    }

    ExprType EvaluateArrayAccess(SemanticContext& ctx, int arrItIdx, int& pos, int line) {
        IT::Entry& entry_it = ctx.lex->idtable.table[arrItIdx];

        if (!entry_it.is_array) {
            throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
        }

        pos++; // '['

        if (ctx.lex->lextable.table[pos].lexema[0] == LEX_LITERAL &&
            ctx.lex->lextable.table[pos + 1].lexema[0] == LEX_RIGHTBRACKET) {
            int lit_idx = ctx.lex->lextable.table[pos].idxTI;

            if (ctx.lex->idtable.table[lit_idx].iddatatype == IT::INT) {
                int index_val = ctx.lex->idtable.table[lit_idx].value.vint;
                int max_arr = (entry_it.iddatatype == IT::INT) ? entry_it.value.varr_int.size : entry_it.value.varr_str.size;

                if (index_val < 0 || (max_arr > 0 && index_val >= max_arr)) {
                    throw ERROR_THROW_IN(315, line, 0); // Ошибка 315: Выход индекса массива за допустимые границы
                }
            }
        }

        if (ctx.lex->lextable.table[pos].lexema[0] == LEX_MINUS &&
            ctx.lex->lextable.table[pos + 1].lexema[0] == LEX_LITERAL &&
            ctx.lex->lextable.table[pos + 2].lexema[0] == LEX_RIGHTBRACKET) {
            int lit_idx = ctx.lex->lextable.table[pos + 1].idxTI;

            if (ctx.lex->idtable.table[lit_idx].iddatatype == IT::INT &&
                ctx.lex->idtable.table[lit_idx].value.vint > 0) {
                throw ERROR_THROW_IN(315, line, 0); // Ошибка 315: Выход индекса массива за допустимые границы
            }
        }

        ExprType idx_type = EvaluateExpression(ctx, pos);

        if (idx_type.data_type != IT::INT || idx_type.is_array) {
            throw ERROR_THROW_IN(314, line, 0); // Ошибка 314: Индекс массива должен иметь целочисленный тип int
        }

        pos++; // ']'

        return { entry_it.iddatatype, false };
    }

    ExprType EvaluateExpression(SemanticContext& ctx, int& pos) {
        ExprType left_type;
        int line = ctx.lex->lextable.table[pos].sn;
        char token = ctx.lex->lextable.table[pos].lexema[0];

        if (token == LEX_IF) {
            pos += 2; // 'u', '('
            CheckCondition(ctx, pos, line);
            pos += 2; // ')', 'h'
            ExprType then_type = EvaluateExpression(ctx, pos);
            pos++; // 'e'
            ExprType else_type = EvaluateExpression(ctx, pos);

            if (then_type != else_type) {
                throw ERROR_THROW_IN(304, line, 0); // Ошибка 304: Несовпадение типов операндов в выражении
            }

            left_type = then_type;
        }
        else if (token == LEX_MINUS) {
            pos++;
            ExprType op_type = EvaluateExpression(ctx, pos);

            if (op_type.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (op_type.data_type != IT::INT) {
                throw ERROR_THROW_IN(303, line, 0); // Ошибка 303: Недопустимая операция для строкового типа
            }

            return { IT::INT, false };
        }
        else if (token == LEX_LEFTHESIS) {
            pos++;
            left_type = EvaluateExpression(ctx, pos);
            pos++; // ')'
        }
        else if (token == LEX_LITERAL) {
            int itIdx = ctx.lex->lextable.table[pos].idxTI;
            left_type = { ctx.lex->idtable.table[itIdx].iddatatype, false };
            pos++;
        }
        else if (token == LEX_ID) {
            int found_idx = ResolveVariableOrFunc(ctx, pos);
            IT::Entry& entry_it = ctx.lex->idtable.table[found_idx];
            pos++;

            if (pos < ctx.lex->lextable.size && ctx.lex->lextable.table[pos].lexema[0] == LEX_LEFTHESIS) {
                left_type = EvaluateFunctionCall(ctx, found_idx, pos, line);
            }
            else if (pos < ctx.lex->lextable.size && ctx.lex->lextable.table[pos].lexema[0] == LEX_LEFTBRACKET) {
                left_type = EvaluateArrayAccess(ctx, found_idx, pos, line);
            }
            else {
                if (entry_it.idtype == IT::F) {
                    throw ERROR_THROW_IN(307, line, 0); // Ошибка 307: Использование имени функции без вызова (отсутствуют скобки)
                }

                left_type = { entry_it.iddatatype, entry_it.is_array };
            }
        }

        while (pos < ctx.lex->lextable.size) {
            char next_token = ctx.lex->lextable.table[pos].lexema[0];

            if (next_token != LEX_PLUS && next_token != LEX_MINUS) {
                break;
            }

            char op = ctx.lex->lextable.table[pos].op;
            int op_line = ctx.lex->lextable.table[pos].sn;
            pos++;

            if (left_type.is_array) {
                throw ERROR_THROW_IN(313, op_line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (left_type.data_type == IT::STR) {
                throw ERROR_THROW_IN(303, op_line, 0); // Ошибка 303: Недопустимая операция для строкового типа
            }

            if ((op == '/' || op == '%') && ctx.lex->lextable.table[pos].lexema[0] == LEX_LITERAL) {
                int lit_idx = ctx.lex->lextable.table[pos].idxTI;

                if (ctx.lex->idtable.table[lit_idx].iddatatype == IT::INT && ctx.lex->idtable.table[lit_idx].value.vint == 0) {
                    throw ERROR_THROW_IN((op == '/') ? 316 : 317, op_line, 0); // Ошибка 316: Недопустимая операция деления на 0 / Ошибка 317: Недопустимая операция остатка от деления на 0
                }
            }

            ExprType right_type = EvaluateExpression(ctx, pos);

            if (right_type.is_array) {
                throw ERROR_THROW_IN(313, op_line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (left_type != right_type) {
                throw ERROR_THROW_IN(304, op_line, 0); // Ошибка 304: Несовпадение типов операндов в выражении
            }
        }

        return left_type;
    }

    void HandleFunction(SemanticContext& ctx, int& i, int line) {
        int func_it_idx = DeclareIdentifier(ctx, i + 2, 0);
        IT::IDDATATYPE ret_base_type = ctx.lex->idtable.table[func_it_idx].iddatatype;
        i += 4; // 'f', 't', 'i', '('

        ctx.inside_function = true;
        ctx.current_func_return_type = { ret_base_type, false };
        ctx.current_func_has_return = false;
        ctx.current_func_line = line;
        int func_scope = IT::EnterScope(ctx.scope_stack, ctx.next_scope_id);

        FuncSignature sig;
        sig.return_type = ctx.current_func_return_type;

        while (ctx.lex->lextable.table[i].lexema[0] != LEX_RIGHTTHESIS) {
            if (ctx.lex->lextable.table[i].lexema[0] == LEX_INT) {
                i++; // 't'

                if (ctx.lex->lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                    i += 2; // '[', ']'
                }

                int param_it_idx = DeclareIdentifier(ctx, i, func_scope);
                const IT::Entry& param_entry_it = ctx.lex->idtable.table[param_it_idx];
                sig.param_types.push_back({ param_entry_it.iddatatype, param_entry_it.is_array });
                i++; // 'i'
            }
            else {
                i++; // ','
            }
        }

        if (sig.param_types.size() > 255) {
            throw ERROR_THROW_IN(312, line, 0); // Ошибка 312: превышено максимальное число параметров (255)
        }

        ctx.signatures[func_it_idx] = sig;
        i += 2; // ')' ':'
    }

    void HandleSet(SemanticContext& ctx, int& i, int line) {
        i++; // 's'

        if (ctx.lex->lextable.table[i].lexema[0] == LEX_INT) {
            i++; // 't'

            if (ctx.lex->lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                DeclareIdentifier(ctx, i + 3, ctx.scope_stack.top());
                i += 5; // '[', 'l', ']', 'i', ';'
            }
            else if (ctx.lex->lextable.table[i + 1].lexema[0] == LEX_ASSIGN) {
                int var_it_idx = DeclareIdentifier(ctx, i, ctx.scope_stack.top());
                IT::IDDATATYPE var_type = ctx.lex->idtable.table[var_it_idx].iddatatype;

                i += 2; // 'i', '='
                ExprType expr_type = EvaluateExpression(ctx, i);

                if (expr_type.is_array) {
                    throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
                }

                if (var_type != expr_type.data_type) {
                    throw ERROR_THROW_IN(302, line, 0); // Ошибка 302: Несовпадение типов при присваивании
                }

                i++; // ';'
            }
            else {
                DeclareIdentifier(ctx, i, ctx.scope_stack.top());
                i += 2; // 'i', ';'
            }
        }
        else {
            int found_idx = ResolveVariableOrFunc(ctx, i);
            IT::Entry& entry_it = ctx.lex->idtable.table[found_idx];

            if (entry_it.idtype == IT::F) {
                throw ERROR_THROW_IN(307, line, 0); // Ошибка 307: Использование имени функции без вызова (отсутствуют скобки)
            }

            i++; // 'i'

            if (ctx.lex->lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                EvaluateArrayAccess(ctx, found_idx, i, line);
            }
            else if (entry_it.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            i++; // '='
            ExprType expr_type = EvaluateExpression(ctx, i);

            if (expr_type.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (entry_it.iddatatype != expr_type.data_type) {
                throw ERROR_THROW_IN(302, line, 0); // Ошибка 302: Несовпадение типов при присваивании
            }

            i++; // ';'
        }
    }

    void HandleConditionBlock(SemanticContext& ctx, int& i, int line) {
        i += 2; // 'w'/'u', '('
        CheckCondition(ctx, i, line);
        i += 2; // ')', ':'
        IT::EnterScope(ctx.scope_stack, ctx.next_scope_id);
    }

    void HandleInlineAction(SemanticContext& ctx, int& i, int line) {
        char act_tok = ctx.lex->lextable.table[i].lexema[0];

        if (act_tok == LEX_SET) {
            i++; // 's'
            int found_idx = ResolveVariableOrFunc(ctx, i);
            IT::Entry& entry_it = ctx.lex->idtable.table[found_idx];

            if (entry_it.idtype == IT::F) {
                throw ERROR_THROW_IN(307, line, 0); // Ошибка 307: Использование имени функции без вызова (отсутствуют скобки)
            }

            i++; // 'i'

            if (ctx.lex->lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                EvaluateArrayAccess(ctx, found_idx, i, line);
            }
            else if (entry_it.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            i++; // '='
            ExprType expr_type = EvaluateExpression(ctx, i);

            if (expr_type.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (entry_it.iddatatype != expr_type.data_type) {
                throw ERROR_THROW_IN(302, line, 0); // Ошибка 302: Несовпадение типов при присваивании
            }
        }
        else if (act_tok == LEX_PRINT) {
            i++; // 'p'
            ExprType expr_type = EvaluateExpression(ctx, i);

            if (expr_type.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (expr_type.data_type != IT::STR) {
                throw ERROR_THROW_IN(320, line, 0); // Ошибка 320: Оператор print применим только к выражениям типа str (для вывода числа используйте to_str())
            }
        }
        else if (act_tok == LEX_INPUT) {
            i++; // 'q'
            int found_idx = ResolveVariableOrFunc(ctx, i);
            IT::Entry& entry_it = ctx.lex->idtable.table[found_idx];

            if (entry_it.idtype == IT::F) {
                throw ERROR_THROW_IN(307, line, 0); // Ошибка 307: Использование имени функции без вызова (отсутствуют скобки)
            }

            if (entry_it.is_array) {
                throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
            }

            if (entry_it.iddatatype != IT::STR) {
                throw ERROR_THROW_IN(318, line, 0); // Ошибка 318: Оператор input применим только к переменным типа str
            }

            i++; // 'i'
        }
        else if (act_tok == LEX_RETURN) {
            if (!ctx.inside_function) {
                throw ERROR_THROW_IN(311, line, 0); // Ошибка 311: Использование оператора return вне функции
            }

            i++; // 'r'
            ExprType ret_expr_type = EvaluateExpression(ctx, i);

            if (ret_expr_type != ctx.current_func_return_type) {
                throw ERROR_THROW_IN(310, line, 0); // Ошибка 310: Несовпадение типа возвращаемого значения с типом функции
            }

            ctx.current_func_has_return = true;
        }
        else if (act_tok == LEX_ID) {
            EvaluateExpression(ctx, i);
        }
    }
    void HandleInlineIf(SemanticContext& ctx, int& i, int line) {
        i += 2; // 'u', '('
        CheckCondition(ctx, i, line);
        i += 2; // ')', 'h'
        HandleInlineAction(ctx, i, line);
        i++; // 'e'
        HandleInlineAction(ctx, i, line);
        i++; // ';'
    }

    void HandleInput(SemanticContext& ctx, int& i, int line) {
        i++; // 'q'
        int found_idx = ResolveVariableOrFunc(ctx, i);
        IT::Entry& entry_it = ctx.lex->idtable.table[found_idx];

        if (entry_it.idtype == IT::F) {
            throw ERROR_THROW_IN(307, line, 0); // Ошибка 307: Использование имени функции без вызова (отсутствуют скобки)
        }

        if (entry_it.is_array) {
            throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
        }

        if (entry_it.iddatatype != IT::STR) {
            throw ERROR_THROW_IN(318, line, 0); // Ошибка 318: Оператор input применим только к переменным типа str
        }

        i += 2; // 'i', ';'
    }

    void HandleReturn(SemanticContext& ctx, int& i, int line) {
        if (!ctx.inside_function) {
            throw ERROR_THROW_IN(311, line, 0); // Ошибка 311: Использование оператора return вне функции
        }

        i++; // 'r'
        ExprType ret_expr_type = EvaluateExpression(ctx, i);

        if (ret_expr_type != ctx.current_func_return_type) {
            throw ERROR_THROW_IN(310, line, 0); // Ошибка 310: Несовпадение типа возвращаемого значения с типом функции
        }

        ctx.current_func_has_return = true;
        i++; // ';'
    }

    void HandlePrint(SemanticContext& ctx, int& i, int line) {
        i++; // 'p'
        ExprType expr_type = EvaluateExpression(ctx, i);

        if (expr_type.is_array) {
            throw ERROR_THROW_IN(313, line, 0); // Ошибка 313: Некорректная операция с массивом
        }

        if (expr_type.data_type != IT::STR) {
            throw ERROR_THROW_IN(320, line, 0); // Ошибка 320: Оператор print применим только к выражениям типа str (для вывода числа используйте to_str())
        }

        i++; // ';'
    }

    void Analyze(Lex::Lex& lex) {
        SemanticContext ctx;
        ctx.lex = &lex;
        ctx.scope_stack.push(0);
        RegisterBuiltins(ctx);

        int i = 0;

        while (i < lex.lextable.size) {
            char token = lex.lextable.table[i].lexema[0];
            int line = lex.lextable.table[i].sn;

            switch (token) {
            case LEX_FUN: {
                HandleFunction(ctx, i, line);
                break;
            }

            case LEX_START: {
                ctx.inside_function = false;
                ctx.current_func_return_type = { IT::UNTYPE, false };
                IT::EnterScope(ctx.scope_stack, ctx.next_scope_id);
                i += 2;
                break;
            }

            case LEX_END: {
                IT::LeaveScope(ctx.scope_stack);
                i += 2;
                break;
            }

            case LEX_SET: {
                HandleSet(ctx, i, line);
                break;
            }

            case LEX_LOOP: {
                HandleConditionBlock(ctx, i, line);
                break;
            }

            case LEX_IF: {
                int scan = i + 2;
                int depth = 1;

                while (scan < lex.lextable.size && depth > 0) {
                    if (lex.lextable.table[scan].lexema[0] == LEX_LEFTHESIS) {
                        depth++;
                    }
                    else if (lex.lextable.table[scan].lexema[0] == LEX_RIGHTTHESIS) {
                        depth--;
                    }

                    scan++;
                }

                if (scan < lex.lextable.size && lex.lextable.table[scan].lexema[0] == LEX_THEN) {
                    HandleInlineIf(ctx, i, line);
                }
                else {
                    HandleConditionBlock(ctx, i, line);
                }

                break;
            }

            case LEX_ELSE: {
                IT::LeaveScope(ctx.scope_stack);
                IT::EnterScope(ctx.scope_stack, ctx.next_scope_id);
                i += 2;
                break;
            }

            case LEX_BLOCK_END: {
                IT::LeaveScope(ctx.scope_stack);

                if (ctx.scope_stack.size() == 1 && ctx.inside_function) {
                    if (!ctx.current_func_has_return) {
                        throw ERROR_THROW_IN(319, ctx.current_func_line, 0); // Ошибка 319: В функции отсутствует обязательный оператор return
                    }

                    ctx.inside_function = false;
                    ctx.current_func_return_type = { IT::UNTYPE, false };
                }

                i += 2;
                break;
            }

            case LEX_PRINT: {
                HandlePrint(ctx, i, line);
                break;
            }

            case LEX_INPUT: {
                HandleInput(ctx, i, line);
                break;
            }

            case LEX_RETURN: {
                HandleReturn(ctx, i, line);
                break;
            }

            case LEX_ID: {
                EvaluateExpression(ctx, i);
                i++;
                break;
            }

            default: {
                i++;
                break;
            }
            }
        }
    }

}
