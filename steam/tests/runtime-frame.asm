; Minimal VC4 frame. A throwing callback must execute the one cleanup
; in the 19930520 unwind map before reaching the caller's C++ catch.
.386
.model flat
option casemap:none
EXTERN ___CxxFrameHandler:NEAR
EXTERN _recordCleanup:NEAR
.const
frameInfo DD 19930520h, 1, OFFSET unwindMap, 0, 0, 0, 0, 0
unwindMap DD -1, OFFSET releaseLocal
.code
assume fs:nothing
frameHandler PROC
    mov eax, OFFSET frameInfo
    jmp ___CxxFrameHandler
frameHandler ENDP
.safeseh frameHandler
releaseLocal PROC
    jmp _recordCleanup
releaseLocal ENDP
PUBLIC _legacyFrame
_legacyFrame PROC
    push ebp
    mov ebp, esp
    push 0
    push OFFSET frameHandler
    push dword ptr fs:[0]
    mov fs:[0], esp
    push ecx
    mov [ebp-16], esp
    call dword ptr [ebp+8]
    mov ecx, [ebp-12]
    mov fs:[0], ecx
    leave
    ret
_legacyFrame ENDP
END
