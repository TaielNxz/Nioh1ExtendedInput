; Synthetic stack/register fixtures for the game-specific mouse detours.
EXTERN MouseCaptureGate:PROC
EXTERN MousePriorityInitGate:PROC
EXTERN MousePriorityMarkGate:PROC
EXTERN MousePriorityCheckGate:PROC
EXTERN MouseLabelHelperGate:PROC
EXTERN MouseLabelCaptureGate:PROC
EXTERN MouseLabelRowGate:PROC
EXTERN TestNativeLabel:WORD

PUBLIC TestMouseCapture
PUBLIC TestCaptureOriginal
PUBLIC TestCaptureLoop
PUBLIC TestCaptureExit
PUBLIC TestMousePriorityInit
PUBLIC TestPriorityInitOriginal
PUBLIC TestPriorityInitDone
PUBLIC TestMousePriorityMark
PUBLIC TestPriorityMarkOriginal
PUBLIC TestPriorityMarkValid
PUBLIC TestPriorityMarkSkip
PUBLIC TestMousePriorityCheck
PUBLIC TestPriorityCheckOriginal
PUBLIC TestPriorityCheckValid
PUBLIC TestPriorityCheckSkip
PUBLIC TestMouseLabelHelper
PUBLIC TestLabelHelperOriginal
PUBLIC TestLabelHelperDone
PUBLIC TestLabelHelperInvalid
PUBLIC TestMouseLabelCapture
PUBLIC TestLabelCaptureOriginal
PUBLIC TestLabelCaptureDone
PUBLIC TestMouseLabelRow
PUBLIC TestLabelRowOriginal
PUBLIC TestLabelRowDone

.code
TestMouseCapture PROC
    push rdi
    mov edi, ecx
    jmp MouseCaptureGate
TestMouseCapture ENDP
TestCaptureOriginal PROC
    inc edi
    cmp edi, 9
    jb TestCaptureLoop
    jmp TestCaptureExit
TestCaptureOriginal ENDP
TestCaptureLoop PROC
    mov eax, edi
    or eax, 100h
    pop rdi
    ret
TestCaptureLoop ENDP
TestCaptureExit PROC
    mov eax, edi
    or eax, 200h
    pop rdi
    ret
TestCaptureExit ENDP

TestMousePriorityInit PROC
    sub rsp, 48h
    mov rdx, rcx
    mov rax, 0AAAAAAAAAAAAAAAAh
    mov QWORD PTR [rsp+28h], rax
    mov QWORD PTR [rsp+30h], rax
    mov rax, 0101010101010101h
    jmp MousePriorityInitGate
TestMousePriorityInit ENDP
TestPriorityInitOriginal PROC
    mov QWORD PTR [rsp+28h], rax
    mov BYTE PTR [rsp+30h], al
    jmp TestPriorityInitDone
TestPriorityInitOriginal ENDP
TestPriorityInitDone PROC
    mov rax, QWORD PTR [rsp+28h]
    mov QWORD PTR [rdx], rax
    mov rax, QWORD PTR [rsp+30h]
    mov QWORD PTR [rdx+8], rax
    add rsp, 48h
    ret
TestPriorityInitDone ENDP

TestMousePriorityMark PROC
    push rbp
    mov rbp, rcx
    jmp MousePriorityMarkGate
TestMousePriorityMark ENDP
TestPriorityMarkOriginal PROC
    cmp rbp, 9
    jae TestPriorityMarkSkip
    jmp TestPriorityMarkValid
TestPriorityMarkOriginal ENDP
TestPriorityMarkValid PROC
    mov eax, 1
    pop rbp
    ret
TestPriorityMarkValid ENDP
TestPriorityMarkSkip PROC
    xor eax, eax
    pop rbp
    ret
TestPriorityMarkSkip ENDP

TestMousePriorityCheck PROC
    push rsi
    mov esi, ecx
    jmp MousePriorityCheckGate
TestMousePriorityCheck ENDP
TestPriorityCheckOriginal PROC
    cmp esi, -1
    je TestPriorityCheckSkip
    jmp TestPriorityCheckValid
TestPriorityCheckOriginal ENDP
TestPriorityCheckValid PROC
    mov eax, 1
    pop rsi
    ret
TestPriorityCheckValid ENDP
TestPriorityCheckSkip PROC
    xor eax, eax
    pop rsi
    ret
TestPriorityCheckSkip ENDP

TestMouseLabelHelper PROC
    mov edx, ecx
    jmp MouseLabelHelperGate
TestMouseLabelHelper ENDP
TestLabelHelperOriginal PROC
    lea rax, TestNativeLabel
    ret
TestLabelHelperOriginal ENDP
TestLabelHelperDone PROC
    ret
TestLabelHelperDone ENDP
TestLabelHelperInvalid PROC
    xor eax, eax
    ret
TestLabelHelperInvalid ENDP

TestMouseLabelCapture PROC
    push rbx
    push rdi
    mov rbx, rcx
    mov edi, edx
    jmp MouseLabelCaptureGate
TestMouseLabelCapture ENDP
TestLabelCaptureOriginal PROC
    lea rax, TestNativeLabel
    pop rdi
    pop rbx
    ret
TestLabelCaptureOriginal ENDP
TestLabelCaptureDone PROC
    pop rdi
    pop rbx
    ret
TestLabelCaptureDone ENDP

TestMouseLabelRow PROC
    push r13
    mov r13, rcx
    mov rax, rdx
    mov r9d, r8d
    jmp MouseLabelRowGate
TestMouseLabelRow ENDP
TestLabelRowOriginal PROC
    lea rax, TestNativeLabel
    pop r13
    ret
TestLabelRowOriginal ENDP
TestLabelRowDone PROC
    pop r13
    ret
TestLabelRowDone ENDP
END
