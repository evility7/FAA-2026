#include "VM.h"
#include "Error.h"

#include <climits>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace VM {

    using Bytecode::OpCode;

    Value MakeInt(int32_t v) {
        Value r;
        r.type = Value::INT;
        r.num = v;

        return r;
    }

    Value MakeStr(const std::string& s) {
        Value r;
        r.type = Value::STR;
        r.str = std::make_shared<const std::string>(s);

        return r;
    }

    Value MakeArr(int32_t id) {
        Value r;
        r.type = Value::ARR;
        r.num = id;

        return r;
    }

    void NeedBytes(const ReaderState& r, size_t n) {
        if (r.data.size() - r.pos < n) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }
    }

    uint8_t ReadU8(ReaderState& r) {
        NeedBytes(r, 1);

        return r.data[r.pos++];
    }

    uint16_t ReadU16(ReaderState& r) {
        NeedBytes(r, 2);
        uint16_t v = (uint16_t)(r.data[r.pos] | (r.data[r.pos + 1] << 8));
        r.pos += 2;

        return v;
    }

    uint32_t ReadU32(ReaderState& r) {
        NeedBytes(r, 4);
        uint32_t v = (uint32_t)(r.data[r.pos]) |
            ((uint32_t)(r.data[r.pos + 1]) << 8) |
            ((uint32_t)(r.data[r.pos + 2]) << 16) |
            ((uint32_t)(r.data[r.pos + 3]) << 24);
        r.pos += 4;

        return v;
    }

    std::string ReadBytes(ReaderState& r, size_t n) {
        NeedBytes(r, n);
        std::string s(reinterpret_cast<const char*>(&r.data[r.pos]), n);
        r.pos += n;

        return s;
    }

    uint16_t FetchU16(MachineState& m) {
        if (m.prog.code.size() - m.ip < 2) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        uint16_t v = (uint16_t)(m.prog.code[m.ip] | (m.prog.code[m.ip + 1] << 8));
        m.ip += 2;

        return v;
    }

    uint32_t FetchU32(MachineState& m) {
        if (m.prog.code.size() - m.ip < 4) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        uint32_t v = (uint32_t)(m.prog.code[m.ip]) |
            ((uint32_t)(m.prog.code[m.ip + 1]) << 8) |
            ((uint32_t)(m.prog.code[m.ip + 2]) << 16) |
            ((uint32_t)(m.prog.code[m.ip + 3]) << 24);
        m.ip += 4;

        return v;
    }

    uint8_t FetchU8(MachineState& m) {
        if (m.ip >= m.prog.code.size()) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        return m.prog.code[m.ip++];
    }

    void Push(MachineState& m, const Value& v) {
        if (m.stack.size() >= m.opt.max_stack) {
            throw ERROR_THROW(404); // Ошибка 404: Переполнение стека вычислений или вызовов
        }

        m.stack.push_back(v);
    }

    Value Pop(MachineState& m) {
        if (m.stack.size() <= m.frames.back().stack_base) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        Value v = m.stack.back();
        m.stack.pop_back();

        return v;
    }

    const Value& Top(const MachineState& m) {
        if (m.stack.size() <= m.frames.back().stack_base) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        return m.stack.back();
    }

    int32_t PopInt(MachineState& m) {
        Value v = Pop(m);

        if (v.type != Value::INT) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        return v.num;
    }

    std::shared_ptr<const std::string> PopStr(MachineState& m) {
        Value v = Pop(m);

        if (v.type != Value::STR) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        return v.str;
    }

    Array& PopArray(MachineState& m) {
        Value v = Pop(m);

        if (v.type != Value::ARR || v.num < 0 || (size_t)(v.num) >= m.heap.size()) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        return m.heap[v.num];
    }

    Value& Local(MachineState& m, uint16_t slot) {
        Frame& f = m.frames.back();

        if (slot >= f.locals.size()) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        return f.locals[slot];
    }

    int32_t Arithmetic(OpCode op, int32_t a, int32_t b) {
        long long r = 0;

        switch (op) {
        case OpCode::OP_ADD: {
            r = (long long)(a)+b;
            break;
        }

        case OpCode::OP_SUB: {
            r = (long long)(a)-b;
            break;
        }

        case OpCode::OP_MUL: {
            r = (long long)(a)*b;
            break;
        }

        case OpCode::OP_DIV: {
            if (b == 0) {
                throw ERROR_THROW(401); // Ошибка 401: Деление на ноль
            }

            r = (long long)(a) / b;
            break;
        }

        case OpCode::OP_MOD: {
            if (b == 0) {
                throw ERROR_THROW(401); // Ошибка 401: Деление на ноль
            }

            r = (b == -1) ? 0 : (long long)(a) % b;
            break;
        }

        default: {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }
        }

        if (r > INT_MAX || r < INT_MIN) {
            throw ERROR_THROW(402); // Ошибка 402: Переполнение при вычислении выражения
        }

        return (int32_t)(r);
    }

    bool Compare(OpCode op, const Value& a, const Value& b) {
        if (a.type != b.type) {
            throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
        }

        if (a.type == Value::INT) {
            switch (op) {
            case OpCode::OP_EQ: {
                return a.num == b.num;
            }

            case OpCode::OP_NEQ: {
                return a.num != b.num;
            }

            case OpCode::OP_LT: {
                return a.num < b.num;
            }

            default: {
                return a.num > b.num;
            }
            }
        }

        if (a.type == Value::STR) {
            if (op == OpCode::OP_EQ) {
                return *a.str == *b.str;
            }

            if (op == OpCode::OP_NEQ) {
                return *a.str != *b.str;
            }
        }

        throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
    }

    bool PowChecked(int32_t base, int32_t exp, int32_t& result) {
        long long acc = 1, b = base;
        int32_t e = exp;

        while (e > 0) {
            if (e & 1) {
                acc *= b;

                if (acc > INT_MAX || acc < INT_MIN) {
                    return false;
                }
            }

            e >>= 1;

            if (e > 0) {
                b *= b;

                if (b > INT_MAX || b < INT_MIN) {
                    return false;
                }
            }
        }

        result = (int32_t)(acc);

        return true;
    }

    void CallBuiltin(MachineState& m, uint8_t id, uint8_t argc) {
        switch ((Bytecode::BuiltinId)(id)) {
        case Bytecode::BuiltinId::COPY: {
            if (argc != 3) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            int32_t end_idx = PopInt(m);
            int32_t start_idx = PopInt(m);
            auto s = PopStr(m);
            int32_t len = (int32_t)(s->size());

            if (start_idx < 0 || end_idx >= len || start_idx > end_idx) {
                throw ERROR_THROW(407); // Ошибка 407: Недопустимое значение аргумента стандартной функции
            }

            Push(m, MakeStr(s->substr((size_t)(start_idx), (size_t)(end_idx - start_idx + 1))));
            break;
        }

        case Bytecode::BuiltinId::TO_INT: {
            if (argc != 1) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            auto s = PopStr(m);
            size_t k = 0;
            bool neg = false;

            if (k < s->size() && (*s)[k] == '-') {
                neg = true;
                k++;
            }

            if (k >= s->size()) {
                throw ERROR_THROW(407); // Ошибка 407: Недопустимое значение аргумента стандартной функции
            }

            long long v = 0;

            for (; k < s->size(); k++) {
                char c = (*s)[k];

                if (c < '0' || c > '9') {
                    throw ERROR_THROW(407); // Ошибка 407: Недопустимое значение аргумента стандартной функции
                }

                v = v * 10 + (c - '0');

                if (v > 2147483648LL) {
                    throw ERROR_THROW(402); // Ошибка 402: Переполнение при вычислении выражения
                }
            }

            if (neg) {
                v = -v;
            }

            if (v > INT_MAX || v < INT_MIN) {
                throw ERROR_THROW(402); // Ошибка 402: Переполнение при вычислении выражения
            }

            Push(m, MakeInt((int32_t)(v)));
            break;
        }

        case Bytecode::BuiltinId::TO_STR: {
            if (argc != 1) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            int32_t n = PopInt(m);
            Push(m, MakeStr(std::to_string(n)));
            break;
        }

        case Bytecode::BuiltinId::POW: {
            if (argc != 2) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            int32_t e = PopInt(m);
            int32_t b = PopInt(m);

            if (e < 0) {
                throw ERROR_THROW(407); // Ошибка 407: Недопустимое значение аргумента стандартной функции
            }

            int32_t r = 0;

            if (!PowChecked(b, e, r)) {
                throw ERROR_THROW(402); // Ошибка 402: Переполнение при вычислении выражения
            }

            Push(m, MakeInt(r));
            break;
        }

        default: {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }
        }
    }
    void ExecuteMachine(MachineState& m) {
        const std::vector<uint8_t>& code = m.prog.code;

        Frame main;
        main.locals.assign(m.prog.main_local_count, Value());
        m.frames.push_back(main);
        m.ip = m.prog.main_entry_ip;

        uint64_t executed = 0;

        while (true) {
            if (++executed > m.opt.max_instructions) {
                throw ERROR_THROW(414); // Ошибка 414: Ошибка выполнения: превышен лимит инструкций (возможен бесконечный цикл)
            }

            if (m.ip >= code.size()) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            OpCode op = (OpCode)(code[m.ip++]);

            switch (op) {
            case OpCode::OP_HALT: {
                m.out->flush();
                return;
            }

            case OpCode::OP_PUSH_CONST: {
                uint16_t idx = FetchU16(m);

                if (idx >= m.consts.size()) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                Push(m, m.consts[idx]);
                break;
            }

            case OpCode::OP_POP: {
                Pop(m);
                break;
            }

            case OpCode::OP_DUP: {
                Value v = Top(m);
                Push(m, v);
                break;
            }

            case OpCode::OP_LOAD_LOCAL: {
                uint16_t slot = FetchU16(m);
                Push(m, Local(m, slot));
                break;
            }

            case OpCode::OP_STORE_LOCAL: {
                uint16_t slot = FetchU16(m);
                Value v = Pop(m);
                Local(m, slot) = v;
                break;
            }

            case OpCode::OP_ALLOC_ARR: {
                uint16_t slot = FetchU16(m);
                uint16_t size = FetchU16(m);
                uint8_t elem = FetchU8(m);

                if (elem != 1 && elem != 2) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                if (m.heap.size() >= m.opt.max_heap_arrays) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                Array a;
                a.elem_type = (Bytecode::ConstType)(elem);
                a.data.assign(size, elem == 1 ? MakeInt(0) : MakeStr(""));
                m.heap.push_back(a);

                Local(m, slot) = MakeArr((int32_t)(m.heap.size() - 1));
                break;
            }

            case OpCode::OP_LOAD_ARR: {
                int32_t idx = PopInt(m);
                Array& a = PopArray(m);

                if (idx < 0 || (size_t)(idx) >= a.data.size()) {
                    throw ERROR_THROW(403); // Ошибка 403: Выход индекса массива за допустимые границы
                }

                Push(m, a.data[idx]);
                break;
            }

            case OpCode::OP_STORE_ARR: {
                Value v = Pop(m);
                int32_t idx = PopInt(m);
                Array& a = PopArray(m);

                if (idx < 0 || (size_t)(idx) >= a.data.size()) {
                    throw ERROR_THROW(403); // Ошибка 403: Выход индекса массива за допустимые границы
                }

                Value::Type need = (a.elem_type == Bytecode::ConstType::INT) ? Value::INT : Value::STR;

                if (v.type != need) {
                    throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
                }

                a.data[idx] = v;
                break;
            }

            case OpCode::OP_ADD:
            case OpCode::OP_SUB:
            case OpCode::OP_MUL:
            case OpCode::OP_DIV:
            case OpCode::OP_MOD: {
                int32_t b = PopInt(m);
                int32_t a = PopInt(m);
                Push(m, MakeInt(Arithmetic(op, a, b)));
                break;
            }

            case OpCode::OP_NEG: {
                int32_t a = PopInt(m);

                if (a == INT_MIN) {
                    throw ERROR_THROW(402); // Ошибка 402: Переполнение при вычислении выражения
                }

                Push(m, MakeInt(-a));
                break;
            }

            case OpCode::OP_EQ:
            case OpCode::OP_NEQ:
            case OpCode::OP_LT:
            case OpCode::OP_GT: {
                Value b = Pop(m);
                Value a = Pop(m);
                Push(m, MakeInt(Compare(op, a, b) ? 1 : 0));
                break;
            }

            case OpCode::OP_JMP: {
                uint32_t target = FetchU32(m);

                if (target > code.size()) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                m.ip = target;
                break;
            }

            case OpCode::OP_JZ: {
                uint32_t target = FetchU32(m);
                int32_t cond = PopInt(m);

                if (cond == 0) {
                    if (target > code.size()) {
                        throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                    }

                    m.ip = target;
                }

                break;
            }

            case OpCode::OP_CALL: {
                uint16_t func_idx = FetchU16(m);
                uint8_t argc = FetchU8(m);

                if (func_idx >= m.prog.functions.size()) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                const Bytecode::FuncMeta& fm = m.prog.functions[func_idx];

                if (argc != fm.param_count || fm.entry_ip >= code.size()) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                if (m.frames.size() >= m.opt.max_frames) {
                    throw ERROR_THROW(404); // Ошибка 404: Переполнение стека вычислений или вызовов
                }

                if (m.stack.size() < argc) {
                    throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
                }

                Frame fr;
                fr.locals.assign(fm.local_count < argc ? argc : fm.local_count, Value());

                for (int k = argc - 1; k >= 0; k--) {
                    fr.locals[k] = Pop(m);
                }

                fr.ret_ip = m.ip;
                fr.stack_base = m.stack.size();
                m.frames.push_back(fr);
                m.ip = fm.entry_ip;
                break;
            }

            case OpCode::OP_CALL_BUILTIN: {
                uint8_t id = FetchU8(m);
                uint8_t argc = FetchU8(m);
                CallBuiltin(m, id, argc);
                break;
            }

            case OpCode::OP_RET: {
                if (m.frames.size() <= 1) {
                    throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
                }

                Value result = Pop(m);
                m.stack.resize(m.frames.back().stack_base);
                m.ip = m.frames.back().ret_ip;
                m.frames.pop_back();
                Push(m, result);
                break;
            }

            case OpCode::OP_PRINT: {
                Value v = Pop(m);

                if (v.type == Value::STR) {
                    *m.out << *v.str << '\n';
                }
                else if (v.type == Value::INT) {
                    *m.out << v.num << '\n';
                }
                else {
                    throw ERROR_THROW(405); // Ошибка 405: Некорректное состояние стека при вычислении выражения (VM)
                }

                if (!*m.out) {
                    throw ERROR_THROW(406); // Ошибка 406: Ошибка ввода-вывода во время выполнения
                }

                break;
            }

            case OpCode::OP_INPUT: {
                uint16_t slot = FetchU16(m);
                Value& dst = Local(m, slot);
                std::string line;

                if (!std::getline(*m.in, line)) {
                    if (!m.in->eof()) {
                        throw ERROR_THROW(406); // Ошибка 406: Ошибка ввода-вывода во время выполнения
                    }

                    line.clear();
                }

                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }

                dst = MakeStr(line);
                break;
            }

            default: {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }
            }
        }
    }
    Bytecode::Program Load(const std::vector<uint8_t>& image) {
        ReaderState r{ image, 0 };

        for (int k = 0; k < 4; k++) {
            if (ReadU8(r) != (uint8_t)(Bytecode::COR[k])) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }
        }

        Bytecode::Program p;
        p.main_entry_ip = ReadU32(r);
        p.main_local_count = ReadU16(r);
        uint16_t const_count = ReadU16(r);

        for (uint16_t k = 0; k < const_count; k++) {
            Bytecode::Constant c;
            uint8_t tag = ReadU8(r);

            if (tag == 1) {
                c.type = Bytecode::ConstType::INT;
                c.int_val = (int32_t)(ReadU32(r));
            }
            else if (tag == 2) {
                c.type = Bytecode::ConstType::STR;
                uint16_t len = ReadU16(r);
                c.str_val = ReadBytes(r, len);
            }
            else {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }

            p.constants.push_back(c);
        }

        uint16_t funcCount = ReadU16(r);

        for (uint16_t k = 0; k < funcCount; k++) {
            Bytecode::FuncMeta f;
            f.entry_ip = ReadU32(r);
            f.param_count = ReadU16(r);
            f.local_count = ReadU16(r);
            p.functions.push_back(f);
        }

        uint32_t codeSize = ReadU32(r);

        if ((r.data.size() - r.pos) != codeSize) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        std::string codeBytes = ReadBytes(r, codeSize);
        p.code.assign(codeBytes.begin(), codeBytes.end());

        if (p.main_entry_ip > p.code.size()) {
            throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
        }

        for (size_t k = 0; k < p.functions.size(); k++) {
            if (p.functions[k].entry_ip > p.code.size() || p.functions[k].local_count < p.functions[k].param_count) {
                throw ERROR_THROW(400); // Ошибка 400: Ошибка этапа выполнения
            }
        }

        return p;
    }

    Bytecode::Program LoadFromFile(const wchar_t* filename) {
#ifdef _MSC_VER
        std::ifstream f(filename, std::ios::binary);
#else
        std::string narrow;

        for (const wchar_t* p = filename; p && *p; ++p) {
            narrow.push_back((char)(*p));
        }

        std::ifstream f(narrow.c_str(), std::ios::binary);
#endif

        if (!f.is_open()) {
            throw ERROR_THROW(110); // Ошибка 110: Ошибка при открытии файла с исходным кодом (-in)
        }

        f.seekg(0, std::ios::end);
        std::streamsize size = f.tellg();
        f.seekg(0, std::ios::beg);

        std::vector<uint8_t> image((size_t)(size));

        if (size > 0) {
            f.read(reinterpret_cast<char*>(image.data()), size);
        }

        return Load(image);
    }

    void Run(const Bytecode::Program& prog, const Options& opt) {
        try {
            MachineState m{ prog, opt };
            m.in = opt.in ? opt.in : &std::cin;
            m.out = opt.out ? opt.out : &std::cout;

            for (const auto& c : prog.constants) {
                m.consts.push_back(c.type == Bytecode::ConstType::INT ? MakeInt(c.int_val) : MakeStr(c.str_val));
            }

            ExecuteMachine(m);
        }
        catch (const std::bad_alloc&) {
            throw ERROR_THROW(404); // Ошибка 404: Переполнение стека вычислений или вызовов
        }
    }

    void RunFile(const wchar_t* filename, const Options& opt) {
#if defined(_WIN32)
        SetConsoleCP(1251);
        SetConsoleOutputCP(1251);
#endif

        Bytecode::Program prog = LoadFromFile(filename);
        Run(prog, opt);
    }

    bool GetOpInfo(uint8_t op, OpInfo& info) {
        switch ((Bytecode::OpCode)op) {
        case Bytecode::OpCode::OP_HALT:         info = { "HALT", 0 }; return true;
        case Bytecode::OpCode::OP_PUSH_CONST:   info = { "PUSH_CONST", 1 }; return true;
        case Bytecode::OpCode::OP_POP:          info = { "POP", 0 }; return true;
        case Bytecode::OpCode::OP_DUP:          info = { "DUP", 0 }; return true;
        case Bytecode::OpCode::OP_LOAD_LOCAL:   info = { "LOAD_LOCAL", 1 }; return true;
        case Bytecode::OpCode::OP_STORE_LOCAL:  info = { "STORE_LOCAL", 1 }; return true;
        case Bytecode::OpCode::OP_ALLOC_ARR:    info = { "ALLOC_ARR", 5 }; return true;
        case Bytecode::OpCode::OP_LOAD_ARR:     info = { "LOAD_ARR", 0 }; return true;
        case Bytecode::OpCode::OP_STORE_ARR:    info = { "STORE_ARR", 0 }; return true;
        case Bytecode::OpCode::OP_ADD:          info = { "ADD", 0 }; return true;
        case Bytecode::OpCode::OP_SUB:          info = { "SUB", 0 }; return true;
        case Bytecode::OpCode::OP_MUL:          info = { "MUL", 0 }; return true;
        case Bytecode::OpCode::OP_DIV:          info = { "DIV", 0 }; return true;
        case Bytecode::OpCode::OP_MOD:          info = { "MOD", 0 }; return true;
        case Bytecode::OpCode::OP_NEG:          info = { "NEG", 0 }; return true;
        case Bytecode::OpCode::OP_EQ:           info = { "EQ", 0 }; return true;
        case Bytecode::OpCode::OP_NEQ:          info = { "NEQ", 0 }; return true;
        case Bytecode::OpCode::OP_LT:           info = { "LT", 0 }; return true;
        case Bytecode::OpCode::OP_GT:           info = { "GT", 0 }; return true;
        case Bytecode::OpCode::OP_JMP:          info = { "JMP", 2 }; return true;
        case Bytecode::OpCode::OP_JZ:           info = { "JZ", 2 }; return true;
        case Bytecode::OpCode::OP_CALL:         info = { "CALL", 3 }; return true;
        case Bytecode::OpCode::OP_CALL_BUILTIN: info = { "CALL_BUILTIN", 4 }; return true;
        case Bytecode::OpCode::OP_RET:          info = { "RET", 0 }; return true;
        case Bytecode::OpCode::OP_PRINT:        info = { "PRINT", 0 }; return true;
        case Bytecode::OpCode::OP_INPUT:        info = { "INPUT", 1 }; return true;
        default:                                return false;
        }
    }

    uint16_t ReadCodeU16(const std::vector<uint8_t>& c, size_t p) {
        return (uint16_t)(c[p] | (c[p + 1] << 8));
    }

    uint32_t ReadCodeU32(const std::vector<uint8_t>& c, size_t p) {
        return (uint32_t)(c[p]) |
            ((uint32_t)(c[p + 1]) << 8) |
            ((uint32_t)(c[p + 2]) << 16) |
            ((uint32_t)(c[p + 3]) << 24);
    }

    void Disassemble(const Bytecode::Program& prog, std::ostream& os) {
        os << "main: ip=" << prog.main_entry_ip << " locals=" << prog.main_local_count << "\n";

        for (size_t k = 0; k < prog.functions.size(); k++) {
            const auto& f = prog.functions[k];
            os << "func " << k << ": ip=" << f.entry_ip << " params=" << f.param_count << " locals=" << f.local_count << "\n";
        }

        os << "constants:\n";
        for (size_t k = 0; k < prog.constants.size(); k++) {
            os << "  [" << k << "] ";
            if (prog.constants[k].type == Bytecode::ConstType::INT) {
                os << prog.constants[k].int_val << "\n";
            }
            else {
                os << "'" << prog.constants[k].str_val << "'\n";
            }
        }

        os << "code:\n";
        const std::vector<uint8_t>& c = prog.code;
        size_t ip = 0;

        while (ip < c.size()) {
            OpInfo inf;
            os << std::setw(5) << ip << ": ";

            if (!GetOpInfo(c[ip], inf)) {
                os << "??? 0x" << std::hex << (int)c[ip] << std::dec << "\n";
                ip++;
                continue;
            }

            os << inf.name;
            size_t len = 1;

            switch (inf.format) {
            case 1:
                len = 3;
                if (ip + len <= c.size()) {
                    os << " " << ReadCodeU16(c, ip + 1);
                }
                break;
            case 2:
                len = 5;
                if (ip + len <= c.size()) {
                    os << " " << ReadCodeU32(c, ip + 1);
                }
                break;
            case 3:
                len = 4;
                if (ip + len <= c.size()) {
                    os << " " << ReadCodeU16(c, ip + 1) << ", " << (int)c[ip + 3];
                }
                break;
            case 4:
                len = 3;
                if (ip + len <= c.size()) {
                    os << " " << (int)c[ip + 1] << ", " << (int)c[ip + 2];
                }
                break;
            case 5:
                len = 6;
                if (ip + len <= c.size()) {
                    os << " slot=" << ReadCodeU16(c, ip + 1) << ", size=" << ReadCodeU16(c, ip + 3) << ", type=" << (int)c[ip + 5];
                }
                break;
            default:
                break;
            }

            os << "\n";
            ip += len;
        }
    }
}