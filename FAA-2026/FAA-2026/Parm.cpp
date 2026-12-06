#include "Parm.h"
#include "Error.h"

#include <cwchar>

namespace Parm
{
	PARM getparm(int argc, wchar_t* argv[]) {
		bool isIN = false;
		bool isOUT = false;
		bool isLOG = false;
		PARM p;

		for (int i = 1; i < argc; i++) { // argv[0] - имя программы
			if (!argv[i]) {
				continue;
			}

			if (std::wcslen(argv[i]) >= PARM_MAX_SIZE) {
				throw ERROR_THROW(104); // Ошибка: "Превышена длина входного параметра
			}

			if (wcsstr(argv[i], PARM_IN) == argv[i]) {
				const wchar_t* val = argv[i] + std::wcslen(PARM_IN);
				if (*val == L'\0') {
					throw ERROR_THROW(100); // // Ошибка: Параметр -in должен быть задан
				}

				wcscpy_s(p.in, PARM_MAX_SIZE, val);
				isIN = 1;
			}
			else if (wcsstr(argv[i], PARM_OUT) == argv[i]) {
				wcscpy_s(p.out, PARM_MAX_SIZE, argv[i] + std::wcslen(PARM_OUT));
				isOUT = 1;
			}
			else if (wcsstr(argv[i], PARM_LOG) == argv[i]) {
				wcscpy_s(p.log, PARM_MAX_SIZE, argv[i] + std::wcslen(PARM_LOG));
				isLOG = 1;
			}
		}

		if (!isIN) {
			throw ERROR_THROW(100); // Ошибка: Параметр -in должен быть задан
		}

		if (!isOUT) {
			if (std::wcslen(p.in) + std::wcslen(PARM_OUT_DEFAULT_EXT) >= PARM_MAX_SIZE) {
				throw ERROR_THROW(104); // Ошибка: "Превышена длина входного параметра
			}
			wcscpy_s(p.out, PARM_MAX_SIZE, p.in);
			wcscat_s(p.out, PARM_MAX_SIZE, PARM_OUT_DEFAULT_EXT);
		}

		if (!isLOG) {
			if (std::wcslen(p.in) + std::wcslen(PARM_LOG_DEFAULT_EXT) >= PARM_MAX_SIZE) {
				throw ERROR_THROW(104); // Ошибка: "Превышена длина входного параметра
			}
			wcscpy_s(p.log, PARM_MAX_SIZE, p.in);
			wcscat_s(p.log, PARM_MAX_SIZE, PARM_LOG_DEFAULT_EXT);
		}

		return p;
	}
};