#pragma once
#include <cstdint>
#include <vector>
#include <string>

namespace Bytecode
{
    constexpr char COR[4] = { 'F', 'A', 'A', 'b' };

    enum ConstType : uint8_t {
        INT = 1,
        STR = 2
    };

    struct Constant {
        ConstType type = ConstType::INT;
        int32_t int_val = 0;
        std::string str_val;
    };

    struct FuncMeta {
        uint32_t entry_ip = 0;
        uint16_t param_count = 0;
        uint16_t local_count = 0;
    };

    enum BuiltinId : uint8_t {
        COPY = 0,
        TO_INT = 1,
        TO_STR = 2,
        POW = 3
    };

    enum OpCode : uint8_t {
        OP_HALT = 0x00,

        OP_PUSH_CONST = 0x01,
        OP_POP = 0x02,
        OP_DUP = 0x03,

        OP_LOAD_LOCAL = 0x10,
        OP_STORE_LOCAL = 0x11,

        OP_ALLOC_ARR = 0x12,
        OP_LOAD_ARR = 0x13,
        OP_STORE_ARR = 0x14,

        OP_ADD = 0x20,
        OP_SUB = 0x21,
        OP_MUL = 0x22,
        OP_DIV = 0x23,
        OP_MOD = 0x24,
        OP_NEG = 0x25,

        OP_EQ = 0x30,
        OP_NEQ = 0x31,
        OP_LT = 0x32,
        OP_GT = 0x33,

        OP_JMP = 0x40,
        OP_JZ = 0x41,

        OP_CALL = 0x50,
        OP_CALL_BUILTIN = 0x51,
        OP_RET = 0x52,

        OP_PRINT = 0x60,
        OP_INPUT = 0x61
    };

    struct Program {
        uint32_t main_entry_ip = 0;
        uint16_t main_local_count = 0;
        std::vector<Constant> constants;
        std::vector<FuncMeta> functions;
        std::vector<uint8_t> code;
    };
}
