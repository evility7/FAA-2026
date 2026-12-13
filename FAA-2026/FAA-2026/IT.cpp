#include "Error.h"
#include "IT.h"

#include <cstring>

namespace IT {

    IdTable Create(int size) {
        if (size <= 0 || size > TI_MAXSIZE) {
            throw ERROR_THROW(108); // Ошибка 108: Недопустимый размер таблицы идентификаторов
        }

        Entry* array_idx = new Entry[size];
        IdTable itable;
        itable.size = 0;
        itable.maxsize = size;
        itable.table = array_idx;

        return itable;
    }

    void Add(IdTable& idtable, const Entry& entry) {
        if (!idtable.table) {
            throw ERROR_THROW(109); // Ошибка 109: Таблица идентификаторов не инициализирована
        }

        if (idtable.size >= idtable.maxsize) {
            throw ERROR_THROW(116); // Ошибка 116: Переполнение таблицы идентификаторов (максимальный размер: 4096 записей)
        }

        idtable.table[idtable.size] = entry;
        idtable.size++;
    }

    Entry& GetEntry(IdTable& idtable, int n) {
        if (!idtable.table) {
            throw ERROR_THROW(109); // Ошибка 109: Таблица идентификаторов не инициализирована
        }

        if (n < 0 || n >= idtable.size) {
            throw ERROR_THROW(115); // Ошибка 115: Элемент не найден
        }

        return idtable.table[n];
    }

    int IsId(IdTable& idtable, const char id[ID_MAXSIZE], int scopeId) {
        if (!idtable.table || !id) {
            return TI_NULLIDX;
        }

        for (int i = 0; i < idtable.size; i++) {
            if (idtable.table[i].scopeId == scopeId &&
                strncmp(idtable.table[i].id, id, ID_MAXSIZE) == 0) {
                return i;
            }
        }

        return TI_NULLIDX;
    }

    void Delete(IdTable& idtable) {
        if (idtable.table != nullptr) {
            delete[] idtable.table;
            idtable.table = nullptr;
        }

        idtable.size = 0;
        idtable.maxsize = 0;
    }

    int FindInScopes(IdTable& idtable, const char id[ID_MAXSIZE], std::stack<int> scope_stack) {
        while (!scope_stack.empty()) {
            int idx = IsId(idtable, id, scope_stack.top());

            if (idx != TI_NULLIDX) {
                return idx;
            }

            scope_stack.pop();
        }

        return TI_NULLIDX;
    }

    int EnterScope(std::stack<int>& scope_stack, int& next_scope_id) {
        int newId = next_scope_id++;
        scope_stack.push(newId);

        return newId;
    }

    void LeaveScope(std::stack<int>& scope_stack) {
        if (scope_stack.size() > 1) {
            scope_stack.pop();
        }
    }

}
