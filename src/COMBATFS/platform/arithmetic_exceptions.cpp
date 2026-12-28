#include "arithmetic_exceptions.h"

// Original: COMBATFS.EXE 0x00414840
// FUNCTION: COMBATFS 0x00414840
DWORD DecodeExceptionSib(BYTE mode, BYTE scale, BYTE index, BYTE base,
                         EXCEPTION_POINTERS* exception)
{
    DWORD offset = 0;
    DWORD address = 0;
    switch (index) {
    case 0: offset = exception->ContextRecord->Eax; break;
    case 1: offset = exception->ContextRecord->Ecx; break;
    case 2: offset = exception->ContextRecord->Edx; break;
    case 3: offset = exception->ContextRecord->Ebx; break;
    case 5: offset = exception->ContextRecord->Ebp; break;
    case 6: offset = exception->ContextRecord->Esi; break;
    case 7: offset = exception->ContextRecord->Edi; break;
    }
    offset <<= scale;
    switch (base) {
    case 0: address = exception->ContextRecord->Eax; break;
    case 1: address = exception->ContextRecord->Ecx; break;
    case 2: address = exception->ContextRecord->Edx; break;
    case 3: address = exception->ContextRecord->Ebx; break;
    case 4: address = exception->ContextRecord->Esp; break;
    case 5:
        if (mode != 0)
            address = exception->ContextRecord->Ebp;
        break;
    case 6: address = exception->ContextRecord->Esi; break;
    case 7: address = exception->ContextRecord->Edi; break;
    }
    return address + offset;
}

// Original: COMBATFS.EXE 0x00414210
// FUNCTION: COMBATFS 0x00414210
LONG RecoverIntegerDivision(EXCEPTION_POINTERS* exception)
{
    BOOL signedDivide;
    DWORD fullDisplacement;
    DWORD byteDisplacement;
    BYTE base;
    BYTE index;
    BYTE scale;
    BYTE mode;
    BYTE operation;
    BYTE operand;
    BYTE opcode;
    DWORD length;
    BOOL byteOperand;
    BOOL wordOperand;
    const BYTE* instruction;



    wordOperand = FALSE;
    byteOperand = FALSE;
    length = 0;
    instruction = (const BYTE*)exception->ContextRecord->Eip;
    if (*instruction == 0x66) {
        wordOperand = TRUE;
        ++instruction;
        length = 1;
    }

    opcode = instruction[0];
    mode = instruction[1] >> 6;
    operation = (instruction[1] >> 3) & 7;
    operand = instruction[1] & 7;
    if ((opcode & 0xfe) != 0xf6)
        return EXCEPTION_CONTINUE_SEARCH;

    // Retail checks r/m before mod: even a register operand numbered four
    // consumes a SIB byte when calculating the resumed instruction address.
    if (operand == 4) {
        ++length;
        scale = instruction[2] >> 6;
        index = (instruction[2] >> 3) & 7;
        base = instruction[2] & 7;
        byteDisplacement = instruction[3];
        fullDisplacement = *(const DWORD*)(instruction + 3);
    } else {
        byteDisplacement = instruction[2];
        fullDisplacement = *(const DWORD*)(instruction + 2);
    }
    if (!(opcode & 1))
        byteOperand = TRUE;

    if (operation == 6)
        signedDivide = FALSE;
    else if (operation == 7)
        signedDivide = TRUE;
    else
        return EXCEPTION_CONTINUE_SEARCH;

    if (mode == 0) {
        if (operand == 5 || (operand == 4 && base == 5))
            length += 4;
        length += 2;
    } else if (mode == 1) {
        length += 3;
    } else if (mode == 2) {
        length += 6;
    } else if (mode == 3) {
        length += 2;
    }

    if (!signedDivide) {
        // DIV overflow: saturate the quotient and remainder registers.
        if (byteOperand) {
            exception->ContextRecord->Eax |= 0xffff;
        } else if (wordOperand) {
            exception->ContextRecord->Eax |= 0xffff;
            exception->ContextRecord->Edx |= 0xffff;
        } else {
            exception->ContextRecord->Eax = 0xffffffff;
            exception->ContextRecord->Edx = 0xffffffff;
        }
    } else {
        // IDIV: fetch the divisor to give the saturated quotient its sign.
        // The retail decoder selects the full general register even for F6;
        // it does not remap register codes four through seven to AH..BH.
        // Register reads leave the divisor unset for impossible codes.
        DWORD divisor;
        if (mode == 3) {
            switch (operand) {
            case 0: divisor = exception->ContextRecord->Eax; break;
            case 1: divisor = exception->ContextRecord->Ecx; break;
            case 2: divisor = exception->ContextRecord->Edx; break;
            case 3: divisor = exception->ContextRecord->Ebx; break;
            case 4: divisor = exception->ContextRecord->Esp; break;
            case 5: divisor = exception->ContextRecord->Ebp; break;
            case 6: divisor = exception->ContextRecord->Esi; break;
            case 7: divisor = exception->ContextRecord->Edi; break;
            }
        } else {
            // Retail reads a DWORD, then tests only the operand-width sign.
            if (mode == 0) {
                switch (operand) {
                case 0: divisor = exception->ContextRecord->Eax; break;
                case 1: divisor = exception->ContextRecord->Ecx; break;
                case 2: divisor = exception->ContextRecord->Edx; break;
                case 3: divisor = exception->ContextRecord->Ebx; break;
                case 4:
                    divisor = DecodeExceptionSib(mode, scale, index, base, exception);
                    if (base == 5)
                        divisor += fullDisplacement;
                    break;
                case 5: divisor = fullDisplacement; break;
                case 6: divisor = exception->ContextRecord->Esi; break;
                case 7: divisor = exception->ContextRecord->Edi; break;
                }
            } else if (mode == 1) {
                switch (operand) {
                case 0: divisor = exception->ContextRecord->Eax; break;
                case 1: divisor = exception->ContextRecord->Ecx; break;
                case 2: divisor = exception->ContextRecord->Edx; break;
                case 3: divisor = exception->ContextRecord->Ebx; break;
                case 4: divisor = DecodeExceptionSib(mode, scale, index, base, exception); break;
                case 5: divisor = exception->ContextRecord->Ebp; break;
                case 6: divisor = exception->ContextRecord->Esi; break;
                case 7: divisor = exception->ContextRecord->Edi; break;
                }
                // This is unsigned in retail, including displacement >= 128.
                divisor += byteDisplacement;
            } else if (mode == 2) {
                switch (operand) {
                case 0: divisor = exception->ContextRecord->Eax; break;
                case 1: divisor = exception->ContextRecord->Ecx; break;
                case 2: divisor = exception->ContextRecord->Edx; break;
                case 3: divisor = exception->ContextRecord->Ebx; break;
                case 4: divisor = DecodeExceptionSib(mode, scale, index, base, exception); break;
                case 5: divisor = exception->ContextRecord->Ebp; break;
                case 6: divisor = exception->ContextRecord->Esi; break;
                case 7: divisor = exception->ContextRecord->Edi; break;
                }
                divisor += fullDisplacement;
            }
            divisor = *(const DWORD*)divisor;
        }

        if (byteOperand) {
            char quotient = (char)divisor;
            char dividend = (char)(exception->ContextRecord->Eax >> 8);
            if ((quotient < 0 && dividend >= 0) || (quotient >= 0 && dividend < 0)) {
                exception->ContextRecord->Eax &= 0xffff0000;
                exception->ContextRecord->Eax |= 0x7f81;
            } else {
                exception->ContextRecord->Eax &= 0xffff0000;
                exception->ContextRecord->Eax |= 0x7f7f;
            }
        } else if (wordOperand) {
            short quotient = (short)divisor;
            short dividend = (short)exception->ContextRecord->Edx;
            if ((quotient < 0 && dividend >= 0) || (quotient >= 0 && dividend < 0)) {
                exception->ContextRecord->Eax &= 0xffff0000;
                exception->ContextRecord->Edx &= 0xffff0000;
                exception->ContextRecord->Eax |= 0x8001;
                exception->ContextRecord->Edx |= 0x7fff;
            } else {
                exception->ContextRecord->Eax &= 0xffff0000;
                exception->ContextRecord->Edx &= 0xffff0000;
                exception->ContextRecord->Eax |= 0x7fff;
                exception->ContextRecord->Edx |= 0x7fff;
            }
        } else {
            LONG quotient = (LONG)divisor;
            LONG dividend = (LONG)exception->ContextRecord->Edx;
            if ((quotient < 0 && dividend >= 0) || (quotient >= 0 && dividend < 0)) {
                exception->ContextRecord->Eax = 0x80000001;
                exception->ContextRecord->Edx = 0x7fffffff;
            } else {
                exception->ContextRecord->Eax = 0x7fffffff;
                exception->ContextRecord->Edx = 0x7fffffff;
            }
        }
    }
    exception->ContextRecord->Eip += length;
    return EXCEPTION_CONTINUE_EXECUTION;
}

// Original: COMBATFS.EXE 0x004149a0
// FUNCTION: COMBATFS 0x004149a0
LONG MaskFloatingPointException(EXCEPTION_POINTERS* exception)
{
    // Retail evidence: an inline FNCLEX, which also gives this function the
    // EBP frame VC5 sets up around __asm blocks.
    __asm fnclex
    exception->ContextRecord->FloatSave.ControlWord |= 0x3f;
    return EXCEPTION_CONTINUE_EXECUTION;
}

// Original: COMBATFS.EXE 0x004149c0
// FUNCTION: COMBATFS 0x004149c0
LONG FilterArithmeticException(EXCEPTION_POINTERS* exception)
{
    switch (exception->ExceptionRecord->ExceptionCode) {
    case EXCEPTION_FLT_DENORMAL_OPERAND:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_INEXACT_RESULT:
    case EXCEPTION_FLT_INVALID_OPERATION:
    case EXCEPTION_FLT_OVERFLOW:
    case EXCEPTION_FLT_STACK_CHECK:
    case EXCEPTION_FLT_UNDERFLOW:
        return MaskFloatingPointException(exception);
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
        return RecoverIntegerDivision(exception);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// Original: COMBATFS.EXE 0x00414a10
// FUNCTION: COMBATFS 0x00414a10
int RunWithArithmeticRecovery(GuardedApplicationCallback callback)
{
    // Retail has no return statement: the callback's result stays in EAX
    // across the guarded block, and callers return it (VC5 warns C4035).
    // The filter returns only CONTINUE_SEARCH or CONTINUE_EXECUTION, so the
    // handler never runs.
    __try {
        callback();
    } __except (FilterArithmeticException(GetExceptionInformation())) {
    }
}
