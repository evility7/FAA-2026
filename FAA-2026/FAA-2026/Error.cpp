#include "Error.h"

namespace Error
{
    // Серии ошибок:
    //   0 -  99 : системные ошибки и ошибки параметров командной строки
    // 100 - 199 : ввод исходного кода и лексический анализ
    // 200 - 299 : синтаксический анализ
    // 300 - 399 : семантический анализ
    // 400 - 499 : этап выполнения / код / вычисление выражений
    ERROR errors[ERROR_MAX_ENTRY] =
    {
        ERROR_ENTRY(0, "Недопустимый код ошибки"),
        ERROR_ENTRY(1, "Системный сбой"),
        ERROR_ENTRY_NODEF(2), ERROR_ENTRY_NODEF(3), ERROR_ENTRY_NODEF(4), ERROR_ENTRY_NODEF(5),
        ERROR_ENTRY_NODEF(6), ERROR_ENTRY_NODEF(7), ERROR_ENTRY_NODEF(8), ERROR_ENTRY_NODEF(9),
        ERROR_ENTRY_NODEF10(10), ERROR_ENTRY_NODEF10(20), ERROR_ENTRY_NODEF10(30), ERROR_ENTRY_NODEF10(40), ERROR_ENTRY_NODEF10(50),
        ERROR_ENTRY_NODEF10(60), ERROR_ENTRY_NODEF10(70), ERROR_ENTRY_NODEF10(80), ERROR_ENTRY_NODEF10(90),

        // 100 - 199: ввод файла и лексический анализ
        ERROR_ENTRY(100, "Параметр -in должен быть задан"),
        ERROR_ENTRY(101, "Не закрыта строковая константа (отсутствует завершающая кавычка ')"),
        ERROR_ENTRY(102, "Переполнение целочисленного литерала (допустимый диапазон: -2147483648 .. 2147483647)"),
        ERROR_ENTRY(103, "Незавершённый комментарий (отсутствует закрывающее ** до конца строки)"),
        ERROR_ENTRY(104, "Превышена длина входного параметра"),
        ERROR_ENTRY(105, "Превышен максимальный размер строкового литерала (максимум 255 символов, буфер 256 байт с учётом '\\0')"),
        ERROR_ENTRY(106, "Недопустимый размер таблицы лексем"),
        ERROR_ENTRY(107, "Таблица лексем не инициализирована"),
        ERROR_ENTRY(108, "Недопустимый размер таблицы идентификаторов"),
        ERROR_ENTRY(109, "Таблица идентификаторов не инициализирована"),
        ERROR_ENTRY(110, "Ошибка при открытии файла с исходным кодом (-in)"),
        ERROR_ENTRY(111, "Недопустимый символ в исходном коде"),
        ERROR_ENTRY(112, "Ошибка при создании файла протокола (-log)"),
        ERROR_ENTRY(113, "Превышен максимальный размер исходного кода (максимум 1048576 байт / 1 МБ)"),
        ERROR_ENTRY(114, "Переполнение таблицы лексем (максимальный размер: 4096 записей)"),
        ERROR_ENTRY(115, "Элемент не найден"),
        ERROR_ENTRY(116, "Переполнение таблицы идентификаторов (максимальный размер: 4096 записей)"),
        ERROR_ENTRY(117, "Недопустимый формат литерала"),
        ERROR_ENTRY(118, "Нераспознанная лексема (некорректный идентификатор, числовой литерал или ключевое слово)"),
        ERROR_ENTRY(119, "Ошибка записи в выходной файл"),
        ERROR_ENTRY(120, "Недопустимый размер массива (допустимый диапазон: от 1 до 128 элементов)"),
        ERROR_ENTRY(121, "Превышена максимальная длина идентификатора (максимум 31 символ, буфер 32 байта с учётом '\\0')"),
        ERROR_ENTRY(122, "Недопустимый управляющий символ в исходном коде"),
        ERROR_ENTRY_NODEF(123), ERROR_ENTRY_NODEF(124), ERROR_ENTRY_NODEF(125), ERROR_ENTRY_NODEF(126),
        ERROR_ENTRY_NODEF(127), ERROR_ENTRY_NODEF(128), ERROR_ENTRY_NODEF(129),
        ERROR_ENTRY_NODEF10(130), ERROR_ENTRY_NODEF10(140), ERROR_ENTRY_NODEF10(150),
        ERROR_ENTRY_NODEF10(160), ERROR_ENTRY_NODEF10(170), ERROR_ENTRY_NODEF10(180), ERROR_ENTRY_NODEF10(190),

        // 200 - 299: синтаксический анализ
        ERROR_ENTRY(200, "Неверная структура программы: ожидаются объявления function и блок START; ... END;"),
        ERROR_ENTRY(201, "Некорректная инструкция в теле программы, функции или управляющей конструкции"),
        ERROR_ENTRY(202, "Некорректный синтаксис инструкции объявления или присваивания set"),
        ERROR_ENTRY(203, "Некорректный заголовок или тело функции"),
        ERROR_ENTRY(204, "Некорректный синтаксис цикла"),
        ERROR_ENTRY(205, "Некорректный синтаксис условного оператора if"),
        ERROR_ENTRY(206, "Синтаксическая ошибка в выражении"),
        ERROR_ENTRY(207, "Некорректный список параметров при объявлении функции"),
        ERROR_ENTRY(208, "Некорректный список аргументов при вызове функции"),
        ERROR_ENTRY_NODEF(209),
        ERROR_ENTRY_NODEF10(210), ERROR_ENTRY_NODEF10(220), ERROR_ENTRY_NODEF10(230),
        ERROR_ENTRY_NODEF10(240), ERROR_ENTRY_NODEF10(250), ERROR_ENTRY_NODEF10(260),
        ERROR_ENTRY_NODEF10(270), ERROR_ENTRY_NODEF10(280), ERROR_ENTRY_NODEF10(290),


        // 300 - 399: семантический анализ
        ERROR_ENTRY(300, "Повторное объявление идентификатора в одной области видимости"),
        ERROR_ENTRY(301, "Использование необъявленного идентификатора"),
        ERROR_ENTRY(302, "Несовпадение типов при присваивании"),
        ERROR_ENTRY(303, "Недопустимая операция для строкового типа"),
        ERROR_ENTRY(304, "Несовпадение типов операндов в выражении"),
        ERROR_ENTRY(305, "Несовпадение типов операндов в условии"),
        ERROR_ENTRY(306, "Попытка вызвать переменную как функцию"),
        ERROR_ENTRY(307, "Использование имени функции без вызова (отсутствуют скобки)"),
        ERROR_ENTRY(308, "Неверное количество аргументов при вызове функции"),
        ERROR_ENTRY(309, "Несовпадение типов фактического и формального параметров функции"),
        ERROR_ENTRY(310, "Несовпадение типа возвращаемого значения с типом функции"),
        ERROR_ENTRY(311, "Использование оператора return вне функции"),
        ERROR_ENTRY_NODEF(312),
        ERROR_ENTRY(313, "Некорректная операция с массивом"),
        ERROR_ENTRY(314, "Индекс массива должен иметь целочисленный тип int"),
        ERROR_ENTRY(315, "Выход индекса массива за допустимые границы"),
        ERROR_ENTRY(316, "Недопустимая операция деления на 0"),
        ERROR_ENTRY(317, "Недопустимая операция остатка от деления на 0"),
        ERROR_ENTRY(318, "Оператор input применим только к переменным типа str"),
        ERROR_ENTRY(319, "В функции отсутствует обязательный оператор return"),
        ERROR_ENTRY(320, "Оператор print применим только к выражениям типа str (для вывода числа используйте to_str())"),
        ERROR_ENTRY(321, "Имя идентификатора конфликтует с именем встроенной библиотечной функции"),
        ERROR_ENTRY_NODEF(322), ERROR_ENTRY_NODEF(323), ERROR_ENTRY_NODEF(324), ERROR_ENTRY_NODEF(325),
        ERROR_ENTRY_NODEF(326), ERROR_ENTRY_NODEF(327), ERROR_ENTRY_NODEF(328), ERROR_ENTRY_NODEF(329),
        ERROR_ENTRY_NODEF10(330), ERROR_ENTRY_NODEF10(340), ERROR_ENTRY_NODEF10(350),
        ERROR_ENTRY_NODEF10(360), ERROR_ENTRY_NODEF10(370), ERROR_ENTRY_NODEF10(380), ERROR_ENTRY_NODEF10(390),


        // 400 - 499: этап выполнения / вычисление выражений / генерация кода
        ERROR_ENTRY(400, "Ошибка этапа выполнения"),
        ERROR_ENTRY(401, "Деление на ноль"),
        ERROR_ENTRY(402, "Переполнение при вычислении выражения"),
        ERROR_ENTRY(403, "Выход индекса массива за допустимые границы"),
        ERROR_ENTRY(404, "Переполнение стека вычислений или вызовов"),
        ERROR_ENTRY(405, "Некорректное состояние стека при вычислении выражения (VM)"),
        ERROR_ENTRY(406, "Ошибка ввода-вывода во время выполнения"),
        ERROR_ENTRY(407, "Недопустимое значение аргумента стандартной функции"),
        ERROR_ENTRY(408, "Ошибка генерации целевого кода: неподдерживаемая операция"),
        ERROR_ENTRY(409, "Ошибка генерации целевого кода: незакрытый блок ветвления или цикла"),
        ERROR_ENTRY(410, "Ошибка построения ОПЗ: некорректное арифметическое или логическое выражение"),
        ERROR_ENTRY(411, "Ошибка построения ОПЗ: некорректное индексное выражение массива"),
        ERROR_ENTRY(412, "Ошибка построения ОПЗ: некорректное условие в операторе if или loop"),
        ERROR_ENTRY(413, "Ошибка построения ОПЗ: нарушен баланс скобок или аргументов функции"),
        ERROR_ENTRY(414, "Ошибка выполнения: превышен лимит инструкций (возможен бесконечный цикл)"), 
        ERROR_ENTRY_NODEF(415), ERROR_ENTRY_NODEF(416),
        ERROR_ENTRY_NODEF(417), ERROR_ENTRY_NODEF(418), ERROR_ENTRY_NODEF(419),
        ERROR_ENTRY_NODEF10(420), ERROR_ENTRY_NODEF10(430), ERROR_ENTRY_NODEF10(440),
        ERROR_ENTRY_NODEF10(450), ERROR_ENTRY_NODEF10(460), ERROR_ENTRY_NODEF10(470), ERROR_ENTRY_NODEF10(480), ERROR_ENTRY_NODEF10(490),

        ERROR_ENTRY_NODEF100(500),
        ERROR_ENTRY_NODEF100(600),
        ERROR_ENTRY_NODEF100(700),
        ERROR_ENTRY_NODEF100(800),
        ERROR_ENTRY_NODEF100(900)
    };

    ERROR geterror(int id)
    {
        if (id > 0 && id < ERROR_MAX_ENTRY)
        {
            return errors[id];
        }
        return errors[0];
    }

    ERROR geterrorin(int id, int line, int col)
    {
        ERROR err;

        if (id > 0 && id < ERROR_MAX_ENTRY)
        {
            err = errors[id];
        }
        else
        {
            err = errors[0];
        }

        err.inext.col = (short)col;
        err.inext.line = (short)line;
        return err;
    }
}