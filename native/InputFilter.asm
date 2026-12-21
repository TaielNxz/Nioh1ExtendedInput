; This local continuation runs at the verified Nioh keyboard filter boundary.
; ECX is the event code. Only EAX and flags are scratch at both continuations.
; The original event processing and state writes remain in the game.
EXTERN NativeIntegrationReady:DWORD
EXTERN NativeFilterOriginal:QWORD
EXTERN NativeFilterAccepted:QWORD
EXTERN NativeFilterRejected:QWORD
EXTERN NativeFilterHighRejections:QWORD
PUBLIC NativeInputFilter

.code
NativeInputFilter PROC
    cmp DWORD PTR [NativeIntegrationReady], 0
    je original
    cmp ecx, 0DBh
    jb accepted
    cmp ecx, 100h
    jae rejected
    lea eax, [rcx - 0DBh]
    bt QWORD PTR [NativeFilterHighRejections], rax
    jc rejected
accepted:
    jmp QWORD PTR [NativeFilterAccepted]
rejected:
    jmp QWORD PTR [NativeFilterRejected]
original:
    jmp QWORD PTR [NativeFilterOriginal]
NativeInputFilter ENDP
END
