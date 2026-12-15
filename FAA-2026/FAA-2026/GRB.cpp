#include "GRB.h"
#include <cstdarg>
#include <cstring>
#include <string>

#define GRB_ERROR_SERIES 200
namespace GRB
{
#define NS(n) Rule::Chain::N(n)
#define TS(n) Rule::Chain::T(n)

	Greibach greibach(NS('S'), TS('$'),	// стартовый символ, дно стека
		11,
		Rule(NS('S'), GRB_ERROR_SERIES + 0,	// 200: Неверная структура программы: ожидаются объявления function и блок START; ... END;
			3,	// S -> fTS | a;Bb; | a;b;
			Rule::Chain(3, TS('f'), NS('T'), NS('S')),
			Rule::Chain(5, TS('a'), TS(';'), NS('B'), TS('b'), TS(';')),
			Rule::Chain(4, TS('a'), TS(';'), TS('b'), TS(';'))
		),
		Rule(NS('B'), GRB_ERROR_SERIES + 1,	// 201: Некорректная инструкция в теле программы, функции или управляющей конструкции
			18,  // B -> sDB | sD | wLB | wL | u(EcE)hAeA;B | u(EcE)hAeA; | uIB | uI | pE;B | pE; | qi;B | qi; | rE;B | rE; | i(W);B | i(W); | i();B | i();
			Rule::Chain(3, TS('s'), NS('D'), NS('B')),
			Rule::Chain(2, TS('s'), NS('D')),
			Rule::Chain(3, TS('w'), NS('L'), NS('B')),
			Rule::Chain(2, TS('w'), NS('L')),
			Rule::Chain(12, TS('u'), TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS('h'), NS('A'), TS('e'), NS('A'), TS(';'), NS('B')),
			Rule::Chain(11, TS('u'), TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS('h'), NS('A'), TS('e'), NS('A'), TS(';')),
			Rule::Chain(3, TS('u'), NS('I'), NS('B')),
			Rule::Chain(2, TS('u'), NS('I')),
			Rule::Chain(4, TS('p'), NS('E'), TS(';'), NS('B')),
			Rule::Chain(3, TS('p'), NS('E'), TS(';')),
			Rule::Chain(4, TS('q'), TS('i'), TS(';'), NS('B')),
			Rule::Chain(3, TS('q'), TS('i'), TS(';')),
			Rule::Chain(4, TS('r'), NS('E'), TS(';'), NS('B')),
			Rule::Chain(3, TS('r'), NS('E'), TS(';')),
			Rule::Chain(6, TS('i'), TS('('), NS('W'), TS(')'), TS(';'), NS('B')),
			Rule::Chain(5, TS('i'), TS('('), NS('W'), TS(')'), TS(';')),
			Rule::Chain(5, TS('i'), TS('('), TS(')'), TS(';'), NS('B')),
			Rule::Chain(4, TS('i'), TS('('), TS(')'), TS(';'))
		),
		Rule(NS('A'), GRB_ERROR_SERIES + 5,	// 205: Некорректный синтаксис условного оператора if
			7,	// A -> si[E]=E | si=E | pE | qi | rE | i(W) | i()
			Rule::Chain(7, TS('s'), TS('i'), TS('['), NS('E'), TS(']'), TS('='), NS('E')),
			Rule::Chain(4, TS('s'), TS('i'), TS('='), NS('E')),
			Rule::Chain(2, TS('p'), NS('E')),
			Rule::Chain(2, TS('q'), TS('i')),
			Rule::Chain(2, TS('r'), NS('E')),
			Rule::Chain(4, TS('i'), TS('('), NS('W'), TS(')')),
			Rule::Chain(3, TS('i'), TS('('), TS(')'))
		),
		Rule(NS('D'), GRB_ERROR_SERIES + 2,	// 202: Некорректный синтаксис инструкции объявления или присваивания set
			5,	// D -> t[l]i; | ti=E; | ti; | i[E]=E; | i=E;
			Rule::Chain(6, TS('t'), TS('['), TS('l'), TS(']'), TS('i'), TS(';')),
			Rule::Chain(5, TS('t'), TS('i'), TS('='), NS('E'), TS(';')),
			Rule::Chain(3, TS('t'), TS('i'), TS(';')),
			Rule::Chain(7, TS('i'), TS('['), NS('E'), TS(']'), TS('='), NS('E'), TS(';')),
			Rule::Chain(4, TS('i'), TS('='), NS('E'), TS(';'))
		),
		Rule(NS('T'), GRB_ERROR_SERIES + 3,	// 203: Некорректный заголовок или тело функции
			4,	// T -> ti(P):Bn; | ti():Bn; | ti(P):n; | ti():n;
			Rule::Chain(9, TS('t'), TS('i'), TS('('), NS('P'), TS(')'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(8, TS('t'), TS('i'), TS('('), TS(')'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(8, TS('t'), TS('i'), TS('('), NS('P'), TS(')'), TS(':'), TS('n'), TS(';')),
			Rule::Chain(7, TS('t'), TS('i'), TS('('), TS(')'), TS(':'), TS('n'), TS(';'))
		),
		Rule(NS('L'), GRB_ERROR_SERIES + 4,	// 204: Некорректный синтаксис цикла
			2,	// L -> (EcE):Bn; | (EcE):n;
			Rule::Chain(9, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(8, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), TS('n'), TS(';'))
		),
		Rule(NS('I'), GRB_ERROR_SERIES + 5,	// 205: Некорректный синтаксис условного оператора if
			6,	// I -> (EcE):Be:Bn; | (EcE):e:Bn; | (EcE):Be:n; | (EcE):e:n; | (EcE):Bn; | (EcE):n;
			Rule::Chain(12, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), NS('B'), TS('e'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(11, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), TS('e'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(11, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), NS('B'), TS('e'), TS(':'), TS('n'), TS(';')),
			Rule::Chain(10, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), TS('e'), TS(':'), TS('n'), TS(';')),
			Rule::Chain(9, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), NS('B'), TS('n'), TS(';')),
			Rule::Chain(8, TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS(':'), TS('n'), TS(';'))
		),
		Rule(NS('E'), GRB_ERROR_SERIES + 6,	// 206: Синтаксическая ошибка в выражении
			19,	// E -> u(EcE)hEeE | i(W)M | i(W) | i()M | i() | i[E]M | i[E] | iM | i | lM | l | (E)M | (E) | -iM | -i | -lM | -l | -(E)M | -(E)
			Rule::Chain(10, TS('u'), TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS('h'), NS('E'), TS('e'), NS('E')),
			Rule::Chain(5, TS('i'), TS('('), NS('W'), TS(')'), NS('M')),
			Rule::Chain(4, TS('i'), TS('('), NS('W'), TS(')')),
			Rule::Chain(4, TS('i'), TS('('), TS(')'), NS('M')),
			Rule::Chain(3, TS('i'), TS('('), TS(')')),
			Rule::Chain(5, TS('i'), TS('['), NS('E'), TS(']'), NS('M')),
			Rule::Chain(4, TS('i'), TS('['), NS('E'), TS(']')),
			Rule::Chain(2, TS('i'), NS('M')),
			Rule::Chain(1, TS('i')),
			Rule::Chain(2, TS('l'), NS('M')),
			Rule::Chain(1, TS('l')),
			Rule::Chain(4, TS('('), NS('E'), TS(')'), NS('M')),
			Rule::Chain(3, TS('('), NS('E'), TS(')')),
			Rule::Chain(3, TS('-'), TS('i'), NS('M')),
			Rule::Chain(2, TS('-'), TS('i')),
			Rule::Chain(3, TS('-'), TS('l'), NS('M')),
			Rule::Chain(2, TS('-'), TS('l')),
			Rule::Chain(5, TS('-'), TS('('), NS('E'), TS(')'), NS('M')),
			Rule::Chain(4, TS('-'), TS('('), NS('E'), TS(')'))
		),
		Rule(NS('M'), GRB_ERROR_SERIES + 6,	// 206: Синтаксическая ошибка в выражении
			4,	// M -> vEM | vE | -EM | -E
			Rule::Chain(3, TS('v'), NS('E'), NS('M')),
			Rule::Chain(2, TS('v'), NS('E')),
			Rule::Chain(3, TS('-'), NS('E'), NS('M')),
			Rule::Chain(2, TS('-'), NS('E'))
		),
		Rule(NS('P'), GRB_ERROR_SERIES + 7,	// 207: Некорректный список параметров при объявлении функции
			4,	// P -> t[]i,P | t[]i | ti,P | ti
			Rule::Chain(6, TS('t'), TS('['), TS(']'), TS('i'), TS(','), NS('P')),
			Rule::Chain(4, TS('t'), TS('['), TS(']'), TS('i')),
			Rule::Chain(4, TS('t'), TS('i'), TS(','), NS('P')),
			Rule::Chain(2, TS('t'), TS('i'))
		),
		Rule(NS('W'), GRB_ERROR_SERIES + 8,	// 208: Некорректный список аргументов при вызове функции
			38,
			Rule::Chain(12, TS('u'), TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS('h'), NS('E'), TS('e'), NS('E'), TS(','), NS('W')),
			Rule::Chain(10, TS('u'), TS('('), NS('E'), TS('c'), NS('E'), TS(')'), TS('h'), NS('E'), TS('e'), NS('E')),
			Rule::Chain(7, TS('i'), TS('('), NS('W'), TS(')'), NS('M'), TS(','), NS('W')),
			Rule::Chain(5, TS('i'), TS('('), NS('W'), TS(')'), NS('M')),
			Rule::Chain(6, TS('i'), TS('('), NS('W'), TS(')'), TS(','), NS('W')),
			Rule::Chain(4, TS('i'), TS('('), NS('W'), TS(')')),
			Rule::Chain(6, TS('i'), TS('('), TS(')'), NS('M'), TS(','), NS('W')),
			Rule::Chain(4, TS('i'), TS('('), TS(')'), NS('M')),
			Rule::Chain(5, TS('i'), TS('('), TS(')'), TS(','), NS('W')),
			Rule::Chain(3, TS('i'), TS('('), TS(')')),
			Rule::Chain(7, TS('i'), TS('['), NS('E'), TS(']'), NS('M'), TS(','), NS('W')),
			Rule::Chain(5, TS('i'), TS('['), NS('E'), TS(']'), NS('M')),
			Rule::Chain(6, TS('i'), TS('['), NS('E'), TS(']'), TS(','), NS('W')),
			Rule::Chain(4, TS('i'), TS('['), NS('E'), TS(']')),
			Rule::Chain(4, TS('i'), NS('M'), TS(','), NS('W')),
			Rule::Chain(2, TS('i'), NS('M')),
			Rule::Chain(3, TS('i'), TS(','), NS('W')),
			Rule::Chain(1, TS('i')),
			Rule::Chain(4, TS('l'), NS('M'), TS(','), NS('W')),
			Rule::Chain(2, TS('l'), NS('M')),
			Rule::Chain(3, TS('l'), TS(','), NS('W')),
			Rule::Chain(1, TS('l')),
			Rule::Chain(6, TS('('), NS('E'), TS(')'), NS('M'), TS(','), NS('W')),
			Rule::Chain(4, TS('('), NS('E'), TS(')'), NS('M')),
			Rule::Chain(5, TS('('), NS('E'), TS(')'), TS(','), NS('W')),
			Rule::Chain(3, TS('('), NS('E'), TS(')')),
			Rule::Chain(5, TS('-'), TS('i'), NS('M'), TS(','), NS('W')),
			Rule::Chain(3, TS('-'), TS('i'), NS('M')),
			Rule::Chain(4, TS('-'), TS('i'), TS(','), NS('W')),
			Rule::Chain(2, TS('-'), TS('i')),
			Rule::Chain(5, TS('-'), TS('l'), NS('M'), TS(','), NS('W')),
			Rule::Chain(3, TS('-'), TS('l'), NS('M')),
			Rule::Chain(4, TS('-'), TS('l'), TS(','), NS('W')),
			Rule::Chain(2, TS('-'), TS('l')),
			Rule::Chain(7, TS('-'), TS('('), NS('E'), TS(')'), NS('M'), TS(','), NS('W')),
			Rule::Chain(5, TS('-'), TS('('), NS('E'), TS(')'), NS('M')),
			Rule::Chain(6, TS('-'), TS('('), NS('E'), TS(')'), TS(','), NS('W')),
			Rule::Chain(4, TS('-'), TS('('), NS('E'), TS(')'))
			)
		);

	Rule::Chain::Chain(short psize, GRBALPHABET s, ...) {
		size = psize;
		nt = new GRBALPHABET[size];
		nt[0] = s;

		va_list p;
		va_start(p, s);

		for (int i = 1; i < size; i++) {
			nt[i] = GRBALPHABET(va_arg(p, int));
		}

		va_end(p);
	}

	Rule::Rule(GRBALPHABET pnn, int piderror, short psize, Chain c, ...) {
		nn = pnn;
		iderror = piderror;
		size = psize;

		chains = new Chain[size];
		chains[0] = c;

		va_list p;
		va_start(p, c);

		for (int i = 1; i < size; i++) {
			chains[i] = va_arg(p, Chain);
		}

		va_end(p);
	}

	Greibach::Greibach(GRBALPHABET pstartN, GRBALPHABET pstbottomT, short psize, Rule r, ...) {
		size = psize;
		startN = pstartN;
		stbottomT = pstbottomT;
		rules = new Rule[size];
		rules[0] = r;

		va_list p;
		va_start(p, r);

		for (int i = 1; i < size; i++) {
			rules[i] = va_arg(p, Rule);
		}

		va_end(p);
	}

	char* Rule::Chain::getCChain(char* b) {
		for (int i = 0; i < size; i++) {
			b[i] = Chain::alphabet_to_char(nt[i]);
		}

		b[size] = '\0';
		return b;
	}

	char* Rule::getCRule(char* b, short nchain) {
		char bchain[200];

		b[0] = Chain::alphabet_to_char(nn);
		b[1] = '-';
		b[2] = '>';
		b[3] = '\0';

		if (nchain >= 0 && nchain < size) {
			chains[nchain].getCChain(bchain);
			strcat_s(b, 205, bchain);
		}

		return b;
	}

	short Rule::getNextChain(GRBALPHABET t, Rule::Chain& pchain, short j) {
		short result = -1;

		for (int i = j + 1; i < size; i++) {
			if (chains[i].size > 0 && chains[i].nt[0] == t) {
				pchain = chains[i];
				result = (short)i;
				break;
			}
		}

		return result;
	}

	short Greibach::getRule(GRBALPHABET pnn, Rule& prule) {
		short result = -1;

		for (int i = 0; i < size; i++) {
			if (rules[i].size > 0 && rules[i].nn == pnn) {
				result = (short)i;
				prule = rules[i];
				break;
			}
		}

		return result;
	}

	Rule Greibach::getRule(short n) {
		Rule result;

		if (n >= 0 && n < size) {
			result = rules[n];
		}

		return result;
	}

	Greibach getGreibach() {
		return greibach;
	}
}