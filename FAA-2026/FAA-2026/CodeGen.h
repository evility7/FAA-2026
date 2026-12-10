#pragma once
#include <vector>
#include <map>
#include <stack>
#include <string>
#include "Bytecode.h"
#include "Lexer.h"
#include "Error.h"

namespace CodeGen
{
    struct BlockPatch {
        enum Type { IF_BLOCK, LOOP_BLOCK } type;
        uint32_t loop_start_ip = 0;
        uint32_t jz_patch_pos = 0;
        uint32_t jmp_patch_pos = 0;
        bool has_else = false;
    };

    struct GenContext {
        Lex::Lex* lex = nullptr;
        Bytecode::Program program;

        std::map<int, uint16_t> const_map;
        std::map<int, uint16_t> func_map;
        std::map<int, uint16_t> local_slots;
        uint16_t current_slot_count = 0;

        int active_func_idx = -1;
        IT::IDDATATYPE active_func_ret_type = IT::INT;
        std::stack<BlockPatch> blocks;

        int default_int_const = -1;
        int default_str_const = -1;
    };

    Bytecode::Program Generate(Lex::Lex& lex);

    std::vector<uint8_t> Serialize(const Bytecode::Program& prog);

    void SaveToFile(const wchar_t* filename, const Bytecode::Program& prog);
}
