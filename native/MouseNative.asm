; Mouse extensions for the verified Nioh build. Each detour preserves the
; original trampoline until the entire mouse integration is ready.
EXTERN MouseNativeReady:DWORD
EXTERN MouseCaptureOriginal:QWORD
EXTERN MouseCaptureNext:QWORD
EXTERN MouseCaptureDone:QWORD
EXTERN MousePriorityInitOriginal:QWORD
EXTERN MousePriorityInitDone:QWORD
EXTERN MousePriorityMarkOriginal:QWORD
EXTERN MousePriorityMarkValid:QWORD
EXTERN MousePriorityMarkSkip:QWORD
EXTERN MousePriorityCheckOriginal:QWORD
EXTERN MousePriorityCheckValid:QWORD
EXTERN MousePriorityCheckSkip:QWORD
EXTERN MouseLabelHelperOriginal:QWORD
EXTERN MouseLabelHelperDone:QWORD
EXTERN MouseLabelHelperInvalid:QWORD
EXTERN MouseLabelCaptureOriginal:QWORD
EXTERN MouseLabelCaptureDone:QWORD
EXTERN MouseLabelRowOriginal:QWORD
EXTERN MouseLabelRowDone:QWORD
EXTERN MouseLabelX1:WORD
EXTERN MouseLabelX2:WORD
EXTERN MouseLabelEmpty:WORD
EXTERN MousePriorityPassReady:PROC

PUBLIC MouseCaptureGate
PUBLIC MousePriorityInitGate
PUBLIC MousePriorityMarkGate
PUBLIC MousePriorityCheckGate
PUBLIC MouseLabelHelperGate
PUBLIC MouseLabelCaptureGate
PUBLIC MouseLabelRowGate

.code
; The mid-function gates are at native call-aligned positions. Preserve the
; volatile registers across this additional call and leave its boolean in ZF.
CHECK_PRIORITY_PASS MACRO
    sub rsp, 0C0h
    mov [rsp+20h], rax
    mov [rsp+28h], rcx
    mov [rsp+30h], rdx
    mov [rsp+38h], r8
    mov [rsp+40h], r9
    mov [rsp+48h], r10
    mov [rsp+50h], r11
    movdqu XMMWORD PTR [rsp+60h], xmm0
    movdqu XMMWORD PTR [rsp+70h], xmm1
    movdqu XMMWORD PTR [rsp+80h], xmm2
    movdqu XMMWORD PTR [rsp+90h], xmm3
    movdqu XMMWORD PTR [rsp+0A0h], xmm4
    movdqu XMMWORD PTR [rsp+0B0h], xmm5
    call MousePriorityPassReady
    test al, al
    movdqu xmm5, XMMWORD PTR [rsp+0B0h]
    movdqu xmm4, XMMWORD PTR [rsp+0A0h]
    movdqu xmm3, XMMWORD PTR [rsp+90h]
    movdqu xmm2, XMMWORD PTR [rsp+80h]
    movdqu xmm1, XMMWORD PTR [rsp+70h]
    movdqu xmm0, XMMWORD PTR [rsp+60h]
    mov r11, [rsp+50h]
    mov r10, [rsp+48h]
    mov r9, [rsp+40h]
    mov r8, [rsp+38h]
    mov rdx, [rsp+30h]
    mov rcx, [rsp+28h]
    mov rax, [rsp+20h]
    lea rsp, [rsp+0C0h]
ENDM

MouseCaptureGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je captureOriginal
    inc edi
    cmp edi, 11
    jb captureNext
    jmp QWORD PTR [MouseCaptureDone]
captureNext:
    jmp QWORD PTR [MouseCaptureNext]
captureOriginal:
    jmp QWORD PTR [MouseCaptureOriginal]
MouseCaptureGate ENDP

MousePriorityInitGate PROC
    pushfq
    cmp DWORD PTR [MouseNativeReady], 0
    je initOriginal
    popfq
    ; The verified frame reserves [rsp+28h..37h] before its stack cookie.
    mov QWORD PTR [rsp+28h], rax
    mov BYTE PTR [rsp+30h], al
    mov WORD PTR [rsp+31h], 0101h
    jmp QWORD PTR [MousePriorityInitDone]
initOriginal:
    popfq
    jmp QWORD PTR [MousePriorityInitOriginal]
MousePriorityInitGate ENDP

MousePriorityMarkGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je markOriginal
    cmp rbp, 9
    jb markValid
    cmp rbp, 11
    jae markSkip
    CHECK_PRIORITY_PASS
    jz markSkip
markValid:
    jmp QWORD PTR [MousePriorityMarkValid]
markSkip:
    jmp QWORD PTR [MousePriorityMarkSkip]
markOriginal:
    jmp QWORD PTR [MousePriorityMarkOriginal]
MousePriorityMarkGate ENDP

MousePriorityCheckGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je checkOriginal
    cmp esi, 9
    jb checkValid
    cmp esi, 11
    jae checkSkip
    CHECK_PRIORITY_PASS
    jz checkSkip
checkValid:
    jmp QWORD PTR [MousePriorityCheckValid]
checkSkip:
    jmp QWORD PTR [MousePriorityCheckSkip]
checkOriginal:
    jmp QWORD PTR [MousePriorityCheckOriginal]
MousePriorityCheckGate ENDP

; Each label continuation is immediately after the native localization call.
; RAX supplies its wide-string result. The game still formats the text.
MouseLabelHelperGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je helperOriginal
    cmp edx, 9
    jb helperOriginal
    je helperX1
    cmp edx, 10
    je helperX2
    jmp QWORD PTR [MouseLabelHelperInvalid]
helperX1:
    lea rax, MouseLabelX1
    jmp QWORD PTR [MouseLabelHelperDone]
helperX2:
    lea rax, MouseLabelX2
    jmp QWORD PTR [MouseLabelHelperDone]
helperOriginal:
    jmp QWORD PTR [MouseLabelHelperOriginal]
MouseLabelHelperGate ENDP

MouseLabelCaptureGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je labelCaptureOriginal
    ; BCE9E4 loads the pending mouse selector from the editor, not the row index.
    movsxd rdi, DWORD PTR [rbx+138h]
    cmp edi, 9
    jb labelCaptureOriginal
    je labelCaptureX1
    cmp edi, 10
    je labelCaptureX2
    lea rax, MouseLabelEmpty
    jmp QWORD PTR [MouseLabelCaptureDone]
labelCaptureX1:
    lea rax, MouseLabelX1
    jmp QWORD PTR [MouseLabelCaptureDone]
labelCaptureX2:
    lea rax, MouseLabelX2
    jmp QWORD PTR [MouseLabelCaptureDone]
labelCaptureOriginal:
    jmp QWORD PTR [MouseLabelCaptureOriginal]
MouseLabelCaptureGate ENDP

MouseLabelRowGate PROC
    cmp DWORD PTR [MouseNativeReady], 0
    je labelRowOriginal
    ; BCF604..BCF614 computes the row offset in RAX and reads its mouse selector
    ; into R9. Read the binding field itself, retaining the original row offset.
    movsxd r9, DWORD PTR [rax+r13+150h]
    cmp r9d, 9
    jb labelRowOriginal
    je labelRowX1
    cmp r9d, 10
    je labelRowX2
    lea rax, MouseLabelEmpty
    jmp QWORD PTR [MouseLabelRowDone]
labelRowX1:
    lea rax, MouseLabelX1
    jmp QWORD PTR [MouseLabelRowDone]
labelRowX2:
    lea rax, MouseLabelX2
    jmp QWORD PTR [MouseLabelRowDone]
labelRowOriginal:
    jmp QWORD PTR [MouseLabelRowOriginal]
MouseLabelRowGate ENDP
END
