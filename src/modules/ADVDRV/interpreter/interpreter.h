#ifndef ADVDRV_INTERPRETER_H
#define ADVDRV_INTERPRETER_H

#include "adventure/program.h"

// Kinds of targets of an assignment, which are operators in expressions.
#define OPERATOR_NUMBER 7 // Offset of a double behind the code
#define OPERATOR_VARIABLE 8 // Index of a variable of the simulator

typedef struct AssignmentTarget {
    short isVariable;
    union {
        double* number;
        int variable;
    };
    int readOnly;
} AssignmentTarget;
typedef char CheckAssignmentTarget[sizeof(AssignmentTarget) == 12 ? 1 : -1];

// Operands follow the byte code directly and are not aligned. These are macros
// because inline functions of the original compiler leave traces that the retail
// code does not show. ReadInteger and ReadDouble rely on its casts to lvalues.
#define ReadByte() (*g_next++)
#define ReadInteger() (*((int*)g_next)++)
#define ReadDouble() (*((double*)g_next)++)

// Reconstruction-only inline helper.
__inline void SkipString(void)
{
    while (*g_next++)
        ;
}

#define OPERATOR_COUNT 64
#define STACK_SIZE 100

typedef void (*OperatorFunction)(void);
extern OperatorFunction g_operators[OPERATOR_COUNT];
extern unsigned g_stackSize;
extern double g_stack[STACK_SIZE];

void EndProgram(void); // 0x20611c70
void InvalidProgram(void); // 0x20611c80
void RunHandler(int target); // 0x20612120
void ExecuteStatement(void); // 0x20612f30

void InitializeOperators(void); // 0x20612f60
void ReadTarget(AssignmentTarget* target); // 0x20612f90
void Assign(AssignmentTarget* target, double value); // 0x20613020
double EvaluateNumber(void); // 0x20613060
int EvaluateInteger(void); // 0x206130d0
void Push(double value); // 0x206130e0
double Pop(void); // 0x20613110

#endif
