#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>
#include "Bytecode.h"

namespace VM
{
    struct Options
    {
        std::istream* in = nullptr;          // поток ввода для OP_INPUT (nullptr - std::cin)
        std::ostream* out = nullptr;         // поток вывода для OP_PRINT (nullptr - std::cout)
        uint64_t max_instructions = 200000000ULL; // лимит инструкций (защита от бесконечного цикла, ошибка 414)
        uint32_t max_stack = 1u << 20;        // максимальная глубина стека вычислений (ошибка 404)
        uint32_t max_frames = 20000;          // максимальная глубина вложенных вызовов (ошибка 404)
        uint32_t max_heap_arrays = 1u << 20;   // максимальное число массивов в куче (ошибка 404)
    };


    Bytecode::Program Load(const std::vector<uint8_t>& image);
    Bytecode::Program LoadFromFile(const wchar_t* filename);

    void Run(const Bytecode::Program& prog, const Options& opt = Options());
    void RunFile(const wchar_t* filename, const Options& opt = Options());

    void Disassemble(const Bytecode::Program& prog, std::ostream& os);
}
