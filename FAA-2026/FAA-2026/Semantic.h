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
        IT::IDDATATYPE dataType = IT::UNTYPE;
        bool isArray = false;

        bool operator==(const ExprType& other) const {
            return dataType == other.dataType && isArray == other.isArray;
        }
        bool operator!=(const ExprType& other) const {
            return !(*this == other);
        }
    };

    struct FuncSignature {
        ExprType returnType;
        std::vector<ExprType> paramTypes;
    };

    struct SemanticContext {
        Lex::Lex* lex = nullptr;
        std::stack<int> scopeStack;
        int nextScopeId = 1;
        std::map<int, FuncSignature> signatures;

        bool insideFunction = false;
        ExprType currentFuncReturnType;
        bool currentFuncHasReturn = false;
        int currentFuncLine = 0;
    };

    void RegisterBuiltins(SemanticContext& ctx);

    int DeclareIdentifier(
        SemanticContext& ctx,
        int leIdx,
        int currentScope);

    int ResolveVariableOrFunc(SemanticContext& ctx, int leIdx);
    void CheckCondition(SemanticContext& ctx, int& pos, int line);
    ExprType EvaluateFunctionCall(SemanticContext& ctx, int funcItIdx, int& pos, int line);
    ExprType EvaluateArrayAccess(SemanticContext& ctx, int arrItIdx, int& pos, int line);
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
