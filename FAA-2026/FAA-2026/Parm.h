#pragma once
#include <tchar.h>

#define PARM_IN   L"-in:"
#define PARM_OUT  L"-out:"
#define PARM_LOG  L"-log:"

#define PARM_MFST L"-mfst"   // вывод дерева разбора MFST
#define PARM_LT   L"-lt"     // таблица лексем до и после ОПЗ в 2 столбца
#define PARM_IT   L"-it"     // таблица идентификаторов
#define PARM_DIS  L"-dis"    // дизассемблер байт-кода

#define PARM_MAX_SIZE 300
#define PARM_OUT_DEFAULT_EXT L".out"
#define PARM_LOG_DEFAULT_EXT L".log"

namespace Parm
{
    struct PARM
    {
        wchar_t in[PARM_MAX_SIZE];
        wchar_t out[PARM_MAX_SIZE];
        wchar_t log[PARM_MAX_SIZE];

        bool show_mfst = false;
        bool show_lt = false;
        bool show_it = false;
        bool show_dis = false;
    };

    PARM getparm(int argc, _TCHAR* argv[]);
}
