#pragma once

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

#include "Bytecode.h"

namespace VM {

    struct Options {
        std::istream* in = nullptr;               // поток ввода для OP_INPUT (nullptr - std::cin)
        std::ostream* out = nullptr;              // поток вывода для OP_PRINT (nullptr - std::cout)
        uint64_t max_instructions = 200000000ULL; // лимит инструкций
        uint32_t max_stack = 1u << 20;            // максимальная глубина стека вычислений
        uint32_t max_frames = 20000;              // максимальная глубина вложенных вызовов
        uint32_t max_heap_arrays = 1u << 20;      // максимальное число массивов в куче
    };

    struct Value {
        enum Type : uint8_t {
            NONE,
            INT,
            STR,
            ARR
        };

        Type type = NONE;
        int32_t num = 0;
        std::shared_ptr<const std::string> str;
    };

    struct Array {
        Bytecode::ConstType elem_type = Bytecode::ConstType::INT;
        std::vector<Value> data;
    };

    struct Frame {
        std::vector<Value> locals;
        uint32_t ret_ip = 0;
        size_t stack_base = 0;
    };

    struct ReaderState {
        const std::vector<uint8_t>& data;
        size_t pos = 0;
    };

    struct MachineState {
        const Bytecode::Program& prog;
        Options opt;
        std::istream* in = nullptr;
        std::ostream* out = nullptr;
        std::vector<Value> consts;
        std::vector<Value> stack;
        std::vector<Frame> frames;
        std::vector<Array> heap;
        uint32_t ip = 0;
    };

    struct OpInfo {
        const char* name;
        int format;
    };

    Bytecode::Program Load(const std::vector<uint8_t>& image);
    Bytecode::Program LoadFromFile(const wchar_t* filename);

    void Run(const Bytecode::Program& prog, const Options& opt = Options());
    void RunFile(const wchar_t* filename, const Options& opt = Options());

    void Disassemble(const Bytecode::Program& prog, std::ostream& os);

}
