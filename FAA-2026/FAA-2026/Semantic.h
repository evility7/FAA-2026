#pragma once
#include <stack>
#include <vector>
#include <map>
#include "Lexer.h"
#include "Error.h"
#include "LT.h"

namespace Semantic
{
    struct ExprType {
        IT::IDDATATYPE data_type = IT::UNTYPE;
        bool is_array = false;

        bool operator==(const ExprType& other) const {
            return data_type == other.data_type && is_array == other.is_array;
        }
        bool operator!=(const ExprType& other) const {
            return !(*this == other);
        }
    };

    struct FuncSignature {
        ExprType return_type;
        std::vector<ExprType> param_types;
    };

    struct SemanticContext {
        Lex::Lex* lex = nullptr;
        std::stack<int> scope_stack;
        int next_scope_id = 1;
        std::map<int, FuncSignature> signatures;

        bool inside_function = false;
        ExprType current_func_return_type;
        bool current_func_has_return = false;
        int current_func_line = 0;
    };

    void RegisterBuiltins(SemanticContext& ctx);

    int DeclareIdentifier(SemanticContext& ctx, int lex_row_idx, int current_scope);

    int ResolveVariableOrFunc(SemanticContext& ctx, int lex_rwo_idx);
    void CheckCondition(SemanticContext& ctx, int& pos, int line);
    ExprType EvaluateFunctionCall(SemanticContext& ctx, int func_it_idx, int& pos, int line);
    ExprType EvaluateArrayAccess(SemanticContext& ctx, int array_it_idx, int& pos, int line);
    ExprType EvaluateExpression(SemanticContext& ctx, int& pos);

    void HandleFunction(SemanticContext& ctx, int& i, int line);
    void HandleSet(SemanticContext& ctx, int& i, int line);
    void HandleConditionBlock(SemanticContext& ctx, int& i, int line);
    void HandleInlineAction(SemanticContext& ctx, int& i, int line);
    void HandleInlineIf(SemanticContext& ctx, int& i, int line);
    void HandleInput(SemanticContext& ctx, int& i, int line);
    void HandleReturn(SemanticContext& ctx, int& i, int line);
    void HandlePrint(SemanticContext& ctx, int& i, int line);

    void Analyze(Lex::Lex& lex);
}