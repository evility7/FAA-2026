#pragma once
#define LEXEMA_FIXSIZE 1               // фиксированный размер лексемы
#define LT_MAXSIZE     4096           // максимальное количество строк в таблице лексем
#define LT_TI_NULLIDX  0xffffffff      // нет элемента таблицы идентификаторов

#define LEX_START        'a'            // ключевое слово START
#define LEX_END          'b'            // ключевое слово END
#define LEX_SET          's'            // ключевое слово set
#define LEX_FUN          'f'            // ключевое слово function
#define LEX_RETURN       'r'            // ключевое слово return
#define LEX_LOOP         'w'            // ключевое слово loop
#define LEX_IF           'u'            // ключевое слово if
#define LEX_THEN         'h'            // ключевое слово then
#define LEX_ELSE         'e'            // ключевое слово else
#define LEX_BLOCK_END    'n'            // ключевое слово end (закрытие блока/функции/цикла/if)
#define LEX_PRINT        'p'            // ключевое слово print
#define LEX_INPUT        'q'            // ключевое слово input

#define LEX_INT          't'            // тип данных int
#define LEX_STR          't'            // тип данных str

#define LEX_ID           'i'            // идентификатор
#define LEX_LITERAL      'l'            // литерал (числовой или строковый)

#define LEX_COMMA        ','            // разделитель ,
#define LEX_COLON        ':'            // разделитель :
#define LEX_ASSIGN       '='            // присваивание =
#define LEX_LEFTHESIS    '('            // лева€ кругла€ скобка (
#define LEX_RIGHTTHESIS  ')'            // права€ кругла€ скобка )
#define LEX_LEFTBRACKET  '['            // лева€ квадратна€ скобка [
#define LEX_RIGHTBRACKET ']'            // права€ квадратна€ скобка ]
#define LEX_SEMICOLON    ';'            // конец инструкции ;

#define LEX_PLUS         'v'            // операци€ +
#define LEX_MINUS        '-'            // операци€ - (унарный и бинарный)
#define LEX_STAR         'v'            // операци€ *
#define LEX_DIRSLASH     'v'            // операци€ /
#define LEX_PERCENT      'v'            // операци€ %

#define LEX_CMP          'c'            // операции сравнени€: ==, !=, <, >

namespace LT               // таблица лексем
{
    struct Entry       // строка таблицы лексем
    {
        char lexema[LEXEMA_FIXSIZE];   // лексема
        int sn;                        // номер строки в исходном тексте
        int idxTI;                     // индекс в таблице идентификаторов или LT_TI_NULLIDX
        unsigned char op;

        Entry();
        Entry(char lex, int line, int idx, unsigned char operation = '\0');
    };

    struct LexTable    // экземпл€р таблицы лексем
    {
        int maxsize;                   // емкость таблицы лексем < LT_MAXSIZE
        int size;                      // текущий размер таблицы лексем < maxsize
        Entry* table;                  // массив строк таблицы лексем
    };

    LexTable Create(       // создать таблицу лексем
        int size       // емкость таблицы лексем < LT_MAXSIZE
    );

    void Add(              // добавить строку в таблицу лексем
        LexTable& lextable,    // экземпл€р таблицы лексем
        Entry entry            // строка таблицы лексем
    );

    Entry GetEntry(        // получить строку таблицы лексем
        LexTable& lextable,    // экземпл€р таблицы лексем
        int n                  // номер получаемой строки
    );

    void Delete(LexTable& lextable);   // удалить таблицу лексем (освободить пам€ть)
};
