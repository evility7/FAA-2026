#pragma once
#include <stack>

#define ID_MAXSIZE     32              // максимальное количество символов в идентификаторе (31 + \0)
#define TI_MAXSIZE     4096           // максимальное количество строк в таблице идентификаторов
#define TI_INT_DEFAULT 0x00000000      // значение по умолчанию для типа integer
#define TI_STR_DEFAULT 0x00            // значение по умолчанию для типа string
#define TI_NULLIDX     0xffffffff      // нет элемента таблицы идентификаторов
#define TI_STR_MAXSIZE 256
#define TI_ARR_MAXSIZE 128

namespace IT               // таблица идентификаторов
{
    enum IDDATATYPE { UNTYPE = 0, INT = 1, STR = 2 };             // типы данных идентификаторов: integer, string
    enum IDTYPE { UNDEF = 0, V = 1, F = 2, P = 3, L = 4 };       // типы идентификаторов: переменная, функция, параметр, литерал

    struct Entry       // строка таблицы идентификаторов
    {
        int       idxfirstLE = 0;                  // индекс первой строки в таблице лексем
        char      id[ID_MAXSIZE] = { 0 };              // идентификатор
        IDDATATYPE iddatatype = UNTYPE;                  // тип данных
        IDTYPE     idtype = UNDEF;                      // тип идентификатора
        int        scopeId = 0;           // идентификатор области видимости
        bool       is_array = false;       // true — массив, false — скаляр/функция/литерал

        union
        {
            int vint;                          // значение integer
            struct
            {
                unsigned char len;                      // количество символов в string
                char str[TI_STR_MAXSIZE];              // символы string
            } vstr;            // значение string
            struct
            {
                int size;                 // размер массива (количество элементов)
            } varr_int;                   // массив int
            struct
            {
                int size;                 // размер массива (количество элементов)
            } varr_str;
        } value = { 0 };       // значение идентификатора
    };
    struct IdTable     // экземпляр таблицы идентификаторов
    {
        int    maxsize;                        // емкость таблицы идентификаторов < TI_MAXSIZE
        int    size;                           // текущий размер таблицы идентификаторов < maxsize
        Entry* table;                          // массив строк таблицы идентификаторов
    };

    IdTable Create(        // создать таблицу идентификаторов
        int size       // емкость таблицы идентификаторов < TI_MAXSIZE
    );

    void Add(              // добавить строку в таблицу идентификаторов
        IdTable& idtable,      // экземпляр таблицы идентификаторов
        const Entry& entry            // строка таблицы идентификаторов
    );

    Entry& GetEntry(        // получить строку таблицы идентификаторов
        IdTable& idtable,      // экземпляр таблицы идентификаторов
        int n                  // номер получаемой строки
    );

    int IsId(              // возврат: номер строки (если есть), TI_NULLIDX(если нет)
        IdTable& idtable,      // экземпляр таблицы идентификаторов
        const char id[ID_MAXSIZE],   // идентификатор
        int scopeId = 0     // область видимости
    );

    void Delete(IdTable& idtable);     // удалить таблицу лексем (освободить память)

    int FindInScopes(                     // поиск от текущей области вверх по стеку
        IdTable& idtable,                 // экземпляр таблицы идентификаторов
        const char id[ID_MAXSIZE],        // идентификатор
        std::stack<int> scope_stack        // стек активных областей (копия для безопасного pop)
    );

    int EnterScope(                       // вход в новую область видимости
        std::stack<int>& scope_stack,      // стек активных областей
        int& next_scope_id                  // счётчик идентификаторов областей
    );

    void LeaveScope(                      // выход из текущей области видимости
        std::stack<int>& scope_stack       // стек активных областей
    );
};

