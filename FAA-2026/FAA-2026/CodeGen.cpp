#include "CodeGen.h"
#include <fstream>
#include <cstring>
#include <cwchar>

namespace CodeGen {

    void EmitByte(std::vector<uint8_t>& code, uint8_t b) {
        code.push_back(b);
    }

    void EmitOp(std::vector<uint8_t>& code, Bytecode::OpCode op) {
        code.push_back((uint8_t)(op));
    }

    void EmitU16(std::vector<uint8_t>& code, uint16_t v) {
        code.push_back((uint8_t)(v & 0xFF));
        code.push_back((uint8_t)((v >> 8) & 0xFF));
    }

    void EmitU32(std::vector<uint8_t>& code, uint32_t v) {
        for (int k = 0; k < 4; k++) {
            code.push_back((uint8_t)((v >> (8 * k)) & 0xFF));
        }
    }

    uint32_t EmitJumpPlaceholder(std::vector<uint8_t>& code, Bytecode::OpCode op) {
        EmitOp(code, op);

        uint32_t patch_pos = (uint32_t)(code.size());
        EmitU32(code, 0);

        return patch_pos;
    }

    void PatchJump(std::vector<uint8_t>& code, uint32_t patch_pos, uint32_t target) {
        for (int k = 0; k < 4; k++) {
            code[patch_pos + k] = (uint8_t)((target >> (8 * k)) & 0xFF);
        }
    }

    uint32_t Here(const GenContext& ctx) {
        return (uint32_t)(ctx.program.code.size());
    }

    bool IsBuiltin(const char* name, Bytecode::BuiltinId& out_id) {
        if (std::strcmp(name, "copy") == 0) {
            out_id = Bytecode::BuiltinId::COPY;
            return true;
        }

        if (std::strcmp(name, "to_int") == 0) {
            out_id = Bytecode::BuiltinId::TO_INT;
            return true;
        }

        if (std::strcmp(name, "to_str") == 0) {
            out_id = Bytecode::BuiltinId::TO_STR;
            return true;
        }

        if (std::strcmp(name, "pow") == 0) {
            out_id = Bytecode::BuiltinId::POW;
            return true;
        }

        return false;
    }

    void SkipFill(const GenContext& ctx, int& pos) {
        while (pos < ctx.lex->lextable.size && ctx.lex->lextable.table[pos].lexema[0] == '#') {
            pos++;
        }
    }

    int NextSignificant(const GenContext& ctx, int pos) {
        pos++;
        SkipFill(ctx, pos);

        return pos;
    }

    void Expect(GenContext& ctx, int& pos, char lex) {
        SkipFill(ctx, pos);

        if (pos >= ctx.lex->lextable.size || ctx.lex->lextable.table[pos].lexema[0] != lex) {
            int line = (pos < ctx.lex->lextable.size) ? ctx.lex->lextable.table[pos].sn : (ctx.lex->lextable.size ? ctx.lex->lextable.table[ctx.lex->lextable.size - 1].sn : 0);
            throw ERROR_THROW_IN(408, line, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
        }

        pos++;
    }

    uint16_t GetOrAllocSlot(GenContext& ctx, int it_idx, int line) {
        auto it = ctx.local_slots.find(it_idx);

        if (it != ctx.local_slots.end()) {
            return it->second;
        }

        if (ctx.current_slot_count == 0xFFFF) {
            throw ERROR_THROW_IN(408, line, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
        }

        uint16_t slot = ctx.current_slot_count++;
        ctx.local_slots[it_idx] = slot;

        return slot;
    }

    uint16_t AddConstant(GenContext& ctx, const Bytecode::Constant& c, int line) {
        if (ctx.program.constants.size() >= 0xFFFF) {
            throw ERROR_THROW_IN(408, line, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
        }

        ctx.program.constants.push_back(c);

        return (uint16_t)(ctx.program.constants.size() - 1);
    }

    uint16_t DefaultConst(GenContext& ctx, IT::IDDATATYPE type, int line) {
        int& cache = (type == IT::STR) ? ctx.default_str_const : ctx.default_int_const;

        if (cache < 0) {
            Bytecode::Constant c;
            c.type = (type == IT::STR) ? Bytecode::ConstType::STR : Bytecode::ConstType::INT;
            cache = AddConstant(ctx, c, line);
        }

        return (uint16_t)(cache);
    }

    void EmitPushDefault(GenContext& ctx, IT::IDDATATYPE type, int line) {
        EmitOp(ctx.program.code, Bytecode::OpCode::OP_PUSH_CONST);
        EmitU16(ctx.program.code, DefaultConst(ctx, type, line));
    }

    void BuildConstantAndFuncPools(GenContext& ctx) {
        for (int i = 0; i < ctx.lex->idtable.size; i++) {
            const IT::Entry& entry_it = ctx.lex->idtable.table[i];

            if (entry_it.idtype == IT::L) {
                Bytecode::Constant constant;

                if (entry_it.iddatatype == IT::INT) {
                    constant.type = Bytecode::ConstType::INT;
                    constant.int_val = entry_it.value.vint;
                }
                else {
                    constant.type = Bytecode::ConstType::STR;

                    size_t len = 0;

                    while (len < TI_STR_MAXSIZE - 1 && entry_it.value.vstr.str[len] != '\0') {
                        len++;
                    }

                    constant.str_val.assign(entry_it.value.vstr.str, len);
                }

                ctx.const_map[i] = AddConstant(ctx, constant, 0);
            }
            else if (entry_it.idtype == IT::F) {
                Bytecode::BuiltinId b_id;

                if (!IsBuiltin(entry_it.id, b_id)) {
                    ctx.func_map[i] = (uint16_t)(ctx.program.functions.size());
                    ctx.program.functions.push_back(Bytecode::FuncMeta());
                }
            }
        }
    }

    void EmitRpnUntil(GenContext& ctx, int& pos, char stop_lex1, char stop_lex2 = '\0', bool is_line_if = false) {
        struct InlineIfPatch {
            uint32_t jz_pos = 0;
            uint32_t jmp_pos = 0;
            bool has_colon = false;
        };

        std::stack<InlineIfPatch> inline_if_stack;
        std::vector<uint8_t>& code = ctx.program.code;

        while (pos < ctx.lex->lextable.size) {
            const LT::Entry& lex_row = ctx.lex->lextable.table[pos];
            char token = lex_row.lexema[0];

            if (token == '#') {
                pos++;
                continue;
            }

            if (inline_if_stack.empty() && (token == stop_lex1 || (stop_lex2 != '\0' && token == stop_lex2))) {
                break;
            }

            switch (token) {
            case LEX_LITERAL: {
                auto it = ctx.const_map.find(lex_row.idxTI);

                if (it == ctx.const_map.end()) {
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                EmitOp(code, Bytecode::OpCode::OP_PUSH_CONST);
                EmitU16(code, it->second);
                pos++;
                break;
            }

            case LEX_ID: {
                uint16_t slot = GetOrAllocSlot(ctx, lex_row.idxTI, lex_row.sn);

                EmitOp(code, Bytecode::OpCode::OP_LOAD_LOCAL);
                EmitU16(code, slot);
                pos++;
                break;
            }

            case LEX_RIGHTBRACKET: {
                EmitOp(code, Bytecode::OpCode::OP_LOAD_ARR);
                pos++;
                break;
            }

            case LEX_PLUS:
            case LEX_MINUS: {
                switch (lex_row.op) {
                case '+':
                    EmitOp(code, Bytecode::OpCode::OP_ADD);
                    break;
                case '-':
                    EmitOp(code, Bytecode::OpCode::OP_SUB);
                    break;
                case '*':
                    EmitOp(code, Bytecode::OpCode::OP_MUL);
                    break;
                case '/':
                    EmitOp(code, Bytecode::OpCode::OP_DIV);
                    break;
                case '%':
                    EmitOp(code, Bytecode::OpCode::OP_MOD);
                    break;
                case '~':
                    EmitOp(code, Bytecode::OpCode::OP_NEG);
                    break;
                default:
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                pos++;
                break;
            }

            case LEX_CMP: {
                switch (lex_row.op) {
                case '=':
                    EmitOp(code, Bytecode::OpCode::OP_EQ);
                    break;
                case '!':
                    EmitOp(code, Bytecode::OpCode::OP_NEQ);
                    break;
                case '<':
                    EmitOp(code, Bytecode::OpCode::OP_LT);
                    break;
                case '>':
                    EmitOp(code, Bytecode::OpCode::OP_GT);
                    break;
                default:
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                pos++;
                break;
            }

            case '@': {
                uint8_t arg_count = (uint8_t)(lex_row.op);
                int call_line = lex_row.sn;

                pos++;
                SkipFill(ctx, pos);

                if (pos >= ctx.lex->lextable.size || ctx.lex->lextable.table[pos].lexema[0] != LEX_ID) {
                    throw ERROR_THROW_IN(408, call_line, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                const LT::Entry& func_lex_row = ctx.lex->lextable.table[pos];
                const IT::Entry& func_it_row = ctx.lex->idtable.table[func_lex_row.idxTI];
                Bytecode::BuiltinId b_id;

                if (IsBuiltin(func_it_row.id, b_id)) {
                    EmitOp(code, Bytecode::OpCode::OP_CALL_BUILTIN);
                    EmitByte(code, (uint8_t)(b_id));
                    EmitByte(code, arg_count);
                }
                else {
                    auto it = ctx.func_map.find(func_lex_row.idxTI);

                    if (it == ctx.func_map.end()) {
                        throw ERROR_THROW_IN(408, call_line, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                    }

                    EmitOp(code, Bytecode::OpCode::OP_CALL);
                    EmitU16(code, it->second);
                    EmitByte(code, arg_count);
                }

                pos++;

                if (is_line_if && inline_if_stack.size() == 1) {
                    int next_lexema = NextSignificant(ctx, pos - 1);

                    if (next_lexema < ctx.lex->lextable.size && (ctx.lex->lextable.table[next_lexema].lexema[0] == ':' || ctx.lex->lextable.table[next_lexema].lexema[0] == '!')) {
                        EmitOp(code, Bytecode::OpCode::OP_POP);
                    }
                }

                break;
            }

            case '?': {
                InlineIfPatch p;
                p.jz_pos = EmitJumpPlaceholder(code, Bytecode::OpCode::OP_JZ);
                inline_if_stack.push(p);

                pos++;
                break;
            }

            case ':': {
                if (inline_if_stack.empty() || inline_if_stack.top().has_colon) {
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                InlineIfPatch& p = inline_if_stack.top();
                p.jmp_pos = EmitJumpPlaceholder(code, Bytecode::OpCode::OP_JMP);
                p.has_colon = true;
                PatchJump(code, p.jz_pos, Here(ctx));

                pos++;
                break;
            }

            case '!': {
                if (inline_if_stack.empty() || !inline_if_stack.top().has_colon) {
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                PatchJump(code, inline_if_stack.top().jmp_pos, Here(ctx));
                inline_if_stack.pop();

                pos++;
                break;
            }

            case LEX_SET: {
                int line = lex_row.sn;

                pos++;
                SkipFill(ctx, pos);

                int var_it_idx = ctx.lex->lextable.table[pos].idxTI;
                uint16_t slot = GetOrAllocSlot(ctx, var_it_idx, line);

                pos++;
                SkipFill(ctx, pos);

                if (pos < ctx.lex->lextable.size && ctx.lex->lextable.table[pos].lexema[0] == LEX_LEFTBRACKET) {
                    pos++;
                    EmitOp(code, Bytecode::OpCode::OP_LOAD_LOCAL);
                    EmitU16(code, slot);

                    EmitRpnUntil(ctx, pos, LEX_RIGHTBRACKET);
                    Expect(ctx, pos, LEX_RIGHTBRACKET);
                    Expect(ctx, pos, LEX_ASSIGN);

                    EmitRpnUntil(ctx, pos, ':', '!');
                    EmitOp(code, Bytecode::OpCode::OP_STORE_ARR);
                }
                else {
                    Expect(ctx, pos, LEX_ASSIGN);
                    EmitRpnUntil(ctx, pos, ':', '!');
                    EmitOp(code, Bytecode::OpCode::OP_STORE_LOCAL);
                    EmitU16(code, slot);
                }

                break;
            }

            case LEX_PRINT: {
                pos++;
                EmitRpnUntil(ctx, pos, ':', '!');
                EmitOp(code, Bytecode::OpCode::OP_PRINT);

                break;
            }

            case LEX_INPUT: {
                pos++;
                SkipFill(ctx, pos);

                uint16_t slot = GetOrAllocSlot(ctx, ctx.lex->lextable.table[pos].idxTI, lex_row.sn);
                EmitOp(code, Bytecode::OpCode::OP_INPUT);
                EmitU16(code, slot);

                pos++;
                break;
            }

            case LEX_RETURN: {
                pos++;
                EmitRpnUntil(ctx, pos, ':', '!');
                EmitOp(code, Bytecode::OpCode::OP_RET);

                break;
            }

            default: {
                pos++;
                break;
            }
            }
        }

        if (!inline_if_stack.empty()) {
            throw ERROR_THROW_IN(408, pos < ctx.lex->lextable.size ? ctx.lex->lextable.table[pos].sn : 0, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
        }
    }

    Bytecode::Program Generate(Lex::Lex& lex) {
        GenContext ctx;
        ctx.lex = &lex;
        BuildConstantAndFuncPools(ctx);

        std::vector<uint8_t>& code = ctx.program.code;
        int i = 0;

        while (i < lex.lextable.size) {
            const LT::Entry& lex_row = lex.lextable.table[i];
            char token = lex_row.lexema[0];

            if (token == '#') {
                i++;
                continue;
            }

            switch (token) {
            case LEX_FUN: {
                if (ctx.active_func_idx >= 0) {
                    throw ERROR_THROW_IN(409, lex_row.sn, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
                }

                int func_it_idx = lex.lextable.table[i + 2].idxTI;
                auto fun_map_it = ctx.func_map.find(func_it_idx);

                if (fun_map_it == ctx.func_map.end()) {
                    throw ERROR_THROW_IN(408, lex_row.sn, 0); // Ошибка 408: Ошибка генерации целевого кода: неподдерживаемая операция
                }

                uint16_t func_idx = fun_map_it->second;
                ctx.active_func_idx = func_idx;
                ctx.active_func_ret_type = lex.idtable.table[func_it_idx].iddatatype;
                ctx.local_slots.clear();
                ctx.current_slot_count = 0;
                ctx.program.functions[func_idx].entry_ip = Here(ctx);

                i += 4; // 'f', 't', 'i', '('
                uint16_t param_counter = 0;

                while (i < lex.lextable.size && lex.lextable.table[i].lexema[0] != LEX_RIGHTTHESIS) {
                    if (lex.lextable.table[i].lexema[0] == LEX_INT) {
                        i++; // 't'

                        if (lex.lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                            i += 2; // '[', ']'
                        }

                        GetOrAllocSlot(ctx, lex.lextable.table[i].idxTI, lex_row.sn);
                        param_counter++;
                        i++; // 'i'
                    }
                    else {
                        i++; // ','
                    }
                }

                ctx.program.functions[func_idx].param_count = param_counter;
                i += 2; // ')', ':'
                break;
            }

            case LEX_START: {
                if (ctx.active_func_idx >= 0) {
                    throw ERROR_THROW_IN(409, lex_row.sn, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
                }

                ctx.local_slots.clear();
                ctx.current_slot_count = 0;
                ctx.program.main_entry_ip = Here(ctx);

                i += 2; // 'a', ';'
                break;
            }

            case LEX_END: {
                if (!ctx.blocks.empty() || ctx.active_func_idx >= 0) {
                    throw ERROR_THROW_IN(409, lex_row.sn, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
                }

                ctx.program.main_local_count = ctx.current_slot_count;
                EmitOp(code, Bytecode::OpCode::OP_HALT);

                i += 2; // 'b', ';'
                break;
            }

            case LEX_SET: {
                int line = lex_row.sn;
                i++; // 's'

                if (lex.lextable.table[i].lexema[0] == LEX_INT) {
                    i++; // 't'

                    if (lex.lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                        int array_it_idx = lex.lextable.table[i + 3].idxTI;
                        const IT::Entry& array_entry = lex.idtable.table[array_it_idx];
                        uint16_t slot = GetOrAllocSlot(ctx, array_it_idx, line);
                        int array_size = (array_entry.iddatatype == IT::INT) ? array_entry.value.varr_int.size : array_entry.value.varr_str.size;

                        EmitOp(code, Bytecode::OpCode::OP_ALLOC_ARR);
                        EmitU16(code, slot);
                        EmitU16(code, (uint16_t)(array_size));
                        EmitByte(code, (uint8_t)(array_entry.iddatatype));

                        i += 5; // '[', 'l', ']', 'i', ';'
                    }
                    else if (lex.lextable.table[i + 1].lexema[0] == LEX_ASSIGN) {
                        int var_it_idx = lex.lextable.table[i].idxTI;
                        uint16_t slot = GetOrAllocSlot(ctx, var_it_idx, line);

                        i += 2; // 'i', '='
                        EmitRpnUntil(ctx, i, LEX_SEMICOLON);
                        EmitOp(code, Bytecode::OpCode::OP_STORE_LOCAL);
                        EmitU16(code, slot);
                        Expect(ctx, i, LEX_SEMICOLON);
                    }
                    else {
                        int var_it_idx = lex.lextable.table[i].idxTI;
                        uint16_t slot = GetOrAllocSlot(ctx, var_it_idx, line);

                        EmitPushDefault(ctx, lex.idtable.table[var_it_idx].iddatatype, line);
                        EmitOp(code, Bytecode::OpCode::OP_STORE_LOCAL);
                        EmitU16(code, slot);

                        i += 2; // 'i', ';'
                    }
                }
                else {
                    int var_it_idx = lex.lextable.table[i].idxTI;
                    uint16_t slot = GetOrAllocSlot(ctx, var_it_idx, line);

                    i++; // 'i'
                    SkipFill(ctx, i);

                    if (lex.lextable.table[i].lexema[0] == LEX_LEFTBRACKET) {
                        i++; // '['
                        EmitOp(code, Bytecode::OpCode::OP_LOAD_LOCAL);
                        EmitU16(code, slot);

                        EmitRpnUntil(ctx, i, LEX_RIGHTBRACKET);
                        Expect(ctx, i, LEX_RIGHTBRACKET);
                        Expect(ctx, i, LEX_ASSIGN);

                        EmitRpnUntil(ctx, i, LEX_SEMICOLON);
                        EmitOp(code, Bytecode::OpCode::OP_STORE_ARR);
                        Expect(ctx, i, LEX_SEMICOLON);
                    }
                    else {
                        Expect(ctx, i, LEX_ASSIGN);
                        EmitRpnUntil(ctx, i, LEX_SEMICOLON);
                        EmitOp(code, Bytecode::OpCode::OP_STORE_LOCAL);
                        EmitU16(code, slot);
                        Expect(ctx, i, LEX_SEMICOLON);
                    }
                }

                break;
            }

            case LEX_PRINT: {
                i++; // 'p'
                EmitRpnUntil(ctx, i, LEX_SEMICOLON);
                EmitOp(code, Bytecode::OpCode::OP_PRINT);
                Expect(ctx, i, LEX_SEMICOLON);

                break;
            }

            case LEX_INPUT: {
                i++; // 'q'
                SkipFill(ctx, i);

                uint16_t slot = GetOrAllocSlot(ctx, lex.lextable.table[i].idxTI, lex_row.sn);
                EmitOp(code, Bytecode::OpCode::OP_INPUT);
                EmitU16(code, slot);

                i++; // 'i'
                Expect(ctx, i, LEX_SEMICOLON);

                break;
            }

            case LEX_RETURN: {
                i++; // 'r'
                EmitRpnUntil(ctx, i, LEX_SEMICOLON);
                EmitOp(code, Bytecode::OpCode::OP_RET);
                Expect(ctx, i, LEX_SEMICOLON);

                break;
            }

            case LEX_LOOP: {
                BlockPatch bp;
                bp.type = BlockPatch::LOOP_BLOCK;
                bp.loop_start_ip = Here(ctx);

                i++; // 'w'
                EmitRpnUntil(ctx, i, LEX_COLON);
                bp.jz_patch_pos = EmitJumpPlaceholder(code, Bytecode::OpCode::OP_JZ);
                ctx.blocks.push(bp);
                Expect(ctx, i, LEX_COLON);

                break;
            }

            case LEX_IF: {
                BlockPatch bp;
                bp.type = BlockPatch::IF_BLOCK;

                i++; // 'u'
                EmitRpnUntil(ctx, i, LEX_COLON);
                bp.jz_patch_pos = EmitJumpPlaceholder(code, Bytecode::OpCode::OP_JZ);
                ctx.blocks.push(bp);
                Expect(ctx, i, LEX_COLON);

                break;
            }

            case LEX_ELSE: {
                if (ctx.blocks.empty() || ctx.blocks.top().type != BlockPatch::IF_BLOCK || ctx.blocks.top().has_else) {
                    throw ERROR_THROW_IN(409, lex_row.sn, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
                }

                BlockPatch& bp = ctx.blocks.top();
                bp.has_else = true;
                bp.jmp_patch_pos = EmitJumpPlaceholder(code, Bytecode::OpCode::OP_JMP);
                PatchJump(code, bp.jz_patch_pos, Here(ctx));

                i += 2; // 'e', ':'
                break;
            }

            case LEX_BLOCK_END: {
                if (!ctx.blocks.empty()) {
                    BlockPatch bp = ctx.blocks.top();
                    ctx.blocks.pop();

                    if (bp.type == BlockPatch::LOOP_BLOCK) {
                        EmitOp(code, Bytecode::OpCode::OP_JMP);
                        EmitU32(code, bp.loop_start_ip);
                        PatchJump(code, bp.jz_patch_pos, Here(ctx));
                    }
                    else if (bp.has_else) {
                        PatchJump(code, bp.jmp_patch_pos, Here(ctx));
                    }
                    else {
                        PatchJump(code, bp.jz_patch_pos, Here(ctx));
                    }
                }
                else if (ctx.active_func_idx >= 0) {
                    EmitPushDefault(ctx, ctx.active_func_ret_type, lex_row.sn);
                    EmitOp(code, Bytecode::OpCode::OP_RET);
                    ctx.program.functions[ctx.active_func_idx].local_count = ctx.current_slot_count;
                    ctx.active_func_idx = -1;
                }
                else {
                    throw ERROR_THROW_IN(409, lex_row.sn, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
                }

                i += 2; // 'n', ';'
                break;
            }

            default: {
                int start = i;
                int end = i;

                while (end < lex.lextable.size && lex.lextable.table[end].lexema[0] != LEX_SEMICOLON) {
                    end++;
                }

                int last = end - 1;

                while (last >= start && lex.lextable.table[last].lexema[0] == '#') {
                    last--;
                }

                bool is_inline_if = (last >= start && lex.lextable.table[last].lexema[0] == '!');
                EmitRpnUntil(ctx, i, LEX_SEMICOLON, '\0', is_inline_if);

                if (i > start && !is_inline_if) {
                    EmitOp(code, Bytecode::OpCode::OP_POP);
                }

                if (i < lex.lextable.size) {
                    i++; // ';'
                }

                break;
            }
            }
        }

        if (!ctx.blocks.empty() || ctx.active_func_idx >= 0) {
            throw ERROR_THROW_IN(409, lex.lextable.size ? lex.lextable.table[lex.lextable.size - 1].sn : 0, 0); // Ошибка 409: Ошибка генерации целевого кода: незакрытый блок ветвления или цикла
        }

        return ctx.program;
    }
    std::vector<uint8_t> Serialize(const Bytecode::Program& prog) {
        std::vector<uint8_t> out;

        for (int k = 0; k < 4; k++) {
            out.push_back((uint8_t)(Bytecode::COR[k]));
        }

        EmitU32(out, prog.main_entry_ip);
        EmitU16(out, prog.main_local_count);
        EmitU16(out, (uint16_t)(prog.constants.size()));

        for (const auto& c : prog.constants) {
            EmitByte(out, (uint8_t)(c.type));

            if (c.type == Bytecode::ConstType::INT) {
                EmitU32(out, (uint32_t)(c.int_val));
            }
            else {
                EmitU16(out, (uint16_t)(c.str_val.size()));

                for (char ch : c.str_val) {
                    out.push_back((uint8_t)(ch));
                }
            }
        }

        EmitU16(out, (uint16_t)(prog.functions.size()));

        for (const auto& f : prog.functions) {
            EmitU32(out, f.entry_ip);
            EmitU16(out, f.param_count);
            EmitU16(out, f.local_count);
        }

        EmitU32(out, (uint32_t)(prog.code.size()));
        out.insert(out.end(), prog.code.begin(), prog.code.end());

        return out;
    }

    void SaveToFile(const wchar_t* filename, const Bytecode::Program& prog) {
        std::vector<uint8_t> bytes = Serialize(prog);

#ifdef _MSC_VER
        std::ofstream out(filename, std::ios::binary);
#else
        std::string narrow;

        for (const wchar_t* p = filename; p && *p; ++p) {
            narrow.push_back((char)(*p));
        }

        std::ofstream out(narrow.c_str(), std::ios::binary);
#endif

        if (!out.is_open()) {
            throw ERROR_THROW(119); // Ошибка 119: Ошибка записи в выходной файл
        }

        out.write(reinterpret_cast<const char*>(bytes.data()), (std::streamsize)(bytes.size()));

        if (!out) {
            throw ERROR_THROW(119); // Ошибка 119: Ошибка записи в выходной файл
        }
    }

}
