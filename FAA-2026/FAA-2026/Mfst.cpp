#include "Mfst.h"

int FST_TRACE_n = -1;
char rbuf[205], sbuf[1024], lbuf[1024];

namespace MFST {

    MfstState::MfstState() {
        lenta_position = 0;
        nrule = -1;
        nrulechain = -1;
    }

    MfstState::MfstState(short pposition, MFSTSTSTACK pst, short pnrulechain) {
        lenta_position = pposition;
        st = pst;
        nrule = -1;
        nrulechain = pnrulechain;
    }

    MfstState::MfstState(short pposition, MFSTSTSTACK pst, short pnrule, short pnrulechain) {
        lenta_position = pposition;
        st = pst;
        nrule = pnrule;
        nrulechain = pnrulechain;
    }

    Mfst::MfstDiagnosis::MfstDiagnosis() {
        lenta_position = -1;
        rc_step = SURPRISE;
        nrule = -1;
        nrule_chain = -1;
    }

    Mfst::MfstDiagnosis::MfstDiagnosis(short plenta_position, RC_STEP prc_step, short pnrule, short pnrule_chain) {
        lenta_position = plenta_position;
        rc_step = prc_step;
        nrule = pnrule;
        nrule_chain = pnrule_chain;
    }

    Mfst::Mfst() {
        lex = {};
        lenta = 0;
        lenta_size = 0;
        lenta_position = 0;
        nrule = -1;
        nrulechain = -1;
        trace_on = false;
    }

    Mfst::Mfst(Lex::Lex plex, GRB::Greibach pgrebach, bool ptrace_on) {
        grebach = pgrebach;
        lex = plex;
        trace_on = ptrace_on;
        FST_TRACE_n = -1;

        size_t alloc_size = (size_t)lex.lextable.size + 1;
        lenta_size = (short)alloc_size;

        lenta = new GRBALPHABET[alloc_size];

        for (size_t k = 0; k < (size_t)lex.lextable.size; k++) {
            lenta[k] = GRB::Rule::Chain::T(lex.lextable.table[k].lexema[0]);
        }

        lenta_position = 0;
        lenta[alloc_size - 1] = grebach.stbottomT;
        nrule = -1;
        nrulechain = -1;

        st.push(grebach.stbottomT);
        st.push(grebach.startN);
    }

    Mfst::~Mfst() {
        delete[] lenta;
        lenta = nullptr;

        delete[] deducation.nrules;
        deducation.nrules = nullptr;

        delete[] deducation.nrulechains;
        deducation.nrulechains = nullptr;
    }

    char* Mfst::getCSt(char* buf) {
        MFSTSTSTACK temp = st;
        size_t size = temp.size();

        for (size_t i = 0; i < size; i++) {
            buf[i] = GRB::Rule::Chain::alphabet_to_char(temp.top());
            temp.pop();
        }

        buf[size] = '\0';

        return buf;
    }

    char* Mfst::getCLenta(char* buf, short pos, short n) {
        if (pos < 0) {
            pos = 0;
        }

        int end = (pos + n < lenta_size) ? (pos + n) : lenta_size;
        int index_buf = 0;

        for (int i = pos; i < end; i++) {
            buf[index_buf++] = GRB::Rule::Chain::alphabet_to_char(lenta[i]);
        }

        buf[index_buf] = '\0';

        return buf;
    }

    char* Mfst::getDiagnosis(short n, char* buf) {
        buf[0] = '\0';

        if (n >= 0 && n < MFST_DIAGN_NUMBER && diagnosis[n].lenta_position >= 0) {
            int errorId = grebach.getRule(diagnosis[n].nrule).iderror;
            Error::ERROR err = Error::geterror(errorId);

            int err_line = 0;

            if (diagnosis[n].lenta_position < lex.lextable.size) {
                err_line = lex.lextable.table[diagnosis[n].lenta_position].sn;
            }
            else if (lex.lextable.size > 0) {
                err_line = lex.lextable.table[lex.lextable.size - 1].sn;
            }

            sprintf_s(buf, MFST_DIAGN_MAXSIZE, "%d: строка %d, %s",
                err.id, err_line, err.message);
        }

        return buf;
    }

    bool Mfst::savediagnosis(RC_STEP pprc_step) {
        short k = 0;

        while (k < MFST_DIAGN_NUMBER && lenta_position <= diagnosis[k].lenta_position) {
            k++;
        }

        bool result = (k < MFST_DIAGN_NUMBER);

        if (result) {
            diagnosis[k] = MfstDiagnosis(lenta_position, pprc_step, nrule, nrulechain);

            for (short j = k + 1; j < MFST_DIAGN_NUMBER; j++) {
                diagnosis[j].lenta_position = -1;
            }
        }

        return result;
    }

    bool Mfst::savestate() {
        storestate.push(MfstState(lenta_position, st, nrule, nrulechain));
        MFST_TRACE6("SAVESTATE: ", storestate.size())

            return true;
    }

    bool Mfst::reststate() {
        bool result = false;

        if (storestate.size() > 0) {
            MfstState state = storestate.top();
            lenta_position = state.lenta_position;
            st = state.st;
            nrule = state.nrule;
            nrulechain = state.nrulechain;
            storestate.pop();

            MFST_TRACE5("RESSTATE")
                MFST_TRACE2

                result = true;
        }

        return result;
    }

    bool Mfst::push_chain(GRB::Rule::Chain chain) {
        for (int i = chain.size - 1; i >= 0; i--) {
            st.push(chain.nt[i]);
        }

        return true;
    }

    Mfst::RC_STEP Mfst::step() {
        RC_STEP result = SURPRISE;

        if (lenta_position < lenta_size) {
            if (st.empty()) {
                MFST_TRACE4("TS_NOK/NS_NORULECHAIN")
                    savediagnosis(TS_NOK);
                result = reststate() ? TS_NOK : NS_NORULECHAIN;
            }
            else if (GRB::Rule::Chain::isN(st.top())) {
                GRB::Rule rule;

                if ((nrule = grebach.getRule(st.top(), rule)) >= 0) {
                    GRB::Rule::Chain chain;

                    if ((nrulechain = rule.getNextChain(lenta[lenta_position], chain, nrulechain)) >= 0) {
                        MFST_TRACE1

                            savestate();
                        st.pop();
                        push_chain(chain);
                        result = NS_OK;
                        nrulechain = -1;

                        MFST_TRACE2
                    }
                    else {
                        MFST_TRACE4("TNS_NORULECHAIN/NS_NORULE")

                            savediagnosis(NS_NORULECHAIN);
                        result = reststate() ? NS_NORULECHAIN : NS_NORULE;
                    }
                }
                else {
                    result = NS_ERROR;
                }
            }
            else if (st.top() == lenta[lenta_position]) {
                lenta_position++;
                st.pop();
                nrulechain = -1;
                result = TS_OK;

                MFST_TRACE3
            }
            else {
                MFST_TRACE4("TS_NOK/NS_NORULECHAIN")

                    savediagnosis(TS_NOK);
                result = reststate() ? TS_NOK : NS_NORULECHAIN;
            }
        }
        else {
            result = LENTA_END;
            MFST_TRACE4("LENTA_END")
        }

        return result;
    }
    void Mfst::printdiagnosis() {
        if (!trace_on) {
            return;
        }

        char buf[MFST_DIAGN_MAXSIZE];

        for (short i = 0; i < MFST_DIAGN_NUMBER; i++) {
            getDiagnosis(i, buf);

            if (buf[0] != '\0') {
                std::cout << buf << std::endl;
            }
        }
    }

    bool Mfst::start() {
        MFST_TRACE_START

            bool result = false;
        RC_STEP rc_step = step();

        while (rc_step == NS_OK || rc_step == NS_NORULECHAIN || rc_step == TS_OK || rc_step == TS_NOK) {
            rc_step = step();
        }

        switch (rc_step) {
        case LENTA_END: {
            MFST_TRACE4("------>LENTA_END")

                if (st.empty()) {
                    if (trace_on) {
                        int total_lines = (lex.lextable.size > 0) ? lex.lextable.table[lex.lextable.size - 1].sn : 0;
                        std::cout << std::setw(4) << std::left << 0 << ": "
                            << "всего строк " << total_lines << ", "
                            << "синтаксический анализ выполнен без ошибок" << std::endl;
                    }

                    result = true;
                }
                else {
                    printdiagnosis();
                }

            break;
        }

        case NS_NORULE:
        case NS_NORULECHAIN: {
            MFST_TRACE4("------>NS_NORULE")
                printdiagnosis();
            break;
        }

        case NS_ERROR: {
            MFST_TRACE4("------>NS_ERROR")

                if (trace_on) {
                    std::cout << "Ошибка в грамматике (неизвестный нетерминал)" << std::endl;
                }

            break;
        }

        case SURPRISE: {
            MFST_TRACE4("------>SURPRISE")

                if (trace_on) {
                    std::cout << "Неожиданный код возврата из step" << std::endl;
                }

            break;
        }

        default: {
            break;
        }
        }

        return result;
    }

    bool Mfst::savededucation() {
        delete[] deducation.nrules;
        deducation.nrules = nullptr;

        delete[] deducation.nrulechains;
        deducation.nrulechains = nullptr;

        size_t count = storestate.size();
        deducation.size = (short)count;

        if (count > 0) {
            deducation.nrules = new short[deducation.size];
            deducation.nrulechains = new short[deducation.size];

            for (size_t k = 0; k < count; k++) {
                MfstState state = storestate.c[k];
                deducation.nrules[k] = state.nrule;
                deducation.nrulechains[k] = state.nrulechain;
            }
        }

        return true;
    }

    void Mfst::printrules() {
        MfstState state;
        GRB::Rule rule;

        for (unsigned short k = 0; k < storestate.size(); k++) {
            state = storestate.c[k];
            rule = grebach.getRule(state.nrule);
            MFST_TRACE7
        }
    }

    void Mfst::printrules(std::ostream& out) {
        MfstState state;
        GRB::Rule rule;
        char local_rbuf[205];

        for (unsigned short k = 0; k < storestate.size(); k++) {
            state = storestate.c[k];
            rule = grebach.getRule(state.nrule);
            out << std::setw(4) << std::left << state.lenta_position << ": "
                << std::setw(20) << std::left << rule.getCRule(local_rbuf, state.nrulechain)
                << "\n";
        }
    }

}
