; Synthetic filter with the same initial instructions and original acceptance
; rules as the verified game filter. Its continuations return a test result.
PUBLIC TestInputFilter
PUBLIC TestInputFilterGate
PUBLIC TestInputFilterAccept
PUBLIC TestInputFilterReject

.code
TestInputFilter PROC
    mov r9, 0240000000001801h
    mov r10, 4000000008000005h
TestInputFilterGate LABEL NEAR
    lea eax, [rcx - 3Ah]
    cmp eax, 39h
    ja checkSecondMask
    bt r9, rax
    jc TestInputFilterReject
checkSecondMask:
    lea eax, [rcx - 79h]
    cmp eax, 3Eh
    ja checkUpperBound
    bt r10, rax
    jc TestInputFilterReject
checkUpperBound:
    cmp ecx, 0C5h
    je TestInputFilterReject
    cmp ecx, 0DBh
    jae TestInputFilterReject
TestInputFilterAccept LABEL NEAR
    mov eax, 1
    ret
TestInputFilterReject LABEL NEAR
    xor eax, eax
    ret
TestInputFilter ENDP
END
