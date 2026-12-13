#include "Parm.h"
#include "Error.h"

#include <cwchar>

namespace Parm {

    PARM getparm(int argc, wchar_t* argv[]) {
        bool is_IN = false;
        bool is_OUT = false;
        bool is_LOG = false;
        PARM p;

        for (int i = 1; i < argc; i++) {
            if (!argv[i]) {
                continue;
            }

            if (std::wcslen(argv[i]) >= PARM_MAX_SIZE) {
                throw ERROR_THROW(104); // Ошибка 104: Превышена длина входного параметра
            }

            if (wcsstr(argv[i], PARM_IN) == argv[i]) {
                const wchar_t* val = argv[i] + std::wcslen(PARM_IN);

                if (*val == L'\0') {
                    throw ERROR_THROW(100); // Ошибка 100: Параметр -in должен быть задан
                }

                wcscpy_s(p.in, PARM_MAX_SIZE, val);
                is_IN = 1;
            }
            else if (wcsstr(argv[i], PARM_OUT) == argv[i]) {
                wcscpy_s(p.out, PARM_MAX_SIZE, argv[i] + std::wcslen(PARM_OUT));
                is_OUT = 1;
            }
            else if (wcsstr(argv[i], PARM_LOG) == argv[i]) {
                wcscpy_s(p.log, PARM_MAX_SIZE, argv[i] + std::wcslen(PARM_LOG));
                is_LOG = 1;
            }
            else if (std::wcscmp(argv[i], PARM_MFST) == 0) {
                p.show_mfst = true;
            }
            else if (std::wcscmp(argv[i], PARM_LT) == 0) {
                p.show_lt = true;
            }
            else if (std::wcscmp(argv[i], PARM_IT) == 0) {
                p.show_it = true;
            }
            else if (std::wcscmp(argv[i], PARM_DIS) == 0) {
                p.show_dis = true;
            }
        }

        if (!is_IN) {
            throw ERROR_THROW(100); // Ошибка 100: Параметр -in должен быть задан
        }

        if (!is_OUT) {
            if (std::wcslen(p.in) + std::wcslen(PARM_OUT_DEFAULT_EXT) >= PARM_MAX_SIZE) {
                throw ERROR_THROW(104); // Ошибка 104: Превышена длина входного параметра
            }

            wcscpy_s(p.out, PARM_MAX_SIZE, p.in);
            wcscat_s(p.out, PARM_MAX_SIZE, PARM_OUT_DEFAULT_EXT);
        }

        if (!is_LOG) {
            if (std::wcslen(p.in) + std::wcslen(PARM_LOG_DEFAULT_EXT) >= PARM_MAX_SIZE) {
                throw ERROR_THROW(104); // Ошибка 104: Превышена длина входного параметра
            }

            wcscpy_s(p.log, PARM_MAX_SIZE, p.in);
            wcscat_s(p.log, PARM_MAX_SIZE, PARM_LOG_DEFAULT_EXT);
        }

        if (_wcsicmp(p.in, p.out) == 0 || _wcsicmp(p.in, p.log) == 0) {
            throw ERROR_THROW(123); // Ошибка 123: -out и -log не должны совпадать с -in
        }

        return p;
    }

}
