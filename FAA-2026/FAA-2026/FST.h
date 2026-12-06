#pragma once
#include <cstddef>

namespace FST {
    struct RELATION { // ребро: символ -> вершина графа переходов КА
        char symbol;     // символ перехода
        short nnode;     // номер смежной вершины
        RELATION(
            char c = 0x00,    // символ перехода
            short ns = 0      // новое состояние
        );
    };

    struct NODE { // вершина графа переходов
        short n_relation;        // количество инцидентных ребер
        RELATION* relations;     // инцидентные ребра
        NODE();
        NODE(
            short n,             // количество инцидентных ребер
            RELATION rel, ...    // список ребер
        );
        NODE(const NODE& other);            // конструктор копирования
        NODE& operator=(const NODE& other); // создание независимой копии
        ~NODE();
    };

    struct FST { // недетерминированный конечный автомат
        const char* string; // цепочка (строка, завершается 0x00)
        short position;     // текущая позиция в цепочке
        short nstates;      // количество состояний автомата
        NODE* nodes;        // граф переходов: [0] - начальное состояние, [nstate-1] - конечное
        short* rstates;     // возможные состояния автомата на данной позиции
        FST(
            const char* s,  // цепочка (строка, завершается 0x00)
            short ns,       // количество состояний автомата
            NODE n, ...     // список состояний (граф переходов)
        );
        FST(const FST& other);            // конструктор копирования
        FST& operator=(const FST& other); // создание независимой копии
        ~FST();
    };

    typedef FST(*FSTFactory)(const char*);

    struct FSTRule {
        char lexeme;         // символ лексемы
        FSTFactory createFST;// указатель на функцию-фабрику
    };

    bool execute(          // выполнить распознавание цепочки
        FST& fst           // недетерминированный конечный автомат
    );

    FST getFstStart(const char* str = nullptr);
    FST getFstEndProg(const char* str = nullptr);
    FST getFstSet(const char* str = nullptr);
    FST getFstFunction(const char* str = nullptr);
    FST getFstReturn(const char* str = nullptr);
    FST getFstLoop(const char* str = nullptr);
    FST getFstIf(const char* str = nullptr);
    FST getFstThen(const char* str = nullptr);
    FST getFstElse(const char* str = nullptr);
    FST getFstEndBlock(const char* str = nullptr);
    FST getFstPrint(const char* str = nullptr);
    FST getFstInput(const char* str = nullptr);
    FST getFstInt(const char* str = nullptr);
    FST getFstStr(const char* str = nullptr);

    FST getFstDecLiteral(const char* str = nullptr);
    FST getFstOctLiteral(const char* str = nullptr);
    FST getFstStrLiteral(const char* str = nullptr);
    FST getFstIdent(const char* str = nullptr);

    FST getFstEq(const char* str = nullptr);
    FST getFstNeq(const char* str = nullptr);

    char IdentifySymbol(char c);

    extern const FSTRule FST_TABLE[];
    extern const size_t FST_TABLE_SIZE;
}