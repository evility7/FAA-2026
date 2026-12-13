#include "Error.h"
#include "LT.h"

namespace LT {

    Entry::Entry() {
        lexema[0] = '\0';
        sn = -1;
        idxTI = -1;
        op = '\0';
    }

    Entry::Entry(char lex, int line, int idx, unsigned char operation) {
        lexema[0] = lex;
        sn = line;
        idxTI = idx;
        op = operation;
    }

    LexTable Create(int size) {
        if (size <= 0 || size > LT_MAXSIZE) {
            throw ERROR_THROW(106); // Ошибка 106: Недопустимый размер таблицы лексем
        }

        Entry* ArrayLex = new Entry[size];
        LexTable ltable;
        ltable.size = 0;
        ltable.maxsize = size;
        ltable.table = ArrayLex;

        return ltable;
    }

    void Add(LexTable& lextable, Entry entry) {
        if (!lextable.table) {
            throw ERROR_THROW(107); // Ошибка 107: Таблица лексем не инициализирована
        }

        if (lextable.size >= lextable.maxsize) {
            throw ERROR_THROW(114); // Ошибка 114: Переполнение таблицы лексем (максимальный размер: 4096 записей)
        }

        lextable.table[lextable.size] = entry;
        lextable.size++;
    }

    Entry GetEntry(LexTable& lextable, int n) {
        if (!lextable.table) {
            throw ERROR_THROW(107); // Ошибка 107: Таблица лексем не инициализирована
        }

        if (n < 0 || n >= lextable.size) {
            throw ERROR_THROW(115); // Ошибка 115: Элемент не найден
        }

        return lextable.table[n];
    }

    void Delete(LexTable& lextable) {
        if (lextable.table != nullptr) {
            delete[] lextable.table;
            lextable.table = nullptr;
        }

        lextable.size = 0;
        lextable.maxsize = 0;
    }

}
