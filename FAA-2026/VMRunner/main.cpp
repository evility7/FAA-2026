#include <iostream>
#include "VM.h"
#include "Error.h"

int wmain(int argc, wchar_t* argv[]) {
    if (argc < 2) {
        std::wcerr << L"Usage: VMRunner.exe <path_to_file.bin>\n";
        return 1;
    }

    try {
        VM::RunFile(argv[1]);
        return 0;
    }
    catch (const Error::ERROR& e) {
        std::cerr << "Error " << e.id << ": " << e.message << "\n";
        return e.id;
    }
}
