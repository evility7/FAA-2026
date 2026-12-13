#include "FST.h"
#include "In.h"

#include <cstdarg>
#include <cstring>

namespace FST {

    RELATION::RELATION(char c, short n) {
        symbol = c;
        nnode = n;
    }

    NODE::NODE() {
        n_relation = 0;
        relations = nullptr;
    }

    NODE::NODE(short n, RELATION rel, ...) {
        n_relation = (n > 0) ? n : 0;
        relations = (n_relation > 0) ? new RELATION[n_relation] : nullptr;

        if (n_relation > 0) {
            relations[0] = rel;
            va_list args;
            va_start(args, rel);

            for (short i = 1; i < n_relation; i++) {
                relations[i] = va_arg(args, RELATION);
            }
            va_end(args);
        }
    }

    NODE::NODE(const NODE& other) {
        n_relation = (other.n_relation > 0 && other.relations != nullptr) ? other.n_relation : 0;
        relations = (n_relation > 0) ? new RELATION[n_relation] : nullptr;

        if (relations != nullptr && other.relations != nullptr) {
            for (short i = 0; i < n_relation; i++) {
                relations[i] = other.relations[i];
            }
        }
    }

    NODE& NODE::operator=(const NODE& other) {
        if (this == &other) {
            return *this;
        }

        delete[] relations;
        n_relation = (other.n_relation > 0 && other.relations != nullptr) ? other.n_relation : 0;
        relations = (n_relation > 0) ? new RELATION[n_relation] : nullptr;
        if (relations != nullptr && other.relations != nullptr) {
            for (short i = 0; i < n_relation; i++) {
                relations[i] = other.relations[i];
            }
        }
        return *this;
    }


    NODE::~NODE() {
        delete[] relations;
        relations = nullptr;
    }

    FST::FST(const char* s, short ns, NODE n, ...) {
        string = s;
        position = 0;
        nstates = (ns > 0) ? ns : 0;
        nodes = (nstates > 0) ? new NODE[nstates] : nullptr;
        rstates = (nstates > 0) ? new short[nstates] : nullptr;

        if (nstates > 0) {
            nodes[0] = n;
            va_list args;
            va_start(args, n);
            for (short i = 1; i < nstates; i++) {
                nodes[i] = va_arg(args, NODE);
            }
            va_end(args);
        }
        for (short i = 0; i < nstates; i++) {
            rstates[i] = -1;
        }
    }

    FST::FST(const FST& other) {
        string = other.string;
        position = other.position;
        nstates = other.nstates;
        nodes = (nstates > 0 && other.nodes) ? new NODE[nstates] : nullptr;
        rstates = (nstates > 0 && other.rstates) ? new short[nstates] : nullptr;

        for (short i = 0; i < nstates; i++) {
            if (nodes) {
                nodes[i] = other.nodes[i];
            }
            if (rstates) {
                rstates[i] = other.rstates[i];
            }
        }
    }

    FST& FST::operator=(const FST& other) {
        if (this == &other) {
            return *this;
        }

        delete[] nodes;
        delete[] rstates;

        string = other.string;
        position = other.position;
        nstates = other.nstates;
        nodes = (nstates > 0 && other.nodes) ? new NODE[nstates] : nullptr;
        rstates = (nstates > 0 && other.rstates) ? new short[nstates] : nullptr;

        for (short i = 0; i < nstates; i++) {
            if (nodes) {
                nodes[i] = other.nodes[i];
            }
            if (rstates) {
                rstates[i] = other.rstates[i];
            }
        }
        return *this;
    }

    FST::~FST() {
        delete[] nodes;
        delete[] rstates;
        nodes = nullptr;
        rstates = nullptr;
    }

    bool execute(FST& fst) {
        if (!fst.string || fst.nstates <= 0 || !fst.nodes || !fst.rstates) {
            return false;
        }

        fst.position = 0;
        for (short i = 0; i < fst.nstates; i++) {
            fst.rstates[i] = -1;
        }
        fst.rstates[0] = 0;

        short* collection_node = new short[fst.nstates];
        short str_len = short(strlen(fst.string));

        while (fst.position < str_len) {
            char symbol = fst.string[fst.position];

            for (short i = 0; i < fst.nstates; i++) {
                collection_node[i] = -1;
            }

            for (short i = 0; i < fst.nstates; i++) {
                if (fst.rstates[i] == fst.position) {
                    for (short j = 0; j < fst.nodes[i].n_relation; j++) {
                        if (fst.nodes[i].relations[j].symbol == symbol) {
                            collection_node[fst.nodes[i].relations[j].nnode] = fst.position + 1;
                        }
                    }
                }
            }

            bool there_is_way = false;
            for (short i = 0; i < fst.nstates; i++) {
                fst.rstates[i] = collection_node[i];
                if (collection_node[i] != -1) {
                    there_is_way = true;
                }
            }

            if (!there_is_way) {
                delete[] collection_node;
                return false;
            }
            fst.position++;
        }

        delete[] collection_node;
        return (fst.rstates[fst.nstates - 1] == str_len);
    }

    FST getFstStart(const char* str) {
        return FST(str, 6,
            NODE(1, RELATION('S', 1)),
            NODE(1, RELATION('T', 2)),
            NODE(1, RELATION('A', 3)),
            NODE(1, RELATION('R', 4)),
            NODE(1, RELATION('T', 5)),
            NODE()
        );
    }

    FST getFstEndProg(const char* str) {
        return FST(str, 4,
            NODE(1, RELATION('E', 1)),
            NODE(1, RELATION('N', 2)),
            NODE(1, RELATION('D', 3)),
            NODE()
        );
    }

    FST getFstSet(const char* str) {
        return FST(str, 4,
            NODE(1, RELATION('s', 1)),
            NODE(1, RELATION('e', 2)),
            NODE(1, RELATION('t', 3)),
            NODE()
        );
    }

    FST getFstFunction(const char* str) {
        return FST(str, 9,
            NODE(1, RELATION('f', 1)),
            NODE(1, RELATION('u', 2)),
            NODE(1, RELATION('n', 3)),
            NODE(1, RELATION('c', 4)),
            NODE(1, RELATION('t', 5)),
            NODE(1, RELATION('i', 6)),
            NODE(1, RELATION('o', 7)),
            NODE(1, RELATION('n', 8)),
            NODE()
        );
    }

    FST getFstReturn(const char* str) {
        return FST(str, 7,
            NODE(1, RELATION('r', 1)),
            NODE(1, RELATION('e', 2)),
            NODE(1, RELATION('t', 3)),
            NODE(1, RELATION('u', 4)),
            NODE(1, RELATION('r', 5)),
            NODE(1, RELATION('n', 6)),
            NODE()
        );
    }

    FST getFstLoop(const char* str) {
        return FST(str, 5,
            NODE(1, RELATION('l', 1)),
            NODE(1, RELATION('o', 2)),
            NODE(1, RELATION('o', 3)),
            NODE(1, RELATION('p', 4)),
            NODE()
        );
    }

    FST getFstIf(const char* str) {
        return FST(str, 3,
            NODE(1, RELATION('i', 1)),
            NODE(1, RELATION('f', 2)),
            NODE()
        );
    }

    FST getFstThen(const char* str) {
        return FST(str, 5,
            NODE(1, RELATION('t', 1)),
            NODE(1, RELATION('h', 2)),
            NODE(1, RELATION('e', 3)),
            NODE(1, RELATION('n', 4)),
            NODE()
        );
    }

    FST getFstElse(const char* str) {
        return FST(str, 5,
            NODE(1, RELATION('e', 1)),
            NODE(1, RELATION('l', 2)),
            NODE(1, RELATION('s', 3)),
            NODE(1, RELATION('e', 4)),
            NODE()
        );
    }

    FST getFstEndBlock(const char* str) {
        return FST(str, 4,
            NODE(1, RELATION('e', 1)),
            NODE(1, RELATION('n', 2)),
            NODE(1, RELATION('d', 3)),
            NODE()
        );
    }

    FST getFstPrint(const char* str) {
        return FST(str, 6,
            NODE(1, RELATION('p', 1)),
            NODE(1, RELATION('r', 2)),
            NODE(1, RELATION('i', 3)),
            NODE(1, RELATION('n', 4)),
            NODE(1, RELATION('t', 5)),
            NODE()
        );
    }

    FST getFstInput(const char* str) {
        return FST(str, 6,
            NODE(1, RELATION('i', 1)),
            NODE(1, RELATION('n', 2)),
            NODE(1, RELATION('p', 3)),
            NODE(1, RELATION('u', 4)),
            NODE(1, RELATION('t', 5)),
            NODE()
        );
    }

    FST getFstInt(const char* str) {
        return FST(str, 4,
            NODE(1, RELATION('i', 1)),
            NODE(1, RELATION('n', 2)),
            NODE(1, RELATION('t', 3)),
            NODE()
        );
    }

    FST getFstStr(const char* str) {
        return FST(str, 4,
            NODE(1, RELATION('s', 1)),
            NODE(1, RELATION('t', 2)),
            NODE(1, RELATION('r', 3)),
            NODE()
        );
    }

    FST getFstEq(const char* str) {
        return FST(str, 3,
            NODE(1, RELATION('=', 1)),
            NODE(1, RELATION('=', 2)),
            NODE()
        );
    }

    FST getFstNeq(const char* str) {
        return FST(str, 3,
            NODE(1, RELATION('!', 1)),
            NODE(1, RELATION('=', 2)),
            NODE()
        );
    }

    // Литералы и идентификаторы

    FST getFstDecLiteral(const char* str) {
        return FST(str, 2,
            NODE(10,
                RELATION('0', 1),
                RELATION('1', 1), RELATION('2', 1), RELATION('3', 1), RELATION('4', 1),
                RELATION('5', 1), RELATION('6', 1), RELATION('7', 1), RELATION('8', 1), RELATION('9', 1)),
            NODE(10,
                RELATION('0', 1), RELATION('1', 1), RELATION('2', 1), RELATION('3', 1), RELATION('4', 1),
                RELATION('5', 1), RELATION('6', 1), RELATION('7', 1), RELATION('8', 1), RELATION('9', 1))
        );
    }

    FST getFstOctLiteral(const char* str) {
        return FST(str, 4,
            NODE(8,
                RELATION('0', 1), RELATION('1', 1), RELATION('2', 1), RELATION('3', 1),
                RELATION('4', 1), RELATION('5', 1), RELATION('6', 1), RELATION('7', 1)),
            NODE(10,
                RELATION('0', 1), RELATION('1', 1), RELATION('2', 1), RELATION('3', 1),
                RELATION('4', 1), RELATION('5', 1), RELATION('6', 1), RELATION('7', 1),
                RELATION('x', 2), RELATION('X', 2)),
            NODE(1, RELATION('0', 3)),
            NODE()
        );
    }

    FST getFstStrLiteral(const char* str) {
        char allowed[256];
        int allowed_counter = 0;

        for (int code = 0; code < 256; ++code) {
            unsigned char ch = (unsigned char) code;

            if (In::isAllowedInStrLiteral(ch)) {
                allowed[allowed_counter++] = ch;
            }
        }

        NODE str_lit_body;
        str_lit_body.n_relation = short(allowed_counter + 1);
        str_lit_body.relations = new RELATION[str_lit_body.n_relation];

        for (int i = 0; i < allowed_counter; i++) {
            str_lit_body.relations[i] = RELATION(allowed[i], 1);
        }

        str_lit_body.relations[allowed_counter] = RELATION('\'', 2);

        return FST(str, 3,
            NODE(1,
                RELATION('\'', 1)
            ),
            str_lit_body,
            NODE()
        );
    }

    FST getFstIdent(const char* str) {
        return FST(str, 2,
            NODE(53,
                RELATION('a', 1), RELATION('b', 1), RELATION('c', 1), RELATION('d', 1), RELATION('e', 1),
                RELATION('f', 1), RELATION('g', 1), RELATION('h', 1), RELATION('i', 1), RELATION('j', 1),
                RELATION('k', 1), RELATION('l', 1), RELATION('m', 1), RELATION('n', 1), RELATION('o', 1),
                RELATION('p', 1), RELATION('q', 1), RELATION('r', 1), RELATION('s', 1), RELATION('t', 1),
                RELATION('u', 1), RELATION('v', 1), RELATION('w', 1), RELATION('x', 1), RELATION('y', 1), RELATION('z', 1),
                RELATION('A', 1), RELATION('B', 1), RELATION('C', 1), RELATION('D', 1), RELATION('E', 1),
                RELATION('F', 1), RELATION('G', 1), RELATION('H', 1), RELATION('I', 1), RELATION('J', 1),
                RELATION('K', 1), RELATION('L', 1), RELATION('M', 1), RELATION('N', 1), RELATION('O', 1),
                RELATION('P', 1), RELATION('Q', 1), RELATION('R', 1), RELATION('S', 1), RELATION('T', 1),
                RELATION('U', 1), RELATION('V', 1), RELATION('W', 1), RELATION('X', 1), RELATION('Y', 1), RELATION('Z', 1),
                RELATION('_', 1)
            ),
            NODE(63,
                RELATION('a', 1), RELATION('b', 1), RELATION('c', 1), RELATION('d', 1), RELATION('e', 1),
                RELATION('f', 1), RELATION('g', 1), RELATION('h', 1), RELATION('i', 1), RELATION('j', 1),
                RELATION('k', 1), RELATION('l', 1), RELATION('m', 1), RELATION('n', 1), RELATION('o', 1),
                RELATION('p', 1), RELATION('q', 1), RELATION('r', 1), RELATION('s', 1), RELATION('t', 1),
                RELATION('u', 1), RELATION('v', 1), RELATION('w', 1), RELATION('x', 1), RELATION('y', 1), RELATION('z', 1),
                RELATION('A', 1), RELATION('B', 1), RELATION('C', 1), RELATION('D', 1), RELATION('E', 1),
                RELATION('F', 1), RELATION('G', 1), RELATION('H', 1), RELATION('I', 1), RELATION('J', 1),
                RELATION('K', 1), RELATION('L', 1), RELATION('M', 1), RELATION('N', 1), RELATION('O', 1),
                RELATION('P', 1), RELATION('Q', 1), RELATION('R', 1), RELATION('S', 1), RELATION('T', 1),
                RELATION('U', 1), RELATION('V', 1), RELATION('W', 1), RELATION('X', 1), RELATION('Y', 1), RELATION('Z', 1),
                RELATION('0', 1), RELATION('1', 1), RELATION('2', 1), RELATION('3', 1), RELATION('4', 1),
                RELATION('5', 1), RELATION('6', 1), RELATION('7', 1), RELATION('8', 1), RELATION('9', 1),
                RELATION('_', 1)
            )
        );
    }

    char IdentifySymbol(char c) {
        switch (c) {
        case ',': return ',';
        case ';': return ';';
        case ':': return ':';
        case '(': return '(';
        case ')': return ')';
        case '[': return '[';
        case ']': return ']';
        case '=': return '=';
        case '<':
        case '>': return 'c';
        case '-': return '-';
        case '+':
        case '*':
        case '/':
        case '%': return 'v';
        default: return '\0';
        }
    }

    const FSTRule FST_TABLE[] = {
        { 'a', getFstStart },
        { 'b', getFstEndProg },
        { 's', getFstSet },
        { 'f', getFstFunction },
        { 'r', getFstReturn },
        { 'w', getFstLoop },
        { 'u', getFstIf },
        { 'h', getFstThen },
        { 'e', getFstElse },
        { 'n', getFstEndBlock },
        { 'p', getFstPrint },
        { 'q', getFstInput },
        { 't', getFstInt },
        { 't', getFstStr },
        { 'l', getFstOctLiteral },
        { 'l', getFstDecLiteral },
        { 'i', getFstIdent },
        { 'c', getFstEq },
        { 'c', getFstNeq }
    };

    const size_t FST_TABLE_SIZE = sizeof(FST_TABLE) / sizeof(FST_TABLE[0]);
}