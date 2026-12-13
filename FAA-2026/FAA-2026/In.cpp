#include "In.h"
#include "Error.h"

#include <fstream>

namespace In {

    bool isAllowedInStrLiteral(unsigned char ch) {
        static const int rule[256] = IN_CODE_TABLE;

        if (rule[int(ch)] != IN::T) {
            return false;
        }

        return ch != '\'' && ch != '\n' && ch != '\r';
    }

    IN getin(wchar_t infile[]) {
        unsigned char ch;
        int rule[256] = IN_CODE_TABLE;

        IN out_struct;
        out_struct.size = 0;
        out_struct.ignor = 0;
        out_struct.lines = 1;
        out_struct.text = new unsigned char[IN_MAX_LEN_TEXT + 1];

        int col = 0;

        std::ifstream file(infile, std::ios::binary);

        if (!file.is_open()) {
            delete[] out_struct.text;
            throw ERROR_THROW(110); // Ошибка 110: Ошибка при открытии файла с исходным кодом (-in)
        }

        while (file.get((char&)ch)) {
            int code = (int)ch;
            col++;

            switch (rule[code]) {
            case IN::F: {
                delete[] out_struct.text;
                file.close();

                if (code < 32 || code == 127) {
                    throw ERROR_THROW_IN(122, out_struct.lines, col); // Ошибка 122: Недопустимый управляющий символ в исходном коде
                }

                throw ERROR_THROW_IN(111, out_struct.lines, col); // Ошибка 111: Недопустимый символ в исходном коде
            }

            case IN::I: {
                if (code != 13) {
                    out_struct.ignor++;
                }

                continue;
            }

            case IN::T: {
                break;
            }

            default: {
                ch = (unsigned char)rule[code];
                break;
            }
            }

            if (out_struct.size >= IN_MAX_LEN_TEXT) {
                delete[] out_struct.text;
                file.close();
                throw ERROR_THROW(113); // Ошибка 113: Превышен максимальный размер исходного кода (максимум 1048576 байт / 1 МБ)
            }

            out_struct.text[out_struct.size] = ch;
            out_struct.size++;

            if (ch == IN_CODE_ENDL) {
                out_struct.lines++;
                col = 0;
            }
        }

        file.close();

        if (out_struct.size == 0) {
            out_struct.lines = 0;
        }

        out_struct.text[out_struct.size] = '\0';

        return out_struct;
    }

}
