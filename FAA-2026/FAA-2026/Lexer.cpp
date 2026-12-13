#include "Lexer.h"
#include "FST.h"
#include "Error.h"

#include <string>
#include <cerrno>
#include <cstring>
#include <cctype>
#include <climits>

namespace Lex {

    void SkipComment(const In::IN& in, int& i, int& line, int& col) {
        int start_line = line;
        int start_col = col;

        i += 2;
        col += 1;

        while (i + 1 < in.size && in.text[i] != '\n') {
            if (in.text[i] == '*' && in.text[i + 1] == '*') {
                i += 1;
                col += 2;

                return;
            }

            col++;
            i++;
        }

        throw ERROR_THROW_IN(103, start_line, start_col); // Ошибка 103: Незавершённый комментарий (отсутствует закрывающее ** до конца строки)
    }

    int ProcessIdentifier(const char* token, LT::LexTable& lextable, IT::IdTable& idtable,
        IT::IDDATATYPE current_type, IT::IDTYPE current_idtype,
        bool is_array, int array_size, bool is_declaration) {

        if (!is_declaration) {
            for (int i = idtable.size - 1; i >= 0; i--) {
                if (idtable.table[i].idtype != IT::L &&
                    std::strncmp(idtable.table[i].id, token, ID_MAXSIZE) == 0) {
                    return i;
                }
            }
        }

        IT::Entry entry_it;
        std::memset(&entry_it, 0, sizeof(entry_it));

        entry_it.idxfirstLE = lextable.size;
        strncpy_s(entry_it.id, sizeof(entry_it.id), token, _TRUNCATE);
        entry_it.scopeId = 0;

        if (is_declaration) {
            entry_it.iddatatype = current_type;
            entry_it.idtype = current_idtype;
            entry_it.is_array = is_array;

            if (is_array) {
                if (entry_it.iddatatype == IT::STR) {
                    entry_it.value.varr_str.size = array_size;
                }
                else {
                    entry_it.value.varr_int.size = array_size;
                }
            }
            else {
                if (entry_it.iddatatype == IT::INT) {
                    entry_it.value.vint = TI_INT_DEFAULT;
                }
                else if (entry_it.iddatatype == IT::STR) {
                    entry_it.value.vstr.len = 0;
                    entry_it.value.vstr.str[0] = '\0';
                }
            }
        }
        else {
            entry_it.iddatatype = IT::UNTYPE;
            entry_it.idtype = IT::UNDEF;
            entry_it.is_array = false;
        }

        IT::Add(idtable, entry_it);

        return idtable.size - 1;
    }

    int ProcessNumericLiteral(const char* token, int line, int col,
        LT::LexTable& lextable, IT::IdTable& idtable) {

        if (token == nullptr || token[0] == '\0') {
            throw ERROR_THROW_IN(117, line, col); // Ошибка 117: Недопустимый формат литерала
        }

        size_t len = std::strlen(token);
        bool is_octal = (len >= 3 &&
            (token[len - 2] == 'x' || token[len - 2] == 'X') &&
            token[len - 1] == '0');

        char buf[32] = "";
        int base = 10;

        if (is_octal) {
            base = 8;
            size_t digits_len = len - 2;

            if (digits_len >= sizeof(buf)) {
                throw ERROR_THROW_IN(102, line, col); // Ошибка 102: Переполнение целочисленного литерала (допустимый диапазон: -2147483648 .. 2147483647)
            }

            std::memcpy(buf, token, digits_len);
            buf[digits_len] = '\0';
        }
        else {
            if (len >= sizeof(buf)) {
                throw ERROR_THROW_IN(102, line, col); // Ошибка 102: Переполнение целочисленного литерала (допустимый диапазон: -2147483648 .. 2147483647)
            }

            std::memcpy(buf, token, len);
            buf[len] = '\0';
        }

        errno = 0;
        char* end_ptr = nullptr;
        long long val = std::strtoll(buf, &end_ptr, base);

        if (errno == ERANGE || end_ptr == buf || *end_ptr != '\0' ||
            val > (long long)INT_MAX || val < (long long)INT_MIN) {
            throw ERROR_THROW_IN(102, line, col); // Ошибка 102: Переполнение целочисленного литерала (допустимый диапазон: -2147483648 .. 2147483647)
        }

        int int_val = (int)val;

        for (int i = 0; i < idtable.size; i++) {
            const IT::Entry& item = idtable.table[i];

            if (item.idtype == IT::L && item.iddatatype == IT::INT &&
                !item.is_array && item.value.vint == int_val) {
                return i;
            }
        }

        IT::Entry it_entry;
        std::memset(&it_entry, 0, sizeof(it_entry));
        it_entry.idxfirstLE = lextable.size;
        strncpy_s(it_entry.id, sizeof(it_entry.id), token, _TRUNCATE);

        it_entry.idtype = IT::L;
        it_entry.iddatatype = IT::INT;
        it_entry.is_array = false;
        it_entry.scopeId = 0;
        it_entry.value.vint = int_val;

        IT::Add(idtable, it_entry);

        return idtable.size - 1;
    }

    void ProcessStringLiteral(In::IN& in, int& i, int current_line, int& start_col,
        LT::LexTable& lextable, IT::IdTable& idtable) {

        char str_buf[TI_STR_MAXSIZE] = "";
        int str_len = 0;
        i++;

        while (i < in.size && in.text[i] != '\'' && in.text[i] != IN_CODE_ENDL) {
            unsigned char ch = in.text[i];

            if (str_len >= TI_STR_MAXSIZE - 1) {
                throw ERROR_THROW_IN(105, current_line, start_col + 1); // Ошибка 105: Превышен максимальный размер строкового литерала (максимум 255 символов, буфер 256 байт с учётом '\0')
            }

            str_buf[str_len++] = char(ch);
            start_col++;
            i++;
        }

        if (i >= in.size || in.text[i] != '\'') {
            throw ERROR_THROW_IN(101, current_line, start_col + 1); // Ошибка 101: Не закрыта строковая константа (отсутствует завершающая кавычка ')
        }

        str_buf[str_len] = '\0';

        for (int idx = 0; idx < idtable.size; idx++) {
            const IT::Entry& item = idtable.table[idx];

            if (item.idtype == IT::L && item.iddatatype == IT::STR &&
                !item.is_array && item.value.vstr.len == (unsigned char)str_len &&
                std::strcmp(item.value.vstr.str, str_buf) == 0) {
                LT::Entry entry(LEX_LITERAL, current_line, idx, '\0');
                LT::Add(lextable, entry);

                return;
            }
        }

        IT::Entry it_entry;
        std::memset(&it_entry, 0, sizeof(it_entry));
        it_entry.idxfirstLE = lextable.size;
        it_entry.idtype = IT::L;
        it_entry.iddatatype = IT::STR;
        it_entry.is_array = false;
        it_entry.scopeId = 0;

        it_entry.value.vstr.len = (unsigned char)str_len;
        strncpy_s(it_entry.value.vstr.str, TI_STR_MAXSIZE, str_buf, _TRUNCATE);
        snprintf(it_entry.id, sizeof(it_entry.id), "L%d", idtable.size + 1);

        IT::Add(idtable, it_entry);

        LT::Entry entry(LEX_LITERAL, current_line, idtable.size - 1, '\0');
        LT::Add(lextable, entry);
    }

    LT::Entry AnalyzeToken(const char* token, int current_line, int current_col,
        LT::LexTable& lextable, IT::IdTable& idtable, IT::IDDATATYPE current_type,
        IT::IDTYPE current_idtype, bool is_array, int array_size, bool is_declaration) {

        LT::Entry entry('\0', current_line, int(LT_TI_NULLIDX), '\0');

        if (token == nullptr || token[0] == '\0') {
            return entry;
        }

        if (token[1] == '\0') {
            char symbol = token[0];
            char symbol_lex = FST::IdentifySymbol(symbol);

            if (symbol_lex != '\0') {
                entry.lexema[0] = symbol_lex;

                if (symbol_lex == LEX_CMP || symbol_lex == LEX_PLUS || symbol_lex == LEX_MINUS) {
                    entry.op = (unsigned char)symbol;
                }

                return entry;
            }
        }

        for (size_t i = 0; i < FST::FST_TABLE_SIZE; i++) {
            FST::FST fst = FST::FST_TABLE[i].createFST(token);

            if (FST::execute(fst)) {
                entry.lexema[0] = FST::FST_TABLE[i].lexeme;

                switch (entry.lexema[0]) {
                case LEX_CMP: {
                    entry.op = (unsigned char)token[0];
                    break;
                }

                case LEX_ID: {
                    if (std::strlen(token) >= ID_MAXSIZE) {
                        throw ERROR_THROW_IN(121, current_line, current_col); // Ошибка 121: Превышена максимальная длина идентификатора (максимум 31 символ, буфер 32 байта с учётом '\0')
                    }

                    entry.idxTI = ProcessIdentifier(token, lextable, idtable, current_type,
                        current_idtype, is_array, array_size, is_declaration);
                    break;
                }

                case LEX_LITERAL: {
                    entry.idxTI = ProcessNumericLiteral(token, current_line, current_col, lextable, idtable);
                    break;
                }

                default: {
                    break;
                }
                }

                return entry;
            }
        }

        throw ERROR_THROW_IN(118, current_line, current_col); // Ошибка 118: Нераспознанная лексема (некорректный идентификатор, числовой литерал или ключевое слово)
    }
    void FlushTokenBuffer(char* token, int& token_idx, int current_line, int current_col,
        LT::LexTable& lextable, IT::IdTable& idtable, IT::IDDATATYPE& current_type,
        bool& is_function, bool& is_parameters, int& param_paren_depth, bool& is_array,
        int& array_size, bool& is_declaration, IT::IDTYPE& current_idtype) {

        if (token_idx <= 0) {
            token_idx = 0;
            return;
        }

        token[token_idx] = '\0';

        if (is_parameters) {
            current_idtype = IT::P;
        }
        else if (is_function) {
            current_idtype = IT::F;
        }
        else {
            current_idtype = IT::V;
        }

        LT::Entry entry = AnalyzeToken(token, current_line, current_col, lextable, idtable,
            current_type, current_idtype, is_array, array_size, is_declaration);
        const char lex = entry.lexema[0];
        LT::Add(lextable, entry);

        switch (lex) {
        case LEX_INT: {
            is_declaration = true;
            is_array = false;
            array_size = 0;

            if (std::strcmp(token, "int") == 0) {
                current_type = IT::INT;
            }
            else if (std::strcmp(token, "str") == 0) {
                current_type = IT::STR;
            }

            break;
        }

        case LEX_LITERAL: {
            if (is_declaration && is_array) {
                const IT::Entry& id_entry = idtable.table[entry.idxTI];

                if (id_entry.iddatatype != IT::INT || id_entry.value.vint <= 0 || id_entry.value.vint > TI_ARR_MAXSIZE) {
                    throw ERROR_THROW_IN(120, current_line, current_col); // Ошибка 120: Недопустимый размер массива (допустимый диапазон: от 1 до 128 элементов)
                }

                array_size = id_entry.value.vint;
            }

            break;
        }

        case LEX_ID: {
            if (is_declaration) {
                is_declaration = false;
                is_array = false;
                array_size = 0;
            }

            break;
        }

        case LEX_FUN: {
            is_function = true;
            is_parameters = false;
            param_paren_depth = 0;

            break;
        }

        case LEX_COLON: {
            is_function = false;
            is_parameters = false;
            param_paren_depth = 0;

            break;
        }

        case LEX_SEMICOLON: {
            is_declaration = false;
            is_array = false;
            array_size = 0;

            break;
        }

        case LEX_LEFTHESIS: {
            if (is_function && param_paren_depth == 0) {
                is_parameters = true;
                param_paren_depth++;
            }
            else if (is_function) {
                param_paren_depth++;
            }

            break;
        }

        case LEX_RIGHTTHESIS: {
            if (is_function && is_parameters) {
                if (param_paren_depth == 1) {
                    param_paren_depth = 0;
                    is_parameters = false;
                    is_function = false;
                }
                else {
                    param_paren_depth--;
                }
            }

            break;
        }

        case LEX_LEFTBRACKET: {
            if (is_declaration) {
                is_array = true;
            }

            break;
        }

        default: {
            break;
        }
        }

        token_idx = 0;
    }

    void Analyze(In::IN& in, LT::LexTable& lextable, IT::IdTable& idtable) {
        int current_line = 1;
        int current_col = 0;
        int token_start_col = 1;

        char token[256] = "";
        int token_idx = 0;

        IT::IDDATATYPE current_type = IT::IDDATATYPE::INT;
        IT::IDTYPE current_idtype = IT::IDTYPE::V;

        bool is_array = false;
        int array_size = 0;
        bool is_declaration = false;

        bool is_function = false;
        bool is_parameters = false;
        int param_paren_depth = 0;

        for (int i = 0; i < in.size; i++) {
            unsigned char ch = in.text[i];

            switch (ch) {
            case IN_CODE_ENDL: {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);
                current_line++;
                current_col = 0;
                token_start_col = 1;

                continue;
            }

            case '\r': {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);

                continue;
            }

            case 0xA0:
            case ' ':
            case '\t':
            case '\v':
            case '\f': {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);
                current_col++;

                continue;
            }

            case LEX_COMMA:
            case LEX_COLON:
            case LEX_LEFTHESIS:
            case LEX_RIGHTTHESIS:
            case LEX_LEFTBRACKET:
            case LEX_RIGHTBRACKET:
            case LEX_SEMICOLON: {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);
                current_col++;

                if (token_idx == 0) {
                    token[token_idx++] = (char)ch;
                    FlushTokenBuffer(token, token_idx, current_line, current_col, lextable,
                        idtable, current_type, is_function, is_parameters, param_paren_depth,
                        is_array, array_size, is_declaration, current_idtype);
                }

                continue;
            }

            case '+':
            case '-':
            case '/':
            case '*':
            case '%':
            case '=':
            case '!':
            case '<':
            case '>': {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);
                token[token_idx++] = ch;
                current_col++;
                token_start_col = current_col;

                if ((ch == '=' || ch == '!') && i + 1 < in.size && in.text[i + 1] == '=') {
                    token[token_idx++] = in.text[i + 1];
                    i++;
                    current_col++;
                }
                else if (ch == '*' && i + 1 < in.size && in.text[i + 1] == '*') {
                    token_idx = 0;
                    SkipComment(in, i, current_line, current_col);

                    continue;
                }

                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);

                continue;
            }

            case '\'': {
                FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                    idtable, current_type, is_function, is_parameters, param_paren_depth,
                    is_array, array_size, is_declaration, current_idtype);
                current_col++;
                token_start_col = current_col;

                if (is_declaration && is_array) {
                    throw ERROR_THROW_IN(120, current_line, current_col); // Ошибка 120: Недопустимый размер массива (допустимый диапазон: от 1 до 128 элементов)
                }

                ProcessStringLiteral(in, i, current_line, current_col, lextable, idtable);

                continue;
            }

            default: {
                if (std::isspace(ch) != 0) {
                    FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
                        idtable, current_type, is_function, is_parameters, param_paren_depth,
                        is_array, array_size, is_declaration, current_idtype);
                    current_col++;

                    continue;
                }

                if (token_idx >= 0 && token_idx < (int)sizeof(token) - 1) {
                    token[token_idx++] = ch;
                    current_col++;

                    if (token_idx == 1) {
                        token_start_col = current_col;
                    }
                }
                else {
                    throw ERROR_THROW_IN(121, current_line, token_start_col); // Ошибка 121: Превышена максимальная длина идентификатора (максимум 31 символ, буфер 32 байта с учётом '\0')
                }
                break;
                }
            }
        }
    FlushTokenBuffer(token, token_idx, current_line, token_start_col, lextable,
        idtable, current_type, is_function, is_parameters, param_paren_depth,
        is_array, array_size, is_declaration, current_idtype);
}
}